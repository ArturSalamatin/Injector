#pragma once

#include <numbers>
#include <memory>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>

#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleFluidSolverFactory.hpp>

#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/FullImplicit/Solver.hpp>

namespace GPN
{
    namespace Hydrodynamic
    {
        template <
            template <typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct CompressibleFluidField
            : public Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t, 
                  Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
        {
            using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
            using Base = Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>;
            using Base::ext_pressure;
            using Base::grid2D;
            using Base::P;
            using Base::P_prev;
            using Base::well;
            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                typename Well_t:: template solver_type<
                    Grid2D_Rocks_t,
                    Properties::MediumCompressibility<Grid2D_Rocks_t>,
                    EqSolver::EmptyConvectionField,
                    hydro_bc_type>;

            CompressibleFluidField(
                const RealType start_time,
                const auto /*CollectorDataFactory<Fluid_t, Grid2D_Rocks_t>*/ &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : Base{
                      start_time,
                      collector_data_factory,
                      well, history, grid2D_rocks,
                      overall_temperature, overall_pressure},
                  face_mobility{collector_data_factory.mobility_field_face()
                //    LiquidFaceProperties::Rocks::RocksFaceProps{collector_data_factory, grid2D_rocks}.mobility
                },
                  first_size{grid2D_rocks->grid2D->first_coord().mesh_size()},
                  second_size{grid2D_rocks->grid2D->second_coord().mesh_size()}
            {
                solver = std::make_unique<CompressibleFluidSolver<Solver_t>>(
                        CompressibleFluidSolverFactory::create_solver_ptr(well, *this)
                );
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
                Functor2_t &&sandface_pressure)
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

            // const auto &get_mobility() const
            // {
            //     return solver->mobility;
            // }
            const auto &get_rock_pressure() const
            {
                return get_solver()->get_state().cur_state;
            }

            const auto get_solver() const
            {
                return solver.get();
            }

            const FaceProperties::Mobility<Grid2D_Rocks_t> face_mobility;

        private:
            std::unique_ptr<CompressibleFluidSolver<Solver_t>> solver;
            const ptrdiff_t first_size, second_size;
        };
    } // Hydrodynamic
} // GPN