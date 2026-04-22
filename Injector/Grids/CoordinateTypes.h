/**
 * @file CoordinateTypes.h
 * @brief Типы координат и связанные с ними вычисления для одномерных сеток.
 *
 * Содержит базовую структуру GeneralCoordinate и её специализации:
 * - CartesianCoordinate (декартовы координаты X, Y, Z);
 * - R_CylCoord (радиальная координата цилиндрической системы).
 *
 * Каждый тип предоставляет статические методы для вычисления шагов сетки,
 * центров контрольных объёмов, интерполяции на грани и объёмов контрольного объёма.
 */

#pragma once

#include <cmath>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateSystem.hpp>

namespace GPN
{
    namespace CoordinateTypes
    {
        /**
         * @brief Базовые вычисления, общие для любой координатной оси.
         *
         * @details Предоставляет методы для расчёта нормальных расстояний между
         * гранями контрольных объёмов (dual_steps) и шагов между центрами контрольных объёмов (mesh_steps).
         * Конкретные типы координат наследуют этот класс и дополняют его
         * специфическими для геометрии вычислениями.
         */
        struct GeneralCoordinate
        {
            /**
             * @brief Вычисляет нормальные расстояния между гранями контрольных объёмов.
             *
             * @details Для сопряженной сетки с n+1 узлами возвращает n расстояний,
             * каждое из которых равно разности соседних узлов.
             *
             * @param nodes Координаты узлов сопряженной сетки (грани контрольного объема).
             * @return Контейнер шагов сопряженной сетки (размер = nodes.size() - 1).
             */
            static auto dual_steps(const DualNodesContainer &nodes)
            {
                auto size{nodes.size() - 1ull};
                assert(size > 0);
                DualStepsContainer out(size);
                for (auto idx{size - size}; idx < size; ++idx)
                    out(idx) = nodes(idx + 1) - nodes(idx);
                return out;
            }

            /**
             * @brief Вычисляет расстояния между соседними центрами контрольных объёмов.
             *
             * @details Сначала вычисляются центры котрольных объемов через метод cell_centers конкретного
             * типа координат, затем берутся разности соседних центров.
             *
             * @param nodes   Координаты узлов сопряженной сетки (грани котрольных объемов).
             * @param coord_t Объект конкретного типа координат (должен иметь метод cell_centers).
             * @return Контейнер расстояний между центрами контрольных объемов (КО) (размер = число контрольных объёмов - 1).
             */
            static auto mesh_steps(
                const DualNodesContainer &nodes,
                const auto& coord_t)
            {
                auto mesh_nodes{coord_t.cell_centers(nodes)};

                assert(mesh_nodes.size() > 1ll);
                auto size{mesh_nodes.size() - 1ll};
                MeshStepsContainer out(size);
                for (auto id{0ll}; id < size; ++id)
                    out(id) = mesh_nodes(id + 1) - mesh_nodes(id);
                return out;
            }
        };

        /**
         * @brief Вычисления для декартовой координатной оси.
         *
         * @details Расширяет GeneralCoordinate методами, специфичными для
         * равномерного декартового пространства: центры контрольного объёма — среднее арифметическое
         * граней, объём ячейки — длина отрезка, интерполяция — гармоническое среднее
         * по расстоянию (взвешенное).
         */
        struct CartesianCoordinate : public GeneralCoordinate
        {
            /**
             * @brief Вычисляет координаты центров контрольных объёмов.
             *
             * @details Центры внутренних контрольных объёмов — среднее арифметическое граней.
             * Центры граничных контрольных объёмов смещаются вплотную к границе области (с допуском tol),
             * чтобы граничные условия применялись точно на границе.
             *
             * @param nodes Координаты узлов сопряжённой сетки (грани контрольного объёма), размер ≥ 3.
             * @return Координаты центров контрольных объёмов (размер = nodes.size() - 1).
             */
            static auto cell_centers(const DualNodesContainer &nodes)
            {
                assert(nodes.size() > 2ll);

                auto size{nodes.size() - 1ll};
                MeshNodesContainer out(size);
                // centers of boundary cells are moved to the domain boundary
                for (auto idx{0ll}; idx < size - 0ll; ++idx)
                    out(idx) = (nodes(idx + 1) + nodes(idx)) / 2.0;

                const RealType tol = 1e-12;
                out.head(1ll) = nodes.head(1ll) + tol;
                out.tail(1ll) = nodes.tail(1ll) - tol;

                return out;
            }

