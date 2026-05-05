/** @file SomeWell.hpp
 * @brief Базовый шаблонный класс газовой скважины.
 * @details Содержит контейнер GasWells::SomeWell, управляющий полями температуры и давления
 * в коллекторе, профилями потоков (RFP, WFP), индексом продуктивности и историей решения.
 * Поддерживает проверку физической согласованности профиля давления после сходимости итераций Ньютона.
 */
#pragma once

#include <vector>
#include <numeric>
#include <cassert>
#include <iostream>
#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>

#include <Injector/Solver/State1D.hpp>

namespace GPN
{
    namespace GasWells
    {
        /** @brief Базовый шаблонный класс газовой скважины.
         * @details Наследует CrossFlow_t и добавляет хранение двумерных полей температуры/давления,
         * профилей потоков, индекса продуктивности, а также методы вычисления RFP с учётом
         * подвижности газа (rho/mu) и проверки физической согласованности.
         * @tparam Fluid_t тип газового флюида
         * @tparam History_t тип истории режимов работы скважины
         * @tparam Grid2D_t тип двумерной сетки коллектора
         * @tparam CrossFlow_t базовый тип поперечного перетока
         */
        template <
            typename Fluid_t,
            typename History_t,
            typename Grid2D_t,
            typename CrossFlow_t>
        struct SomeWell : public CrossFlow_t
        {
            /** @brief Псевдоним базового класса CrossFlow_t. */
            using Base = CrossFlow_t;

            /** @brief Псевдоним одномерного координатного типа сетки. */
            using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

            /** @brief Контейнер одномерных профилей решения на промежуточных временных срезах. */
            struct Solution1D
            {
                /** @brief Конструктор с резервированием памяти по размеру истории.
                 * @param history указатель на объект истории режимов работы
                 */
                Solution1D(const auto history)
                {
                    times.reserve(history->size());

                    rfp.reserve(history->size());
                    wfp.reserve(history->size());
                    verticle_cement_flow.reserve(history->size());
                    verticle_well_flow.reserve(history->size());
                    well_pressure.reserve(history->size());
                }

                /** @brief Моменты времени сохранённых профилей. */
                std::vector<RealType> times;
                /** @brief Одномерный профиль RFP на призабойной поверхности. */
                std::vector<EqSolver::State::State1D> rfp;
                /** @brief Одномерный профиль WFP на внутренней стенке трубы. */
                std::vector<EqSolver::State::State1D> wfp;
                /** @brief Одномерный профиль вертикального потока в цементном зазоре. */
                std::vector<EqSolver::State::State1D> verticle_cement_flow;
                /** @brief Одномерный профиль вертикального потока внутри трубы. */
                std::vector<EqSolver::State::State1D> verticle_well_flow;
                /** @brief Одномерный профиль давления вдоль скважины. */
                std::vector<EqSolver::State::State1D> well_pressure;
            };
            /** @brief Контейнер точечных данных (забойное давление, дебит) на каждом шаге. */
            struct SolutionPoint
            {
                /** @brief Конструктор с резервированием памяти (10 записей на каждый режим истории).
                 * @param history указатель на объект истории режимов работы
                 */
                SolutionPoint(const auto history)
                    : z_ref{history->z_ref}
                {
                    times.reserve(10 * history->size());
                    bottom_pressure.reserve(10 * history->size());
                    bottom_rate.reserve(10 * history->size());
                }
                /** @brief Моменты времени, в которые сохранены данные. */
                std::vector<RealType> times;
                /** @brief Забойное давление (Па) по временным шагам. */
                std::vector<RealType> bottom_pressure;
                /** @brief Массовый дебит (кг/с) по временным шагам. */
                std::vector<RealType> bottom_rate;
                /** @brief Вертикальная координата опорной точки скважины, м. */
                const RealType z_ref;

