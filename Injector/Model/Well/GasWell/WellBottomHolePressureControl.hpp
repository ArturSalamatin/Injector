#pragma once

#include <cassert>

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
        namespace BHPControl
        {
#pragma region BOUNDARY-CONDITION
            /// @brief Functor that calculates and sets boundary conditions for bottomhole pressure control.
            /// West BC: Newton-linearized flux PI*K*(p_wf - p_collector), with d(PI*K)/dP in Jacobian.
            /// p_wf(z) is computed by AdamovPressureFactory using the current Q_mass.
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct BHPFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                using AdamovPressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                BHPFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const AdamovPressureFactory_t &well_pressure_factory,
                    const RealType &Q_mass,
                    const StepPropertyContainer &PI,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      well_pressure_factory{well_pressure_factory},
                      Q_mass{Q_mass},
                      PI{PI},
                      grid_ptr{grid_ptr},
                      pressure{collector_pressure},
                      fluid{fluid},
                      temperature{collector_temperature}
                {
                    static_assert(Grid2D_t::l_margin == 3ll);
                }

                BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                                         const BCType bc_type) const override
                {
                    // sandface: Newton-linearized BC_II with gas mobility
                    if (r == grid_ptr->second_coord().dual_front())
                    {
                        assert(bc_type == BCType::second);

                        const auto p_wf{well_pressure_factory.create(history->pressure(), Q_mass).log_vals(z_id)};
                        const auto T_val{PointTD::T{temperature(z_id, 0ll)}};
                        const auto P_val{PointTD::P{pressure(z_id, 0ll)}};
                        const auto K_val{fluid.K(T_val, P_val)};
                        const auto dK_dP{fluid.K.D_DP(T_val, P_val)};
                        const auto dp{p_wf - pressure(z_id, 0ll)};
                        // flux = PI * K * (p_wf - p), linearized:
                        // rhs contribution:       PI * K * dp
                        // -d(flux)/dP added to Jacobian diagonal: PI * (K - dp * dK/dP)
                        return BC_descriptor::BC_II_Newton(
                            PI(z_id) * K_val * dp,
                            PI(z_id) * (K_val - dp * dK_dP));
                    }
                    // external contour: BC_I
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
                    assert((z == grid_ptr->first_coord().dual_front()) || (z == grid_ptr->first_coord().dual_back()));
                    assert(bc_type == BCType::second);
                    return BC_descriptor::BC_II(0.0);
                }

            protected:
                const ptr<const History_t> history;
                const Logs::ExternalPressure &ext_pressure;
                const AdamovPressureFactory_t &well_pressure_factory;
                const RealType &Q_mass;
                const StepPropertyContainer &PI;
                const ptr<const Grid2D_t> grid_ptr;
                const cMapGridNodeValues2D pressure;
                const Fluid_t &fluid;
                const cMapGridNodeValues2D temperature;
            };

            struct BHPControlBC : public BoundaryConditions::GeneralBC
            {
                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

                template <typename Grid2D_t>
                BHPControlBC(const cptr<Grid2D_t> &grid,
                             const ptr<const BCFunctorBase> functor)
                    : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second}
                {
                    bc_types[east_id] = BoundaryCondition::BCType::first;
                    east_bc_type = std::vector<BoundaryCondition::BCType>(
                        grid->first_coord().mesh_size(), bc_types[east_id]);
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

                void set_triplet([[maybe_unused]] auto &)
                {
                }

                void set_rhs([[maybe_unused]] auto)
                {
                }
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            struct WellBHPControl
                : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
            {
                using This = WellBHPControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
                using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;

                using functor_type = BHPFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
                using hydro_bc_type = BHPControlBC;
                using pressure_bc_type = hydro_bc_type;
                using grid_type = Grid2D_t;

                template <
                    typename Grid2D_t_,
                    typename Capacity_t,
                    typename Laplace_t,
                    typename BC_t>
                using solver_type =
                    EqSolver::IterativeSolvers::SimpleIterationSolver<
                        Grid2D_t_, Capacity_t, Laplace_t, BC_t>;

                WellBHPControl(
                    const Logs::Rocks::CoreSampleLogs<typename Base::Grid1D_t> &core_logs,
                    const CrossFlow_t &well_base,
                    const cptr<History_t> history,
                    const Fluid_t &fluid,
                    const cptr<Grid2D_t> grid2D_rocks,
                    const GPN::GridNodeValues2D &overall_temperature,
                    const GPN::GridNodeValues2D &overall_pressure)
                    : Base{core_logs, well_base, history, grid2D_rocks,
                           overall_temperature, overall_pressure, fluid},
                      well_pressure_factory{history->z_ref,
                                            fluid, grid2D_rocks->first_coord(),
                                            overall_temperature, overall_pressure,
                                            well_base,
                                            well_base.rho_m,
                                            well_base.p_m,
                                            well_base.d,
                                            well_base.f},
                      Q_mass_{0.0}
                {
                }

                auto boundary_condition_factory(auto guess) const
                {
                    return hydro_bc_type(
                        Base::grid2D_rocks,
                        std::make_shared<const functor_type>(
                            Base::history,
                            Base::ext_pressure,
                            well_pressure_factory,
                            Q_mass_,
                            Base::PI,
                            Base::grid2D_rocks,
                            guess,
                            Base::fluid,
                            Base::collector_temperature));
                }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &,
                    const auto &,
                    const auto &) const
                {
                    return well_pressure_factory.create(Base::history->pressure(), Q_mass_).log_vals
                           * Base::is_permeable.log_vals;
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step,
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    // Update Q_mass after Newton convergence: rfp.sum() is total mass flow rate
                    Q_mass_ = Base::rfp.sum();

                    const auto well_pres_prof{
                        well_pressure_factory.create(Base::history->pressure(), Q_mass_).log_vals};
                    Base::set_flux(
                        Base::set_RFP(well_pres_prof, collector_pressure));

                    Base::set_well_flow_field(
                        t, t_step,
                        Base::get_verticle_well_flow(record),
                        Base::get_verticle_cement_flow(record),
                        Base::get_WFP(record),
                        Base::get_RFP(record),
                        Base::history->pressure(),
                        Q_mass_,
                        well_pres_prof);

                    Base::check_physical_consistency();
                }

                RealType Q_mass() const { return Q_mass_; }

                const Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    well_pressure_factory;

            private:
                mutable RealType Q_mass_;
            };
        } // BHPControl
    } // GasWells
} // GPN
