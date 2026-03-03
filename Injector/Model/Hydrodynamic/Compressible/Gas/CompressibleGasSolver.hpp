#pragma once

// #include <Injector/Grids/Defines.h>

// #include <Injector/History/History.hpp>

// #include <Injector/Properties/Logs.hpp>

// #include <Injector/Model/Phases/PhaseProperties.hpp>

// #include <Injector/Solver/InitialCondition.hpp>
// #include <Injector/Solver/BoundaryConditions.hpp>
// #include <Injector/Solver/State2D.hpp>

#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>

namespace GPN
{
    namespace GasHydrodynamic
    {
        template <typename Solver_t>
        using CompressibleGasSolver = Hydrodynamic::CompressibleFluidSolver<Solver_t>;
        // template <typename Solver_t>
        // struct CompressibleGasSolver
        // {
        //     CompressibleGasSolver(
        //         const ptr<Solver_t> solver)
        //         : solver{solver}
        //     {
        //     }

        //     void advance(
        //         const RealType time_step)
        //     {
        //         solver->advance(time_step);
        //     }

        //     const auto& get_state() const
        //     {
        //         return solver->get_state();
        //     }

        //     const auto& get_problem_matrix() const
        //     {
        //         return solver->A;
        //     }
        //     const auto& get_problem_rhs() const
        //     {
        //         return solver->rhs;
        //     }

        //     const ptr<Solver_t> solver;
        // };
    } // GasHydrodynamic
} // GPN