                /** @brief Сформировать матрицу выходных данных: время (с), давление (бар), дебит.
                 * @return матрица Nx3
                 */
                const auto output() const
                {
                    Eigen::ArrayXX<RealType> out(static_cast<ptrdiff_t>(times.size()), 3ll);
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, 0ll) = times[row];
                        out(row, 1ll) = bottom_pressure[row] / 1E5;
                        out(row, 2ll) = bottom_rate[row];
                    }
                    return out;
                }
            };

            /** @brief История одномерных профилей решения. */
            Solution1D solution1D;
            /** @brief История точечных данных забойного давления и массового дебита. */
            SolutionPoint solutionPoint;

            /** @brief Конструктор базового класса газовой скважины.
             * @param core_logs данные кернового анализа (проницаемость, пористость, флюид)
             * @param well_base объект поперечного перетока
             * @param history указатель на историю режимов работы
             * @param grid2D_rocks двумерная сетка коллектора
             * @param overall_temperature полное поле температуры (2D массив), К
             * @param overall_pressure полное поле давления (2D массив), Па
             * @param fluid газовый флюид
             * @param init_bottom_pressure начальное забойное давление, Па
             */
            SomeWell(
                const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                const CrossFlow_t &well_base,
                const cptr<History_t> history,
                const cptr<Grid2D_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure,
                const Fluid_t &fluid,
                const RealType init_bottom_pressure = 0.0)
                : Base{well_base},
                  grid2D_rocks{grid2D_rocks},
                  flow_axes1_value{
                      FaceValuesContainer::Zero(
                          grid2D_rocks->first_coord().mesh_size() + 1ll,
                          Grid2D_t::l_margin)},
                  flow_axes2_value{
                      FaceValuesContainer::Zero(
                          grid2D_rocks->first_coord().mesh_size(),
                          Grid2D_t::l_margin + 1ll)},
                  history{history},
                  PI{set_productivity_index(core_logs, grid2D_rocks)},
                  core_logs{core_logs},
                  is_permeable{core_logs.is_permeable},
                  porosity{core_logs.porosity},
                  ext_pressure{core_logs.ext_pressure},
                  bottom_pressure{init_bottom_pressure},
                  bottom_rate{0.0},
                  solution1D{history},
                  solutionPoint{history},
                  well_pressure{StepPropertyContainer::Constant(grid2D_rocks->first_coord().mesh_size(), 0.0)},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure},
                  collector_temperature{
                      grid2D_rocks->map(overall_temperature)},
                  collector_pressure{
                      grid2D_rocks->map(overall_pressure)},
                      fluid{fluid},
                  max_collector_rate{compute_max_collector_rate(
                      fluid, PI, core_logs.is_permeable, core_logs.ext_pressure,
                      overall_temperature.col(overall_temperature.cols() - 1ll).eval())}
            {
                static_assert(Grid2D_t::l_margin == 3ll);

                assert(std::all_of(PI.cbegin(), PI.cend(), [](const RealType v)
                                   { return v >= 0.0; }));
                assert(std::any_of(PI.cbegin(), PI.cend(), [](const RealType v)
                                   { return v > 0.0; }));
            }

            /** @brief Обновить поля потоков скважины и записать данные в историю решения.
             * @param t текущее время, с
             * @param t_step размер временного шага, с
             * @param vert_well_flow вертикальный поток внутри трубы скважины
             * @param vert_cem_flow вертикальный поток в цементном кольцевом зазоре
             * @param wfp поток на внутренней стенке трубы (WFP)
             * @param rfp поток на призабойной поверхности (RFP)
             * @param p_bot забойное давление, Па
             * @param q_bot суммарный массовый дебит на забое, кг/с
             * @param well_p профиль давления вдоль скважины
             */
            void set_well_flow_field(
                double t, RealType t_step,
                const auto &vert_well_flow,
                const auto &vert_cem_flow,
                const auto &wfp,
                const auto &rfp,
                const auto p_bot,
                const auto q_bot,
                const auto well_p)
            {
                const_cast<RealType &>(bottom_pressure) = p_bot;
                const_cast<RealType &>(bottom_rate) = q_bot;
                const_cast<StepPropertyContainer &>(well_pressure) = well_p;

                // set verticle flux
                flow_axes1_value.col(0ll) = vert_well_flow;
                flow_axes1_value.col(1ll) = 0.0;
                flow_axes1_value.col(2ll) = vert_cem_flow;

                // set radial flux
                flow_axes2_value.col(0ll) = 0.0;
                flow_axes2_value.col(1ll) = wfp;
                flow_axes2_value.col(2ll) = wfp;
                flow_axes2_value.col(3ll) = rfp;
#pragma region PUSH-TO-SOLUTION
                {
                    const auto mid_time{history->get_current_record().mid_time};
                    if ((t < mid_time) && (t + t_step > mid_time))
                    {
                        solution1D.times.push_back(t + t_step / 2.0);
                        solution1D.rfp.emplace_back(RFP());
                        solution1D.wfp.emplace_back(WFP());
                        solution1D.verticle_cement_flow.emplace_back(verticle_cement_flow());
                        solution1D.verticle_well_flow.emplace_back(verticle_well_flow());
                        solution1D.well_pressure.emplace_back(well_pressure);
                    }
                    solutionPoint.times.push_back(t + t_step);
                    solutionPoint.bottom_pressure.push_back(bottom_pressure);
                    solutionPoint.bottom_rate.push_back(bottom_rate);
                }
#pragma endregion
            }

            /** @brief Получить вертикальную координату опорной точки скважины.
             * @return координата z_ref из объекта истории, м
             */
            const RealType z_ref() const
            {
                return history->z_ref;
            }

