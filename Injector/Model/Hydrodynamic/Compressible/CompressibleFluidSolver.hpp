/**
 * @file CompressibleFluidSolver.hpp
 * @brief Обёртка над солвером давления для сжимаемого флюида.
 * @details Инкапсулирует разделяемый указатель на конкретный солвер
 *          (полностью неявный или солвер с контролем дебита на забое),
 *          предоставляя единый интерфейс для продвижения по времени
 *          и доступа к результатам.
 */
#pragma once

#include <Injector/Grids/Defines.h>

namespace GPN
{
    namespace Hydrodynamic
    {
        /**
         * @brief Обёртка над солвером давления для сжимаемого флюида.
         * @details Хранит разделяемый указатель на солвер типа @p Solver_t
         *          и делегирует ему вызовы advance, get_state, а также
         *          доступ к матрице и правой части системы уравнений.
         * @tparam Solver_t Тип внутреннего солвера (например,
         *         EqSolver::FullImplicit::Solver или
         *         EqSolver::FullImplicit::WellRateControlSolver).
         */
        template <typename Solver_t>
        struct CompressibleFluidSolver
        {
            /**
             * @brief Конструктор обёртки.
             * @param solver Разделяемый указатель на объект солвера.
             */
            CompressibleFluidSolver(
                const ptr<Solver_t> solver)
                : solver{solver}
            {
            }

            /**
             * @brief Выполняет один шаг интегрирования уравнения давления.
             * @param time_step Шаг по времени.
             */
            void advance(
                const RealType time_step)
            {
                solver->advance(time_step);
            }

            /**
             * @brief Возвращает текущее состояние солвера (поле давления).
             * @return Константная ссылка на объект состояния, содержащий
             *         текущее поле давления в области коллектора.
             */
            const auto& get_state() const
            {
                return solver->get_state();
            }

            /**
             * @brief Возвращает матрицу СЛАУ, собранную на последнем шаге.
             * @return Константная ссылка на матрицу системы уравнений (A).
             */
            const auto& get_problem_matrix() const
            {
                return solver->A;
            }
            /**
             * @brief Возвращает правую часть СЛАУ, собранную на последнем шаге.
             * @return Константная ссылка на вектор правой части (rhs).
             */
            const auto& get_problem_rhs() const
            {
                return solver->rhs;
            }

            /** @brief Разделяемый указатель на внутренний солвер давления. */
            const ptr<Solver_t> solver;
        };
    } // Hydrodynamic
} // GPN