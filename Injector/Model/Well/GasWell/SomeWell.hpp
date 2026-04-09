#pragma once

#include <vector>
#include <numeric>
#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>

#include <Injector/Solver/State1D.hpp>

namespace GPN
{
    namespace GasWells
    {
        template <
            typename Fluid_t,
            typename History_t,
            typename Grid2D_t,
            typename CrossFlow_t>
        struct SomeWell : public CrossFlow_t
        {
            using Base = CrossFlow_t;
            
            using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

            struct Solution1D
            {
                Solution1D(const auto history)
                {
                    times.reserve(history->size());

                    rfp.reserve(history->size());
                    wfp.reserve(history->size());
                    verticle_cement_flow.reserve(history->size());
                    verticle_well_flow.reserve(history->size());
                    well_pressure.reserve(history->size());
                }

                std::vector<RealType> times;
                std::vector<EqSolver::State::State1D>
                    rfp, wfp,
                    verticle_cement_flow,
                    verticle_well_flow,
                    well_pressure;
            };
            struct SolutionPoint
            {
                SolutionPoint(const auto history)
                    : z_ref{history->z_ref}
                {
                    times.reserve(10 * history->size());
                    bottom_pressure.reserve(10 * history->size());
                    bottom_rate.reserve(10 * history->size());
                }
                std::vector<RealType> times, bottom_pressure, bottom_rate;
                const RealType z_ref;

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

            Solution1D solution1D;
            SolutionPoint solutionPoint;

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
                      fluid{fluid}
            {
                static_assert(Grid2D_t::l_margin == 3ll);

                assert(std::all_of(PI.cbegin(), PI.cend(), [](const RealType v)
                                   { return v >= 0.0; }));
                assert(std::any_of(PI.cbegin(), PI.cend(), [](const RealType v)
                                   { return v > 0.0; }));
            }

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

            const RealType z_ref() const
            {
                return history->z_ref;
            }

#pragma region WELL-PARAMS-OF-INTEREST
            const auto RFP() const
            {
                return flow_axes2_value.col(3ll);
            }
            const auto WFP() const
            {
                return flow_axes2_value.col(1ll);
            }
            const auto verticle_cement_flow() const
            {
                return flow_axes1_value.col(2ll);
            }
            const auto verticle_well_flow() const
            {
                return flow_axes1_value.col(0ll);
            }
            const RealType bottom_pressure, bottom_rate;
            const StepPropertyContainer well_pressure;
#pragma endregion

            FaceValuesContainer flow_axes1_value, flow_axes2_value;
            const cptr<Grid2D_t> grid2D_rocks;
            const StepPropertyContainer PI;
            const cptr<History_t> history;
            const Logs::IsPermeable &is_permeable;
            const Logs::Porosity &porosity;
            const Logs::ExternalPressure &ext_pressure;

            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs;

            const GridNodeValues2D &overall_temperature;
            const cMapGridNodeValues2D collector_temperature;
            const GridNodeValues2D &overall_pressure;
            const cMapGridNodeValues2D collector_pressure;
            const Fluid_t &fluid;

            const auto get_sandface_temperature() const
            {
                const auto margin{grid2D_rocks->l_margin};
                return
                    ((overall_temperature.col(margin) + overall_temperature.col(margin - 1ll))/2.0).eval();
            }

        protected:
            /// @brief Sets constant part of productivity index, i.e., 2*pi*k*h/log(r_collector/r_sandface)
            /// @param core_logs
            /// @param grid2D_rocks
            /// @return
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