/**
 * @file ConcreteGrids.hpp
 * @brief Конкретные одномерные сетки для каждого типа координатной оси.
 *
 * Определяет готовые к использованию типы сеток, полученные специализацией
 * шаблона AxesGrid по конкретному типу координаты.
 */

#pragma once

#include <Injector/Grids/Grids1D.hpp>

namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Одномерная сетка вдоль радиальной оси цилиндрической системы координат.
         *
         * @details Использует R_CylCoord для вычисления шагов, центров контрольных и значений объёмов
         * с учётом цилиндрической геометрии.
         * @see AxesGrid, CoordinateTypes::R_CylCoord
         */
        struct RGrid : public AxesGrid<CoordinateTypes::R_CylCoord>{};

        /**
         * @brief Одномерная сетка вдоль оси Z декартовой системы координат.
         * @see AxesGrid, CoordinateTypes::Z
         */
        struct ZGrid : public AxesGrid<CoordinateTypes::Z>{};

        /**
         * @brief Одномерная сетка вдоль оси X декартовой системы координат.
         * @see AxesGrid, CoordinateTypes::X
         */
        struct XGrid : public AxesGrid<CoordinateTypes::X>{};

        /**
         * @brief Одномерная сетка вдоль оси Y декартовой системы координат.
         * @see AxesGrid, CoordinateTypes::Y
         */
        struct YGrid : public AxesGrid<CoordinateTypes::Y>{};
    } // Grids

} // GPN

