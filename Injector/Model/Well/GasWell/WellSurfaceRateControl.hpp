/** @file WellSurfaceRateControl.hpp
 * @brief Газовая скважина с управлением по поверхностному объёмному расходу.
 * @details Реализует одно дополнительное неизвестное: p_ref (давление в опорной точке скважины).
 * Q_s фиксирован из истории (history->rate()). Граничное условие — ньютоновский поток Дюпюи.
 */
#pragma once

#include <cassert>
#include <numeric>

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Well/GasWell/SomeWell.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>

#include <Injector/Solver/BoundaryConditions.hpp>
#include <Injector/Solver/FullImplicit/SimpleIterationSolver.hpp>

namespace GPN
{
    namespace GasWells
    {
        namespace SurfaceRateControl
        {
#pragma region BOUNDARY-CONDITION
            /** @brief Функтор граничных условий для управления по поверхностному расходу.
             * @details На западной границе (призабойная поверхность) задаётся ньютоновское
             * граничное условие второго рода: поток = PI*K*(p_wf - p_coll).
             * Профиль p_wf(z) вычисляется по закону Адамова; p_ref — дополнительное неизвестное.
             * Q_s = history->rate() фиксирован (управление по поверхностному расходу).
             * @tparam Well_t тип скважины
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             */
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfaceRateFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                /** @brief Псевдоним фабрики давления по закону Адамова. */
                using AdamovPressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                /** @brief Конструктор функтора (поверхностный расход, газ).
                 * @param history указатель на историю режимов работы
                 * @param ext_pressure давление на внешнем контуре
                 * @param well_pressure_factory фабрика давления по закону Адамова
                 * @param PI индекс продуктивности по слоям
                 * @param grid_ptr указатель на двумерную сетку
                 * @param collector_pressure отображение давления коллектора
                 * @param fluid газовый флюид
                 * @param collector_temperature отображение температуры коллектора
                 * @param is_permeable индикатор проницаемых слоёв
                 * @param p_ref_map отображение вектора дополнительного неизвестного [p_ref]
                 */
                SurfaceRateFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const AdamovPressureFactory_t &well_pressure_factory,
                    const StepPropertyContainer &PI,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature,
                    const Logs::IsPermeable &is_permeable,
                    const Eigen::Map<const Eigen::VectorX<RealType>> p_ref_map)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      well_pressure_factory{well_pressure_factory},
                      PI{PI},
                      grid_ptr{grid_ptr},
                      pressure{collector_pressure},
                      fluid{fluid},
                      temperature{collector_temperature},
                      is_permeable{is_permeable},
                      p_ref_map{p_ref_map}
                {
                    static_assert(Grid2D_t::l_margin == 3ll);
                }

                BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                                         const BCType bc_type) const override
                {
                    if (r == grid_ptr->second_coord().dual_front())
                    {
                        assert(bc_type == BCType::second);
                        const auto p_ref{p_ref_map(0)};
                        // history->rate() is volumetric [m^3/s]; Q_mass = rho_s * Q_s [kg/s]
                        const auto Q_mass{well_pressure_factory.rho_s * history->rate()};
                        const auto p_wf{well_pressure_factory.create(p_ref, Q_mass).log_vals(z_id)};
                        const auto T_val{PointTD::T{temperature(z_id, 0ll)}};
                        const auto P_val{PointTD::P{pressure(z_id, 0ll)}};
                        const auto K_val{fluid.K(T_val, P_val)};
                        const auto dK_dP{fluid.K.D_DP(T_val, P_val)};
                        const auto dp{p_wf - pressure(z_id, 0ll)};
                        return BC_descriptor::BC_II_Newton(
                            PI(z_id) * K_val * dp,
                            PI(z_id) * (K_val - dp * dK_dP));
                    }
                    if (r == grid_ptr->second_coord().dual_back())
                    {
                        using namespace Eigen::placeholders;
                        assert(bc_type == BCType::first);
                        return BC_descriptor::BC_I(ext_pressure(z_id) - pressure(z_id, last));
                    }
                    assert(false);
                    throw std::runtime_error("Wrong radial coordinate in BC.");
                }

