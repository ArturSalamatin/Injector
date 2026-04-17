/**
 * @file SplitX.hpp
 * @brief Сборка 1D лапласовых матриц вдоль второй координаты (расщепление по X).
 * @details Содержит SplitX — класс, заполняющий набор трёхдиагональных разреженных матриц
 *          для 1D задач вдоль второй координаты (радиус), по одной матрице на каждую строку
 *          первой координаты (глубина). Используется в методе расщепления по направлениям.
 */

#pragma once

#include <vector>
#include <memory>
#include <cassert>

#include <omp.h>

#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/SparseCore>

#include <Injector/Grids/Defines.h>
#include <Injector/Solver/State2D.hpp>

#include <Injector/Solver/SplittingMethod/BaseSplit.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace SplittingMethod
        {
            /**
             * @brief Расщепление по первой координате: 1D задачи решаются вдоль второй координаты.
             * @details Для каждой строки m_id (фиксированная первая координата) строится
             *          трёхдиагональная матрица лапласова оператора вдоль второй координаты.
             *          Значения коэффициента на гранях контрольных объёмов берутся из face_vals_axes2.
             */
            struct SplitX
                : public BaseSplit
            {
                /**
                 * @brief Конструктор: инициализирует базовый класс и заполняет лапласовы матрицы.
                 * @tparam Grid_t Тип двумерной расчётной сетки.
                 * @tparam LaplaceFactor_t Тип лапласова коэффициента с полем face_vals_axes2.
                 * @param laplace_factor Лапласов коэффициент с значениями на гранях вдоль второй координаты.
                 * @param grid Указатель на двумерную расчётную сетку.
                 */
                template <typename Grid_t, typename LaplaceFactor_t>
                SplitX(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid_t> &grid)
                    : BaseSplit{
                          laplace_factor.face_vals_axes2,
                          grid->first_coord().mesh_size(),  // nmbr of matricies
                          grid->second_coord().mesh_size()} // nmbr of unknowns
                {
                    assert(BaseSplit::laplace_factor.rows() == grid->first_coord().mesh_size());
                    assert(BaseSplit::laplace_factor.cols() == grid->second_coord().dual_size() - 2ll);
                    FillLaplaceTerm(*grid);
                }

            protected:
                /**
                 * @brief Заполняет трёхдиагональные лапласовы матрицы для всех строк (параллельно OpenMP).
                 * @details Для каждой строки m_id вычисляет коэффициенты матрицы лапласова оператора
                 *          вдоль второй координаты с учётом площадей граней контрольных объёмов.
                 * @tparam Grid_t Тип двумерной расчётной сетки.
                 * @param grid Двумерная расчётная сетка.
                 */
                template <typename Grid_t>
                void FillLaplaceTerm(const Grid_t &grid)
                {
                    const auto &y_face_factor = laplace_factor;
                    assert(y_face_factor.rows() == static_cast<std::ptrdiff_t>(size()));
                    const auto &y_face_area = grid.face_area_axes2;
                    assert(y_face_factor.rows() == y_face_area.size());

#pragma omp parallel for
                    // m_id --- matrix id or stripe id. Problem is solved along every stripe
                    // m_id == fixed row in 2D grid ArrayXX representation
                    for (std::ptrdiff_t m_id = 0;
                         m_id < static_cast<std::ptrdiff_t>(size());
                         ++m_id)
                    {
                        // 3-diag matrix, rows() x rows() size
                        auto &matrix = LaplaceTerm(m_id);
                        std::vector<Eigen::Triplet<RealType, ptrdiff_t>> tripletList;
                        tripletList.reserve(matrix.rows() * 3ull - 2ull);

                        tripletList.emplace_back(
                            0, 0,
                            y_face_factor(m_id, 0) * y_face_area(m_id));
                        tripletList.emplace_back(
                            0, 1,
                            -y_face_factor(m_id, 0) * y_face_area(m_id));
                        for (ptrdiff_t row = 1; row < ptrdiff_t(matrix.rows()) - 1; ++row)
                        {
                            tripletList.emplace_back(
                                row, row - 1,
                                -y_face_factor(m_id, row - 1) * y_face_area(m_id));
                            tripletList.emplace_back(
                                row, row,
                                (y_face_factor(m_id, row - 1) +
                                 y_face_factor(m_id, row)) *
                                    y_face_area(m_id));
                            tripletList.emplace_back(
                                row, row + 1,
                                -y_face_factor(m_id, row) * y_face_area(m_id));
                        }
                        auto end{std::ptrdiff_t(matrix.rows()) - 1ll};

                        tripletList.emplace_back(
                            end, end - 1ll,
                            -y_face_factor(m_id, end - 1ll) * y_face_area(m_id));
                        tripletList.emplace_back(
                            end, end,
                            y_face_factor(m_id, end - 1ll) * y_face_area(m_id));

                        matrix.setFromTriplets(tripletList.begin(), tripletList.end());

                        for(auto row{0ll}; row < matrix.rows(); ++row)
                        {
                            assert(!std::isnan(matrix.coeff(row, row)));
                            assert(!std::isinf(matrix.coeff(row, row)));
                        }


                    }
                }
            };

            /**
             * @brief Заглушка для конвективного члена вдоль второй координаты (не реализован).
             */
            struct ConvectionX
            {
                /**
                 * @brief Конструктор заглушки.
                 * @tparam Grid_t Тип двумерной расчётной сетки.
                 * @param grid Указатель на расчётную сетку (не используется).
                 */
                template<typename Grid_t>
                ConvectionX(
                    const cptr<Grid_t> &grid)
                {}

            };
        } // SplittingMethod
    } // EqSolver
} // GPN
