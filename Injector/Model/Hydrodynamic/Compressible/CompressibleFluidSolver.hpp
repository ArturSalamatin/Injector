#pragma once

#include <Injector/Grids/Defines.h>

namespace GPN
{
    namespace Hydrodynamic
    {
        template <typename Solver_t>
        struct CompressibleFluidSolver
        {
            CompressibleFluidSolver(
                const ptr<Solver_t> solver)
                : solver{solver}
            {
            }

            void advance(
                const RealType time_step)
            {
                solver->advance(time_step);
            }

            const auto& get_state() const
            {
                return solver->get_state();
            }

            const auto& get_problem_matrix() const
            {
                return solver->A;
            }
            const auto& get_problem_rhs() const
            {
                return solver->rhs;
            }

            const ptr<Solver_t> solver;
        };
    } // Hydrodynamic
} // GPN