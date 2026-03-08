#pragma once

#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>

namespace GPN
{
    namespace GasHydrodynamic
    {
        template <typename Solver_t>
        using CompressibleGasSolver = Hydrodynamic::CompressibleFluidSolver<Solver_t>;
    } // GasHydrodynamic
} // GPN