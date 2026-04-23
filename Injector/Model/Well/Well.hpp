/** @file Well.hpp
 * @brief Дескрипторы материала скважины и базовые структуры распределения потока по пластам.
 * @details Содержит структуры WellMaterial, IWellDesign, Well_Explicit и Well_KH,
 * реализующие геометрию скважины и логику вычисления RFP/WFP.
 */
#pragma once

#include <vector>
#include <algorithm>
#include <numbers>
#include <numeric>
#include <cmath>
#include <cassert>

#include <Eigen/Core>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Well/WellHoles.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>

namespace GPN
{
    /** @brief Дескриптор материалов кольцевых зон скважины до призабойной поверхности.
     * @details Задаёт материалы (теплопроводность, свойства) кольцевого пространства и цемента.
     * Свойства могут варьироваться вдоль вертикали. Труба заканчивается на глубине tube_depth.
     */
    /** @brief Базовый интерфейс конструкции скважины.
     * @details Хранит индикаторы проницаемых и перфорированных слоёв,
     * весовые профили RFP и WFP и сумму весов для нормировки.
     */
    struct IWellDesign
    {
        /** @brief Конструктор базового дескриптора конструкции скважины.
         * @param is_permeable индикатор проницаемых слоёв
         * @param is_perforated индикатор перфорированных слоёв
         * @param RFP_weights весовой профиль потока на призабойной поверхности
         */
        IWellDesign(
            const Logs::IsPermeable &is_permeable,
            const Logs::IsPerforated &is_perforated,
            const StepPropertyContainer &RFP_weights)
            : is_permeable{is_permeable},
              is_perforated{is_perforated},
              RFP_weights{RFP_weights},
              WFP_weights{wfp_weights(Logs::IsGhostLayerFactory::create(is_permeable, is_perforated), RFP_weights, layer_id(is_perforated))},
              weights_sum{RFP_weights.sum()},
              its_top_collector_cell_id{layer_id(is_perforated)}
        {
            assert(is_permeable.size() == is_permeable.grid.dual_steps.size());
            assert(is_perforated.size() == is_perforated.grid.dual_steps.size());
        }
        using Grid_t = Logs::StepPropertyGrid::Grid_t;

        LogValuesContainer get_RFP(const auto &history_record) const = delete;
        LogValuesContainer get_WFP(const auto &history_record) const = delete;
        LogValuesContainer get_verticle_cement_flow(const auto &history_record) const = delete;

        /** @brief Индикатор проницаемых слоёв пласта. */
        const Logs::IsPermeable is_permeable;
        /** @brief Индикатор перфорированных слоёв колонны. */
        const Logs::IsPerforated is_perforated;

        /** @brief Весовой профиль потока на призабойной поверхности (RFP). */
        const StepPropertyContainer RFP_weights;
        /** @brief Весовой профиль потока на внутренней стенке трубы (WFP). */
        const StepPropertyContainer WFP_weights;
        /** @brief Сумма весов RFP для нормировки. */
        const RealType weights_sum;

        /** @brief Получить индекс верхнего контрольного объёма коллектора (откуда уходит переток).
         * @return индекс верхнего перфорированного контрольного объёма
         */
        ptrdiff_t top_collector_cell_id() const
        {
            return its_top_collector_cell_id;
        }

    private:
        /** @brief Вычислить весовой профиль WFP с перераспределением потока через фиктивный слой с течением ЗКЦ.
         * @param is_ghost индикатор фиктивных слоёв
         * @param RFP_weights входной весовой профиль RFP
         * @param top_collector_cell_id индекс верхнего коллекторного контрольного объёма
         * @return весовой профиль WFP
         */
        static StepPropertyContainer wfp_weights(
            const Logs::IsGhostLayer &is_ghost,
            const StepPropertyContainer &RFP_weights,
            const ptrdiff_t top_collector_cell_id)
        {
            // the well rate is zero at the ghost layer
            StepPropertyContainer WFP_weights{RFP_weights * (1.0 - is_ghost.log_vals)};
            // all ghost layer fluxes flow through the top collector layer
            WFP_weights(top_collector_cell_id) = (RFP_weights * is_ghost.log_vals).sum() + RFP_weights(top_collector_cell_id);
            return WFP_weights;
        }

