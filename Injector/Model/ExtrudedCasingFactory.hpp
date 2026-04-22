/**
 * @file ExtrudedCasingFactory.hpp
 * @brief Фабрики для экструзии скалярных кольцевых слоёв (Ring) на z-сетку
 *        с получением объектов ExtrudedRing и ExtrudedCasing.
 * @details Определяет ExtrudedRingFactory — набор статических методов create_ring
 *          для каждого типа кольцевого слоя (поток, труба, затрубное, колонна, цемент),
 *          и ExtrudedCasingFactory, собирающую полную обсадную колонну из Casing<Ring>.
 */
#pragma once

#include <vector>
#include <cassert>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Completion.hpp>

namespace GPN
{
    namespace Completion
    {
        /**
         * @brief Фабрика для создания отдельных экструдированных кольцевых слоёв из скалярных Ring.
         * @details Каждая перегрузка create_ring обрабатывает конкретный тип слоя,
         *          учитывая его геометрические особенности (глубину, переход к колонне и т.п.).
         */
        struct ExtrudedRingFactory
        {
            /**
             * @brief Создаёт ExtrudedRing для зоны потока (от оси до трубы).
             * @details Толщина слоя равна flo_ring.thickness выше tub_ring.max_depth,
             *          ниже — inner_radius колонны.
             * @tparam Grid_t Тип одномерной z-сетки.
             * @param flo_ring Скалярный кольцевой слой зоны потока.
             * @param tub_ring Скалярный кольцевой слой трубы.
             * @param col_ring Скалярный кольцевой слой обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return ExtrudedRing с массивами геометрии по оси z.
             */
            template <typename Grid_t>
            static ExtrudedRing create_ring(
                const FlowRing<Ring> &flo_ring,
                const TubeRing<Ring> &tub_ring,
                const ColumnRing<Ring> &col_ring,
                const Grid_t &grid_z)
            {
                using namespace Eigen;

                const auto size{grid_z.mesh_size()};
                ArrayX<RealType> thickness(size), inner_radius(size);
                inner_radius = 0.0;
                for (auto id{0ll}; id < size; ++id)
                {
                    thickness(id) = grid_z.mesh_nodes(id) < tub_ring.max_depth
                                        ? flo_ring.thickness
                                        : col_ring.inner_radius;
                }

                return ExtrudedRing{flo_ring, inner_radius, thickness};
            }

            /**
             * @brief Создаёт ExtrudedRing для трубы.
             * @details Выше tub_ring.depth — толщина tub_ring.thickness, ниже — нулевая толщина;
             *          внутренний радиус переключается между tub_ring и col_ring.
             * @tparam Grid_t Тип одномерной z-сетки.
             * @tparam Ring_t Базовый тип кольцевого слоя.
             * @param tub_ring Скалярный кольцевой слой трубы.
             * @param col_ring Скалярный кольцевой слой обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return ExtrudedRing с массивами геометрии по оси z.
             */
            template <typename Grid_t, typename Ring_t>
            static ExtrudedRing create_ring(
                const TubeRing<Ring_t> &tub_ring,
                const ColumnRing<Ring_t> &col_ring,
                const Grid_t &grid_z)
            {
                using namespace Eigen;

                const auto size{grid_z.mesh_size()};
                ArrayX<RealType> thickness(size), inner_radius(size);
                for (auto id{0ll}; id < size; ++id)
                {
                    thickness(id) = grid_z.mesh_nodes(id) < tub_ring.depth
                                        ? tub_ring.thickness
                                        : 0.0;
                    inner_radius(id) = grid_z.mesh_nodes(id) < tub_ring.depth
                                           ? tub_ring.inner_radius
                                           : col_ring.inner_radius;
                }

                return ExtrudedRing{tub_ring, inner_radius, thickness};
            }

            /**
             * @brief Создаёт ExtrudedRing для затрубного пространства.
             * @details Выше tub_ring.depth — ann_ring параметры, ниже — нулевая толщина.
             * @tparam Grid_t Тип одномерной z-сетки.
             * @tparam Ring_t Базовый тип кольцевого слоя.
             * @param ann_ring Скалярный кольцевой слой затрубного пространства.
             * @param tub_ring Скалярный кольцевой слой трубы.
             * @param col_ring Скалярный кольцевой слой обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return ExtrudedRing с массивами геометрии по оси z.
             */
            template <typename Grid_t, typename Ring_t>
            static ExtrudedRing create_ring(
                const AnnulusRing<Ring_t> &ann_ring,
                const TubeRing<Ring_t> &tub_ring,
                const ColumnRing<Ring_t> &col_ring,
                const Grid_t &grid_z)
            {
                using namespace Eigen;

                const auto size{grid_z.mesh_size()};
                ArrayX<RealType> thickness(size), inner_radius(size);
                for (auto id{0ll}; id < size; ++id)
                {
                    thickness(id) = grid_z.mesh_nodes(id) < tub_ring.depth
                                        ? ann_ring.thickness
                                        : 0.0;
                    inner_radius(id) = grid_z.mesh_nodes(id) < tub_ring.depth
                                           ? ann_ring.inner_radius
                                           : col_ring.inner_radius;
                }

                return ExtrudedRing{ann_ring, inner_radius, thickness};
            }

