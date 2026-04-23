/**
 * @file SomeRatesFactory.hpp
 * @brief Базовый шаблонный класс фабрики расходов флюида на гранях
 *        контрольных объёмов.
 * @details Содержит вспомогательную структуру @ref GPN::FaceProperties::HeatCapacityMultiplier
 *          для умножителей теплоёмкости на гранях, а также структуру
 *          @ref GPN::FaceProperties::SomeRatesFactory, которая вычисляет гидродинамическое поле
 *          потоков и тепловое поле потоков после каждого шага по давлению.
 */
#pragma once

#include <vector>

#include <Injector/Solver/State2D.hpp>

namespace GPN
{
    namespace FaceProperties
    {
        /**
         * @brief Обёртка для функторов умножения на теплоёмкость флюида
         *        на гранях контрольных объёмов.
         * @details При вычислении теплового потока объёмный расход умножается
         *          на объёмную теплоёмкость флюида, либо массовый расход на удельную теплоёмкость.
         *          Для вертикальных и
         *          горизонтальных граней могут использоваться разные функторы.
         * @tparam Functor_vertical_t Тип функтора для граней, нормальных
         *         к вертикальной (первой) оси.
         * @tparam Functor_horizontal_t Тип функтора для граней, нормальных
         *         к горизонтальной (второй) оси.
         */
        template <
            typename Functor_vertical_t,
            typename Functor_horizontal_t>
        struct HeatCapacityMultiplier
        {
            /**
             * @brief Конструктор, принимающий функторы по значению (move).
             * @param factor_at_vert_flux Функтор умножителя для вертикальных граней.
             * @param factor_at_hor_flux Функтор умножителя для горизонтальных граней.
             */
            HeatCapacityMultiplier(
                Functor_vertical_t &&factor_at_vert_flux,
                Functor_horizontal_t &&factor_at_hor_flux)
                : factor_at_vert_flux{std::move(factor_at_vert_flux)},
                  factor_at_hor_flux{std::move(factor_at_hor_flux)}
            {
            }
            /** @brief Функтор умножителя на теплоёмкость для граней вертикального потока. */
            Functor_vertical_t factor_at_vert_flux;
            /** @brief Функтор умножителя на теплоёмкость для граней горизонтального потока. */
            Functor_horizontal_t factor_at_hor_flux;
        };

