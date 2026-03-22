#pragma once

#include <numbers>
#include <memory>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>

#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleGasSolverFactory.hpp>

#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/InitialCondition.hpp>
#include <Injector/Solver/FullImplicit/Solver.hpp>

namespace GPN
{
    namespace GasHydrodynamic
    {
    //    using Temperature_t = EqSolver::State::State2D;

        template <typename Well_t>
        const static auto make_initial_pressure_state(const Well_t &well)
        {
            return EqSolver::Problem::ICFactory(
                well.history->start_time,
                well.grid2D_rocks,
                well.rock_field_props.base_hydrodynamics.ext_pressure);
        }

        template <
            typename Grid2D_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct CompressibleGasField
            : public Hydrodynamic::SomeFluidField<typename Grid2D_t::OriginalGrid, Fluid_t, Well_t, History_t>
        {
            using OriginalGrid = typename Grid2D_t::OriginalGrid;
            using Base = Hydrodynamic::SomeFluidField<OriginalGrid, Fluid_t, Well_t, History_t>;
            using Base::ext_pressure;
            using Base::grid2D;
            using Base::P;
            using Base::P_prev;
            using Base::well;
            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                typename Well_t::template solver_type<
                    Grid2D_t,
                    CompressibleGasSolverFactory::Capacity<Fluid_t>,
                    CompressibleGasSolverFactory::Laplace<Fluid_t>,
                    hydro_bc_type>;

            CompressibleGasField(
                const RealType start_time,
                const Fluid_t &fluid,
                const auto /*GasProperties::Rocks::RocksProps<Grid2D_t>*/ &
                    rock_field_props,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_t> grid2D_rocks)
                : Base{
                      start_time, fluid,
                      rock_field_props.base_hydrodynamics.permeability,
                      rock_field_props.base_hydrodynamics.porosity,
                      rock_field_props.base_hydrodynamics.ext_pressure,
                      well, history, grid2D_rocks->grid2D},
                  face_permeability{GasFaceProperties::Rocks::RocksFaceProps{rock_field_props, grid2D_rocks}.permeability}, 
                  first_size{grid2D_rocks->grid2D->first_coord().mesh_size()}, 
                  second_size{grid2D_rocks->grid2D->second_coord().mesh_size()}, 
                  grid2D_rocks{grid2D_rocks},
                  current_rock_pressure{grid2D_rocks->map(Base::P->values())}
            {
            }

            /// @brief Unfortunately, temperature is updated at the beginning of every
            /// temporal integration step. So, every property of colelctor must be
            /// recalculated, and the solver is expected to be reinitialized.
            /// @param temperature temperature at the beginning of the temporal integration step
            void set_temperature_field(const RealType cur_time, const auto &temperature)
            {
                solver = std::make_unique<CompressibleGasSolver<Solver_t>>(
                    CompressibleGasSolverFactory::create_solver_ptr(
                        well, *this,
                        temperature,
                        get_rock_pressure(),
                        cur_time));
                    
                // solver =
                //     std::make_unique<CompressibleFluidSolver<Solver_t>>(set_solver(
                //         start_time, history,
                //         rock_field_props,
                //         mobility,
                //         grid2D_rocks));
            }

            template <
                typename HistoryRecord_t,
                typename Functor2_t>
            void set_pressure_field(
                const RealType time_step,
                const HistoryRecord_t &history_record,
                const Functor2_t &&sandface_pressure)
            {
                solver->advance(time_step);
                // copy by value, rather then by reference
                P_prev->values() = P->values();
                
                // set pressure in reservoir as a solution of respective problem
                P->values().rightCols(second_size - Grid2D_t::l_margin) = 
                    get_solver()->get_state().cur_state;
                // get pressure at the sandface
                P->values().leftCols(Grid2D_t::l_margin).colwise() =
                    sandface_pressure(history_record, get_rock_pressure());

                Base::set_time(time_step, history_record);
            }

            const auto &get_rock_pressure() const
            {
                return current_rock_pressure;
            }

            const auto get_solver() const
            {
                return solver.get();
            }

            const FaceProperties::Permeability<Grid2D_t> face_permeability;

        private:
            std::unique_ptr<
                GasHydrodynamic::CompressibleGasSolver<Solver_t>>
                solver;
            const ptrdiff_t first_size, second_size;
            const cptr<Grid2D_t> grid2D_rocks;

            const cMapGridNodeValues2D current_rock_pressure;
        };
    } // Hydrodynamic
} // GPN