        /** @brief Найти индекс первого перфорированного контрольного объёма.
         * @param indicator логический индикатор (перфорация)
         * @return индекс первого контрольного объёма, для которого indicator == 1.0
         */
        static ptrdiff_t layer_id(const auto &indicator)
        {
            const auto perforated_it = std::ranges::find(indicator.log_vals, 1.0);
            return std::distance(indicator.log_vals.cbegin(), perforated_it);
        }
        /** @brief Индекс контрольного объёма, откуда переток покидает колонну (верхний перфорированный слой). */
        const ptrdiff_t its_top_collector_cell_id{-1ll};
    };

    /** @brief Конструкция скважины с явно заданными весовыми профилями RFP и WFP.
     * @details Реализует вычисление RFP, WFP и вертикального потока в цементе при заданном дебите
     * или при заданном давлении (только дебит поддерживается в данной реализации).
     */
    struct Well_Explicit
        : public IWellDesign
    {
        /** @brief Конструктор скважины с явными весами.
         * @param is_permeable индикатор проницаемых слоёв
         * @param is_perforated индикатор перфорированных слоёв
         * @param weights весовой профиль RFP
         */
        Well_Explicit(
            const Logs::IsPermeable &is_permeable,
            const Logs::IsPerforated &is_perforated,
            const StepPropertyContainer &weights)
            : IWellDesign{
                  is_permeable,
                  is_perforated,
                  /*RFP_weights*/ weights}
        {
        }

        template <typename HistoryRecord_t>
        auto get_RFP(const HistoryRecord_t &history_record) const
        {
            return get_RFP(history_record.rate, history_record.pressure);
        }
        template <typename HistoryRecord_t>
        auto get_WFP(const HistoryRecord_t &history_record) const
        {
            return get_WFP(history_record.rate, history_record.pressure);
        }
        template <typename HistoryRecord_t>
        auto get_verticle_cement_flow(const HistoryRecord_t &history_record) const
        {
            return get_verticle_cement_flow(history_record.rate, history_record.pressure);
        }

    protected:
        StepPropertyContainer get_verticle_cement_flow(
            RealType rate,
            RealType pressure) const
        {
            if (std::isnan(rate))
            { // define rate from pressure
                throw std::invalid_argument("cement flow: Rate must be set");
            }
            else if (std::isnan(pressure))
            { // define pressure from rate
                assert(!std::isnan(rate));
                //        assert(rate >= 0.0);

                const auto rfp_vals{get_RFP(rate, pressure)};
                // leftover flowrate along the well
                LogValuesContainer cum_sum{LogValuesContainer::Zero(is_permeable.grid.dual_size())};
                std::partial_sum(
                    rfp_vals.cbegin(),
                    rfp_vals.cbegin() + top_collector_cell_id(),
                    cum_sum.begin() + 1ll, std::plus<RealType>());
                // the flow in cement goes UP,
                // while the flow in the tube -- DOWN
                return -cum_sum;
            }
            else
                throw std::invalid_argument("cement flow: Either rate or pressure must be set, but not both.");
        }

        StepPropertyContainer get_RFP(
            RealType rate,
            RealType pressure) const
        {
            if (std::isnan(rate))
            { // define rate from pressure
                throw std::invalid_argument("RFP: Rate must be set");
            }
            else if (std::isnan(pressure))
            { // define pressure from rate
                assert(!std::isnan(rate));
                //    assert(rate >= 0.0);
                return ((rate / weights_sum) * RFP_weights).eval();
            }
            else
                throw std::invalid_argument("RFP: Either rate or pressure must be set, but not both.");
        }

        StepPropertyContainer get_WFP(
            RealType rate,
            RealType pressure) const
        {
            if (std::isnan(rate))
            { // define rate from pressure
                throw std::invalid_argument("WFP: Rate must be set");
            }
            else if (std::isnan(pressure))
            { // define pressure from rate
                assert(!std::isnan(rate));
                //    assert(rate >= 0.0);
                return ((rate / weights_sum) * WFP_weights).eval();
            }
            else
                throw std::invalid_argument("WFP: Either rate or pressure must be set, but not both.");
        }
    };