            /**
             * @brief Создаёт ExtrudedRing для обсадной колонны (постоянные параметры по z).
             * @tparam Grid_t Тип одномерной z-сетки.
             * @tparam Ring_t Базовый тип кольцевого слоя.
             * @param ring Скалярный кольцевой слой обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return ExtrudedRing с постоянными массивами по оси z.
             */
            template <typename Grid_t, typename Ring_t>
            static ExtrudedRing create_ring(
                const ColumnRing<Ring_t> &ring,
                const Grid_t &grid_z)
            {
                using namespace Eigen;

                const auto size{grid_z.mesh_size()};
                const auto thickness{ArrayX<RealType>::Constant(size, ring.thickness)};
                const auto inner_radius{ArrayX<RealType>::Constant(size, ring.inner_radius)};

                return ExtrudedRing{ring, inner_radius, thickness};
            }

            /**
             * @brief Создаёт ExtrudedRing для цементного кольца (постоянные параметры по z).
             * @tparam Grid_t Тип одномерной z-сетки.
             * @tparam Ring_t Базовый тип кольцевого слоя.
             * @param ring Скалярный кольцевой слой цемента.
             * @param grid_z Одномерная z-сетка скважины.
             * @return ExtrudedRing с постоянными массивами по оси z.
             */
            template <typename Grid_t, typename Ring_t>
            static ExtrudedRing create_ring(
                const CementRing<Ring_t> &ring,
                const Grid_t &grid_z)
            {
                using namespace Eigen;

                const auto size{grid_z.mesh_size()};
                const auto thickness{ArrayX<RealType>::Constant(size, ring.thickness)};
                const auto inner_radius{ArrayX<RealType>::Constant(size, ring.inner_radius)};

                return ExtrudedRing{ring, inner_radius, thickness};
            }
        };

        /**
         * @brief Фабрика полной обсадной колонны ExtrudedCasing из Casing<Ring> и z-сетки.
         * @details Создаёт все пять кольцевых слоёв (поток, труба, затрубное,
         *          колонна, цемент) с помощью ExtrudedRingFactory и проверяет
         *          плотное примыкание соседних слоёв по всей длине скважины.
         */
        struct ExtrudedCasingFactory
        {
            /**
             * @brief Создаёт ExtrudedCasing из скалярной обсадной колонны Casing<Ring>.
             * @tparam Grid_t Тип одномерной z-сетки.
             * @param casing Модель скважины с постоянными по глубине параметрами слоёв.
             * @param grid_z Одномерная z-сетка скважины.
             * @return ExtrudedCasing с экструдированными слоями и проверенной геометрией.
             */
            template <typename Grid_t>
            static ExtrudedCasing create(
                const Casing<Ring> &casing,
                const Grid_t &grid_z)
            {
                std::vector<ExtrudedRing> extruded_casing;
                extruded_casing.reserve(MaterialType::Size);

                extruded_casing.emplace_back(
                    ExtrudedRingFactory::create_ring(
                        FlowRing{casing[MaterialType::Flow]},
                        TubeRing{casing[MaterialType::Tube]},
                        ColumnRing{casing[MaterialType::Column]},
                        grid_z));

                extruded_casing.emplace_back(
                    ExtrudedRingFactory::create_ring(
                        TubeRing{casing[MaterialType::Tube]},
                        ColumnRing{casing[MaterialType::Column]},
                        grid_z));

                extruded_casing.emplace_back(
                    ExtrudedRingFactory::create_ring(
                        AnnulusRing{casing[MaterialType::Annulus]},
                        TubeRing{casing[MaterialType::Tube]},
                        ColumnRing{casing[MaterialType::Column]},
                        grid_z));

                extruded_casing.emplace_back(
                    ExtrudedRingFactory::create_ring(
                        ColumnRing{casing[MaterialType::Column]},
                        grid_z));

                extruded_casing.emplace_back(
                    ExtrudedRingFactory::create_ring(
                        CementRing{casing[MaterialType::Cement]},
                        grid_z));

                for (auto id{0ll}; id < grid_z.mesh_size(); ++id)
                {
                    for (ptrdiff_t i{MaterialType::Tube}; i <= MaterialType::Cement; ++i)
                    {
                        assert(is_tight_casing(extruded_casing[i].inner_radius(id), extruded_casing[i - 1ll].outer_radius(id)));
                    }
                    for (const auto &r : extruded_casing)
                    {
                        assert(std::abs(r.inner_radius(id) + r.thickness(id) - r.outer_radius(id)) < 1e-12);
                    }
                }

                return ExtrudedCasing{extruded_casing};
            }
        };
    } // Completion
} // GPN