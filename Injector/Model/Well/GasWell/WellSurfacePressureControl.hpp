#pragma once

#include <cassert>
#include <cmath>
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
        namespace SurfacePressureControl
        {
#pragma region BOUNDARY-CONDITION
            /// @brief Functor for surface-pressure-control BC.
            /// West BC: Newton-linearized Dupuit flux PI*K*(p_wf - p_coll).
            /// p_wf(z) is computed by AdamovPressureFactory.
            /// Additional unknowns: [p_ref, Q_s] (index 0 and 1).
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfacePressureFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                using PressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                SurfacePressureFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const PressureFactory_t &well_pressure_factory,
                    const StepPropertyContainer &PI,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature,
                    const Logs::IsPermeable &is_permeable,
                    const Eigen::Map<const Eigen::VectorX<RealType>> unknowns_map)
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
                      unknowns_map{unknowns_map}
                {
                    static_assert(Grid2D_t::l_margin == 3ll);
                }

                BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                                         const BCType bc_type) const override
                {
                    if (r == grid_ptr->second_coord().dual_front())
                    {
                        assert(bc_type == BCType::second);
                        const auto p_ref{unknowns_map(0)};
                        const auto Q_s{unknowns_map(1)};
                        const auto p_wf{well_pressure_factory.create(p_ref, Q_s * well_pressure_factory.rho_s).log_vals(z_id)};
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
                const PressureFactory_t &well_pressure_factory;
                const StepPropertyContainer &PI;
                const ptr<const Grid2D_t> grid_ptr;
                const cMapGridNodeValues2D pressure;
                const Fluid_t &fluid;
                const cMapGridNodeValues2D temperature;
                const Logs::IsPermeable &is_permeable;
                const Eigen::Map<const Eigen::VectorX<RealType>> unknowns_map;
            };

            template <typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfacePressureControlBC : public BoundaryConditions::GeneralBC
            {
                using PressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

                SurfacePressureControlBC(
                    const cptr<Grid2D_t> &grid,
                    const ptr<const BCFunctorBase> functor,
                    const PressureFactory_t &well_pressure_factory,
                    const Eigen::Map<Eigen::VectorX<RealType>> unknowns_map,
                    const ptrdiff_t field_size,
                    const StepPropertyContainer &PI,
                    const Logs::IsPermeable &is_permeable,
                    const cMapGridNodeValues2D pressure,
                    const cMapGridNodeValues2D temperature,
                    const Fluid_t &fluid,
                    const ptr<const History_t> history,
                    const cptr<Grid2D_t> grid_ptr)
                    : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second},
                      unknowns_map{unknowns_map},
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

                const PressureFactory_t &well_pressure_factory;

                void set_bc_type(const RealType cur_time, const RealType step)
                {
                    this->t = cur_time + step;
                    functor->update_state(cur_time, step);
                }

                /// Two additional unknowns: p_ref (index 0) and Q_s (index 1).
                constexpr static ptrdiff_t added_unknowns() { return 2ll; }

                /// @brief Assemble triplets for the two closure equations and West-BC columns.
                ///
                /// Equation 0 (row field_size):   p_surface - P(z_top; p_ref, Q_s*rho_s) = 0
                /// Equation 1 (row field_size+1): rho_s*Q_s - sum_i[rho_i/mu_i * PI_i*(p_wf_i - P_{i,3})] = 0
                /// typical use case: Q_s < 0, p_wf_i < P_{i,3})
                ///
                /// Derivatives of P(z) by p_ref (above z_ref, Adamov):
                ///   dP/d(p_ref) = sqrt(A_z) * p_ref / P(z)
                /// Derivatives of P(z) by p_ref (below z_ref, hydrostatic):
                ///   dP/d(p_ref) = 1
                /// Derivatives of P(z) by Q_s (above z_ref, Adamov):
                ///   dP/d(Q_s) = Q_s * theta(z) / P(z),  theta = (beta/alpha)*(A_z-1)
                /// Derivatives of P(z) by Q_s (below z_ref):
                ///   dP/d(Q_s) = 0
                void set_triplet(TripletContainer &tripletList)
                {
                    const auto p_ref{unknowns_map(0)};
                    const auto Q_s{unknowns_map(1)};
                    const auto Q_mass{Q_s * well_pressure_factory.rho_s};
                    const auto p_wf_log{well_pressure_factory.create(p_ref, Q_mass).log_vals};

                    // ── Equation 0: closure at z_top ────────────────────────────────────
                    const auto z_top_id{0ll};
                    const auto P_top{p_wf_log(z_top_id)};
                    const auto dz_top{grid_ptr->first_coord().mesh_nodes(z_top_id) - history->z_ref};
                    const auto A_top{std::exp(2.0 * well_pressure_factory.alpha * dz_top)};
                    const auto theta_top{(well_pressure_factory.beta / well_pressure_factory.alpha) * (A_top - 1.0)};
                    // d(P_top)/d(p_ref) = sqrt(A_top) * p_ref / P_top
                    tripletList.emplace_back(field_size, field_size,
                        -(std::sqrt(A_top) * p_ref / P_top));
                    // d(P_top)/d(Q_s)
                    tripletList.emplace_back(field_size, field_size + 1ll,
                        -(Q_s * theta_top / P_top));

                    // ── West BC columns and Equation 1 ──────────────────────────────────
                    RealType sum_d_by_pref{0.0};
                    RealType sum_d_by_Qs{0.0};
                    for (auto z_id{0ll}; z_id < is_permeable.log_vals.rows(); ++z_id)
                    {
                        if (is_permeable.log_vals(z_id) != 1.0)
                            continue;

                        const auto p_wf{p_wf_log(z_id)};
                        const auto p_z{pressure(z_id, 0ll)};
                        const auto T_v{PointTD::T{temperature(z_id, 0ll)}};
                        const auto P_v{PointTD::P{p_z}};
                        const auto K{fluid.K(T_v, P_v)};
                        // K = rho/mu (mobility), used directly as the mass-flux coefficient
                        const auto l{grid_ptr->to_linear(z_id, 0ll)};

                        RealType dp_wf_d_pref, dp_wf_d_Qs;
                        if (z_id < well_pressure_factory.z_ref_id)
                        {
                            const auto dz{grid_ptr->first_coord().mesh_nodes(z_id) - history->z_ref};
                            const auto A_z{std::exp(2.0 * well_pressure_factory.alpha * dz)};
                            const auto theta_z{(well_pressure_factory.beta / well_pressure_factory.alpha) * (A_z - 1.0)};
                            dp_wf_d_pref = std::sqrt(A_z) * p_ref / p_wf;
                            dp_wf_d_Qs   = Q_s * theta_z / p_wf;
                        }
                        else
                        {
                            dp_wf_d_pref = 1.0;
                            dp_wf_d_Qs   = 0.0;
                        }

                        // West-BC column: d(flux_i)/d(p_ref) → column field_size
                        tripletList.emplace_back(l, field_size,     -PI(z_id) * K * dp_wf_d_pref);
                        // West-BC column: d(flux_i)/d(Q_s)   → column field_size+1
                        tripletList.emplace_back(l, field_size + 1ll, -PI(z_id) * K * dp_wf_d_Qs);

                        // Equation 1: d(F_1)/d(p_ref), d(F_1)/d(Q_s)
                        // A[fs+1, l] omitted — coupling with P_l destabilizes Picard iterations
                        sum_d_by_pref += PI(z_id) * K * dp_wf_d_pref;
                        sum_d_by_Qs   += PI(z_id) * K * dp_wf_d_Qs;
                    }

                    // A = -J, so A[row, col] = -d(rhs)/d(unknown)
                    // d(rhs_1)/d(p_ref) = -sum(PI*K*dp_wf_d_pref) → A[fs+1,fs] = sum_d_by_pref
                    tripletList.emplace_back(field_size + 1ll, field_size,      sum_d_by_pref);
                    // d(rhs_1)/d(Q_s) = rho_s - sum(PI*K*dp_wf_d_Qs) → A[fs+1,fs+1] = -(rho_s - sum_d_by_Qs)
                    tripletList.emplace_back(field_size + 1ll, field_size + 1ll,
                        sum_d_by_Qs - well_pressure_factory.rho_s);
                }

                /// @brief RHS for the two closure equations.
                /// rhs_tail(0) = p_surface - P(z_top; p_ref, Q_s)
                /// rhs_tail(1) = rho_s*Q_s - sum_i[rho_i/mu_i * PI_i*K_i*(p_wf_i - P_{i,3})]
                void set_rhs(Eigen::Map<Eigen::VectorX<RealType>> rhs_tail)
                {
                    const auto p_ref{unknowns_map(0)};
                    const auto Q_s{unknowns_map(1)};
                    const auto Q_mass{Q_s * well_pressure_factory.rho_s};
                    const auto p_wf_log{well_pressure_factory.create(p_ref, Q_mass).log_vals};

                    const auto p_surface{history->pressure()};
                    rhs_tail(0) = p_surface - p_wf_log(0ll);

                    RealType sum_flux{0.0};
                    for (auto z_id{0ll}; z_id < is_permeable.log_vals.rows(); ++z_id)
                    {
                        if (is_permeable.log_vals(z_id) != 1.0)
                            continue;
                        const auto p_wf{p_wf_log(z_id)};
                        const auto p_z{pressure(z_id, 0ll)};
                        const auto T_v{PointTD::T{temperature(z_id, 0ll)}};
                        const auto P_v{PointTD::P{p_z}};
                        const auto K{fluid.K(T_v, P_v)};
                        // K = rho/mu is the mass-flux coefficient
                        sum_flux += PI(z_id) * K * (p_wf - p_z);
                    }
                    // rhs = F_1 = rho_s*Q_s - sum_flux  (convention: A = -J, rhs = F)
                    rhs_tail(1) = well_pressure_factory.rho_s * Q_s - sum_flux;
                }

                Eigen::Map<Eigen::VectorX<RealType>> unknowns_map;
                const ptrdiff_t field_size;
                const StepPropertyContainer &PI;
                const Logs::IsPermeable &is_permeable;
                const cMapGridNodeValues2D pressure;
                const cMapGridNodeValues2D temperature;
                const Fluid_t &fluid;
                const ptr<const History_t> history;
                const cptr<Grid2D_t> grid_ptr;
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            struct WellSurfacePressureControl
                : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
            {
                using This = WellSurfacePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
                using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;

                using functor_type = SurfacePressureFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
                using pressure_bc_type = SurfacePressureControlBC<History_t, Fluid_t, Grid2D_t>;
                using grid_type = Grid2D_t;

                template <typename G, typename C, typename L, typename B>
                using solver_type = EqSolver::IterativeSolvers::SimpleIterationSolver<G, C, L, B>;

                WellSurfacePressureControl(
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
                      unknowns_map_{nullptr, 0}
                {
                }

                auto boundary_condition_factory(auto guess, auto added_unknowns_map) const
                {
                    new (&unknowns_map_) Eigen::Map<Eigen::VectorX<RealType>>(
                        added_unknowns_map.data(), added_unknowns_map.size());
                    const Eigen::Map<const Eigen::VectorX<RealType>> const_unknowns_map(
                        added_unknowns_map.data(), added_unknowns_map.size());
                    return pressure_bc_type(
                        Base::grid2D_rocks,
                        std::make_shared<const functor_type>(
                            Base::history, Base::ext_pressure,
                            well_pressure_factory, Base::PI,
                            Base::grid2D_rocks, guess,
                            Base::fluid, Base::collector_temperature,
                            Base::is_permeable,
                            const_unknowns_map),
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

                /// @brief Initial guess: p_ref from Adamov Q=0 limit; Q_s from previous rfp.
                Eigen::VectorX<RealType> initial_added_unknowns() const
                {
                    const auto p_surface{Base::history->pressure()};
                    const auto z_ref{Base::history->z_ref};
                    const auto z_top{Base::grid2D_rocks->first_coord().dual_front()};
                    const auto dz_top{z_top - z_ref};
                    const auto A_top{std::exp(2.0 * well_pressure_factory.alpha * dz_top)};
                    const auto p_ref_init{p_surface / std::sqrt(A_top)};
                    const auto Q_s_init{Base::rfp.sum() / well_pressure_factory.rho_s};
                    Eigen::VectorX<RealType> v(2ll);
                    v(0) = p_ref_init;
                    v(1) = Q_s_init;
                    return v;
                }

                RealType p_bot() const { return unknowns_map_(0); }
                RealType Q_s()   const { return unknowns_map_(1); }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &,
                    const auto &,
                    const auto &) const
                {
                    return well_pressure_factory.create(p_bot(), Q_s() * well_pressure_factory.rho_s).log_vals
                           * Base::is_permeable.log_vals;
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step,
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    const auto p_ref = p_bot();
                    const auto Q_mass = Q_s() * well_pressure_factory.rho_s;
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
                }

                const Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    well_pressure_factory;

            private:
                mutable Eigen::Map<Eigen::VectorX<RealType>> unknowns_map_;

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
        } // SurfacePressureControl
    } // GasWells
} // GPN
