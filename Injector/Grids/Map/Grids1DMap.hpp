/**
 * @file Grids1DMap.hpp
 * @brief Отображения (Eigen::Map) одномерных сеток без копирования данных.
 *
 * Содержит:
 * - GridDualStencilsMap — отображение опорных узлов сопряжённой сетки с начальным отступом;
 * - AxesGridMap — отображение осевой сетки AxesGrid с начальным отступом.
 *
 * Используются для создания «подвидов» сетки (например, области породы без скважинных ячеек)
 * без выделения дополнительной памяти.
 */

#pragma once

#include <Eigen/Dense>

#include <Injector/Grids/Grids1D.hpp>

namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Eigen::Map-обёртка опорных узлов сопряжённой сетки с начальным отступом.
         *
         * @details Предоставляет доступ к подмножеству узлов GridDualStencils, начиная
         * с индекса start_margin, без копирования данных. Интерфейс совместим с GridDualStencils.
         *
         * @tparam start_margin Количество узлов, пропускаемых с начала массива.
         */
        template <ptrdiff_t start_margin>
        struct GridDualStencilsMap
        {
        private:
            using cMarginMap1D = Eigen::Map<const DualNodesContainer::Base>;

        public:
            /**
             * @brief Конструктор из GridDualStencils.
             *
             * @details Создаёт Eigen::Map, начиная с узла start_margin исходного массива.
             *
             * @param grid_dual_stencils Исходные опорные узлы сопряжённой сетки.
             */
            GridDualStencilsMap(
                const GridDualStencils &
                    grid_dual_stencils)
                : dual_nodes{
                      grid_dual_stencils.dual_nodes.data() + start_margin,
                      grid_dual_stencils.dual_nodes.size() - start_margin}
            {
            }

            /**
             * @brief Возвращает константную ссылку на отображённый массив узлов.
             * @return Eigen::Map на узлы сопряжённой сетки начиная с start_margin.
             */
            const auto &get_dual_nodes() const
            {
                return dual_nodes;
            }

            /**
             * @brief Доступ к узлу сопряжённой сетки по индексу в отображении.
             * @param idx Индекс в отображении (0 соответствует start_margin в исходном массиве).
             * @return Координата узла.
             */
            auto operator()(auto idx) const
            {
                assert(static_cast<ptrdiff_t>(idx) < static_cast<ptrdiff_t>(dual_nodes.size()));
                return dual_nodes(idx);
            }

            /**
             * @brief Возвращает количество узлов в отображении.
             * @return Количество узлов (исходный размер минус start_margin).
             */
            auto size() const
            {
                return dual_nodes.size();
            }

            const cMarginMap1D dual_nodes; ///< Eigen::Map на узлы сопряжённой сетки начиная с start_margin.
        };

        /**
         * @brief Eigen::Map-обёртка осевой сетки AxesGrid с начальным отступом.
         *
         * @details Предоставляет доступ к подмножеству данных AxesGrid (объёмы контрольного объёма,
         * центры контрольного объёма, узлы сопряжённой сетки), начиная с индекса start_margin, без копирования.
         * Используется для вырезания пород из полной сетки, исключая
         * ячейки скважины.
         *
         * @tparam CoordinateType_t Тип координатной оси.
         * @tparam start_margin     Количество ячеек, пропускаемых с начала сетки.
         */
        template <typename CoordinateType_t, ptrdiff_t start_margin>
        struct AxesGridMap
        {
        private:
            using cMarginMap1D = Eigen::Map<const ControlVolumesContainer>;

        public:
            using Axes = CoordinateType_t; ///< Псевдоним типа координатной оси.

            /**
             * @brief Конструктор из AxesGrid.
             *
             * @details Создаёт Eigen::Map для объёмов контрольного объёма, центров контрольных объёмов и узлов сопряжённой сетки,
             * начиная с индекса start_margin.
             *
             * @param axes_grid Исходная осевая сетка.
             */
            AxesGridMap(const AxesGrid<CoordinateType_t> &axes_grid)
                : axes_grid{axes_grid},
                  control_volumes{
                      axes_grid.volumes().data() + start_margin,
                      axes_grid.volumes().size() - start_margin},
                  mesh_nodes{
                      axes_grid.mesh_nodes.data() + start_margin,
                      axes_grid.mesh_nodes.size() - start_margin},
                  dual_nodes{
                      axes_grid.dual_nodes.data() + start_margin,
                      axes_grid.dual_nodes.size() - start_margin}
            {
            }

            /**
             * @brief Возвращает количество контрольных объёмов в отображении.
             * @return Количество контрольных объёмов (исходный размер минус start_margin).
             */
            auto mesh_size() const
            {
                return axes_grid.mesh_size() - start_margin;
            }

            /**
             * @brief Возвращает количество узлов сопряжённой сетки в отображении.
             * @return Количество узлов сопряжённой сетки (исходный размер минус start_margin).
             */
            auto dual_size() const
            {
                return axes_grid.dual_size() - start_margin;
            }

            /**
             * @brief Возвращает координату первого узла сопряжённой сетки в отображении.
             * @return Координата первой (левой) грани контрольного объёма в отображении.
             */
            auto dual_front() const
            {
                return dual_nodes(0ll);
            }

            /**
             * @brief Возвращает координату последнего узла сопряжённой сетки в отображении.
             * @return Координата последней (правой) грани контрольного объёма в отображении.
             */
            auto dual_back() const
            {
                using namespace Eigen::placeholders;
                return dual_nodes(last);
            }

            /**
             * @brief Возвращает координату первого центра контрольного объёма в отображении.
             * @return Координата центра первого контрольного объёма в отображении.
             */
            auto mesh_front() const
            {
                return mesh_nodes(0ll);
            }

            /**
             * @brief Возвращает координату последнего центра контрольного объёма в отображении.
             * @return Координата центра последнего контрольного объёма в отображении.
             */
            auto mesh_back() const
            {
                using namespace Eigen::placeholders;
                return mesh_nodes(last);
            }

            /**
             * @brief Возвращает Eigen::Map на объёмы контрольного объёма в отображении.
             * @return Eigen::Map на массив объёмов контрольных объёмов начиная с start_margin.
             */
            const auto volumes() const
            {
                return control_volumes;
            }

            const cMarginMap1D control_volumes; ///< Eigen::Map на объёмы контрольных объёмов начиная с start_margin.
            const cMarginMap1D mesh_nodes;      ///< Eigen::Map на центры контрольных объёмов начиная с start_margin.
            const cMarginMap1D dual_nodes;      ///< Eigen::Map на узлы сопряжённой сетки начиная с start_margin.

        private:
            const AxesGrid<CoordinateType_t> &axes_grid; ///< Ссылка на исходную осевую сетку.
        };
    } // Grids
} // GPN