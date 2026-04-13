#pragma once

#include <cassert>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace Hydrodynamic
    {
        template <
            template<typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t, 
            typename Well_t, typename History_t>
        struct SomeFluidField
        {
            using Grid2D_t = typename Grid2D_Rocks_t::OriginalGrid;
            using Axes1 = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;

            SomeFluidField(
                const RealType start_time,
                const CollectorDataFactory_t<Fluid_t, Grid2D_Rocks_t> &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : fluid{collector_data_factory.fluid()},
                  // initialize reference
                  P{overall_pressure},
                  // copy value
                  P_prev{overall_pressure},
                  // initialize const reference
                  overall_temperature{overall_temperature},
                  collector_temperature{grid2D_rocks->map(overall_temperature)},
                  collector_pressure{grid2D_rocks->map(overall_pressure)},
                  permeability{collector_data_factory.permeability_log()},
                  porosity{collector_data_factory.porosity_log()},
                  is_permeable{collector_data_factory.is_permeable_log()},
                  well{well},
                  grid2D_rocks{grid2D_rocks},
                  grid2D{grid2D_rocks->grid2D},
                  history{history},
                  current_time{start_time},
                  collector_data_factory{collector_data_factory}
            {
            }

            const GridNodeValues2D &current_pressure() const
            {
                return P;
            }
            const GridNodeValues2D &current_temperature() const
            {
                return overall_temperature;
            }
            const GridNodeValues2D &previous_pressure() const
            {
                return P_prev;
            }
            const GridNodeValues2D previous_collector_pressure() const
            {
                return grid2D_rocks->map(P_prev);
            }
            const cMapGridNodeValues2D current_collector_pressure() const
            {
                return grid2D_rocks->map(P);
            }
            const GridNodeValues2D delta_pressure() const
            {
                assert(P.cols() == P_prev.cols());
                assert(P.rows() == P_prev.rows());
                return P - P_prev;
            }
            
        public:
            const CollectorDataFactory_t<Fluid_t, Grid2D_Rocks_t> &collector_data_factory;
            const Fluid_t &fluid;
            const Well_t &well;
            const cptr<Grid2D_Rocks_t> grid2D_rocks;
            const cptr<Grid2D_t> grid2D;
            const cptr<History_t> history;
            const Logs::Permeability &permeability;
            const Logs::IsPermeable &is_permeable;
            const Logs::Porosity &porosity;
            
        protected:
            const GridNodeValues2D &overall_temperature;
            const cMapGridNodeValues2D collector_temperature, collector_pressure;
            GridNodeValues2D &P;
            GridNodeValues2D P_prev;
            RealType current_time;

            template<typename HistoryRecord_t>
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