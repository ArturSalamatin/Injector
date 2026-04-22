/**
 * @file State2D.hpp
 * @brief Двумерное состояние поля неизвестных для численных решателей.
 * @details Содержит структуру State2D — обёртку над двумерным массивом Eigen (GridNodeValues2D)
 *          с фабричными методами инициализации нулями, константой или функтором начального условия.
 */

#pragma once

#include <cmath>
#include <Eigen/Core>

#include <Injector/Grids/Defines.h>

namespace GPN
{
    namespace EqSolver
    {
        namespace State
        {
            /**
             * @brief Двумерное состояние поля неизвестных (температура, давление и т.п.).
             * @details Хранит двумерный массив Eigen (nz x nr) значений типа RealType.
             *          Предоставляет фабричные статические методы для удобной инициализации
             *          и операторы доступа к элементам по индексам (i, j).
             */
            struct State2D
            {
                /** @brief Тип контейнера двумерного поля (матрица Eigen ArrayXX). */
                using State_Container =
                    Eigen::ArrayXX<RealType>;

                /**
                 * @brief Конструктор из существующего двумерного контейнера состояния.
                 * @param cur_state Двумерный массив значений поля.
                 */
                State2D(
                    const State_Container &cur_state)
                    : cur_state{cur_state}
                {
                }

                /**
                 * @brief Создаёт состояние, заполненное нулями, по заданной двумерной сетке.
                 * @tparam StructuredGrid2D_t Тип структурированной 2D сетки.
                 * @param grid2D Двумерная расчётная сетка.
                 * @return State_Container нулевой матрицы размера nz x nr.
                 */
                template <typename StructuredGrid2D_t>
                static auto FillWithZeros(
                    const StructuredGrid2D_t &grid2D)
                {
                    return FillWithConst(grid2D, (RealType)0.0);
                }

                /**
                 * @brief Создаёт состояние, заполненное константным значением, по заданной двумерной сетке.
                 * @tparam StructuredGrid2D_t Тип структурированной 2D сетки.
                 * @param grid2D Двумерная расчётная сетка.
                 * @param val Значение, которым заполняется матрица.
                 * @return State_Container, заполненный значением val.
                 */
                template <typename StructuredGrid2D_t>
                static auto FillWithConst(
                    const StructuredGrid2D_t &grid2D,
                    RealType val)
                {
                    State_Container cur_state{
                        grid2D.first_coord().mesh_size(),
                        grid2D.second_coord().mesh_size()};
                    cur_state.fill(val);

                    return cur_state;
                }

                /**
                 * @brief Создаёт состояние, инициализированное по функтору начального условия.
                 * @tparam StructuredGrid2D_t Тип структурированной 2D сетки.
                 * @param grid2D Двумерная расчётная сетка (размер nz x nr).
                 * @param f Функтор начального условия, принимающий индексы (i, j) и момент времени.
                 * @param initial_moment Начальный момент времени (по умолчанию 0.0).
                 * @return State2D, инициализированный значениями функтора f.
                 */
                template <
                    typename StructuredGrid2D_t>
                static auto FillWithFunctor(
                    const StructuredGrid2D_t &grid2D,
                    const InitialConditions::ICFunctorBase &f, RealType initial_moment = 0.0)
                {
                    State_Container cur_state{
                        grid2D.first_coord().mesh_size(),
                        grid2D.second_coord().mesh_size()};

                    for (std::ptrdiff_t j{0ll}; j < cur_state.outerSize(); ++j)
                        for (std::ptrdiff_t i{0ll}; i < cur_state.innerSize(); ++i)
                        {
                            cur_state(i, j) = f(
                                i, //grid2D.first_coord.coordinate(i),
                                j, //grid2D.second_coord.coordinate(j),
                                initial_moment);
                        }

                    for (std::ptrdiff_t j = 0; j < cur_state.outerSize(); ++j)
                        for (std::ptrdiff_t i = 0; i < cur_state.innerSize(); ++i)
                        {
                            assert(!std::isinf(cur_state(i, j)));
                            assert(!std::isnan(cur_state(i, j)));
                        }

                    return State2D{cur_state};
                }

                /** @brief Конструктор копирования (не генерирует исключений). */
                State2D(const State2D &) noexcept = default;
                /** @brief Конструктор перемещения (не генерирует исключений). */
                State2D(State2D &&) noexcept = default;
                /** @brief Конструктор по умолчанию запрещён: состояние обязано быть инициализировано. */
                State2D() = delete;

                /**
                 * @brief Возвращает значение поля в узле (i, j) (только для чтения).
                 * @param i Индекс узла по первой (вертикальной) координате.
                 * @param j Индекс узла по второй (радиальной) координате.
                 * @return Значение поля типа RealType.
                 */
                RealType operator()(auto i, auto j) const
                {
                    return cur_state(i, j);
                }

                /**
                 * @brief Возвращает ссылку на значение поля в узле (i, j) (для записи).
                 * @param i Индекс узла по первой (вертикальной) координате.
                 * @param j Индекс узла по второй (радиальной) координате.
                 * @return Ссылка на значение поля типа RealType.
                 */
                RealType &operator()(auto i, auto j)
                {
                    return cur_state(i, j);
                }

                /**
                 * @brief Возвращает число строк двумерного поля (размер по первой координате).
                 * @return Число строк матрицы cur_state.
                 */
                auto rows() const
                {
                    return cur_state.rows();
                }
                /**
                 * @brief Возвращает число столбцов двумерного поля (размер по второй координате).
                 * @return Число столбцов матрицы cur_state.
                 */
                auto cols() const
                {
                    return cur_state.cols();
                }

                /** @brief Неявное преобразование к константной ссылке на внутренний двумерный контейнер. */
                operator const State_Container &() const { return cur_state; }

            public:
                /** @brief Внутренняя двумерная матрица значений поля (nz x nr). */
                State_Container cur_state;
            };
        } // Coefficients
    } // EqSolver
} // GPN