                BC_descriptor operator()(const RealType z, const ptrdiff_t, const RealType,
                                         const BCType bc_type) const override
                {
                    assert((z == grid_ptr->first_coord().dual_front()) ||
                           (z == grid_ptr->first_coord().dual_back()));
                    assert(bc_type == BCType::second);
                    return BC_descriptor::BC_II(0.0);
                }

                /** @brief Указатель на историю режимов работы. */
                const ptr<const History_t> history;
                /** @brief Давление на внешнем контуре. */
                const Logs::ExternalPressure &ext_pressure;
                /** @brief Фабрика давления по закону Адамова. */
                const AdamovPressureFactory_t &well_pressure_factory;
                /** @brief Индекс продуктивности по слоям. */
                const StepPropertyContainer &PI;
                /** @brief Указатель на двумерную сетку. */
                const ptr<const Grid2D_t> grid_ptr;
                /** @brief Отображение поля давления на сетку коллектора. */
                const cMapGridNodeValues2D pressure;
                /** @brief Газовый флюид. */
                const Fluid_t &fluid;
                /** @brief Отображение поля температуры на сетку коллектора. */
                const cMapGridNodeValues2D temperature;
                /** @brief Индикатор проницаемых слоёв. */
                const Logs::IsPermeable &is_permeable;
                /** @brief Отображение вектора дополнительного неизвестного [p_ref]. */
                const Eigen::Map<const Eigen::VectorX<RealType>> p_ref_map;
            };

            /** @brief Объект граничных условий для управления по поверхностному расходу (газ).
             * @details Добавляет одно дополнительное неизвестное: p_ref.
             * Реализует замыкающее уравнение: rho_s * Q_s = sum(PI*K*(p_wf_i - p_i)).
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             */
            template <typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfaceRateControlBC : public BoundaryConditions::GeneralBC
            {
                /** @brief Псевдоним фабрики давления по закону Адамова. */
                using AdamovPressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                /** @brief Псевдоним контейнера триплетов. */
                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

                /** @brief Конструктор объекта граничных условий для поверхностного расхода.
                 * @param grid указатель на двумерную сетку
                 * @param functor функтор граничных условий
                 * @param well_pressure_factory фабрика давления Адамова
                 * @param p_ref_map отображение дополнительного неизвестного [p_ref]
                 * @param field_size размер основного поля
                 * @param PI индекс продуктивности по слоям
                 * @param is_permeable индикатор проницаемых слоёв
                 * @param pressure отображение давления коллектора
                 * @param temperature отображение температуры коллектора
                 * @param fluid газовый флюид
                 * @param history указатель на историю
                 * @param grid_ptr указатель на двумерную сетку
                 */
                SurfaceRateControlBC(
                    const cptr<Grid2D_t> &grid,
                    const ptr<const BCFunctorBase> functor,
                    const AdamovPressureFactory_t &well_pressure_factory,
                    const Eigen::Map<Eigen::VectorX<RealType>> p_ref_map,
                    const ptrdiff_t field_size,
                    const StepPropertyContainer &PI,
                    const Logs::IsPermeable &is_permeable,
                    const cMapGridNodeValues2D pressure,
                    const cMapGridNodeValues2D temperature,
                    const Fluid_t &fluid,
                    const ptr<const History_t> history,
                    const cptr<Grid2D_t> grid_ptr)
                    : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second},
                      p_ref_map{p_ref_map},
                      field_size{field_size},
                      PI{PI},
                      is_permeable{is_permeable},
                      pressure{pressure},
                      temperature{temperature},
                      fluid{fluid},
                      history{history},
                      grid_ptr{grid_ptr},
                      well_pressure_factory{well_pressure_factory}
                {
                    bc_types[east_id] = BoundaryCondition::BCType::first;
                    east_bc_type = std::vector<BoundaryCondition::BCType>(
                        grid->first_coord().mesh_size(), bc_types[east_id]);
                }

                /** @brief Фабрика давления по закону Адамова. */
                const AdamovPressureFactory_t &well_pressure_factory;

                /** @brief Обновить время и состояние функтора перед новым шагом.
                 * @param cur_time текущее время, с
                 * @param step размер шага, с
                 */
                void set_bc_type(const RealType cur_time, const RealType step)
                {
                    this->t = cur_time + step;
                    functor->update_state(cur_time, step);
                }

                constexpr static ptrdiff_t added_unknowns() { return 1ll; }

                /** @brief Собрать триплеты для замыкающего уравнения и столбца западной границы.
                 * @details Уравнение (строка field_size): rho_s*Q_s - sum_i[PI_i*K_i*(p_wf_i - P_{i,0})] = 0.
                 * Производные P(z) по p_ref (выше z_ref, по Адамову): dP/d(p_ref) = A_z * p_ref / P(z).
                 * Производные P(z) по p_ref (ниже z_ref): dP/d(p_ref) = 1.
                 */
                void set_triplet(TripletContainer &tripletList)
                {
                    const auto p_ref{p_ref_map(0)};
                    const auto Q_mass{well_pressure_factory.rho_s * history->rate()};
                    const auto p_wf_log{well_pressure_factory.create(p_ref, Q_mass).log_vals};

                    auto accum_val{0.0};

                    for (auto z_id{0ll}; z_id < is_permeable.log_vals.rows(); ++z_id)
                    {
                        if (is_permeable.log_vals(z_id) != 1.0)
                            continue;

                        const auto p_wf{p_wf_log(z_id)};
                        const auto p_z{pressure(z_id, 0ll)};
                        const auto T_v{PointTD::T{temperature(z_id, 0ll)}};
                        const auto P_v{PointTD::P{p_z}};
                        const auto K{fluid.K(T_v, P_v)};
                        const auto dK{fluid.K.D_DP(T_v, P_v)};
                        const auto dp{p_wf - p_z};
                        const auto l{grid_ptr->to_linear(z_id, 0ll)};

                        RealType dp_wf_d_pref{1.0};
                        if (z_id < well_pressure_factory.z_ref_id)
                        {
                            const auto dz{grid_ptr->first_coord().mesh_nodes(z_id) - history->z_ref};
                            const auto A_z{std::exp(2.0 * well_pressure_factory.alpha * dz)};
                            dp_wf_d_pref = A_z * p_ref / p_wf;
                        }

                        const auto d_flux_d_pref{PI(z_id) * K * dp_wf_d_pref};

                        // West BC row: derivative of flux by p_ref
                        tripletList.emplace_back(l, field_size, -d_flux_d_pref);
                        // Balance equation row (field_size):
                        accum_val += (-d_flux_d_pref);
                        tripletList.emplace_back(field_size, l, PI(z_id) * (K - dp * dK));
                    }
                    tripletList.emplace_back(field_size, field_size, accum_val);
                }

                void set_rhs(Eigen::Map<Eigen::VectorX<RealType>> rhs_tail)
                {
                    const auto p_ref{p_ref_map(0)};
                    const auto Q_mass{well_pressure_factory.rho_s * history->rate()};
                    const auto p_wf_log{well_pressure_factory.create(p_ref, Q_mass).log_vals};

                    RealType flux_sum = 0.0;
                    for (auto z_id = 0ll; z_id < is_permeable.log_vals.rows(); ++z_id)
                    {
                        if (is_permeable.log_vals(z_id) != 1.0)
                            continue;
                        const auto p_wf{p_wf_log(z_id)};
                        const auto p_z{pressure(z_id, 0ll)};
                        const auto dp{p_wf - p_z};
                        const auto K{fluid.K(PointTD::T{temperature(z_id, 0ll)}, PointTD::P{p_z})};
                        flux_sum += PI(z_id) * K * dp;
                    }
                    // F = rho_s * Q_s - flux_sum = Q_mass - flux_sum; rhs = -F
                    rhs_tail(0) = -Q_mass + flux_sum;
                }

                /** @brief Изменяемое отображение вектора дополнительного неизвестного [p_ref]. */
                Eigen::Map<Eigen::VectorX<RealType>> p_ref_map;
                /** @brief Размер основного поля (число контрольных объёмов). */
                const ptrdiff_t field_size;
                /** @brief Индекс продуктивности по слоям. */
                const StepPropertyContainer &PI;
                /** @brief Индикатор проницаемых слоёв. */
                const Logs::IsPermeable &is_permeable;
                /** @brief Отображение поля давления на сетку коллектора. */
                const cMapGridNodeValues2D pressure;
                /** @brief Отображение поля температуры на сетку коллектора. */
                const cMapGridNodeValues2D temperature;
                /** @brief Газовый флюид. */
                const Fluid_t &fluid;
                /** @brief Указатель на историю режимов работы. */
                const ptr<const History_t> history;
                /** @brief Указатель на двумерную сетку коллектора. */
                const cptr<Grid2D_t> grid_ptr;
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            /** @brief Газовая скважина с управлением по поверхностному объёмному расходу.
             * @details Дополнительное неизвестное: p_ref (давление в опорной точке).
             * Замыкающее уравнение: rho_s * Q_s = sum(PI*K*(p_wf_i - p_i)).
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             * @tparam CrossFlow_t базовый тип поперечного перетока
             */
            struct WellSurfaceRateControl
                : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
            {
                /** @brief Псевдоним данного класса. */
                using This = WellSurfaceRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
                /** @brief Псевдоним базового класса SomeWell. */
                using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;

                using functor_type = SurfaceRateFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
                using hydro_bc_type = SurfaceRateControlBC<History_t, Fluid_t, Grid2D_t>;
                using pressure_bc_type = hydro_bc_type;
                using grid_type = Grid2D_t;

                template <typename G, typename C, typename L, typename B>
                using solver_type = EqSolver::IterativeSolvers::SimpleIterationSolver<G, C, L, B>;

                /** @brief Конструктор газовой скважины с управлением по поверхностному расходу.
                 * @param core_logs данные кернового анализа
                 * @param well_base объект поперечного перетока
                 * @param history указатель на историю режимов работы
                 * @param fluid газовый флюид
                 * @param grid2D_rocks двумерная сетка коллектора
                 * @param overall_temperature полное поле температуры, К
                 * @param overall_pressure полное поле давления, Па
                 */
                WellSurfaceRateControl(
                    const Logs::Rocks::CoreSampleLogs<typename Base::Grid1D_t> &core_logs,
                    const CrossFlow_t &well_base,
                    const cptr<History_t> history,
                    const Fluid_t &fluid,
                    const cptr<Grid2D_t> grid2D_rocks,
                    const GPN::GridNodeValues2D &overall_temperature,
                    const GPN::GridNodeValues2D &overall_pressure)
                    : Base{core_logs, well_base, history, grid2D_rocks,
                           overall_temperature, overall_pressure, fluid,
                           init_p_ref(grid2D_rocks->map(overall_pressure),
                                      core_logs.is_permeable)},
                      well_pressure_factory{history->z_ref, fluid,
                                            grid2D_rocks->first_coord(),
                                            overall_temperature, overall_pressure,
                                            well_base,
                                            well_base.rho_m,
                                            well_base.p_m,
                                            well_base.d,
                                            well_base.f},
                      p_ref_map_{nullptr, 0}
                {
                }

                auto boundary_condition_factory(auto guess, auto added_unknowns_map) const
                {
                    new (&p_ref_map_) Eigen::Map<Eigen::VectorX<RealType>>(
                        added_unknowns_map.data(), added_unknowns_map.size());
                    return hydro_bc_type(
                        Base::grid2D_rocks,
                        std::make_shared<const functor_type>(
                            Base::history, Base::ext_pressure,
                            well_pressure_factory, Base::PI,
                            Base::grid2D_rocks, guess,
                            Base::fluid, Base::collector_temperature,
                            Base::is_permeable,
                            Eigen::Map<const Eigen::VectorX<RealType>>(
                                added_unknowns_map.data(), added_unknowns_map.size())),
                        well_pressure_factory,
                        added_unknowns_map,
                        Base::grid2D_rocks->mesh_size(),
                        Base::PI,
                        Base::is_permeable,
                        guess,
                        Base::collector_temperature,
                        Base::fluid,
                        Base::history,
                        Base::grid2D_rocks);
                }

                /** @brief Начальное приближение дополнительного неизвестного [p_ref].
                 * @return вектор из одного элемента: текущее забойное давление, Па
                 */
                Eigen::VectorX<RealType> initial_added_unknowns() const
                {
                    return Eigen::VectorX<RealType>::Constant(1ll, Base::bottom_pressure);
                }

                /** @brief Получить давление в опорной точке скважины.
                 * @return p_ref — давление в опорной точке после последней итерации, Па
                 */
                RealType p_bot() const { return p_ref_map_(0); }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &,
                    const auto &,
                    const auto &) const
                {
                    const auto Q_mass{well_pressure_factory.rho_s * Base::history->rate()};
                    return well_pressure_factory.create(p_bot(), Q_mass).log_vals
                           * Base::is_permeable.log_vals;
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step,
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    const auto p_ref = p_bot();
                    const auto Q_mass = well_pressure_factory.rho_s * Base::history->rate();
                    const auto well_pres_prof{
                        well_pressure_factory.create(p_ref, Q_mass).log_vals};
                    Base::set_flux(Base::set_RFP(well_pres_prof, collector_pressure));
                    Base::set_well_flow_field(
                        t, t_step,
                        Base::get_verticle_well_flow(record),
                        Base::get_verticle_cement_flow(record),
                        Base::get_WFP(record),
                        Base::get_RFP(record),
                        p_ref,
                        Q_mass,
                        well_pres_prof);

                    Base::check_physical_consistency();

                    const auto Q_requested{well_pressure_factory.rho_s * Base::history->rate()};
                    if (Q_requested > Base::max_collector_rate)
                        std::cerr << "WARNING: requested surface rate "
                                  << Base::history->rate() << " m3/s"
                                  << " exceeds max collector capacity "
                                  << Base::max_collector_rate / well_pressure_factory.rho_s
                                  << " m3/s (P_wf >= 1 bar cannot be maintained).\n";
                }

                /** @brief Фабрика профиля давления по закону Адамова. */
                const Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    well_pressure_factory;

            private:
                /** @brief Изменяемое отображение [p_ref], вычисляемого совместно с полем коллектора. */
                mutable Eigen::Map<Eigen::VectorX<RealType>> p_ref_map_;

                /** @brief Инициализировать p_ref как среднее давление у проницаемых слоёв.
                 * @param pressure начальное поле давления (отображение на сетку коллектора)
                 * @param is_perm индикатор проницаемых слоёв
                 * @return начальное значение p_ref, Па
                 */
                static RealType init_p_ref(
                    const cMapGridNodeValues2D pressure,
                    const Logs::IsPermeable &is_perm)
                {
                    RealType sum = 0.0;
                    ptrdiff_t n = 0;
                    for (auto z = 0ll; z < pressure.rows(); ++z)
                        if (is_perm.log_vals(z) == 1.0)
                        {
                            sum += pressure(z, 0ll);
                            ++n;
                        }
                    assert(n > 0);
                    return sum / n;
                }
            };
        } // SurfaceRateControl
    } // GasWells
} // GPN
