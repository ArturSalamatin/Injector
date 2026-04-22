/**
 * @file State1D.hpp
 * @brief Одномерное состояние поля неизвестных для численных решателей.
 * @details Содержит структуру State1D — обёртку над одномерным массивом Eigen
 *          с фабричными методами инициализации нулями, константой или функтором.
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
             * @brief Одномерное состояние поля неизвестных (температура, давление и т.п.).
             * @details Хранит одномерный массив Eigen значений типа RealType.
             *          Предоставляет фабричные статические методы для удобной инициализации.
             */
            struct State1D
            {
                /** @brief Тип контейнера одномерного поля (одномерный массив Eigen). */
                using State_Container =
                    Eigen::ArrayX<RealType>;

                /**
                 * @brief Конструктор из существующего контейнера состояния.
                 * @param cur_state Одномерный массив значений поля.
                 */
                State1D(
                    const State_Container &cur_state)
                    : cur_state{cur_state}
                {
                }

                /**
                 * @brief Создаёт состояние, заполненное нулями, по заданной одномерной сетке.
                 * @tparam StructuredGrid1D_t Тип структурированной 1D сетки с методом mesh_size().
                 * @param grid_z Одномерная расчётная сетка.
                 * @return State_Container, заполненный нулями.
                 */
                template <typename StructuredGrid1D_t>
                static auto FillWithZeros(
                    const StructuredGrid1D_t &grid_z)
                {
                    return FillWithConst(grid_z, (RealType)0.0);
                }

                /**
                 * @brief Создаёт состояние, заполненное константным значением, по заданной одномерной сетке.
                 * @tparam StructuredGrid1D_t Тип структурированной 1D сетки с методом mesh_size().
                 * @param grid_z Одномерная расчётная сетка.
                 * @param val Значение, которым заполняется массив.
                 * @return State_Container, заполненный значением val.
                 */
                template <typename StructuredGrid1D_t>
                static auto FillWithConst(
                    const StructuredGrid1D_t &grid_z,
                    RealType val)
                {
                    State_Container cur_state{
                        grid_z.mesh_size()};
                    cur_state.fill(val);

                    return cur_state;
                }

                /**
                 * @brief Создаёт состояние, инициализированное по функтору начального условия.
                 * @tparam StructuredGrid1D_t Тип структурированной 1D сетки с методом first_coord().mesh_size().
                 * @param grid2D Одномерная (или 2D используемая как 1D) расчётная сетка.
                 * @param f Функтор начального условия, принимающий индекс узла и момент времени.
                 * @param initial_moment Начальный момент времени (по умолчанию 0.0).
                 * @return State1D, инициализированный значениями функтора f.
                 */
                template <
                    typename StructuredGrid1D_t>
                static auto FillWithFunctor(
                    const StructuredGrid1D_t &grid2D,
                    const InitialConditions::ICFunctorBase1D &f,
                    RealType initial_moment = 0.0)
                {
                    State_Container cur_state{
                        grid2D.first_coord().mesh_size()};

                        for (std::ptrdiff_t i{0ll}; i < cur_state.innerSize(); ++i)
                        {
                            cur_state(i) = f(
                                i, //grid2D.first_coord.coordinate(i),
                                initial_moment);
                        }

                        for (std::ptrdiff_t i = 0; i < cur_state.innerSize(); ++i)
                        {
                            assert(!std::isinf(cur_state(i)));
                            assert(!std::isnan(cur_state(i)));
                        }

                    return State1D{cur_state};
                }

                /** @brief Конструктор копирования (не генерирует исключений). */
                State1D(const State1D &) noexcept = default;
                /** @brief Конструктор перемещения (не генерирует исключений). */
                State1D(State1D &&) noexcept = default;
                /** @brief Конструктор по умолчанию запрещён: состояние обязано быть инициализировано. */
                State1D() = delete;

                /**
                 * @brief Возвращает значение поля в узле i (только для чтения).
                 * @param i Индекс узла.
                 * @return Значение поля типа RealType.
                 */
                RealType operator()(auto i) const
                {
                    return cur_state(i);
                }

                /**
                 * @brief Возвращает ссылку на значение поля в узле i (для записи).
                 * @param i Индекс узла.
                 * @return Ссылка на значение поля типа RealType.
                 */
                RealType &operator()(auto i)
                {
                    return cur_state(i);
                }

                /**
                 * @brief Возвращает число строк (узлов) одномерного поля.
                 * @return Размер массива cur_state.
                 */
                auto rows() const
                {
                    return cur_state.rows();
                }
                /**
                 * @brief Возвращает число столбцов одномерного поля (всегда 1).
                 * @return Константа 1.
                 */
                constexpr auto cols() const
                {
                    return 1ll;
                }

                /** @brief Неявное преобразование к константной ссылке на внутренний контейнер. */
                operator const State_Container &() const { return cur_state; }

            public:
                /** @brief Внутренний одномерный массив значений поля. */
                State_Container cur_state;
            };
        } // Coefficients
    } // EqSolver
} // GPN
