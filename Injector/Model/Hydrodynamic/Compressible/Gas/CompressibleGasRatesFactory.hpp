/**
 * @file CompressibleGasRatesFactory.hpp
 * @brief Фабрика расходов для сжимаемого газа.
 * @details Наследует @ref GPN::FaceProperties::SomeRatesFactory и реализует вычисление массовых
 *          расходов на гранях контрольных объёмов с учётом зависимости
 *          плотности и вязкости газа от температуры и давления.
 *          Теплоёмкость для умножения теплового потока вычисляется
 *          поячеечно (для реального газа) или используется константное
 *          значение (для упрощённой модели PointGas).
 */
#pragma once

#include <cassert>
#include <vector>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/History/InjectorRegimes.hpp>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <Injector/Properties/FlowField.hpp>
#include <Injector/Properties/FaceProperties.hpp>
#include <Injector/Properties/JT_FieldFactory.hpp>

#include <Injector/Model/Hydrodynamic/SomeRatesFactory.hpp>

namespace GPN
{
    namespace GasFaceProperties
    {
        /**
         * @brief Фабрика расходов для сжимаемого газа с T,P-зависимыми свойствами.
         * @details Расход газа на грани контрольного объёма:
         *          @f$ q_{ij} = kh_{ij} \cdot K(T_{ij}, P_{ij}) \cdot (P_i - P_j) @f$,
         *          где @f$ K = \rho/\mu @f$ — отношение плотности к вязкости,
         *          @f$ kh_{ij} = 2\pi h k / \ln(r/r) @f$ — проницаемость на грани
         *          (произведение абсолютной проницаемости и площади грани).
         * @tparam Grid2D_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         * @tparam Fluid_t Тип газа.
         * @tparam Hydrodynamics_t Тип объекта поля давления.
         */
        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct CompressibleGasRatesFactory
            : public FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
        {
            /** @brief Псевдоним базового класса. */
            using Base = FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
            using Base::first_size;
            using Base::fluid;
            using Base::get_history_record;
            using Base::get_pressure_field;
            using Base::grid2D_rocks;
            using Base::history;
            using Base::second_size;
            using Base::solution;
            using Base::well;

            /**
             * @brief Конструктор фабрики расходов газа.
             * @details Сохраняет @ref kh_factor — произведение проницаемости на
             *          площадь граней контрольных объёмов (нормальных ко второй оси).
             *          Выполняет проверки размерностей и корректности значений.
             * @param pressure_field Разделяемый указатель на поле давления газа.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param well Изменяемый указатель на объект скважины.
             * @param history Изменяемый указатель на историю режима.
             * @param fluid Константная ссылка на объект газа.
             * @param overall_temperature Поле температуры по всей расчётной области.
             */
            CompressibleGasRatesFactory(
                cptr<Hydrodynamics_t> pressure_field,
                const cptr<Grid2D_t> grid2D_rocks,
                const ptr<Well_t> well,
                const ptr<History_t> history,
                const Fluid_t &fluid,
                const GridNodeValues2D &overall_temperature)
                : Base{pressure_field, grid2D_rocks, well, history, fluid},
                  kh_factor{pressure_field->face_permeability_axes2()},
                  overall_temperature{overall_temperature}
            {
                const auto &face_permeability{pressure_field->face_permeability_axes2()};
                assert(face_permeability.rows() == first_size);
                assert(face_permeability.cols() == second_size - Grid2D_t::l_margin - 1ll);

                for (auto col{Grid2D_t::l_margin + 1ll}, count{0ll}; col < second_size; ++col, ++count)
                {
                    for (auto row{0ll}; row < kh_factor.rows(); ++row)
                        assert(!std::isnan(kh_factor(row, count)) && !std::isinf(kh_factor(row, count)));
                }
            }

            /**
             * @brief Обновляет поле потоков на следующем шаге по времени.
             * @details Вычисляет массовые расходы газа на гранях контрольных
             *          объёмов. Для теплоёмкости использует:
             *          - поячеечные значения cp(T, P) — для реального газа;
             *          - константу — для упрощённой модели PointGas.
             *          Значения T и P на гранях вычисляются как среднеарифметические
             *          значений в соседних узлах.
             * @param t Текущий момент времени.
             * @param t_step Шаг до следующего момента.
             */
            void set_flow_field(double t, RealType t_step)
            {
                const auto &T{overall_temperature};
                const auto &P{Base::get_pressure_field()};
                const auto &kh{kh_factor};
                const auto &gas{fluid};
                const auto margin{grid2D_rocks->l_margin};
                assert(margin == 3ll);
                const auto sandface_temperature{Base::well->get_sandface_temperature()};

                const auto first_size{this->first_size};
                const auto second_size{this->second_size};

                Base::set_flow_field(
                    t, t_step,
                    // MASS rates setter in collector
                    [&kh, &gas, &T, this](
                        const ptrdiff_t /*count*/ collector_col, const ptrdiff_t /*col*/ full_field_col,
                        const auto &overall_pressure)
                    {
                        assert(kh.cols()+4ll == overall_pressure.cols());
                        // K = rho/mu
                        // kh = 2*pi*h*k/log(r/r)
                        const auto K{gas.K(
                            (T.col(full_field_col - 1ll) + T.col(full_field_col)) / 2,
                            (overall_pressure.col(full_field_col - 1ll) + overall_pressure.col(full_field_col)) / 2)};
                        // const auto out{(kh.col(count) * K * (P.col(col - 1ll) - P.col(col))).eval()};
                        // std::cout << "rate:\n" << out.transpose() <<  std::endl;
                        return (kh.col(collector_col) * K *
                                (overall_pressure.col(full_field_col - 1ll) - overall_pressure.col(full_field_col)))
                            .eval();
                    },
                    // sandface_pressure setter in well
                    [&sandface_temperature, this](const auto &record, const auto &collector_pressure)
                    {
                        const auto out{
                            this->well->get_pressure_at_sandface(
                                record,
                                sandface_temperature,
                                collector_pressure)};

                        assert(std::all_of(
                            out.cbegin(),
                            out.cend(),
                            [](const auto &v)
                            {
                                return !std::isnan(v) && !std::isinf(v);
                            }));

                        return out;
                    },
                    // heat_capacity calculator
                    FaceProperties::HeatCapacityMultiplier /*<T1,T2>*/ {
                        [&T, &P, &gas, first_size, second_size]() { // multiier for verticle rates
                            if constexpr (
                                std::is_same_v<
                                    PhasePointProperties::PointGas, std::decay_t<decltype(gas)>>)
                            { // if gas-type == PhasePointProperties::PointGas
                                // then return a const value
                                return gas.specific_heat_capacity(nullptr, nullptr);
                            }
                            else
                            { // otherwise gas properties are T,P-dependent,
                                // calculate the matrix of property value
                                // using namespace Eigen::placeholders;
                                FaceValuesContainer local_T(first_size + 1ll, second_size),
                                    local_P(first_size + 1ll, second_size);

                                local_T.row(0ll) = T.row(0ll);
                                local_T.middleRows(1, first_size - 1ll) = (T.topRows(first_size - 1ll) + T.bottomRows(first_size - 1ll)) / 2;
                                local_T.bottomRows<1ll>() = T.bottomRows<1ll>();

                                local_P.row(0ll) = P.row(0ll);
                                local_P.middleRows(1, first_size - 1ll) = (P.topRows(first_size - 1ll) + P.bottomRows(first_size - 1ll)) / 2;
                                local_P.bottomRows<1ll>() = P.bottomRows<1ll>();

                                return gas.specific_heat_capacity(FieldTD::T{local_T}, FieldTD::P{local_P});
                            }
                        },
                        [&T, &P, &gas, first_size, second_size]() { // multiier for horizontal rates
                            if constexpr (
                                std::is_same_v<
                                    PhasePointProperties::PointGas, std::decay_t<decltype(gas)>>)
                            { // if gas-type == PhasePointProperties::PointGas
                                // then return a const value
                                return gas.specific_heat_capacity(nullptr, nullptr);
                            }
                            else
                            { // otherwise gas properties are T,P-dependent,
                                // calculate the matrix of property value
                                // using namespace Eigen::placeholders;
                                FaceValuesContainer local_T(first_size, second_size + 1ll),
                                    local_P(first_size, second_size + 1ll);

                                local_T.col(0ll) = T.col(0ll);
                                local_T.middleCols(1, second_size - 1ll) = (T.leftCols(second_size - 1ll) + T.rightCols(second_size - 1ll)) / 2;
                                local_T.rightCols<1ll>() = T.rightCols<1ll>();

                                local_P.col(0ll) = P.col(0ll);
                                local_P.middleCols(1, second_size - 1ll) = (P.leftCols(second_size - 1ll) + P.rightCols(second_size - 1ll)) / 2;
                                local_P.rightCols<1ll>() = P.rightCols<1ll>();

                                return gas.specific_heat_capacity(FieldTD::T{local_T}, FieldTD::P{local_P});
                            }
                        }});
            }

            /**
             * @brief Произведение абсолютной проницаемости на площадь граней
             *        контрольных объёмов, нормальных ко второй оси.
             * @details Размер: (first_size) × (second_size - l_margin - 1).
             *          Для газа совпадает с проницаемостью, умноженной на @f$ 2\pi h @f$.
             */
            const FaceValuesContainer kh_factor;
            /** @brief Константная ссылка на поле температуры по всей расчётной области. */
            const GridNodeValues2D &overall_temperature;

        private:
            // static auto set_kh_factor(const auto &permeability, const auto &h)
            // {
            //     const auto pi{std::numbers::pi_v<RealType>};
            //     return FaceValuesContainer{permeability.colwise() * (h * 2.0 * pi)};
            // }
        };
    } // GasFaceProperties
} // GPN
