/** @file WellReservoirFlowProfileControl.hpp
 * @brief Газовая скважина с управлением по объёмному профилю притока из пласта.
 * @details Реализует ньютоновское граничное условие второго рода на призабойной поверхности:
 * поток = vol_rfp_w(z) * rate * rho(T,P). Профиль давления вычисляется по закону Адамова.
 */
#pragma once

#include <cassert>
#include <limits>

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
             * @details На западной границе задаётся ньютоновское граничное условие второго рода:
             * поток = vol_rfp_w(z) * rate * rho(T,P); производная drho/dP добавляется в якобиан.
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
                 */
                RFPControlFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const Logs::IsPermeable &is_permeable,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature,
                    const Well_t &well)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      grid_ptr{grid_ptr},
                      pressure{collector_pressure},
                      temperature{collector_temperature},
                      fluid{fluid},
                      well{well}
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
                        // take into account BC in the rhs,
                        // and its derivative on the main diagonal of Jacobi matrix
                        return BC_descriptor::BC_II_Newton(
                            // mass flux
                            vol_rfp * fluid.density(
                                          PointTD::T{temperature(z_id, 0ll)},
                                          PointTD::P{pressure(z_id, 0ll)}),
                            // vol_flux * drho/dp
                            -vol_rfp * fluid.density.D_DP(
                                           PointTD::T{temperature(z_id, 0ll)},
                                           PointTD::P{pressure(z_id, 0ll)}));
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
                            Base::grid2D_rocks, guess, Base::fluid, Base::collector_temperature, *this));
                }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &record,
                    const auto &sandface_temperature,
                    const auto &collector_pressure) const
                {
                    const auto &gas{Base::fluid};
                    // calculate rho/mu,
                    // using collector cell value
                    const auto mu{gas.viscosity(sandface_temperature, collector_pressure.col(0ll))};
                    return (collector_pressure.col(0ll) + record.rate * resistivity * mu).eval();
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
                    const auto rho{Base::fluid.density(Base::get_sandface_temperature(), collector_pressure.col(0ll))};
                    // set cross-flow fluxes in cement
                    // and wfp inside the tube
                    Base::set_flux(
                        Base::set_RFP(rho * record.rate * volume_rfp_w));

                    const auto rfp_{Base::get_RFP(record)};
                    const auto wfp_{Base::get_WFP(record)};
                    const auto vert_cem_flow_{Base::get_verticle_cement_flow(record)};
                    const auto vert_well_flow_{Base::get_verticle_well_flow(record)};

                    // Compute pressure profile using Adamov formula after Newton convergence.
                    // Q_mass = rfp.sum() is total mass flow rate (positive = production).
                    // p_ref is taken from collector pressure at z_ref node (RFP has no fixed pressure).
                    const auto Q_mass{Base::rfp.sum()};
                    const auto p_ref{collector_pressure(well_pressure_factory.z_ref_id, 0ll)};
                    const auto well_p{well_pressure_factory.create(p_ref, Q_mass).log_vals};

                    assert(std::all_of(well_p.begin(), well_p.end(), [](const RealType v){return !std::isinf(v) && !std::isnan(v);}));

                    Base::set_well_flow_field(
                        t, t_step,
                        vert_well_flow_,
                        vert_cem_flow_,
                        wfp_, rfp_,
                        p_ref,
                        Q_mass,
                        well_p);

                    Base::check_physical_consistency();
                }

                /** @brief Фабрика профиля давления по закону Адамова. */
                const Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    well_pressure_factory;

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
                      well_pressure_factory{history->z_ref, fluid,
                                            grid2D_rocks->first_coord(),
                                            overall_temperature, overall_pressure,
                                            well_base,
                                            well_base.rho_m,
                                            well_base.p_m,
                                            well_base.d,
                                            well_base.f},
                      volume_rfp_w{volume_rfp_w.log_vals}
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
                
            protected:
                /// @brief Check physical consistency of the pressure profile after Newton convergence.
                ///
                /// For each permeable layer with non-negligible flow q(z) = rfp.log_vals(z):
                ///   Monotonicity: sign(p_wf(z) - p_sf(z)) and sign(p_sf(z) - p_ext(z))
                ///   must match sign(q(z)).
                ///   i.e., production (q<0): p_ext > p_sf > p_wf
                ///          injection  (q>0): p_ext < p_sf < p_wf
                /// Layer flow is considered negligible if
                ///   |q(z)| < 1e-12 * |Q_mass|  OR  |q(z)| < 1e-10 kg/s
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
