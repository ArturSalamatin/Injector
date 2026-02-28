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
    namespace GasLogs
    {
        namespace Hydrodynamics
        {
            template<typename Grid1D_t>
            using BaseHydrodynamics = 
                Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>; 
        
            template<typename Grid1D_t>
            using Hydrodynamics = 
                Logs::Hydrodynamics::Hydrodynamics<Grid1D_t,
                    GasLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>>;   
        } // GasHydrodynamics
    } // Logs

    namespace GasProperties
    {
        namespace Rocks
        {
            template<typename Grid2D_t>
            using RocksProps = Properties::Rocks::BaseRocksProps<Grid2D_t,
                GasLogs::Hydrodynamics::BaseHydrodynamics<
                    std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
        } // Rocks
    } // Properties
} // GPN