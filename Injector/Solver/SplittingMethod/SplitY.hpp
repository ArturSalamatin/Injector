/**
 * @file SplitY.hpp
 * @brief Сборка 1D лапласовых матриц вдоль первой координаты (расщепление по Y).
 * @details Содержит SplitY — класс, заполняющий набор трёхдиагональных разреженных матриц
 *          для 1D задач вдоль первой координаты (глубина), по одной матрице на каждый столбец
 *          второй координаты (радиус). Используется в методе расщепления по направлениям.
 */

#pragma once

#include <vector>
#include <memory>

#include <omp.h>

#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/SparseCore>

#include <Injector/Grids/Defines.h>
// #include <Injector/Solver/State2D.hpp>

#include <Injector/Solver/SplittingMethod/BaseSplit.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace SplittingMethod
        {
            /**
             * @brief Расщепление по второй координате: 1D задачи решаются вдоль первой координаты.
             * @details Для каждого столбца m_id (фиксированная вторая координата) строится
             *          трёхдиагональная матрица лапласова оператора вдоль первой координаты.
             *          Значения коэффициента на гранях контрольных объёмов берутся из face_vals_axes1.
             */
            struct SplitY
                : public BaseSplit
            {
                /**
                 * @brief Конструктор: инициализирует базовый класс и заполняет лапласовы матрицы.
                 * @tparam Grid_t Тип двумерной расчётной сетки.
                 * @tparam LaplaceFactor_t Тип лапласова коэффициента с полем face_vals_axes1.
                 * @param laplace_factor Лапласов коэффициент с значениями на гранях вдоль первой координаты.
                 * @param grid Указатель на двумерную расчётную сетку.
                 */
                template <typename Grid_t, typename LaplaceFactor_t>
                SplitY(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid_t> &grid)
                    : BaseSplit{
                          laplace_factor.face_vals_axes1,
                          grid->second_coord().mesh_size(), // nmbr of matricies
                          grid->first_coord().mesh_size()}  // nmbr of unknowns
                {
                    assert(BaseSplit::laplace_factor.cols() == grid->second_coord().mesh_size());
                    assert(BaseSplit::laplace_factor.rows() == grid->first_coord().dual_size() - 2ll);
                    FillLaplaceTerm(*grid);
                }

            protected:
                /**
                 * @brief Заполняет трёхдиагональные лапласовы матрицы для всех столбцов (параллельно OpenMP).
                 * @details Для каждого столбца m_id вычисляет коэффициенты матрицы лапласова оператора
                 *          вдоль первой координаты с учётом площадей граней контрольных объёмов.
                 * @tparam Grid_t Тип двумерной расчётной сетки.
                 * @param grid Двумерная расчётная сетка.
                 */
                template <typename Grid_t>
                void FillLaplaceTerm(const Grid_t &grid)
                {
                    const auto &x_face_factor = laplace_factor;
                    assert(x_face_factor.cols() == static_cast<std::ptrdiff_t>(size()));
                    const auto &x_face_area = grid.face_area_axes1;
                    assert(x_face_factor.cols() == x_face_area.size());

#pragma omp parallel for
                    for (ptrdiff_t m_id = 0; m_id < ptrdiff_t(size()); ++m_id)
                    {
                        auto &matrix = LaplaceTerm(m_id);
                        std::vector<Eigen::Triplet<RealType, ptrdiff_t>> tripletList;
                        tripletList.reserve(matrix.rows() * 3ull - 2ull);

                        tripletList.emplace_back(
                            0, 0,
                            x_face_factor(0, m_id) * x_face_area(m_id));
                        tripletList.emplace_back(
                            0, 1,
                            -x_face_factor(0, m_id) * x_face_area(m_id));
                        for (std::ptrdiff_t row{1ll}; row < std::ptrdiff_t(matrix.rows()) - 1ll; ++row)
                        {
                            tripletList.emplace_back(
                                row, row - 1,
                                -x_face_factor(row - 1ll, m_id) * x_face_area(m_id));
                            tripletList.emplace_back(
                                row, row,
                                (x_face_factor(row - 1ll, m_id) +
                                 x_face_factor(row, m_id)) *
                                    x_face_area(m_id));
                            tripletList.emplace_back(
                                row, row + 1,
                                -x_face_factor(row, m_id) * x_face_area(m_id));
                        }
                        auto end{std::ptrdiff_t(matrix.rows()) - 1ll};
                        tripletList.emplace_back(
                            end, end - 1ll,
                            -x_face_factor(end - 1ll, m_id) * x_face_area(m_id));
                        tripletList.emplace_back(
                            end, end,
                            x_face_factor(end - 1ll, m_id) * x_face_area(m_id));

                        matrix.setFromTriplets(tripletList.begin(), tripletList.end());
                    }
                }
            };
        } // Splitting method
    } // EqSolver
} // GPN