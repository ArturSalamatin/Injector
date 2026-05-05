/** @file WellReservoirFlowProfileControl.hpp
 * @brief Газовая скважина с управлением по объёмному профилю притока из пласта.
 * @details Реализует граничное условие второго рода на призабойной поверхности:
 * массовый поток = vol_rfp_w(z) * rate * rho_s, где rho_s — плотность при стандартных условиях.
 * Профиль давления в стволе вычисляется послойно:
 * - между проницаемыми пластами: линейная интерполяция p_sf(z);
 * - ниже нижнего проницаемого пласта: гидростатика от его давления;
 * - от верхнего проницаемого пласта до z_ref: гидростатика;
 * - выше z_ref: формула Адамова с накопленным снизу дебитом.
 */
#pragma once

#include <cassert>
#include <limits>
#include <vector>
#include <algorithm>
#include <numbers>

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
        namespace ResFlowProfileControl
        {
#pragma region BOUNDARY-CONDITION
            /** @brief Функтор граничных условий для управления по объёмному профилю притока (газ).
             * @details На западной границе задаётся граничное условие второго рода:
             * массовый поток = vol_rfp_w(z) * rate * rho_s, где rho_s — плотность при стандартных условиях.
             * @tparam Well_t тип скважины (для метода volumetric_RFP)
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             */
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct RFPControlFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                /** @brief Конструктор функтора граничных условий (RFP-управление, газ).
                 * @param history указатель на историю режимов работы
                 * @param ext_pressure давление на внешнем контуре
                 * @param is_permeable индикатор проницаемых слоёв
                 * @param grid_ptr сетка коллектора снаружи призабойной поверхности
                 * @param collector_pressure начальное приближение давления в коллекторе (в решателе)
                 * @param fluid газовый флюид
                 * @param collector_temperature поле температуры в коллекторе
                 * @param well скважинный объект для вычисления vol_rfp_w(z)
                 * @param rho_s плотность газа при стандартных условиях, кг/м³
                 */
                RFPControlFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const Logs::IsPermeable &is_permeable,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature,
                    const Well_t &well,
                    const RealType rho_s)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      grid_ptr{grid_ptr},
                      pressure{collector_pressure},
                      temperature{collector_temperature},
                      fluid{fluid},
                      well{well},
                      rho_s{rho_s}
                {
                    static_assert(Grid2D_t::l_margin == 3ll);
                }

                BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                                         const BCType bc_type) const override
                {
                    // sandface
                    if (r == grid_ptr->second_coord().dual_front())
                    {
                        assert(bc_type == BCType::second);
                        const auto vol_rfp{well.volumetric_RFP(history->rate(), z_id)};
                        // mass flux = Q_surface(z) * rho_s; rho_s does not depend on P → jacobian = 0
                        return BC_descriptor::BC_II(vol_rfp * rho_s);
                    }
                    // external contour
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
                    // boundary conditions are set exactly at domain boundaries
                    assert((z == grid_ptr->first_coord().dual_front()) || (z == grid_ptr->first_coord().dual_back()));
                    // assume zero diffusion flux in hydrodynamic equation
                    assert(bc_type == BCType::second);
                    return BC_descriptor::BC_II(0.0);
                }

                void update_state(const RealType cur_time, const RealType step) const override
                {
                }

            protected:
                /** @brief Давление на внешнем контуре коллектора. */
                const Logs::ExternalPressure &ext_pressure;
                /** @brief Отображение поля давления на сетку коллектора. */
                const cMapGridNodeValues2D pressure;
                /** @brief Отображение поля температуры на сетку коллектора. */
                const cMapGridNodeValues2D temperature;
                /** @brief Указатель на двумерную сетку коллектора. */
                const ptr<const Grid2D_t> grid_ptr;
                /** @brief Указатель на историю режимов работы. */
                const ptr<const History_t> history;
                /** @brief Газовый флюид. */
                const Fluid_t &fluid;
                /** @brief Ссылка на скважину для вычисления объёмного профиля притока. */
                const Well_t &well;
                /** @brief Плотность газа при стандартных условиях, кг/м³. */
                const RealType rho_s;
            };

            /** @brief Объект граничных условий для RFP-управления (газовая скважина).
             * @details Не добавляет дополнительных неизвестных.
             */
            struct RFPControlBC : public BoundaryConditions::GeneralBC
            {
                /** @brief Псевдоним контейнера триплетов. */
                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;
                /** @brief Конструктор объекта граничных условий.
                 * @tparam Grid2D_t тип двумерной сетки
                 * @param grid указатель на двумерную сетку
                 * @param functor функтор граничных условий
                 */
                template <typename Grid2D_t>
                RFPControlBC(const cptr<Grid2D_t> &grid,
                             const ptr<const BCFunctorBase> functor)
                    : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second}
                {
                    bc_types[east_id] = BoundaryCondition::BCType::first;
                    east_bc_type = std::vector<BoundaryCondition::BCType>(grid->first_coord().mesh_size(), bc_types[east_id]);
                }
                void set_bc_type(const RealType cur_time, const RealType step)
                {
                    this->t = cur_time + step;
                    functor->update_state(cur_time, step);
                }

                constexpr static ptrdiff_t added_unknowns()
                {
                    return 0ll;
                }

                void set_triplet([[maybe_unused]] auto & /*TripletContainer& tripletList*/)
                {
                }

                void set_rhs([[maybe_unused]] auto /*Map to rhs tail*/)
                {
                }
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            /** @brief Газовая скважина с управлением по объёмному профилю притока из пласта.
             * @details Объёмный расход на поверхности задан историей.
             * Давление вдоль скважины вычисляется по закону Адамова после сходимости Ньютона.
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             * @tparam CrossFlow_t базовый тип поперечного перетока
             */
            struct WellReservoirFlowProfileControl
                : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
            {
                /** @brief Псевдоним данного класса. */
                using This = WellReservoirFlowProfileControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
                /** @brief Псевдоним базового класса SomeWell. */
                using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;
                using Base::grid2D_rocks;

                using functor_type = RFPControlFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
                using hydro_bc_type = RFPControlBC;
                using pressure_bc_type = hydro_bc_type;
                using grid_type = Grid2D_t;

                template <
                    typename Grid2D_t,
                    typename Capacity_t,
                    typename Laplace_t,
                    typename BC_t>
                using solver_type =
                    EqSolver::IterativeSolvers::SimpleIterationSolver<
                        Grid2D_t, Capacity_t, Laplace_t, BC_t>;

                /** @brief Конструктор газовой скважины с RFP-управлением.
                 * @param core_logs данные кернового анализа
                 * @param well_base объект поперечного перетока с volume_rfp_w
                 * @param history указатель на историю режимов работы
                 * @param fluid газовый флюид
                 * @param grid2D_rocks двумерная сетка коллектора
                 * @param overall_temperature полное поле температуры, К
                 * @param overall_pressure полное поле давления, Па
                 */
                WellReservoirFlowProfileControl(
                    const Logs::Rocks::CoreSampleLogs<typename Base::Grid1D_t> &core_logs,
                    const CrossFlow_t &well_base,
                    const cptr<History_t> history,
                    const Fluid_t &fluid,
                    const cptr<Grid2D_t> grid2D_rocks,
                    const GPN::GridNodeValues2D &overall_temperature,
                    const GPN::GridNodeValues2D &overall_pressure)
                    : WellReservoirFlowProfileControl(
                          well_base.volume_rfp_w.value(),
                          core_logs,
                          well_base,
                          history,
                          fluid,
                          grid2D_rocks,
                          overall_temperature,
                          overall_pressure)
                {
                }

                auto boundary_condition_factory(auto guess) const
                {
                    return hydro_bc_type(
                        Base::grid2D_rocks,
                        std::make_shared<const functor_type>(
                            Base::history, Base::ext_pressure,
                            Base::is_permeable,
                            Base::grid2D_rocks, guess, Base::fluid, Base::collector_temperature, *this, rho_s));
                }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &record,
                    const auto &sandface_temperature,
                    const auto &collector_pressure) const
                {
                    const auto &gas{Base::fluid};
                    const auto mu{gas.viscosity(sandface_temperature, collector_pressure.col(0ll))};
                    const auto rho_pl{gas.density(sandface_temperature, collector_pressure.col(0ll))};
                    // Q_surface → Q_reservoir via rho_s / rho_pl; then apply Darcy resistivity
                    return (collector_pressure.col(0ll) + record.rate * (rho_s / rho_pl) * resistivity * mu).eval();
                }

                /** @brief Вычислить объёмный приток из пласта для слоя z_id.
                 * @param rate суммарный объёмный расход на поверхности, м³/с
                 * @param z_id индекс слоя
                 * @return объёмный приток в слое z_id, м³/с
                 */
                const RealType volumetric_RFP(const RealType rate, const ptrdiff_t z_id) const
                {
                    return rate * volume_rfp_w(z_id);
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step,
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    // mass flow per layer = Q_surface * rho_s * w(z)
                    Base::set_flux(
                        Base::set_RFP(rho_s * record.rate * volume_rfp_w));

                    const auto rfp_{Base::get_RFP(record)};
                    const auto wfp_{Base::get_WFP(record)};
                    const auto vert_cem_flow_{Base::get_verticle_cement_flow(record)};
                    const auto vert_well_flow_{Base::get_verticle_well_flow(record)};

                    const auto Q_mass{Base::rfp.sum()};
                    const auto sandface_temperature{Base::get_sandface_temperature()};
                    const auto p_sf{get_pressure_at_sandface(record, sandface_temperature, collector_pressure)};
                    const auto well_p{compute_well_pressure_profile(p_sf, collector_pressure)};
                    const RealType p_ref_val{well_p(well_pressure_factory.z_ref_id)};

                    Base::set_well_flow_field(
                        t, t_step,
                        vert_well_flow_,
                        vert_cem_flow_,
                        wfp_, rfp_,
                        p_ref_val,
                        Q_mass,
                        well_p);
                }

            private:
                /** @brief Делегирующий конструктор с явным volume_rfp_w.
                 * @param volume_rfp_w объёмный весовой профиль притока (нормированный)
                 * @param core_logs данные кернового анализа
                 * @param well_base объект поперечного перетока
                 * @param history указатель на историю
                 * @param fluid газовый флюид
                 * @param grid2D_rocks двумерная сетка
                 * @param overall_temperature поле температуры, К
                 * @param overall_pressure поле давления, Па
                 */
                WellReservoirFlowProfileControl(
                    const Logs::RFP_weights &volume_rfp_w,
                    const Logs::Rocks::CoreSampleLogs<typename Base::Grid1D_t> &core_logs,
                    const CrossFlow_t &well_base,
                    const cptr<History_t> history,
                    const Fluid_t &fluid,
                    const cptr<Grid2D_t> grid2D_rocks,
                    const GPN::GridNodeValues2D &overall_temperature,
                    const GPN::GridNodeValues2D &overall_pressure)
                    : Base{core_logs, well_base, history, grid2D_rocks, overall_temperature,
                           overall_pressure, fluid},
                      resistivity{set_resistivity(volume_rfp_w, core_logs, grid2D_rocks)},
                      volume_rfp_w{volume_rfp_w.log_vals},
                      rho_s{well_base.rho_s},
                      well_pressure_factory{history->z_ref, fluid,
                                            grid2D_rocks->first_coord(),
                                            overall_temperature, overall_pressure,
                                            well_base,
                                            well_base.rho_m, well_base.p_m,
                                            well_base.d, well_base.f}
                {
                }

            private:
                template <typename HistoryRecord_t>
                RealType get_total_bottomhole_rate(
                    const HistoryRecord_t &record,
                    const auto & /*collector_pressure*/) const
                {
                    return Base::rfp.sum();
                }

            private:
                /** @brief Вычислить сопротивление пласта: resistivity = vol_rfp_w / PI.
                 * @param rfp_w объёмный весовой профиль притока
                 * @param core_logs данные кернового анализа
                 * @param grid2D_rocks двумерная сетка коллектора
                 * @return вектор сопротивлений по слоям (нуль для непроницаемых слоёв)
                 */
                static auto set_resistivity(
                    const Logs::RFP_weights &rfp_w,
                    const Logs::Rocks::CoreSampleLogs<typename Base::Grid1D_t> &core_logs,
                    cptr<Grid2D_t> grid2D_rocks)
                {
                    assert(grid2D_rocks->first_coord().mesh_size() == rfp_w.log_vals.rows());
                    assert(grid2D_rocks->first_coord().mesh_size() == core_logs.is_permeable.log_vals.rows());
                    assert(grid2D_rocks->first_coord().mesh_size() == core_logs.permeability.log_vals.rows());

                    const auto r3{grid2D_rocks->second_coord().mesh_nodes(0ll)};
                    const auto r2_face{grid2D_rocks->second_coord().dual_nodes(0ll)};
                    const auto two_pi{2.0 * std::numbers::pi_v<RealType>};
                    const auto is_permeable{core_logs.is_permeable.log_vals};

                    Eigen::ArrayX<RealType> out{rfp_w.log_vals / (two_pi / std::log(r3 / r2_face) *
                                                                  core_logs.permeability.log_vals *
                                                                  grid2D_rocks->first_coord().volumes())};

                    for (auto row{0ll}; row < grid2D_rocks->first_coord().mesh_size(); ++row)
                    {
                        assert((is_permeable(row) == 0.0) || (is_permeable(row) == 1.0));
                        if (is_permeable(row) == 0.0)
                            out(row) = 0.0;
                    }
                    return out;
                }

                /** @brief Сопротивление пласта по слоям (Па·с/кг для газа). */
                const StepPropertyContainer resistivity;
                /** @brief Объёмный весовой профиль притока из пласта (нормированный). */
                const StepPropertyContainer volume_rfp_w;
                /** @brief Плотность газа при стандартных условиях, кг/м³. */
                const RealType rho_s;
                /** @brief Фабрика давления по Адамову (параметры alpha, beta, z_ref_id). */
                const Logs::AdamovPressureFactory<Fluid_t, typename Base::Grid1D_t>
                    well_pressure_factory;

                /** @brief Вычислить профиль давления в стволе скважины по всей глубине.
                 * @details Алгоритм:
                 * 1. Ниже нижнего проницаемого пласта — гидростатика от его давления.
                 * 2. Между проницаемыми пластами — линейная интерполяция p_sf.
                 * 3. От верхнего проницаемого пласта до z_ref — гидростатика.
                 * 4. Выше z_ref — формула Адамова с накопленным снизу дебитом.
                 * @param p_sf давление на стенке скважины для каждого слоя (из get_pressure_at_sandface)
                 * @param collector_pressure поле давления в коллекторе
                 * @return профиль давления в стволе по всем nz слоям, Па
                 */
                StepPropertyContainer compute_well_pressure_profile(
                    const StepPropertyContainer &p_sf,
                    const auto &collector_pressure) const
                {
                    const auto &grid{Base::grid2D_rocks->first_coord()};
                    const auto nz{grid.mesh_size()};
                    const auto &z{grid.mesh_nodes};
                    const auto &is_perm{Base::is_permeable.log_vals};
                    const auto &gas{Base::fluid};
                    const auto &T{Base::overall_temperature};

                    StepPropertyContainer well_p{StepPropertyContainer::Zero(nz)};

                    // collect permeable layer indices (ascending z order)
                    std::vector<ptrdiff_t> perm_ids;
                    perm_ids.reserve(nz);
                    for (auto i{0ll}; i < nz; ++i)
                        if (is_perm(i) == 1.0)
                            perm_ids.push_back(i);

                    if (perm_ids.empty())
                        return well_p;

                    // set p_wf at permeable layers
                    for (const auto id : perm_ids)
                        well_p(id) = p_sf(id);

                    // 1. below the deepest permeable layer — hydrostatic
                    {
                        const auto z_bot{perm_ids.back()};
                        const auto P_bot{well_p(z_bot)};
                        const auto rho_bot{gas.density(
                            PointTD::T{T(z_bot, 0ll)}, PointTD::P{P_bot})};
                        for (auto i{z_bot + 1ll}; i < nz; ++i)
                            well_p(i) = P_bot + rho_bot * Gravity::value() * (z(i) - z(z_bot));
                    }

                    // 2. linear interpolation between adjacent permeable layers
                    for (auto k{0ull}; k + 1ull < perm_ids.size(); ++k)
                    {
                        const auto z_lo{perm_ids[k]};
                        const auto z_hi{perm_ids[k + 1ull]};
                        const auto P_lo{well_p(z_lo)};
                        const auto P_hi{well_p(z_hi)};
                        const auto dz_span{z(z_hi) - z(z_lo)};
                        for (auto i{z_lo + 1ll}; i < z_hi; ++i)
                            well_p(i) = P_lo + (z(i) - z(z_lo)) / dz_span * (P_hi - P_lo);
                    }

                    // 3. hydrostatic from top permeable layer up to z_ref_id (inclusive)
                    {
                        const auto z_top_perm{perm_ids.front()};
                        const auto P_top{well_p(z_top_perm)};
                        const auto rho_top{gas.density(
                            PointTD::T{T(z_top_perm, 0ll)}, PointTD::P{P_top})};
                        const auto z_ref_id{well_pressure_factory.z_ref_id};
                        // fill from z_top_perm-1 down to z_ref_id (z decreases → P decreases)
                        for (auto i{z_top_perm - 1ll}; i >= z_ref_id; --i)
                            well_p(i) = P_top + rho_top * Gravity::value() * (z(i) - z(z_top_perm));
                    }

                    // 4. Adamov above z_ref_id
                    {
                        const auto z_ref_id{well_pressure_factory.z_ref_id};
                        const auto alpha{well_pressure_factory.alpha};
                        const auto beta_{well_pressure_factory.beta};
                        const auto rho_s_{well_pressure_factory.rho_s};
                        const auto z_ref{well_pressure_factory.z_ref};

                        // accumulated mass flow in the tube at z_ref: sum of wfp for all layers at or below z_ref_id
                        // wfp (not rfp) defines flow entering the tube; with cross-flows they differ
                        const auto &wfp_mass{Base::wfp};
                        RealType Q_cur{0.0};
                        for (auto i{z_ref_id}; i < nz; ++i)
                            Q_cur += wfp_mass(i);

                        RealType P_cur{well_p(z_ref_id)};

                        for (auto i{z_ref_id - 1ll}; i >= 0ll; --i)
                        {
                            // remove the contribution of layer i+1 before stepping upward
                            Q_cur -= wfp_mass(i + 1ll);
                            const auto Qs{Q_cur / rho_s_};
                            const auto dz{z(i) - z(i + 1ll)};   // < 0, upward step
                            const auto A{std::exp(2.0 * alpha * dz)};
                            const auto theta{(beta_ / alpha) * (A - 1.0)};
                            const auto radicand{A * P_cur * P_cur + Qs * Qs * theta};
                            if (radicand < 0.0)
                                throw Logs::PhysicallyUnfeasibleRegime(
                                    z(i), z_ref, P_cur, Qs, beta_, alpha, A);
                            well_p(i) = std::sqrt(radicand);
                            P_cur = well_p(i);
                        }
                    }

                    return well_p;
                }
                
            protected:
                /** @brief Проверить физическую согласованность профиля давления после сходимости Ньютона.
                 * @details Для каждого проницаемого слоя с ненулевым потоком q(z) проверяется монотонность:
                 * знак (p_sf(z) - p_ext(z)) должен совпадать со знаком q(z).
                 * Закачка (q > 0): p_ext < p_sf.
                 * Добыча (q < 0): p_ext > p_sf.
                 * Поток считается пренебрежимо малым, если |q(z)| < 1e-12 * |Q_mass| или |q(z)| < 1e-10 кг/с.
                 */
                void check_physical_consistency() const
                {
                    const auto last_col{Base::collector_pressure.cols() - 1ll};
                    const auto nz{Base::is_permeable.log_vals.rows()};

                    for (auto z_id{0ll}; z_id < nz; ++z_id)
                    {
                        if (Base::is_permeable.log_vals(z_id) != 1.0)
                            continue;

                        // rate at this z-coordinate
                        const auto q_z{Base::RFP()(z_id)};
                        // rate absolute value may be very small - assumed zero
                        const bool negligible{
                            (std::abs(q_z) < 1e-12 * std::abs(Base::bottom_rate)) ||
                            (std::abs(q_z) < 1e-10)};
                        // no checks if too small
                        if (negligible)
                            continue;

                        // pressure in the well
                        const auto p_wf{Base::well_pressure(z_id)};
                        // pressure at the sandface
                        const auto p_sf{Base::collector_pressure(z_id, 0ll)};
                        // pressure at the external contour
                        const auto p_ext{Base::collector_pressure(z_id, last_col)};

                        // Relative tolerance: ignore violations smaller than tol * |p_ext|
                        // (handles near-equilibrium initial steps where p_sf ≈ p_ext)
                        const auto p_ref_scale{std::abs(p_ext) + 1.0};
                        const RealType tol{0.0};
                        const bool monotone{
                            ((q_z > 0.0) /*&& (p_wf > p_sf - tol * p_ref_scale)*/ && (p_sf > p_ext - tol * p_ref_scale)) ||
                            ((q_z < 0.0) /*&& (p_wf < p_sf + tol * p_ref_scale)*/ && (p_sf < p_ext + tol * p_ref_scale))};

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
            };
        } // ResFlowProfileControl
    } // GasWells
} // GPN
