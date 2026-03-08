#pragma once

#include <Injector/Grids/Defines.h>
#include <Injector/Solver/State2D.hpp>

#include <Injector/Properties/Logs.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace Problem
        {
            struct InitialCondition : public State::State2D
            {
                using State::State2D::State2D;
                InitialCondition(
                    const State::State2D &state) noexcept
                    : State::State2D{state}
                {
                }
            };

#pragma region INITIAL-CONDITION-FOR-PRESSURE
            /// @brief Initial pressure is assumed to be constant
            struct FunctorIC : public GPN::InitialConditions::ICFunctorBase
            {
                FunctorIC(const Logs::ExternalPressure &ext_pressure)
                    : ext_pressure{ext_pressure}
                {
                }
                RealType operator()(
                    const ptrdiff_t z_id,
                    [[maybe_unused]] const ptrdiff_t,
                    [[maybe_unused]] const GPN::RealType) const override
                {
                    return ext_pressure(z_id);
                }

            protected:
                const Logs::ExternalPressure &ext_pressure;
            };

            template <typename Grid2D_t>
            auto ICFactory(RealType t0, const cptr<Grid2D_t> grid, const auto &ext_pressure)
            {
                return EqSolver::State::State2D{
                    EqSolver::State::State2D::FillWithFunctor(
                        *grid, FunctorIC{ext_pressure}, t0)};
            }
#pragma endregion
        } // Problem
    } // EqSolver
} // GPN