            /**
             * @brief Вычисляет объёмы ячеек из сопряжённой сетки.
             *
             * @details Для декартовой геометрии объём ячейки равен длине отрезка
             * между соседними узлами сопряжённой сетки.
             *
             * @param nodes Координаты узлов сопряжённой сетки (грани контрольного объёма).
             * @return Объёмы (длины) контрольных объёмов (размер = nodes.size() - 1).
             */
            static auto control_volumes(const DualNodesContainer &nodes)
            {
                auto size{nodes.size() - 1ull};
                ControlVolumesContainer out(size);
                for (auto idx{0ll}; idx < (ptrdiff_t)size; ++idx)
                    out(idx) = nodes(idx + 1) - nodes(idx);
                return out;
            }

            /**
             * @brief Интерполирует коэффициент теплопроводности (или аналогичную величину), 
             * заданный в центрах ячеек на грань контрольного объёма.
             *
             * @details Используется гармоническое среднее, взвешенное по расстояниям от
             * центров контрольных объёмов до грани. Применяется как коэффициент при операторе Лапласа.
             * Возвращает 0, если хотя бы одно из значений равно нулю.
             *
             * @param xL   Координата центра левого контрольного объёма.
             * @param xR   Координата центра правого контрольного объёма.
             * @param xMid Координата грани (должна быть строго между xL и xR).
             * @param valL Значение параметра в левом контрольном объёме.
             * @param valR Значение параметра в правом контрольном объёме.
             * @return Интерполированное значение параметра на грани.
             */
            static auto face_interpolator(
                RealType xL, RealType xR,
                RealType xMid,
                RealType valL, RealType valR)
            {
                // coordinates must be monotonous
                assert((xMid - xL) * (xR - xMid) > 0.0);
                assert(xMid != xL);
                assert(xMid != xR);
                assert(xL != xR);

                if ((valL == 0.0) || (valR == 0.0))
                    return 0.0;

                return 1.0 / ((xMid - xL) / valL + (xR - xMid) / valR);
            }

            /**
             * @brief Интерполирует постоянный коэффициент теплопроводности на грань контрольного объёма.
             *
             * @details Используется для случая, когда значение параметра одинаково
             * в обеих соседних ячейках. Возвращает val / (xR - xL).
             *
             * @param xL  Координата левой грани (или центра левого контрольного объёма).
             * @param xR  Координата правой грани (или центра правого контрольного объёма).
             * @param val Массив значений параметра.
             * @return Массив интерполированных значений на грани.
             */
            static auto const_face_interpolator(
                RealType xL,
                RealType xR,
                const Eigen::ArrayX<RealType> &val)
            {
                assert(xL != xR);
                return val / (xR - xL);
            }
        };

        /**
         * @brief Декартова координата X.
         * @see CartesianCoordinate
         */
        struct X : public CartesianCoordinate
        {
        };

        /**
         * @brief Декартова координата Y.
         * @see CartesianCoordinate
         */
        struct Y : public CartesianCoordinate
        {
        };

        /**
         * @brief Декартова координата Z.
         * @see CartesianCoordinate
         */
        struct Z : public CartesianCoordinate
        {
        };

        /**
         * @brief Радиальная координата цилиндрической системы координат.
         *
         * @details Расширяет GeneralCoordinate методами для цилиндрической геометрии:
         * - объём ячейки пропорционален разности квадратов радиусов граней;
         * - центр контрольного объёма вычисляется как взвешенное среднее (центр масс кольцевого слоя);
         * - интерполяция на грань использует логарифмические веса.
         */
        struct R_CylCoord : public GeneralCoordinate
        {
            /**
             * @brief Вычисляет объёмы ячейки для радиальной координаты.
             *
             * @details Объём кольцевой ячейки пропорционален (r2² - r1²) / 2,
             * что соответствует площади кольца, делённой на 2π.
             *
             * @param nodes Координаты узлов сопряжённой сетки (радиусы граней контрольного объёма).
             * @return Объёмы (пропорциональные площади кольца) контрольных объёмов.
             */
            static auto control_volumes(const DualNodesContainer &nodes)
            {
                auto size{nodes.size() - 1ull};
                ControlVolumesContainer out(size);

                for (auto idx{size - size}; idx < size; ++idx)
                    out(idx) = volume(nodes(idx), nodes(idx + 1));

                return out;
            }