#pragma region WELL-PARAMS-OF-INTEREST
            /** @brief Получить профиль массового потока на призабойной поверхности (RFP). */
            const auto RFP() const
            {
                return flow_axes2_value.col(3ll);
            }
            /** @brief Получить профиль потока на внутренней стенке трубы (WFP). */
            const auto WFP() const
            {
                return flow_axes2_value.col(1ll);
            }
            /** @brief Получить вертикальный поток в цементном кольцевом зазоре. */
            const auto verticle_cement_flow() const
            {
                return flow_axes1_value.col(2ll);
            }
            /** @brief Получить вертикальный поток внутри трубы скважины. */
            const auto verticle_well_flow() const
            {
                return flow_axes1_value.col(0ll);
            }
            /** @brief Забойное давление, Па. */
            const RealType bottom_pressure;
            /** @brief Суммарный массовый дебит на забое, кг/с. */
            const RealType bottom_rate;
            /** @brief Профиль давления вдоль скважины, Па. */
            const StepPropertyContainer well_pressure;
#pragma endregion

            /** @brief Поле потоков по вертикальным граням (axes1). */
            FaceValuesContainer flow_axes1_value;
            /** @brief Поле потоков по радиальным граням (axes2). */
            FaceValuesContainer flow_axes2_value;
            /** @brief Двумерная сетка коллектора. */
            const cptr<Grid2D_t> grid2D_rocks;
            /** @brief Постоянная часть индекса продуктивности по слоям: 2*pi*k*h/ln(r_coll/r_sf). */
            const StepPropertyContainer PI;
            /** @brief Указатель на историю режимов работы скважины. */
            const cptr<History_t> history;
            /** @brief Индикатор проницаемых слоёв. */
            const Logs::IsPermeable &is_permeable;
            /** @brief Пористость по слоям. */
            const Logs::Porosity &porosity;
            /** @brief Давление на внешнем контуре коллектора. */
            const Logs::ExternalPressure &ext_pressure;

            /** @brief Данные кернового анализа (проницаемость, пористость, флюид). */
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs;
            /** @brief Максимальный массовый расход коллектора при P_wf=1 бар (несжимаемый флюид, геотерма), кг/с. */
            const RealType max_collector_rate;

            /** @brief Полное поле температуры по всей расчётной области, К. */
            const GridNodeValues2D &overall_temperature;
            /** @brief Отображение поля температуры на сетку коллектора. */
            const cMapGridNodeValues2D collector_temperature;
            /** @brief Полное поле давления по всей расчётной области, Па. */
            const GridNodeValues2D &overall_pressure;
            /** @brief Отображение поля давления на сетку коллектора. */
            const cMapGridNodeValues2D collector_pressure;
            /** @brief Газовый флюид (плотность, вязкость, подвижность). */
            const Fluid_t &fluid;

            /** @brief Получить температуру на призабойной поверхности как среднее двух ближайших ячеек.
             * @return вектор температур на призабойной поверхности по слоям, К
             */
            const auto get_sandface_temperature() const
            {
                const auto margin{grid2D_rocks->l_margin};
                return
                    ((overall_temperature.col(margin) + overall_temperature.col(margin - 1ll))/2.0).eval();
            }

        protected:
            /** @brief Проверить физическую согласованность профиля давления после сходимости итераций Ньютона.
             * @details Для каждого проницаемого слоя с ненулевым потоком q(z) = rfp.log_vals(z)
             * проверяется монотонность: знак (p_wf(z) - p_sf(z)) и знак (p_sf(z) - p_ext(z))
             * должны совпадать со знаком q(z).
             * Закачка (q > 0): p_ext < p_sf < p_wf.
             * Добыча (q < 0): p_ext > p_sf > p_wf.
             * Поток считается пренебрежимо малым, если
             * |q(z)| < 1e-12 * |Q_mass| или |q(z)| < 1e-10 кг/с.
             */
            void check_physical_consistency() const
            {
                const auto last_col{collector_pressure.cols() - 1ll};
                const auto nz{is_permeable.log_vals.rows()};

                for (auto z_id{0ll}; z_id < nz; ++z_id)
                {
                    if (is_permeable.log_vals(z_id) != 1.0)
                        continue;

                    const auto q_z{RFP()(z_id)};
                    const bool negligible{
                        (std::abs(q_z) < 1e-12 * std::abs(bottom_rate)) ||
                        (std::abs(q_z) < 1e-10)};
                    if (negligible)
                        continue;

                    const auto p_wf{well_pressure(z_id)};
                    const auto p_sf{collector_pressure(z_id, 0ll)};
                    const auto p_ext{collector_pressure(z_id, last_col)};

                    // Relative tolerance: ignore violations smaller than 1e-3 * |p_ext|
                    // (handles near-equilibrium initial steps where p_sf ≈ p_ext)
                    const auto p_ref_scale{std::abs(p_ext) + 1.0};
                    const RealType tol{0.0};
                    const bool monotone{
                        ((q_z > 0.0) && (p_wf > p_sf - tol * p_ref_scale) && (p_sf > p_ext - tol * p_ref_scale)) ||
                        ((q_z < 0.0) && (p_wf < p_sf + tol * p_ref_scale) && (p_sf < p_ext + tol * p_ref_scale))};

                    if (bottom_pressure < 1e5)
                    {
                        std::cerr << "WARNING GasWell: p_bot=" << bottom_pressure
                                  << " Pa <= 1 bar. Prescribed rate not physically achievable.\n";
                    }
                    if (!monotone)
                    {
                        std::cerr << "WARNING GasWell layer[" << z_id << "]:"
                                  << " pressure non-monotone."
                                  << " p_ext=" << p_ext
                                  << " p_sf=" << p_sf
                                  << " p_wf=" << p_wf
                                  << " q_z=" << q_z << " kg/s\n";
                    }
                }
            }

            /** @brief Оценить максимальный массовый расход коллектора (несжимаемый флюид, геотерма, P_wf=1 бар).
             * @param fluid газовый флюид
             * @param PI индекс продуктивности по слоям
             * @param is_permeable индикатор проницаемых слоёв
             * @param ext_pressure давление на контуре питания по слоям, Па
             * @param geothermal_temperature температура геотермы на восточной границе по слоям, К
             * @return максимальный суммарный массовый расход [кг/с] при P_wf = 1 бар
             */
            static RealType compute_max_collector_rate(
                const Fluid_t &fluid,
                const StepPropertyContainer &PI,
                const Logs::IsPermeable &is_permeable,
                const Logs::ExternalPressure &ext_pressure,
                const Eigen::ArrayX<RealType> &geothermal_temperature)
            {
                constexpr RealType P_min{1e5}; // 1 bar
                RealType q_max{0.0};
                for (auto z{0ll}; z < is_permeable.log_vals.rows(); ++z)
                {
                    if (is_permeable.log_vals(z) != 1.0)
                        continue;
                    const auto P_ext{ext_pressure(z)};
                    const auto dp{P_ext - P_min};
                    if (dp <= 0.0)
                        continue;
                    const auto K{fluid.K(PointTD::T{geothermal_temperature(z)}, PointTD::P{P_ext})};
                    q_max += PI(z) * K * dp;
                }
                return q_max;
            }

            /** @brief Вычислить постоянную часть индекса продуктивности: 2*pi*k*h/ln(r_coll/r_sf).
             * @param core_logs логи
             * @param grid2D_rocks двумерная сетка коллектора
             * @return вектор значений индекса продуктивности по слоям
             */
            static auto set_productivity_index(
                const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                const ptr<const Grid2D_t> grid2D_rocks)
            {
                // center of cell next to the well
                const auto r3{grid2D_rocks->second_coord().mesh_nodes(0ll)};
                // sandface
                const auto r2_face{grid2D_rocks->second_coord().dual_nodes(0ll)};
                const auto two_pi{2.0 * std::numbers::pi_v<RealType>};
                const auto is_permeable{core_logs.is_permeable.log_vals};

                Eigen::ArrayX<RealType> out{
                    two_pi / std::log(r3 / r2_face) *
                    core_logs.permeability.log_vals *
                    grid2D_rocks->first_coord().volumes()};

                for (auto row{0ll}; row < grid2D_rocks->first_coord().mesh_size(); ++row)
                {
                    assert((is_permeable(row) == 0.0) || (is_permeable(row) == 1.0));
                    if (is_permeable(row) == 0.0)
                        out(row) = 0.0;
                }
                return out;
            }

            /** @brief Вычислить профиль RFP с учётом подвижности газа rho/mu.
             * @details mass_rfp = K * PI * (p_wf - p_coll), где K = rho/mu.
             * @param well_pres_prof профиль давления вдоль скважины
             * @param collector_pressure поле давления в коллекторе
             * @return объект Logs::RFP с вычисленным профилем
             */
            const auto set_RFP(
                const auto &well_pres_prof,
                const auto &collector_pressure) const
            {
                // take the ratio rho/mu into account in
                // the mass flux calculations
                const auto K{fluid.K(FieldTD::T{collector_temperature.col(0ll)}, FieldTD::P{collector_pressure.col(0ll)})};

                return set_RFP((K * PI * (well_pres_prof - collector_pressure.col(0ll)))
                                              .eval());
            }

            /** @brief Создать объект Logs::RFP из массового потока по слоям.
             * @param mass_rfp вектор массовых потоков на призабойной поверхности
             * @return объект Logs::RFP
             */
            const auto set_RFP(
                const StepPropertyContainer &mass_rfp) const
            {
                return Logs::RFPFactory::create_from_container<Logs::RFP>(
                    mass_rfp,
                    is_permeable);
            }

            template <typename HistoryRecord_t>
            const auto &get_RFP(const HistoryRecord_t &record) const
            {
                return Base::rfp;
            }
            template <typename HistoryRecord_t>
            const auto &get_WFP(const HistoryRecord_t &record) const
            {
                return Base::wfp;
            }
            template <typename HistoryRecord_t>
            const auto &get_verticle_cement_flow(const HistoryRecord_t &record) const
            {
                return Base::verticle_flux_in_cement;
            }
            template <typename HistoryRecord_t>
            const auto &get_verticle_well_flow(const HistoryRecord_t &record) const
            {
                return Base::verticle_flux_in_well;
            }
        };
    } // Wells
} // GPN