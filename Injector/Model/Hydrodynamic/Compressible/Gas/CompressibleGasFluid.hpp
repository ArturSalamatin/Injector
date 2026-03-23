#pragma once

#include <numbers>
#include <memory>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleGasSolverFactory.hpp>

namespace GPN
{
    namespace GasHydrodynamic
    {
        template <
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct CompressibleGasField
            : public Hydrodynamic::SomeFluidField<Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
        {
            using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
            using Base = Hydrodynamic::SomeFluidField<Grid2D_Rocks_t, Fluid_t, Well_t, History_t>;
            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                typename Well_t::template solver_type<
                    Grid2D_Rocks_t,
                    CompressibleGasSolverFactory::Capacity<Fluid_t>,
                    CompressibleGasSolverFactory::Laplace<Fluid_t>,
                    hydro_bc_type>;

            CompressibleGasField(
                const RealType start_time,
                const Fluid_t &fluid,
                const auto /*CollectorDataFactory<Fluid_t, Grid2D_Rocks_t>*/ &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : Base{
                      start_time, fluid,
                      collector_data_factory.permeability_log(),
                      collector_data_factory.porosity_log(),
                      collector_data_factory.ext_pressure_log(),
                      well, history, grid2D_rocks,
                      overall_temperature, overall_pressure},
                //  face_permeability{collector_data_factory.permeability_field_face_axes2()},
                  first_size{grid2D_rocks->grid2D->first_coord().mesh_size()}, 
                  second_size{grid2D_rocks->grid2D->second_coord().mesh_size()}, 
                  grid2D_rocks{grid2D_rocks},
                  current_rock_pressure{grid2D_rocks->map(Base::P)},
                  collector_data_factory{collector_data_factory}
            {
            }
            const CollectorDataFactory<Fluid_t, Grid2D_Rocks_t> collector_data_factory;

            /// @brief Unfortunately, temperature is updated at the beginning of every
            /// temporal integration step. So, every property of collector must be
            /// recalculated, and the solver is expected to be reinitialized.
            /// @param temperature temperature at the beginning of the temporal integration step
            void set_temperature_field(const RealType cur_time, const auto &temperature)
            {
                solver = std::make_unique<CompressibleGasSolver<Solver_t>>(
                    CompressibleGasSolverFactory::create_solver_ptr(
                        Base::well, *this,
                        temperature,
                        get_rock_pressure(),
                        cur_time));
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
                Base::P_prev = Base::P;
                
                // set pressure in reservoir as a solution of respective problem
                Base::P.rightCols(second_size - Grid2D_Rocks_t::l_margin) = 
                    get_solver()->get_state().cur_state;
                // get pressure at the sandface
                Base::P.leftCols(Grid2D_Rocks_t::l_margin).colwise() =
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

            const auto &face_permeability_axes2() const
            {
                return collector_data_factory.permeability_field_face_axes2();
            }
        private:
            std::unique_ptr<
                GasHydrodynamic::CompressibleGasSolver<Solver_t>>
                solver;
            const ptrdiff_t first_size, second_size;
            const cptr<Grid2D_Rocks_t> grid2D_rocks;

            const cMapGridNodeValues2D current_rock_pressure;
        };
    } // Hydrodynamic
} // GPN