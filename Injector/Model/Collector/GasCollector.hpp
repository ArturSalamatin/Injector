#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

namespace GPN
{
    namespace Logs
    {
        namespace GasHydrodynamics
        {
            template<typename Grid1D_t>
            struct BaseHydrodynamics
                : public Rocks::CoreSampleLogs<Grid1D_t>
            {
                using Base = Rocks::CoreSampleLogs<Grid1D_t>;
                using Base::is_permeable;
                BaseHydrodynamics(
                    const Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                    const auto &ext_pressure_stencils)
                    : Base{core_logs},
                      ext_pressure{ExtPressureFactory::create(
                          ext_pressure_stencils, core_logs.is_permeable_stencils, core_logs.grid)},
                      grid{core_logs.grid}
                {
                    assert(ext_pressure_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(ext_pressure.size() == grid.dual_nodes.size() - 1ll);
                    for (auto i{0ll}; i < is_permeable.size(); ++i)
                    {
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (ext_pressure(i) == 0.0)));
                    }
                }

                const ExternalPressure ext_pressure;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };
        
            template<typename Grid1D_t>
            using Hydrodynamics = 
                Hydrodynamics::Hydrodynamics<Grid1D_t,
                    GasHydrodynamics::BaseHydrodynamics<Grid1D_t>>;   
        } // GasHydrodynamics
    } // Logs

} // GPN