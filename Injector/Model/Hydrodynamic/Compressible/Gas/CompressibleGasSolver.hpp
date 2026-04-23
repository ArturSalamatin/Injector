/**
 * @file CompressibleGasSolver.hpp
 * @brief Псевдоним солвера давления для сжимаемого газа.
 * @details Определяет тип @ref GPN::GasHydrodynamic::CompressibleGasSolver как псевдоним
 *          @ref GPN::Hydrodynamic::CompressibleFluidSolver, параметризованный
 *          конкретным типом солвера для газа.
 */
#pragma once

#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>

namespace GPN
{
    namespace GasHydrodynamic
    {
        /**
         * @brief Псевдоним солвера давления для сжимаемого газа.
         * @details Переиспользует @ref GPN::Hydrodynamic::CompressibleFluidSolver
         *          без изменений — специфика газа реализована в операторах
         *          ёмкости и диффузии (@ref GPN::CompressibleGasSolverFactory::Capacity
         *          и @ref GPN::CompressibleGasSolverFactory::Laplace).
         * @tparam Solver_t Тип внутреннего полностью неявного солвера.
         */
        template <typename Solver_t>
        using CompressibleGasSolver = Hydrodynamic::CompressibleFluidSolver<Solver_t>;
    } // GasHydrodynamic
} // GPN
