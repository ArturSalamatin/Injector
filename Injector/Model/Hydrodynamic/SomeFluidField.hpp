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
                  permeability{collector_data_factory.permeability_log()},
                  porosity{collector_data_factory.porosity_log()},
                  ext_pressure{collector_data_factory.ext_pressure_log()},
                  // init ref
                  P{overall_pressure},
                  // copy value
                  P_prev{overall_pressure},
                  // init const ref
                  overall_temperature{overall_temperature},
                  thickness_log{grid2D_rocks->first_coord().control_volumes},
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
            
            const auto &face_permeability_axes2() const
            {
                return collector_data_factory.permeability_field_face_axes2();
            }

        public:
            const CollectorDataFactory_t<Fluid_t, Grid2D_Rocks_t> &collector_data_factory;
            const Fluid_t &fluid;
            const Well_t &well;
            const cptr<Grid2D_Rocks_t> grid2D_rocks;
            const cptr<Grid2D_t> grid2D;
            const ControlVolumesContainer &thickness_log;
            const Logs::Permeability &permeability;
            const Logs::Porosity &porosity;
            const Logs::ExternalPressure &ext_pressure;
            const cptr<History_t> history;
            
        protected:
            const GridNodeValues2D &overall_temperature;
            GridNodeValues2D &P;
            GridNodeValues2D P_prev;
            RealType current_time;

            // /// @brief Set the initial pressure replicating the pressure at the external boundary
            // /// @param ext_pressure Pressure log at the external boundary
            // /// @return Intial pressure field, const in r-direction
            // static auto set_initial_pressure(
            //     const auto &ext_pressure,
            //     const auto grid2D)
            // {
            //     return Properties::FieldFactory::create(ext_pressure, grid2D);
            // }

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