#pragma once

#include <vector>

#include <Injector/Solver/State2D.hpp>

namespace GPN
{
    namespace FaceProperties
    {
        template <
            typename Functor_vertical_t,
            typename Functor_horizontal_t>
        struct HeatCapacityMultiplier
        {
            HeatCapacityMultiplier(
                Functor_vertical_t &&factor_at_vert_flux,
                Functor_horizontal_t &&factor_at_hor_flux)
                : factor_at_vert_flux{std::move(factor_at_vert_flux)},
                  factor_at_hor_flux{std::move(factor_at_hor_flux)}
            {
            }
            Functor_vertical_t factor_at_vert_flux;
            Functor_horizontal_t factor_at_hor_flux;
        };

        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct SomeRatesFactory
        {
            using OriginalGrid = typename Grid2D_t::OriginalGrid;

            struct Solution
            {
                Solution(const auto history)
                {
                    times.reserve(history->size());
                    states.reserve(history->size());
                }

                std::vector<RealType> times;
                std::vector<EqSolver::State::State2D> states;
            };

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

            /// @brief set the flow field at the next time moment
            /// @param t current time moment
            /// @param t_step step to the next time moment
            /// @tparam hydrodynamic_rates is used to calculated rates at the cell surface normal to r-axis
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

            const GridNodeValues2D &get_pressure_field() const
            {
                return pressure_field->current_pressure();
            }

            const auto get_spatial_JT_contribution() const
            {
                return Properties::JT_FieldFactory::create_spatial(*this).values();
            }

            const auto get_temporal_JT_contribution() const
            {
                return Properties::JT_FieldFactory::create_temporal(*this).values();
            }

            const auto &get_heat_flow_in_axes1() const
            {
                assert(heat_flow_field != nullptr);
                return heat_flow_field->axes1_as_face_normal;
            }
            const auto &get_heat_flow_in_axes2() const
            {
                assert(heat_flow_field != nullptr);
                return heat_flow_field->axes2_as_face_normal;
            }

            const auto &get_heat_flow_in_axes1_pos() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes1_as_face_normal_pos};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }
            const auto &get_heat_flow_in_axes2_pos() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes2_as_face_normal_pos};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }
            const auto &get_heat_flow_in_axes1_neg() const
            {
                assert(heat_flow_field != nullptr);
                const auto &values{heat_flow_field->axes1_as_face_normal_neg};
                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));
                return values;
            }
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
            const ptr<History_t> history;
            const Fluid_t &fluid;
            const ptr<Hydrodynamics_t> pressure_field;
            const ptr<Well_t> well;
            const cptr<Grid2D_t> grid2D_rocks;
            const cptr<OriginalGrid> grid2D;

            Solution solution;
            Solution rates;

            cptr<FaceProperties::ReservoirFlowField> hydrodynamic_flow_field;
            cptr<FaceProperties::HeatFlowField> heat_flow_field;

        protected:
            const ptrdiff_t first_size, second_size;

            const auto get_history_record() const
            {
                return history->get_current_record();
            }
        };
    } // Hydrodynamic
} // GPN