/**
 * @file BaseSplit.hpp
 * @brief Базовый класс для хранения набора 1D лапласовых матриц метода расщепления.
 * @details Содержит BaseSplit — базовую структуру для SplitX и SplitY,
 *          хранящую вектор разреженных трёхдиагональных матриц (по одной на каждую
 *          полосу сетки) и ссылку на значения коэффициента на гранях контрольных объёмов.
 */

#pragma once

#include <vector>
#include <memory>

#include <Eigen/SparseCore>

#include <Injector/Grids/Defines.h>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace SplittingMethod
        {
            /** @brief Контейнер набора разреженных матриц (по одной на каждую полосу сетки). */
            using VectSpMatrix = std::vector<SpMatrix>;

            /**
             * @brief Базовый класс для хранения 1D лапласовых матриц метода расщепления по направлениям.
             * @details Выделяет память под serial_nodes разреженных матриц размера matrix_size x matrix_size
             *          и хранит ссылку на значения лапласова коэффициента на внутренних гранях контрольных объёмов.
             *          Конкретное заполнение матриц осуществляется в наследниках SplitX и SplitY.
             */
            struct BaseSplit
            {
                /**
                 * @brief Конструктор базового класса расщепления.
                 * @param laplace_factor Контейнер значений лапласова коэффициента на внутренних гранях контрольных объёмов.
                 * @param serial_nodes Число 1D матриц (число полос: строк или столбцов сетки).
                 * @param matrix_size Размер каждой 1D матрицы (число узлов в одной полосе).
                 */
                BaseSplit(
                    const FaceValuesContainer &laplace_factor,
                    std::ptrdiff_t serial_nodes,
                    std::ptrdiff_t matrix_size)
                    : laplace_factor{laplace_factor},
                      its_LaplaceTerm(
                          serial_nodes,
                          Eigen::SparseMatrix<RealType>{
                                                        matrix_size,
                                                        matrix_size})
                {
                    for (auto &m : its_LaplaceTerm)
                        m.reserve(matrix_size * 3ull - 2ull);
                }

                /**
                 * @brief Возвращает константную ссылку на 1D лапласову матрицу для полосы i.
                 * @param i Индекс полосы (строки или столбца двумерной сетки).
                 * @return Константная ссылка на разреженную матрицу.
                 */
                const SpMatrix &LaplaceTerm(auto i) const
                {
                    return its_LaplaceTerm[i];
                }
                /**
                 * @brief Возвращает константную ссылку на весь вектор 1D лапласовых матриц.
                 * @return Константная ссылка на VectSpMatrix.
                 */
                const auto &LaplaceTerms() const
                {
                    return its_LaplaceTerm;
                }

                /**
                 * @brief Возвращает изменяемую ссылку на 1D лапласову матрицу для полосы i.
                 * @param i Индекс полосы (строки или столбца двумерной сетки).
                 * @return Ссылка на разреженную матрицу.
                 */
                SpMatrix &LaplaceTerm(auto i)
                {
                    return its_LaplaceTerm[i];
                }

                /**
                 * @brief Возвращает число хранимых 1D матриц (число полос сетки).
                 * @return Размер вектора its_LaplaceTerm.
                 */
                auto size() const
                {return its_LaplaceTerm.size();}

            protected:
                /** @brief Вектор 1D трёхдиагональных лапласовых матриц (по одной на каждую полосу сетки). */
                VectSpMatrix its_LaplaceTerm;
                /** @brief Значения лапласова коэффициента только на внутренних гранях контрольных объёмов. */
                const FaceValuesContainer &laplace_factor;
            };
        } // SplittingMethod
    } // EqSolver
} // GPN