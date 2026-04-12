#pragma once

#include <cassert>
#include <numeric>

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Well/GasWell/SomeWell.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Properties/Logs.hpp>

#include <Injector/Solver/BoundaryConditions.hpp>
#include <Injector/Solver/FullImplicit/SimpleIterationSolver.hpp>

namespace GPN
{
    namespace GasWells
    {
        namespace SurfaceRateControl
        {
#pragma region BOUNDARY-CONDITION
            /// @brief Functor for surface-rate-control BC.
            /// West BC: Newton-linearized Dupuit flux PI*K*(p_wf - p_coll).
            /// p_wf(z) = p_ref + rho_h(T_ref,p_ref)*g*(z-z_ref), p_ref is additional unknown.
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfaceRateFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                using HydrostaticPressureFactory_t =
                    Logs::HydrostaticPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                SurfaceRateFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const HydrostaticPressureFactory_t &hydrostatic_factory,
                    const StepPropertyContainer &PI,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature,
                    const RealType rho_s,
                    const RealType T_ref,
                    const Logs::IsPermeable &is_permeable,
                    const Eigen::Map<const Eigen::VectorX<RealType>> p_ref_map)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      hydrostatic_factory{hydrostatic_factory},
                      PI{PI},
                      grid_ptr{grid_ptr},
                      pressure{collector_pressure},
                      fluid{fluid},
                      temperature{collector_temperature},
                      rho_s{rho_s},
                      T_ref{T_ref},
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
                        const auto p_wf{hydrostatic_factory.create(p_ref).log_vals(z_id)};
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

                const ptr<const History_t> history;
                const Logs::ExternalPressure &ext_pressure;
                const HydrostaticPressureFactory_t &hydrostatic_factory;
                const StepPropertyContainer &PI;
                const ptr<const Grid2D_t> grid_ptr;
                const cMapGridNodeValues2D pressure;
                const Fluid_t &fluid;
                const cMapGridNodeValues2D temperature;
                const RealType rho_s;
                const RealType T_ref;
                const Logs::IsPermeable &is_permeable;
                const Eigen::Map<const Eigen::VectorX<RealType>> p_ref_map;
            };

