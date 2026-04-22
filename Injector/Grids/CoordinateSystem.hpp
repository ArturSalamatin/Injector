/**
 * @file CoordinateSystem.hpp
 * @brief Определения двух- и трёхмерных систем координат и концепт структурированной сетки.
 *
 * Содержит:
 * - шаблонные структуры CoordinateSystem2D и CoordinateSystem3D;
 * - готовые специализации: Cartesian2DCoordinates, CylinderCoordinates, Cartesian3DCoordinates;
 * - концепт IStructuredGrid2D для проверки совместимости типа сетки.
 */

#pragma once

#include <concepts>

namespace GPN
{
    namespace CoordinateTypes
    {
        struct X;           ///< Декартова ось X. @see CoordinateTypes::X
        struct Y;           ///< Декартова ось Y. @see CoordinateTypes::Y
        struct Z;           ///< Декартова ось Z. @see CoordinateTypes::Z
        struct R_CylCoord;  ///< Радиальная ось цилиндрической системы. @see CoordinateTypes::R_CylCoord
    }

    /**
     * @brief Двумерная система координат, заданная двумя типами осей.
     *
     * @details Хранит типы осей как псевдонимы Axes1 и Axes2 и предоставляет
     * константу размерности Dim() = 2. Используется как базовый класс для
     * конкретных двумерных систем координат (декартова, цилиндрическая и т.д.).
     *
     * @tparam Axes1_t Тип первой координатной оси (X, Y, Z, R_CylCoord и т.д.).
     * @tparam Axes2_t Тип второй координатной оси (X, Y, Z, R_CylCoord и т.д.).
     */
    template <typename Axes1_t, typename Axes2_t>
    struct CoordinateSystem2D
    {
        /**
         * @brief Возвращает размерность пространства.
         * @return 2.
         */
        static constexpr size_t Dim()
        {
            return 2ull;
        }
        using Axes1 = Axes1_t; ///< Тип первой координатной оси.
        using Axes2 = Axes2_t; ///< Тип второй координатной оси.
    };

    /**
     * @brief Двумерная декартова система координат (плоскость X-Y).
     */
    struct Cartesian2DCoordinates : public
        CoordinateSystem2D<
            CoordinateTypes::X,
            CoordinateTypes::Y>{};

    /**
     * @brief Двумерная цилиндрическая система координат (плоскость Z-R).
     *
     * @details Используется для осесимметричных задач: первая ось — Z (вдоль оси скважины),
     * вторая ось — R (радиальное направление).
     */
    struct CylinderCoordinates : public
        CoordinateSystem2D<
            CoordinateTypes::Z,
            CoordinateTypes::R_CylCoord>{};

    /**
     * @brief Трёхмерная система координат, заданная тремя типами осей.
     *
     * @details Хранит типы осей как псевдонимы Axes1, Axes2, Axes3 и предоставляет
     * константу размерности Dim() = 3.
     *
     * @tparam Axes1_t Тип первой координатной оси.
     * @tparam Axes2_t Тип второй координатной оси.
     * @tparam Axes3_t Тип третьей координатной оси.
     */
    template <typename Axes1_t, typename Axes2_t, typename Axes3_t>
    struct CoordinateSystem3D
    {
        /**
         * @brief Возвращает размерность пространства.
         * @return 3.
         */
        static constexpr size_t Dim()
        {
            return 3ull;
        }
        using Axes1 = Axes1_t; ///< Тип первой координатной оси.
        using Axes2 = Axes2_t; ///< Тип второй координатной оси.
        using Axes3 = Axes3_t; ///< Тип третьей координатной оси.
    };

    /**
     * @brief Трёхмерная декартова система координат (пространство X-Y-Z).
     */
    struct Cartesian3DCoordinates : public
        CoordinateSystem3D<
            CoordinateTypes::X,
            CoordinateTypes::Y,
            CoordinateTypes::Z>{};

    namespace Grids
    {
        /**
         * @brief Концепт структурированной двумерной сетки.
         *
         * @details Тип CoordinateSystem_t удовлетворяет концепту, если он предоставляет:
         * - вложенный тип Axes1 (первая координатная ось);
         * - вложенный тип Axes2 (вторая координатная ось);
         * - статический метод Dim() (размерность пространства).
         *
         * Используется для статической проверки совместимости типа системы координат
         * с интерфейсом двумерной структурированной сетки.
         *
         * @tparam CoordinateSystem_t Проверяемый тип системы координат.
         */
        template <typename CoordinateSystem_t>
        concept IStructuredGrid2D = requires {
            typename CoordinateSystem_t::Axes1;
            typename CoordinateSystem_t::Axes2;
            CoordinateSystem_t::Dim();
        };
    } // Grids
} // GPN