    /** @brief Конструкция скважины с явным заданием деления дебита по пластам (закон Дюпюи).
     * @details Предполагается несжимаемый флюид в пласте.
     * Дебит и давление связаны через формулу Дюпюи: Q = 2*pi*k*h/(mu*ln(Rext/r_w)) * p.
     */
    struct Well_KH
        : public Well_Explicit
    {
        /** @brief Конструктор скважины.
         * @param fluid свойства флюида (вязкость)
         * @param is_permeable индикатор проницаемых слоёв
         * @param is_perforated индикатор перфорированных слоёв
         * @param permeability проницаемость по слоям, м²
         * @param holes геометрия скважины (радиусы)
         * @param Rext радиус внешнего контура дренирования, м
         */
        Well_KH(
            const PhaseProperties &fluid,
            const Logs::IsPermeable &is_permeable,
            const Logs::IsPerforated &is_perforated,
            const StepPropertyContainer &permeability,
            const WellHoles &holes,
            const RealType Rext)
            : Well_Explicit{
                  is_permeable,
                  is_perforated,
                  /*RFP_weights*/ permeability * is_permeable.grid.dual_steps * (StepPropertyContainer)is_permeable},
              fluid{fluid}, log_dist{std::log(Rext / holes.sandface_radius)}
        {
            assert(permeability.size() == is_permeable.grid.dual_steps.size());
        }

        template <typename HistoryRecord_t>
        auto get_RFP(const HistoryRecord_t &history_record) const
        {
            return get_RFP(history_record.rate, history_record.pressure);
        }
        template <typename HistoryRecord_t>
        auto get_WFP(const HistoryRecord_t &history_record) const
        {
            return get_WFP(history_record.rate, history_record.pressure);
        }

    protected:
        StepPropertyContainer get_RFP(
            RealType rate,
            RealType pressure) const
        {
            if (std::isnan(rate))
            { // define rate from pressure
                assert(!std::isnan(pressure));
                rate = 2 * std::numbers::pi / fluid.viscosity / log_dist * pressure * weights_sum;
            }
            else if (std::isnan(pressure))
            { // define pressure from rate
                assert(!std::isnan(rate));
                pressure = rate / (2 * std::numbers::pi / fluid.viscosity / log_dist * weights_sum);
            }
            else
                assert("Incorrect injector regime!");

            assert(((pressure == 0.0) && (rate == 0.0)) || ((pressure > 0.0) && (rate > 0.0)));
            return ((rate / weights_sum) * RFP_weights).eval();
        }

        StepPropertyContainer get_WFP(
            RealType rate,
            RealType pressure) const
        {
            if (std::isnan(rate))
            { // define rate from pressure
                assert(!std::isnan(pressure));
                rate = 2 * std::numbers::pi / fluid.viscosity / log_dist * pressure * weights_sum;
            }
            else if (std::isnan(pressure))
            { // define pressure from rate
                assert(!std::isnan(rate));
                pressure = rate / (2 * std::numbers::pi / fluid.viscosity / log_dist * weights_sum);
            }
            else
                assert("Incorrect injector regime!");

            assert(((pressure == 0.0) && (rate == 0.0)) || ((pressure > 0.0) && (rate > 0.0)));

            return ((rate / weights_sum) * WFP_weights).eval();
        }

    private:
        /** @brief Логарифм отношения внешнего контура к радиусу призабойной поверхности: ln(Rext/r_w). */
        const RealType log_dist;
        /** @brief Свойства флюида (вязкость). */
        const PhaseProperties fluid;
    };
} // GPN
