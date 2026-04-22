/** @file WellHoles.hpp
 * @brief Типы-обёртки для радиусов скважины и дескриптор концентрической геометрии WellHoles.
 * @details Содержит строгие типы TubeInnerRadius, ColumnOuterRadius, SandfaceRadius
 * и агрегат WellHoles для хранения геометрии кольцевых зон скважины.
 */
#pragma once

#include <vector>
#include <cassert>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>

namespace GPN
{
    /** @brief Строгий тип: внутренний радиус трубы скважины, м. */
    struct TubeInnerRadius : public SomeProperty
    {
    };
    /** @brief Строгий тип: внешний радиус обсадной колонны, м. */
    struct ColumnOuterRadius : public SomeProperty
    {
    };
    /** @brief Строгий тип: радиус призабойной поверхности (граница цемент–пласт), м. */
    struct SandfaceRadius : public SomeProperty
    {
    };

    /** @brief Дескриптор концентрической геометрии скважины.
     * @details Хранит радиусы кольцевых зон: труба < колонна < призабойная поверхность.
     * Цементный кольцевой зазор расположен между колонной и призабойной поверхностью.
     */
    struct WellHoles
    {
        /** @brief Конструктор с контролем упорядоченности радиусов.
         * @param tube_inner_radius внутренний радиус трубы, м
         * @param column_outer_radius внешний радиус обсадной колонны, м
         * @param sandface_radius радиус призабойной поверхности, м
         */
        WellHoles(
            const TubeInnerRadius tube_inner_radius,
            const ColumnOuterRadius column_outer_radius,
            const SandfaceRadius sandface_radius)
            : tube_inner_radius{tube_inner_radius},
              sandface_radius{sandface_radius},
              column_outer_radius{column_outer_radius}
        {
            assert(tube_inner_radius < column_outer_radius);
            assert(column_outer_radius < sandface_radius);
        }

        /** @brief Получить упорядоченный список радиальных узлов для построения сетки.
         * @param r_min минимальный радиус (ось скважины или внутренняя граница), м
         * @param r_max максимальный радиус (внешняя граница), м
         * @return вектор радиальных координат: r_min, труба, колонна, призабойная поверхность, r_max
         */
        auto get_stencils(
            const RealType r_min, const RealType r_max) const noexcept
        {
            return std::vector<RealType>{
                r_min, tube_inner_radius,
                column_outer_radius, sandface_radius,
                r_max};
        }

        /** @brief Радиус призабойной поверхности (граница цемент–пласт), м. */
        const RealType sandface_radius;
        /** @brief Внутренний радиус трубы скважины, м. */
        const RealType tube_inner_radius;
        /** @brief Внешний радиус обсадной колонны, м. */
        const RealType column_outer_radius;
    };
} // GPN