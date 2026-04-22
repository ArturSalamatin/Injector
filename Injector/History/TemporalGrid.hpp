/**
 * @file TemporalGrid.hpp
 * @brief Временная сетка: тип координаты времени и соответствующие типы сеток.
 *
 * Содержит:
 * - CoordinateTypes::Time — тип временной координаты с вычислением центров временных шагов;
 * - Grids::TemporalGridDualStencils — опорные узлы сопряжённой временной сетки;
 * - Grids::TemporalGridDual — сопряжённая временная сетка.
 */

#pragma once

#include <Injector/Grids/CoordinateTypes.h>
#include <Injector/Grids/Grids1D.hpp>

namespace GPN
{
    namespace CoordinateTypes
    {
        /**
         * @brief Тип координаты времени.
         *
         * @details Расширяет GeneralCoordinate для временной оси.
         * Центры временных шагов вычисляются как среднее арифметическое
         * соседних моментов времени (в отличие от радиальной оси, без специального смещения).
         */
        struct Time : public GeneralCoordinate
        {
            /**
             * @brief Вычисляет координаты центров временных шагов.
             *
             * @details Центр каждого временного шага — среднее арифметическое
             * начала и конца шага. Граничные временные шаги не смещаются к границе,
             * в отличие от пространственных сеток.
             *
             * @param nodes Координаты узлов сопряжённой временной сетки (моменты смены расхода).
             * @return Координаты центров временных шагов (размер = nodes.size() - 1).
             */
            static auto cell_centers(const DualNodesContainer& nodes)
            {
                assert(nodes.size() > 1ll);

                auto size{nodes.size()-1ll};
                MeshNodesContainer out(size);
                // centers of boundary cells are moved to the domain boundary
                for(auto idx{0ll}; idx < size; ++idx)
                    out(idx) = (nodes(idx+1) + nodes(idx))/2.0;

                return out;
            }

        };
    } // CoordinateTypes

    namespace Grids
    {
        /**
         * @brief Опорные узлы сопряжённой временной сетки.
         *
         * @details Опорные узлы — моменты времени, в которые изменяются режим или расход закачки.
         * Является обёрткой над GridDualStencils с семантикой временной оси.
         */
        struct TemporalGridDualStencils : public GridDualStencils
        {
            using GridDualStencils::GridDualStencils;
        };

        /**
         * @brief Сопряжённая временная сетка.
         *
         * @details Расширяет GridDual для временной оси. Хранит:
         * - узлы сопряжённой сетки (моменты смены режима, включая добавленные при измельчении);
         * - центры временных шагов (средние моменты времени внутри каждого шага);
         * - длительности временных шагов.
         */
        struct TemporalGridDual : public GridDual
        {
            using GridDual::GridDual;
        };
    } // Grids
} // GPN