            template <typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfaceRateControlBC : public BoundaryConditions::GeneralBC
            {
                using HydrostaticPressureFactory_t =
                    Logs::HydrostaticPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

                SurfaceRateControlBC(
                    const cptr<Grid2D_t> &grid,
                    const ptr<const BCFunctorBase> functor,
                    const HydrostaticPressureFactory_t &hydrostatic_factory,
                    const Eigen::Map<Eigen::VectorX<RealType>> p_ref_map,
                    const ptrdiff_t field_size,
                    const StepPropertyContainer &PI,
                    const Logs::IsPermeable &is_permeable,
                    const cMapGridNodeValues2D pressure,
                    const cMapGridNodeValues2D temperature,
                    const Fluid_t &fluid,
                    const RealType rho_s,
                    const RealType T_ref,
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
                      rho_s{rho_s},
                      T_ref{T_ref},
                      history{history},
                      grid_ptr{grid_ptr},
                      hydrostatic_factory{hydrostatic_factory}
                {
                    bc_types[east_id] = BoundaryCondition::BCType::first;
                    east_bc_type = std::vector<BoundaryCondition::BCType>(
                        grid->first_coord().mesh_size(), bc_types[east_id]);
                }

                const HydrostaticPressureFactory_t &hydrostatic_factory;
                void set_bc_type(const RealType cur_time, const RealType step)
                {
                    this->t = cur_time + step;
                    functor->update_state(cur_time, step);
                }

                constexpr static ptrdiff_t added_unknowns() { return 1ll; }

                void set_triplet(TripletContainer &tripletList)
                {
                    const auto p_ref{p_ref_map(0)};
                    const auto rho_h{fluid.density(PointTD::T{T_ref}, PointTD::P{p_ref})};
                    const auto drho_h{fluid.density.D_DP(PointTD::T{T_ref}, PointTD::P{p_ref})};
                    const auto g{Gravity::value()};
                    const auto z_ref{history->z_ref};

                    const auto p_wf_log{hydrostatic_factory.create(p_ref).log_vals};

                    auto accum_val{0.0};

                    for (auto z_id{0ll}; z_id < is_permeable.log_vals.rows(); ++z_id)
                    {
                        if (is_permeable.log_vals(z_id) == 1.0)
                        {
                            const auto dz{grid_ptr->first_coord().mesh_nodes(z_id) - z_ref};
                            const auto p_wf{p_wf_log(z_id)};
                            // collector pressure near sandface
                            const auto p_z{pressure(z_id, 0ll)};
                            /*sandface flux*/
                            // sandface flux driving force
                            const auto dp{p_wf - p_z};
                            const auto T_v{PointTD::T{temperature(z_id, 0ll)}};
                            const auto P_v{PointTD::P{p_z}};
                            const auto K{fluid.K(T_v, P_v)};
                            const auto dK{fluid.K.D_DP(T_v, P_v)};
                            const auto d_flux_d_pref{PI(z_id) * K * (1.0 + drho_h * g * dz)};
                            /**/
                            const auto l{grid_ptr->to_linear(z_id, 0ll)};

                            // West BC row: derivative of flux by p_ref
                            tripletList.emplace_back(l, field_size, -d_flux_d_pref);
                            // Balance equation row (field_size):
                            accum_val += (-d_flux_d_pref);
                            tripletList.emplace_back(field_size, l, PI(z_id) * (K - dp * dK));
                        }
                    }
                    tripletList.emplace_back(field_size, field_size, accum_val);
                }

                void set_rhs(Eigen::Map<Eigen::VectorX<RealType>> rhs_tail)
                {
                    const auto p_ref{p_ref_map(0)};
                    const auto p_wf_log{hydrostatic_factory.create(p_ref).log_vals};
                    const auto rho_ref{fluid.density(PointTD::T{T_ref}, PointTD::P{p_ref})};
                    const auto g{Gravity::value()};
                    const auto z_ref{history->z_ref};
                    RealType flux_sum = 0.0;
                    for (auto z_id = 0ll; z_id < is_permeable.log_vals.rows(); ++z_id)
                    {
                        if (is_permeable.log_vals(z_id) == 1.0)
                        {
                            const auto dz {grid_ptr->first_coord().mesh_nodes(z_id) - z_ref};
                            const auto p_wf{p_wf_log(z_id)};
                            // collector pressure near sandface
                            const auto p_z {pressure(z_id, 0ll)};
                            const auto dp {p_wf - p_z};
                            const auto K {fluid.K(PointTD::T{temperature(z_id, 0ll)}, PointTD::P{p_z})};
                            flux_sum += PI(z_id) * K * dp;
                        }
                    }
                    rhs_tail(0) = -rho_s * history->rate() + flux_sum;
                }

                Eigen::Map<Eigen::VectorX<RealType>> p_ref_map;
                const ptrdiff_t field_size;
                const StepPropertyContainer &PI;
                const Logs::IsPermeable &is_permeable;
                const cMapGridNodeValues2D pressure;
                const cMapGridNodeValues2D temperature;
                const Fluid_t &fluid;
                const RealType rho_s;
                const RealType T_ref;
                const ptr<const History_t> history;
                const cptr<Grid2D_t> grid_ptr;
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            struct WellSurfaceRateControl
                : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
            {
                using This = WellSurfaceRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
                using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;

                using functor_type = SurfaceRateFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
                using hydro_bc_type = SurfaceRateControlBC<History_t, Fluid_t, Grid2D_t>;
                using pressure_bc_type = hydro_bc_type;
                using grid_type = Grid2D_t;

                template <typename G, typename C, typename L, typename B>
                using solver_type = EqSolver::IterativeSolvers::SimpleIterationSolver<G, C, L, B>;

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
                      hydrostatic_factory{history->z_ref, fluid,
                                          grid2D_rocks->first_coord(),
                                          overall_temperature,
                                          overall_pressure},
                      rho_s{well_base.rho_s},
                      T_ref{interp_T_ref(grid2D_rocks->map(overall_temperature),
                                         grid2D_rocks->first_coord(),
                                         history->z_ref)},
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
                            hydrostatic_factory, Base::PI,
                            Base::grid2D_rocks, guess,
                            Base::fluid, Base::collector_temperature,
                            rho_s, T_ref, Base::is_permeable,
                            Eigen::Map<const Eigen::VectorX<RealType>>(
                                added_unknowns_map.data(), added_unknowns_map.size())),
                        hydrostatic_factory,
                        added_unknowns_map,
                        Base::grid2D_rocks->mesh_size(),
                        Base::PI,
                        Base::is_permeable,
                        guess,
                        Base::collector_temperature,
                        Base::fluid,
                        rho_s,
                        T_ref,
                        Base::history,
                        Base::grid2D_rocks);
                }

