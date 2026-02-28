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
            using BaseHydrodynamics = 
                Hydrodynamics::BaseHydrodynamics<Grid1D_t>; 
        
            template<typename Grid1D_t>
            using Hydrodynamics = 
                Hydrodynamics::Hydrodynamics<Grid1D_t,
                    GasHydrodynamics::BaseHydrodynamics<Grid1D_t>>;   
        } // GasHydrodynamics
    } // Logs

    namespace GasProperties
    {
        namespace Rocks
        {
            template<typename Grid2D_t>
            using RocksProps = Properties::Rocks::BaseRocksProps<Grid2D_t,
                Logs::GasHydrodynamics::BaseHydrodynamics<
                    std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
        } // Rocks
    } // Properties
} // GPN