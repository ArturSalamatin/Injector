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
            /// @brief Functor for surface-rate-control BC.
            /// West BC: Newton-linearized Dupuit flux PI*K*(p_wf - p_coll).
            /// p_wf(z) is computed by AdamovPressureFactory; p_ref is additional unknown.
            /// Q_s = history->rate() / rho_s is fixed (surface rate control).
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfaceRateFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                using AdamovPressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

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

                const ptr<const History_t> history;
                const Logs::ExternalPressure &ext_pressure;
                const AdamovPressureFactory_t &well_pressure_factory;
                const StepPropertyContainer &PI;
                const ptr<const Grid2D_t> grid_ptr;
                const cMapGridNodeValues2D pressure;
                const Fluid_t &fluid;
                const cMapGridNodeValues2D temperature;
                const Logs::IsPermeable &is_permeable;
                const Eigen::Map<const Eigen::VectorX<RealType>> p_ref_map;
            };

            template <typename History_t, typename Fluid_t, typename Grid2D_t>
            struct SurfaceRateControlBC : public BoundaryConditions::GeneralBC
            {
                using AdamovPressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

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

                const AdamovPressureFactory_t &well_pressure_factory;

                void set_bc_type(const RealType cur_time, const RealType step)
                {
                    this->t = cur_time + step;
                    functor->update_state(cur_time, step);
                }

                constexpr static ptrdiff_t added_unknowns() { return 1ll; }

                /// @brief Assemble triplet for the closure equation and West-BC column.
                ///
                /// Equation (row field_size): rho_s * Q_s - sum_i[PI_i * K_i * (p_wf_i - P_{i,0})] = 0
                ///
                /// Derivatives of P_adamov(z) by p_ref (above z_ref):
                ///   dP/d(p_ref) = A_z * p_ref / P(z)
                /// Derivatives of P_adamov(z) by p_ref (below z_ref):
                ///   dP/d(p_ref) = 1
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

                Eigen::Map<Eigen::VectorX<RealType>> p_ref_map;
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

                    check_physical_consistency(
                        p_ref, Q_mass, well_pres_prof, collector_pressure);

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
                // reference to the p(z_ref) pressure, calculated in the solver together with
                // the collector pressure field
                mutable Eigen::Map<Eigen::VectorX<RealType>> p_ref_map_;
                
                /// @brief Check physical consistency of the pressure profile after Newton convergence.
                ///
                /// For each permeable layer with non-negligible flow q(z):
                ///   - Monotonicity: sign(p_wf - p_sf) == sign(q(z))
                ///                   sign(p_sf - p_ext) == sign(q(z))
                ///   i.e., for production (q<0): p_ext > p_sf > p_wf
                ///          for injection  (q>0): p_ext < p_sf < p_wf
                /// Also checks p_ref > 1 bar.
                /// Layer flow is considered negligible if
                ///   |q(z)| < 1e-12 * |Q_mass|  OR  |q(z)| < 1e-10 kg/s
                void check_physical_consistency(
                    const RealType p_ref,
                    const RealType Q_mass,
                    const auto &well_pres_prof,
                    const auto &collector_pressure) const
                {
                    const auto last_col{collector_pressure.cols() - 1ll};
                    const auto nz{Base::is_permeable.log_vals.rows()};

                    for (auto z_id{0ll}; z_id < nz; ++z_id)
                    {
                        if (Base::is_permeable.log_vals(z_id) != 1.0)
                            continue;

                        const auto p_wf{well_pres_prof(z_id)};
                        const auto p_sf{collector_pressure(z_id, 0ll)};
                        const auto p_ext{collector_pressure(z_id, last_col)};
                        const auto K{Base::fluid.K(
                            PointTD::T{Base::collector_temperature(z_id, 0ll)},
                            PointTD::P{p_sf})};
                        const auto q_z{Base::PI(z_id) * K * (p_wf - p_sf)};

                        const bool negligible{
                            (std::abs(q_z) < 1e-12 * std::abs(Q_mass)) ||
                            (std::abs(q_z) < 1e-10)};
                        if (negligible)
                            continue;

                        // sign(p_wf - p_sf) must match sign(q_z) by construction;
                        // sign(p_sf - p_ext) must also match — this is the non-trivial check.
                        const bool monotone{
                            ((q_z > 0.0) && (p_wf > p_sf) && (p_sf > p_ext)) ||
                            ((q_z < 0.0) && (p_wf < p_sf) && (p_sf < p_ext))};

#ifndef NDEBUG
                        assert(p_ref > 1e5 &&
                               "p_ref <= 1 bar: prescribed rate not physically achievable");
                        assert(monotone &&
                               "pressure non-monotone: p_ext -> p_sf -> p_wf violates flow direction");
#else
                        if (p_ref < 1e5)
                        {
                            std::cerr << "WARNING WellSurfaceRateControl: p_ref=" << p_ref
                                      << " Pa <= 1 bar. Prescribed rate not physically achievable."
                                      << " Clamping p_ref to 1 bar.\n";
                            p_ref_map_(0) = 1e5;
                        }
                        if (!monotone)
                        {
                            std::cerr << "WARNING WellSurfaceRateControl layer[" << z_id << "]:"
                                      << " pressure non-monotone."
                                      << " p_ext=" << p_ext << " p_sf=" << p_sf
                                      << " p_wf=" << p_wf << " q_z=" << q_z << " kg/s\n";
                        }
#endif
                    }
                }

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
            };
        } // SurfaceRateControl
    } // GasWells
} // GPN