        /**
         * @brief Базовый шаблонный класс фабрики расходов флюида.
         * @details Хранит поле давления (гидродинамику), скважину, историю
         *          режима и сетку с породами. Предоставляет метод
         *          @ref set_flow_field, который после каждого шага обновляет
         *          гидродинамическое поле потоков (объёмные расходы на гранях
         *          контрольных объёмов) и тепловое поле потоков.
         * @tparam Grid2D_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         * @tparam Fluid_t Тип флюида.
         * @tparam Hydrodynamics_t Тип объекта поля давления (гидродинамики).
         */
        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct SomeRatesFactory
        {
            /** @brief Тип исходной двумерной сетки (без разреза под скважину). */
            using OriginalGrid = typename Grid2D_t::OriginalGrid;

            /**
             * @brief Хранилище результатов расчёта: моменты времени и
             *        соответствующие им состояния поля давления или потоков.
             * @details Используется для записи промежуточных состояний
             *          в середине каждого интервала истории.
             */
            struct Solution
            {
                /**
                 * @brief Конструктор, резервирующий память под записи истории.
                 * @param history Разделяемый указатель на историю режима.
                 */
                Solution(const auto history)
                {
                    times.reserve(history->size());
                    states.reserve(history->size());
                }

                /** @brief Вектор моментов времени, в которые сохранялись состояния. */
                std::vector<RealType> times;
                /** @brief Вектор двумерных состояний (поле давления или потоков). */
                std::vector<EqSolver::State::State2D> states;
            };

            /**
             * @brief Конструктор фабрики расходов.
             * @param pressure_field Разделяемый указатель на объект поля давления.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param well Изменяемый указатель на объект скважины.
             * @param history Изменяемый указатель на историю режима.
             * @param fluid Константная ссылка на объект флюида.
             */
            SomeRatesFactory(
                const cptr<Hydrodynamics_t> pressure_field,
                const cptr<Grid2D_t> grid2D_rocks,
                const ptr<Well_t> well,
                const ptr<History_t> history,
                const Fluid_t &fluid)
                : history{history},
                  pressure_field{pressure_field},
                  well{well},
                  solution{history},
                  rates{history},
                  fluid{fluid},
                  grid2D_rocks{grid2D_rocks},
                  grid2D{grid2D_rocks->grid2D},
                  first_size{
                      grid2D_rocks->grid2D->first_coord().mesh_size()},
                  second_size{
                      grid2D_rocks->grid2D->second_coord().mesh_size()}
            {
            }

            /**
             * @brief Обновляет поле потоков на следующем шаге по времени.
             * @details Последовательно:
             *          1. Решает уравнение давления через @p hydrodynamic_rates
             *             и @p sandface_pressure;
             *          2. Обновляет профиль притока скважины;
             *          3. Собирает векторы потоков по осям;
             *          4. При попадании середины интервала сохраняет состояние в @ref solution
             *             и @ref rates;
             *          5. Создаёт объекты @ref hydrodynamic_flow_field и @ref heat_flow_field.
             * @tparam Functor1_t Тип функтора для расчёта расходов в коллекторе
             *         (принимает индекс столбца, индекс в полном поле, поле давления).
             * @tparam Functor2_t Тип функтора для давления на забое скважины.
             * @tparam Functor3_t Тип функтора умножителя на теплоёмкость
             *         (@ref HeatCapacityMultiplier или совместимый тип).
             * @param t Текущий момент времени.
             * @param t_step Шаг до следующего момента времени.
             * @param hydrodynamic_rates Функтор, возвращающий вектор расходов
             *        на гранях контрольных объёмов, нормальных ко второй оси.
             * @param sandface_pressure Функтор, вычисляющий давление на забое.
             * @param heat_capacity_multiplier Функтор-умножитель для расчёта
             *        теплового потока из объёмного расхода.
             */
            template <
                typename Functor1_t,
                typename Functor2_t,
                typename Functor3_t>
            void set_flow_field(
                double t, RealType t_step,
                Functor1_t &&hydrodynamic_rates,
                Functor2_t &&sandface_pressure,
                Functor3_t &&heat_capacity_multiplier)
            {
                // this method only works at FixedRate injection
                assert((history->regime() == InjectorRegimes::FixedRate) ||
                       (history->regime() == InjectorRegimes::FixedBottomHolePressure) ||
                       (history->regime() == InjectorRegimes::FixedSurfacePressure));

                // the filed is updated at every time step
                // non-stationary hydrodynamics is assumed
                pressure_field->set_pressure_field(
                    t_step, get_history_record(),
                    std::move(sandface_pressure));
                // set the flow in all cells of the well,
                // taking RFP and WFP into account
                well->set_well_flow_field(
                    t, t_step, get_history_record(),
                    pressure_field->get_rock_pressure());

                const auto &overall_pressure{get_pressure_field()};

                for (auto col{Grid2D_t::l_margin + 1ll}; col < second_size; ++col)
                {
                    for (auto row{0ll}; row < overall_pressure.rows(); ++row)
                    {
                        assert(!std::isnan(overall_pressure(row, col - 1ll)) && !std::isinf(overall_pressure(row, col - 1ll)));
                        assert(!std::isnan(overall_pressure(row, col)) && !std::isinf(overall_pressure(row, col)));
                    }
                }

                const auto mid_time{history->get_current_record().mid_time};
                if ((t < mid_time) && (t + t_step > mid_time))
                {
                    /*Properties::Pressure<Grid2D_t>*/
                    solution.times.push_back(t + t_step / 2.0);
                    solution.states.emplace_back(overall_pressure);
                }

                // volumetric heat flow field in two directions is calculated,
                // once the pressure field is calculated
                FaceValuesContainer axes1_value{
                    FaceValuesContainer::Zero(
                        first_size + 1ll,
                        second_size)};
                axes1_value.leftCols(Grid2D_t::l_margin) = well->flow_axes1_value;
                // other verticle flow components are zero

                for (auto row{0ll}; row < axes1_value.leftCols(Grid2D_t::l_margin).rows(); ++row)
                    for (auto col{0ll}; col < axes1_value.leftCols(Grid2D_t::l_margin).cols(); ++col)
                        assert(!std::isnan(axes1_value(row, col)) && !std::isinf(axes1_value(row, col)));

                FaceValuesContainer axes2_value{
                    FaceValuesContainer::Zero(
                        first_size,
                        second_size + 1ll)};
                axes2_value.leftCols(Grid2D_t::l_margin + 1ll) = well->flow_axes2_value;

                for (auto row{0ll}; row < axes2_value.leftCols(Grid2D_t::l_margin + 1ll).rows(); ++row)
                    for (auto col{0ll}; col < axes2_value.leftCols(Grid2D_t::l_margin + 1ll).cols(); ++col)
                        assert(!std::isnan(axes2_value(row, col)) && !std::isinf(axes2_value(row, col)));

                // col loops through grid2D cols (for temperature and pressure)
                // count loops through grid2D-rocks col (for permeability)
                for (auto full_field_col{Grid2D_t::l_margin + 1ll}, collector_col{0ll};
                    full_field_col < second_size; ++full_field_col, ++collector_col)
                {
                    axes2_value.col(full_field_col) = hydrodynamic_rates(collector_col, full_field_col, overall_pressure); // = well->rfp
                }

                if ((t < mid_time) && (t + t_step > mid_time))
                {
                    /*Properties::Pressure<Grid2D_t>*/
                    rates.times.push_back(t + t_step / 2.0);
                    rates.states.emplace_back(axes2_value.rightCols(second_size + 1ll - Grid2D_t::l_margin));
                }

                // volumetric flow field in two directions is calculated,
                // once the pressure field is calculated
                hydrodynamic_flow_field =
                    std::make_shared<FaceProperties::ReservoirFlowField>(
                        axes1_value,
                        axes2_value);

                heat_flow_field =
                    std::make_shared<FaceProperties::HeatFlowField>(
                        FaceProperties::ReservoirFlowField{
                            axes1_value,
                            axes2_value},
                        // multiply by heat capacity
                        std::move(heat_capacity_multiplier));
            }

            /**
             * @brief Возвращает текущее поле давления по всей расчётной области.
             * @return Константная ссылка на двумерный массив давлений.
             */
            const GridNodeValues2D &get_pressure_field() const
            {
                return pressure_field->current_pressure();
            }

            /**
             * @brief Вычисляет пространственный вклад эффекта Джоуля–Томсона
             *        в правую часть уравнения теплопереноса.
             * @return Двумерный массив значений пространственного члена ДТ.
             */
            const auto get_spatial_JT_contribution() const
            {
                return Properties::JT_FieldFactory::create_spatial(*this).values();
            }

            /**
             * @brief Вычисляет временной вклад эффекта Джоуля–Томсона
             *        в правую часть уравнения теплопереноса.
             * @return Двумерный массив значений временного члена ДТ.
             */
            const auto get_temporal_JT_contribution() const
            {
                return Properties::JT_FieldFactory::create_temporal(*this).values();
            }

            /**
             * @brief Возвращает тепловой поток на гранях, нормальных к первой оси
             *        (знакопеременный, суммарный).
             * @return Константная ссылка на контейнер значений на гранях.
             */
            const auto &get_heat_flow_in_axes1() const
            {
                assert(heat_flow_field != nullptr);
                return heat_flow_field->axes1_as_face_normal;
            }
            /**
             * @brief Возвращает тепловой поток на гранях, нормальных ко второй оси
             *        (знакопеременный, суммарный).
             * @return Константная ссылка на контейнер значений на гранях.
             */
            const auto &get_heat_flow_in_axes2() const
            {
                assert(heat_flow_field != nullptr);
                return heat_flow_field->axes2_as_face_normal;
            }

            /**
             * @brief Возвращает положительную часть теплового потока
             *        на гранях, нормальных к первой оси.
             * @return Константная ссылка на контейнер значений на гранях (только >= 0).
             */
            const auto &get_heat_flow_in_axes1_pos() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes1_as_face_normal_pos};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }
            /**
             * @brief Возвращает положительную часть теплового потока
             *        на гранях, нормальных ко второй оси.
             * @return Константная ссылка на контейнер значений на гранях (только >= 0).
             */
            const auto &get_heat_flow_in_axes2_pos() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes2_as_face_normal_pos};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }
            /**
             * @brief Возвращает отрицательную часть теплового потока
             *        на гранях, нормальных к первой оси.
             * @return Константная ссылка на контейнер значений на гранях (только <= 0).
             */
            const auto &get_heat_flow_in_axes1_neg() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes1_as_face_normal_neg};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }
            /**
             * @brief Возвращает отрицательную часть теплового потока
             *        на гранях, нормальных ко второй оси.
             * @return Константная ссылка на контейнер значений на гранях (только <= 0).
             */
            const auto &get_heat_flow_in_axes2_neg() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes2_as_face_normal_neg};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }

        public:
            /** @brief Изменяемый указатель на историю режима работы скважины. */
            const ptr<History_t> history;
            /** @brief Константная ссылка на объект флюида. */
            const Fluid_t &fluid;
            /** @brief Изменяемый указатель на объект поля давления (гидродинамика). */
            const ptr<Hydrodynamics_t> pressure_field;
            /** @brief Изменяемый указатель на объект скважины. */
            const ptr<Well_t> well;
            /** @brief Разделяемый указатель на сетку с породами. */
            const cptr<Grid2D_t> grid2D_rocks;
            /** @brief Разделяемый указатель на исходную двумерную сетку. */
            const cptr<OriginalGrid> grid2D;

            /**
             * @brief Промежуточные состояния поля давления в середине каждого
             *        интервала истории.
             */
            Solution solution;
            /**
             * @brief Промежуточные состояния поля потоков (расходов) в середине
             *        каждого интервала истории.
             */
            Solution rates;

            /**
             * @brief Разделяемый указатель на гидродинамическое поле потоков
             *        (объёмные расходы на гранях контрольных объёмов).
             */
            cptr<FaceProperties::ReservoirFlowField> hydrodynamic_flow_field;
            /**
             * @brief Разделяемый указатель на тепловое поле потоков
             *        (тепловые потоки на гранях контрольных объёмов).
             */
            cptr<FaceProperties::HeatFlowField> heat_flow_field;

        protected:
            /** @brief Число ячеек сетки по первой оси (вертикальной). */
            const ptrdiff_t first_size, second_size;

            /**
             * @brief Возвращает текущую запись истории режима работы скважины.
             * @return Запись истории для текущего временного интервала.
             */
            const auto get_history_record() const
            {
                return history->get_current_record();
            }
        };
    } // Hydrodynamic
} // GPN