            /**
             * @brief Вычисляет координаты центров контрольных объёмов для радиальной координаты.
             *
             * @details Центр контрольного объёма определяется как радиус, делящий кольцевой слой на равные площади
             * (логарифмически взвешенное среднее). Граничные центры смещаются к границам области.
             *
             * @param nodes Координаты узлов сопряжённой сетки (радиусы граней контрольного объёма), размер ≥ 3.
             * @return Координаты центров контрольных объёмов (размер = nodes.size() - 1).
             */
            static auto cell_centers(const DualNodesContainer &nodes)
            {
                assert(nodes.size() > 2ll);

                auto size{nodes.size() - 1ll};
                MeshNodesContainer out(size);
                // centers of boundary cells are moved to the domain boundary
                for (auto idx{0ll}; idx < size - 0ll; ++idx)
                {
                    const auto x{nodes(idx) / nodes(idx + 1ll) * nodes(idx) / nodes(idx + 1ll)};
                    const auto temp{x == 0 ? 0.0 : x * std::log(x)};
                    out(idx) = nodes(idx + 1ll) *
                               std::sqrt(std::exp(-temp / (1 - x) - 1.0));
                }

                for (auto idx{0ll}; idx < size - 0ll; ++idx)
                {
                    if (idx > 0ll)
                    {
                        const auto x{nodes(idx + 1ll) / nodes(idx)};
                        const auto result{nodes(idx) * std::exp(std::log(x) / (1 - 1 / (x * x)) - 0.5)};
                        assert(std::abs(result - out(idx)) < 1e-12 * (result + out(idx)));
                    }
                    assert(out(idx) > nodes(idx));
                    assert(out(idx) < nodes(idx + 1ll));
                }

                const RealType tol = 1e-12;
                out.head(1ll) = nodes.head(1ll) + tol;
                out.tail(1ll) = nodes.tail(1ll) - tol;

                return out;
            }

            /**
             * @brief Интерполирует коэффициент теплопроводности на грань контрольного объёма в цилиндрических координатах.
             *
             * @details Используется гармоническое среднее с логарифмическими весами,
             * что соответствует точной интерполяции для радиального уравнения диффузии.
             * Возвращает 0, если хотя бы одно из значений равно нулю.
             *
             * @param xL   Координата центра левого контрольного объёма (меньший радиус).
             * @param xR   Координата центра правого контрольного объёма (больший радиус).
             * @param xMid Координата грани (должна быть строго между xL и xR).
             * @param valL Значение параметра в левом контрольном объёме.
             * @param valR Значение параметра в правом контрольном объёме.
             * @return Интерполированное значение параметра на грани.
             */
            static auto face_interpolator(
                RealType xL, RealType xR, // cell centers
                RealType xMid,            // face
                RealType valL, RealType valR)
            {
                // coordinates must be monotonous
                assert((xMid - xL) * (xR - xMid) > 0.0);
                assert(xMid != xL);
                assert(xMid != xR);
                assert(xL != xR);

                if ((valL == 0.0) || (valR == 0.0))
                    return 0.0;

                return 1.0 / (std::log(xMid / xL) / valL +
                              std::log(xR / xMid) / valR);
            }

            /**
             * @brief Интерполирует постоянный коэффициент теплопроводности на грань контрольного объёма в цилиндрических координатах.
             *
             * @details Использует логарифмическое расстояние между радиусами граней
             * как знаменатель, что соответствует точному решению для радиальной диффузии.
             *
             * @param xL  Радиус левой грани контрольного объёма.
             * @param xR  Радиус правой грани контрольного объёма.
             * @param val Массив значений параметра.
             * @return Массив интерполированных значений на грани.
             */
            static auto const_face_interpolator(
                RealType xL,
                RealType xR,
                const Eigen::ArrayX<RealType> &val)
            {
                assert(xL != xR);
                return 1.0 / (std::log(xR / xL) / val);
            }

        protected:
            /**
             * @brief Вычисляет площадь кольцевого слоя, делённую на 2π.
             *
             * @details Используется для вычисления объёма ячейки в цилиндрических координатах:
             * V = π(r2² - r1²) → V / (2π) = (r2² - r1²) / 2.
             *
             * @param x1 Внутренний радиус кольца (должен быть меньше x2).
             * @param x2 Внешний радиус кольца.
             * @return Площадь кольца, делённая на 2π.
             */
            static RealType volume(RealType x1, RealType x2)
            {
                assert(x2 > x1);
                return (x2 * x2 - x1 * x1) / 2.0;
            }
        };
    } // CoordinateTypes
} // GPN
