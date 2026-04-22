/**
 * @file IncompressibleFluid.hpp
 * @brief Поле давления для несжимаемого флюида в коллекторе.
 * @details Реализует аналитическое вычисление поля давления для несжимаемой
 *          жидкости на основе логарифмической зависимости давления от радиуса
 *          (закон Дарси в стационарной постановке). Давление в каждом узле
 *          коллектора вычисляется напрямую без решения СЛАУ.
 */
#pragma once

#include <numbers>
#include <cassert>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>

namespace GPN
{
    namespace Hydrodynamic
    {
        /**
         * @brief Поле давления несжимаемого флюида с аналитическим решением.
         * @details Давление в каждом узле радиальной сетки вычисляется по формуле:
         *          @f[ P(r) = P_{ext} + \frac{-\mu \ln(r/r_{max})}{2\pi h k} \cdot Q @f]
         *          где @f$ Q @f$ — текущий расход из скважины (RFP),
         *          @f$ h @f$ — мощность слоя, @f$ k @f$ — проницаемость,
         *          @f$ \mu @f$ — вязкость флюида.
         *          Вспомогательный член @ref auxillary_term вычисляется один раз
         *          в конструкторе.
         * @tparam CollectorDataFactory_t Двухпараметровая шаблонная фабрика данных
         *         коллектора.
         * @tparam Grid2D_Rocks_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Fluid_t Тип несжимаемого флюида.
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         */
        template <
            template <typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct IncompressibleFluidField
            : public Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t,
                  Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
        {
            /** @brief Тип исходной двумерной сетки (без разреза). */
            using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
            /** @brief Псевдоним базового класса. */
            using Base = Hydrodynamic::SomeFluidField<
                CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>;
            using Base::grid2D;
            using Base::P;
            using Base::P_prev;
            using Base::well;

            /**
             * @brief Конструктор поля давления несжимаемого флюида.
             * @details Вычисляет вспомогательный член @ref auxillary_term
             *          через статический метод @ref set_auxillary_term.
             *          Для слоёв с нулевой проницаемостью член обнуляется.
             * @param start_time Начальный момент времени.
             * @param collector_data_factory Фабрика данных коллектора.
             * @param well Объект скважины.
             * @param history Разделяемый указатель на историю режима.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param overall_temperature Поле температуры по всей области.
             * @param overall_pressure Поле давления по всей области (изменяемое).
             */
            IncompressibleFluidField(
                const RealType start_time,
                const auto /*CollectorDataFactory<Fluid_t, Grid2D_Rocks_t>*/ &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : Base{
                      start_time,
                      collector_data_factory,
                      well, history, grid2D_rocks,
                      overall_temperature, overall_pressure},
                  ext_pressure{Base::collector_data_factory.ext_pressure_log()},
                  auxillary_term{set_auxillary_term(
                      Base::fluid, collector_data_factory.permeability_log(),
                      grid2D_rocks)},
                  first_size{
                      grid2D_rocks->grid2D->first_coord().mesh_size()},
                  second_size{
                      grid2D_rocks->grid2D->second_coord().mesh_size()}
            {
            }

            /**
             * @brief Вычисляет поле давления аналитически и обновляет давление
             *        в коллекторе и на забое.
             * @details Давление:
             *          @f[ P = \mathtt{auxillary\_term} \cdot \mathrm{RFP} + P_{ext} @f]
             *          для каждого узла коллектора. Давление на забое вычисляется
             *          через функтор @p sandface_pressure.
             * @tparam HistoryRecord_t Тип записи истории режима.
             * @tparam Functor2_t Тип функтора для давления на забое.
             * @param time_step Шаг по времени.
             * @param history_record Запись текущего интервала истории.
             * @param sandface_pressure Функтор, вычисляющий давление на забое.
             */
            template <
                typename HistoryRecord_t,
                typename Functor2_t>
            void set_pressure_field(
                const RealType time_step,
                const HistoryRecord_t &history_record,
                Functor2_t &&sandface_pressure)
            {
                // copy by value, rather then by reference
                Base::P_prev = Base::P;
                const StepPropertyContainer RFP{well.get_RFP(history_record)};
                // set pressure in reservoir according to analytical formulas
                Base::P.rightCols(second_size - Grid2D_Rocks_t::l_margin) =
                    ((auxillary_term.colwise() * RFP).colwise() + ext_pressure.log_vals).eval();
                // get pressure at the sandface
                Base::P.leftCols(Grid2D_Rocks_t::l_margin).colwise() =
                    sandface_pressure(history_record, Base::grid2D_rocks->map(P));

                Base::set_time(time_step, history_record);
            }

            /**
             * @brief Возвращает текущее поле давления в области коллектора.
             * @return Двумерный массив давлений коллектора (по значению).
             */
            const auto get_rock_pressure() const
            {
                return GridNodeValues2D{Base::grid2D_rocks->map(P)};
            }

        private:
            /** @brief Ссылка на лог внешнего давления (пластовое давление на границе). */
            const Logs::ExternalPressure &ext_pressure;
            /**
             * @brief Вспомогательный член для аналитического вычисления давления:
             *        @f$ \frac{-\mu \ln(r/r_{max})}{2\pi h k} @f$ для каждого узла сетки.
             */
            const CellNodesContainer2D auxillary_term;
            /** @brief Число ячеек сетки по первой оси (вертикальной). */
            const ptrdiff_t first_size, second_size;

            /**
             * @brief Вычисляет вспомогательный член @ref auxillary_term.
             * @details Для каждой ячейки коллектора:
             *          @f[ \mathtt{aux}(i, j) = \frac{-\mu \ln(r_j/r_{max})}{2\pi h_i k_i} @f]
             *          Для слоёв с нулевой проницаемостью (k = 0) член обнуляется.
             * @param fluid Объект несжимаемого флюида (для вязкости).
             * @param permeability Лог проницаемости по слоям.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @return Двумерный массив вспомогательных коэффициентов.
             */
            static GridNodeValues2D set_auxillary_term(
                const auto &fluid,
                const auto &permeability,
                const auto grid2D_rocks)
            {
                const auto pi{std::numbers::pi_v<RealType>};
                const auto area{(2.0 * pi) * grid2D_rocks->first_coord().volumes()};
                const auto &r_grid{grid2D_rocks->second_coord()};
                const auto r_max{r_grid.mesh_back()};
                // const auto r_min{r_grid.dual_front()}; // sandface

                const auto &r_nodes{r_grid.mesh_nodes};

                const StepPropertyContainer temp1{(-fluid.viscosity) * (r_nodes / r_max).log()};
                StepPropertyContainer temp2{1.0 / (area * permeability.log_vals)};

                // account for layers with zero permeability
                for (auto row{0ll}; row < permeability.size(); ++row)
                    if (permeability(row) == 0.0)
                        temp2(row) = 0.0;

                const GridNodeValues2D temp{(temp2.matrix() * temp1.transpose().matrix()).array()};

                assert(temp.rows() == grid2D_rocks->first_coord().mesh_size());
                assert(temp.cols() == grid2D_rocks->second_coord().mesh_size());

                return temp;
            }
        };
    } // Hydrodynamic
} // GPN