                Eigen::VectorX<RealType> initial_added_unknowns() const
                {
                    return Eigen::VectorX<RealType>::Constant(1ll, Base::bottom_pressure);
                }

                RealType p_bot() const { return p_ref_map_(0); }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &,
                    const auto &,
                    const auto &) const
                {
                    return hydrostatic_factory.create(p_bot()).log_vals * Base::is_permeable.log_vals;
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step,
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    const auto p_ref = p_bot();
                    const auto well_pres_prof{
                        hydrostatic_factory.create(p_ref).log_vals};
                    Base::set_flux(Base::set_RFP(well_pres_prof, collector_pressure));
                    Base::set_well_flow_field(
                        t, t_step,
                        Base::get_verticle_well_flow(record),
                        Base::get_verticle_cement_flow(record),
                        Base::get_WFP(record),
                        Base::get_RFP(record),
                        p_ref,
                        Base::rfp.sum(),
                        well_pres_prof);
                }

                const Logs::HydrostaticPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    hydrostatic_factory;
                const RealType rho_s;
                const RealType T_ref;

            private:
                // reference to the p(z_ref) pressure, calculated in the solver together with
                // the collector pressure field
                mutable Eigen::Map<Eigen::VectorX<RealType>> p_ref_map_;

                /// @brief Init p_ref=p(z_ref) as the average value of pressures at external boundary
                /// for permeable layers
                /// @param pressure
                /// @param is_perm
                /// @return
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

                /// @brief Interpolate temperature at the reference point, z_ref
                /// @param temp
                /// @param grid_z
                /// @param z_ref
                /// @return
                static RealType interp_T_ref(
                    const cMapGridNodeValues2D temp,
                    const typename Grid2D_t::Axes1Coordinate_t &grid_z,
                    const RealType z_ref)
                {
                    const auto n = grid_z.mesh_size();
                    if (z_ref <= grid_z.coordinate(0ll))
                        return temp(0ll, 0ll);
                    if (z_ref >= grid_z.coordinate(n - 1ll))
                        return temp(n - 1ll, 0ll);
                    for (auto i = 0ll; i < n - 1ll; ++i)
                    {
                        const auto z0 = grid_z.coordinate(i);
                        const auto z1 = grid_z.coordinate(i + 1ll);
                        if (z_ref >= z0 && z_ref <= z1)
                        {
                            const auto alpha = (z_ref - z0) / (z1 - z0);
                            return (1.0 - alpha) * temp(i, 0ll) + alpha * temp(i + 1ll, 0ll);
                        }
                    }
                    return temp(n - 1ll, 0ll);
                }
            };
        } // SurfaceRateControl
    } // GasWells
} // GPN
