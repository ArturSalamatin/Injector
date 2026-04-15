#pragma once

#include <numbers>
#include <memory>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>

#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleFluidSolverFactory.hpp>
#include <Injector/Model/Heat/HeatSolver.hpp>
#include <Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/EquationView.hpp>
#include <Injector/Solver/FullImplicit/Solver.hpp>

namespace GPN
{
    namespace Heat
    {
        template <
            typename CollectorHeatDataFactory_t,
            typename FlowFactory_t,
            typename Grid2D_t, typename Fluid_t, typename History_t>
        struct TemperatureField
        {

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

            using JT_t = std::conditional_t<
                std::is_same_v<Fluid_t, PhasePointProperties::PointGas>,
                GPN::EqSolver::EmptyJT,
                CompressibleGasTempSolverFactory::JT<FlowFactory_t>>;

            using Solver_t = GPN::EqSolver::Heat::FullImplicit::FullImplicitSolver<
                Grid2D_t,
                CompressibleGasTempSolverFactory::Capacity<CollectorHeatDataFactory_t>,
                CompressibleGasTempSolverFactory::Laplace<CollectorHeatDataFactory_t>,
                CompressibleGasTempSolverFactory::Convection<FlowFactory_t>,
                HeatBC<FlowFactory_t>,
                JT_t>;

            TemperatureField(
                const RealType start_time,
                const CollectorHeatDataFactory_t &
                    collector_heat_data_factory,
                const cptr<FlowFactory_t> mass_flux_factory,
                const Heat::HeatBC<FlowFactory_t> &bc,
                const cptr<History_t> history,
                const cptr<Grid2D_t> grid2D,
                GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure)
                : fluid{collector_heat_data_factory.fluid()},
                  collector_heat_data_factory{collector_heat_data_factory},
                  mass_flux_factory{mass_flux_factory},
                  bc{bc},
                  current_time{start_time},
                  grid2D{grid2D},
                  // initialize reference
                  T{overall_temperature},
                  // copy value
                  T_prev{overall_temperature},
                  // initialize const reference
                  overall_pressure{overall_pressure},
                  first_size{grid2D->first_coord().mesh_size()},
                  second_size{grid2D->second_coord().mesh_size()},
                  solution{history}
            {
                save_state();
            }

            Solution solution;
            void save_state()
            {
                /*Properties::Pressure<Grid2D_t>*/
                solution.times.push_back(current_time);
                solution.states.emplace_back(get_temperature());
            }

            template <
                typename HistoryRecord_t>
            void set_temperature_field(
                const RealType time_step,
                const HistoryRecord_t &history_record)
            {
                solver =
                    CompressibleGasTempSolverFactory::create_solver_ptr(
                        fluid, *this, mass_flux_factory,
                        collector_heat_data_factory, bc,
                        current_time, grid2D);
                solver->advance(time_step);
                // update the temperature field first, then save as T_prev
                // so that previous_temperature() returns T_n (= the initial guess
                // for the just-completed step) and matches Base::guess
                T = get_solver()->get_state().cur_state;
                T_prev = T;

                set_time(time_step, history_record);
            }

            const auto &get_temperature() const
            {
                return T;
            }

            const GridNodeValues2D &current_temperature() const
            {
                return T;
            }
            const GridNodeValues2D &previous_temperature() const
            {
                return T_prev;
            }

            const auto &get_pressure() const
            {
                return overall_pressure;
            }

            const auto get_solver() const
            {
                return solver.get();
            }

        private:
            std::unique_ptr<Solver_t> solver;
            const ptrdiff_t first_size, second_size;

        protected:
            const Fluid_t &fluid;
            const CollectorHeatDataFactory_t &
                collector_heat_data_factory;
            const cptr<FlowFactory_t> mass_flux_factory;
            const Heat::HeatBC<FlowFactory_t> &bc;
            const GridNodeValues2D &overall_pressure;
            GridNodeValues2D &T;
            GridNodeValues2D T_prev;
            RealType current_time;
            const cptr<Grid2D_t> grid2D;

            template <typename HistoryRecord_t>
            void set_time(
                const RealType time_step,
                const HistoryRecord_t &history_record)
            {
                assert(time_step <= history_record.time_step);
                current_time += time_step;
            }
        };
    } // Hydrodynamic
} // GPN