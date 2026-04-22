/**
 * @file InitialCondition.hpp
 * @brief Начальные условия для задачи давления в пористой среде.
 * @details Содержит структуру InitialCondition — обёртку над State2D,
 *          функтор FunctorIC и фабричную функцию ICFactory для создания
 *          начального поля давления по профилю внешнего давления.
 */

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
            /**
             * @brief Начальное условие задачи, представленное как двумерное состояние поля.
             * @details Наследует State2D и используется для явной типизации начального условия
             *          при передаче в конструкторы решателей.
             */
            struct InitialCondition : public State::State2D
            {
                using State::State2D::State2D;
                /**
                 * @brief Конструктор из существующего состояния State2D.
                 * @param state Состояние поля, используемое как начальное условие.
                 */
                InitialCondition(
                    const State::State2D &state) noexcept
                    : State::State2D{state}
                {
                }
            };

#pragma region INITIAL-CONDITION-FOR-PRESSURE
            /**
             * @brief Функтор начального условия для поля давления.
             * @details Предполагает, что начальное давление соответствует внешнему профилю давления,
             *          заданному по индексу вертикального узла (z_id).
             */
            struct FunctorIC : public GPN::InitialConditions::ICFunctorBase
            {
                /**
                 * @brief Конструктор функтора начального условия.
                 * @param ext_pressure Профиль внешнего давления (давление на внешней границе пласта).
                 */
                FunctorIC(const Logs::ExternalPressure &ext_pressure)
                    : ext_pressure{ext_pressure}
                {
                }
                /**
                 * @brief Возвращает начальное давление в узле сетки.
                 * @param z_id Индекс узла по вертикальной (первой) координате.
                 * @return Значение начального давления в данном узле.
                 */
                RealType operator()(
                    const ptrdiff_t z_id,
                    [[maybe_unused]] const ptrdiff_t,
                    [[maybe_unused]] const GPN::RealType) const override
                {
                    return ext_pressure(z_id);
                }

            protected:
                /** @brief Профиль внешнего давления, используемый для инициализации поля. */
                const Logs::ExternalPressure &ext_pressure;
            };

            /**
             * @brief Фабричная функция для создания начального состояния поля давления.
             * @tparam Grid2D_t Тип двумерной расчётной сетки.
             * @param t0 Начальный момент времени.
             * @param grid Указатель на расчётную сетку.
             * @param ext_pressure Профиль внешнего давления по вертикальной оси.
             * @return State2D, инициализированный значениями внешнего давления в каждом узле.
             */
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