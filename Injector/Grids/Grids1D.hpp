/**
 * @file Grids1D.hpp
 * @brief Одномерные структурированные сетки: сетка опорных узлов, сопряжённая сетка и осевая сетка.
 *
 * Содержит три ключевые структуры:
 * - GridDualStencils — набор обязательных узлов сопряжённой сетки (физические границы слоёв);
 * - GridDual — полная сопряжённая сетка с центрами контрольных объёмов и шагами;
 * - AxesGrid — сетка с объёмами ячеек и шагами между центрами, параметризованная типом координаты.
 */

#pragma once

#include <vector>
#include <algorithm>
#include <numeric>
#include <cassert>

#include <Eigen/Core>
#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateTypes.h>


namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Контейнер опорных узлов сопряжённой сетки.
         *
         * @details Опорные узлы — это обязательные точки, которые должны присутствовать
         * в сопряженной сетке как грани контрольных объёмов. Физически они соответствуют
         * границам геологических слоёв или другим разрывам свойств среды.
         * При измельчении сетки (refinement) между опорными узлами добавляются
         * дополнительные узлы, но сами опорные узлы сохраняются.
         */
        struct GridDualStencils
        {
            /**
             * @brief Конструктор из контейнера узлов сопряжённой сетки.
             * @param adata Координаты узлов сопряжённой сетки.
             */
            GridDualStencils(
                const DualNodesContainer &adata) noexcept
                : GridDualStencils{
                      std::vector<RealType>(
                          adata.begin(),
                          adata.end())}
            {
            }

            /**
             * @brief Конструктор из контейнера шагов сопряжённой сетки.
             *
             * @details Координаты узлов вычисляются как кумулятивные суммы шагов,
             * начиная с нуля.
             *
             * @param adata Шаги между узлами сопряжённой сетки.
             */
            GridDualStencils(
                const DualStepsContainer &adata) noexcept
                : GridDualStencils{partial_sum_steps(adata)}
            {
            }

            /**
             * @brief Конструктор из вектора координат узлов.
             *
             * @details Узлы должны быть строго монотонно возрастающими,
             * а их количество должно быть не менее 2 (минимум — две границы области).
             *
             * @param nodes Вектор координат узлов сопряжённой сетки.
             */
            GridDualStencils(
                const std::vector<RealType> &nodes) noexcept
                : dual_nodes{copy_vals(nodes)}
            {
#pragma region ASSERTIONS
                // at least two nodes are required,
                // min and max boundares of computation domain
                // in that particular direction
                assert(nodes.size() > 1ull);
                // stencils must be strictly monotonuos
                for (size_t idx{0}; idx < nodes.size() - 1; ++idx)
                    assert(nodes[idx] < nodes[idx + 1]);
#pragma endregion
            }

            GridDualStencils(GridDualStencils &&) noexcept = default;
            GridDualStencils(const GridDualStencils &) noexcept = default;
            GridDualStencils() = delete;

            /**
             * @brief Возвращает константную ссылку на массив узлов сопряжённой сетки.
             * @return Константная ссылка на DualNodesContainer.
             */
            const auto &get_dual_nodes() const
            {
                return dual_nodes;
            }

            /**
             * @brief Доступ к узлу сопряжённой сетки по индексу.
             * @param idx Индекс узла.
             * @return Координата узла.
             */
            auto operator()(auto idx) const
            {
                assert(static_cast<ptrdiff_t>(idx) < static_cast<ptrdiff_t>(dual_nodes.size()));
                return dual_nodes(idx);
            }

            /**
             * @brief Возвращает количество опорных узлов.
             * @return Количество узлов.
             */
            auto size() const
            {
                return dual_nodes.size();
            }

        public:
            const DualNodesContainer dual_nodes; ///< Координаты опорных узлов (только чтение).

        private:
            /**
             * @brief Вычисляет координаты узлов из шагов через кумулятивное суммирование.
             * @param adata Шаги между узлами.
             * @return Вектор координат узлов (размер = adata.size() + 1).
             */
            static std::vector<RealType> partial_sum_steps(const DualStepsContainer &adata)
            {
                std::vector<RealType> out(adata.size() + 1ull, (RealType)0.0);

                std::partial_sum(
                    adata.cbegin(),
                    adata.cend(),
                    out.begin() + 1ull,
                    std::plus<RealType>{});
                return out;
            }

            /**
             * @brief Копирует координаты из std::vector в DualNodesContainer.
             * @param nodes Вектор координат.
             * @return DualNodesContainer с теми же значениями.
             */
            static DualNodesContainer copy_vals(const std::vector<RealType> &nodes)
            {
                DualNodesContainer out(nodes.size());
                for (size_t idx{0ull}; idx < nodes.size(); ++idx)
                    out(idx) = nodes[idx];

                return out;
            }
        };

        /**
         * @brief Полная сопряжённая сетка с центрами контрольных объёмов и шагами.
         *
         * @details Хранит:
         * - опорные узлы (dual_stencils) — физические границы слоёв;
         * - узлы сопряжённой сетки (dual_nodes) — грани контрольных объёмов, включая добавленные при измельчении;
         * - центры контрольных объёмов (mesh_nodes) — основные расчётные узлы;
         * - шаги сопряжённой сетки (dual_steps) — расстояния между соседними гранями контрольных объёмов.
         *
         * Поддерживает два режима построения: без измельчения (узлы совпадают с опорными)
         * и с измельчением через политику RefinementPolicy.
         */
        struct GridDual
        {
        public:
            /**
             * @brief Конструктор без измельчения сетки.
             *
             * @details Узлы сопряжённой сетки совпадают с опорными узлами.
             *
             * @tparam CoordinateType Тип координатной оси.
             * @param nodes Опорные узлы сопряжённой сетки.
             * @param ct    Объект типа координаты (используется для выбора вычислений).
             */
            template <typename CoordinateType>
            GridDual(const GridDualStencils &nodes, const CoordinateType &ct) noexcept
                : GridDual{
                      nodes,                      // stencils for the dual mesh
                      nodes.get_dual_nodes(), ct} // nodes of the dual mesh --- same as stencils
            {
            }

            /**
             * @brief Конструктор с измельчением сетки.
             *
             * @details Политика измельчения (RefinementPolicy) генерирует дополнительные узлы
             * между опорными узлами. Опорные узлы гарантированно сохраняются
             * в результирующей сопряженной сетке.
             *
             * @tparam RefinementPolicy Тип политики измельчения.
             * @tparam CoordinateType   Тип координатной оси.
             * @param policy               Объект политики измельчения.
             * @param dual_nodes_stencils  Опорные узлы сопряжённой сетки.
             * @param ct                   Объект типа координаты.
             */
            template <typename RefinementPolicy, typename CoordinateType>
            GridDual(
                RefinementPolicy &&policy,
                const GridDualStencils &dual_nodes_stencils,
                const CoordinateType &ct) noexcept
                : GridDual{
                      dual_nodes_stencils,                // nodes of dual mesh
                      policy.refine(dual_nodes_stencils), // nodes of dual mesh --- refined from stencils
                      ct}
            {
            }

            /**
             * @brief Возвращает количество узлов сопряжённой сетки.
             * @return Количество узлов сопряжённой сетки (граней контрольного объёма + 1).
             */
            auto dual_size() const { return dual_nodes.size(); }

            /**
             * @brief Возвращает количество узлов базовой сетки (центров контрольных объёмов).
             * @return Количество контрольных объёмов.
             */
            auto mesh_size() const { return mesh_nodes.size(); }

            /**
             * @brief Возвращает координату узла сопряжённой сетки по индексу.
             * @param id Индекс узла сопряжённой сетки.
             * @return Координата грани контрольного объёма.
             */
            auto dual_coordinate(auto id) const
            {
                assert(id < dual_nodes.size());
                return dual_nodes(id);
            }

            GridDual(GridDual &&) noexcept = default;
            GridDual(const GridDual &) noexcept = default;
            GridDual() = delete;

            /**
             * @brief Возвращает константную ссылку на узлы сопряжённой сетки.
             * @return Координаты граней контрольного объёма.
             */
            const auto &get_dual_nodes() const
            {
                return dual_nodes;
            }

            /**
             * @brief Возвращает константную ссылку на шаги сопряжённой сетки.
             * @return Расстояния между соседними гранями контрольного объёма.
             */
            const auto &get_dual_steps() const
            {
                return dual_steps;
            }

            /**
             * @brief Возвращает константную ссылку на узлы базовой сетки (центры контрольного объёма).
             * @return Координаты центров контрольных объёмов.
             */
            const auto &get_mesh_nodes() const
            {
                return mesh_nodes;
            }

            /**
             * @brief Возвращает координату центра контрольного объёма по индексу.
             * @param id Индекс контрольного объёма.
             * @return Координата центра контрольного объёма.
             */
            auto coordinate(auto id) const
            {
                assert(id < mesh_nodes.size());
                return mesh_nodes(id);
            }

            /**
             * @brief Возвращает координату первого центра контрольного объёма.
             * @return Координата центра первого (граничного) контрольного объёма.
             */
            auto mesh_front() const
            {
                return mesh_nodes(0);
            }

            /**
             * @brief Возвращает координату последнего центра контрольного объёма.
             * @return Координата центра последнего (граничного) контрольного объёма.
             */
            auto mesh_back() const
            {
                using namespace Eigen::placeholders;
                return mesh_nodes(last);
            }

            /**
             * @brief Возвращает координату первого узла сопряжённой сетки (начало области).
             * @return Координата левой границы области.
             */
            auto dual_front() const
            {
                return dual_nodes(0);
            }

            /**
             * @brief Возвращает координату последнего узла сопряжённой сетки (конец области).
             * @return Координата правой границы области.
             */
            auto dual_back() const
            {
                using namespace Eigen::placeholders;
                return dual_nodes(last);
            }

        public:
            /**
             * @brief Опорные узлы сопряжённой сетки.
             *
             * @details В этих точках происходят скачки физических свойств среды.
             * Все опорные узлы гарантированно содержатся в dual_nodes.
             */
            const GridDualStencils dual_stencils;

            const DualNodesContainer dual_nodes;  ///< Узлы сопряжённой сетки (грани контрольного объёма), включая добавленные при измельчении.
            const MeshNodesContainer mesh_nodes;  ///< Координаты центров контрольных объёмов.
            const DualStepsContainer dual_steps;  ///< Расстояния между соседними узлами сопряжённой сетки.

        protected:
            /**
             * @brief Защищённый конструктор, общий для обоих публичных конструкторов.
             *
             * @tparam CoordinateType Тип координатной оси.
             * @param nodes        Опорные узлы.
             * @param refined_mesh Узлы сопряжённой сетки (после возможного измельчения).
             * @param ct           Объект типа координаты (используется только для вывода типа CoordinateType).
             */
            template <typename CoordinateType>
            GridDual(
                const GridDualStencils &nodes,
                const DualNodesContainer &refined_mesh,
                const CoordinateType &ct) noexcept
                : dual_stencils{nodes},
                  dual_nodes{refined_mesh},
                  mesh_nodes{CoordinateType::cell_centers(refined_mesh)},
                  dual_steps{CoordinateType::dual_steps(refined_mesh)}
            {
                assert(dual_stencils.size() <= dual_nodes.size());
                auto size{dual_nodes.size()};
                // nodes must be strictly monotonuos
                for (auto idx{size - size}; idx < dual_nodes.size() - 1; ++idx)
                    assert(dual_nodes[idx] < dual_nodes[idx + 1]);
            }
        };

        /**
         * @brief Одномерная осевая сетка с объёмами ячеек и шагами между центрами.
         *
         * @details Расширяет GridDual, добавляя:
         * - объёмы ячеек (control_volumes), вычисленные с учётом геометрии оси;
         * - шаги между соседними центрами контрольных объёмов (mesh_steps).
         *
         * Параметризуется типом координатной оси CoordinateType_t, что позволяет
         * использовать соответствующие методы вычисления объёмов и центров.
         *
         * @tparam CoordinateType_t Тип координатной оси (X, Z, R_CylCoord и т.д.).
         */
        template <typename CoordinateType_t>
        struct AxesGrid : public GridDual
        {
            using Axes = CoordinateType_t; ///< Псевдоним типа координатной оси.

        public:
            /**
             * @brief Конструктор из объекта GridDual.
             *
             * @details Вычисляет объёмы ячеек и шаги между центрами на основе
             * узлов сопряжённой сетки и типа координаты.
             *
             * @param dual_nodes Готовая сопряжённая сетка.
             */
            AxesGrid(const GridDual &dual_nodes) noexcept
                : GridDual{dual_nodes},
                  control_volumes{CoordinateType_t::control_volumes(dual_nodes.dual_nodes)},
                  mesh_steps{CoordinateType_t::mesh_steps(dual_nodes.dual_nodes, Axes{})}
            {
                assert(dual_nodes.dual_size() > (decltype(dual_nodes.dual_size()))1ull);
                assert(dual_nodes.dual_size() == (decltype(dual_nodes.dual_size()))(dual_steps.size() + 1ull));
                assert(dual_nodes.dual_size() == (decltype(dual_nodes.dual_size()))(control_volumes.size() + 1ull));
                assert(dual_nodes.dual_size() == (decltype(dual_nodes.dual_size()))(mesh_nodes.size() + 1ull));
                assert(mesh_nodes.size() == (decltype(mesh_nodes.size()))(mesh_steps.size() + 1ull));
            }

            AxesGrid(AxesGrid &&) noexcept = default;
            AxesGrid(const AxesGrid &) noexcept = default;
            AxesGrid() = delete;

            /**
             * @brief Возвращает шаг между центрами контрольных объёмов с индексами id и id+1.
             * @param id Индекс шага (от 0 до mesh_steps.size()-1).
             * @return Расстояние между соседними центрами контрольных объёмов.
             */
            auto step(auto id) const
            {
                assert(id < mesh_steps.size());
                return mesh_steps(id);
            }

            /**
             * @brief Возвращает объём ячейки с заданным индексом.
             * @param idx Индекс контрольного объёма.
             * @return Объём (или длина/площадь в зависимости от геометрии) контрольного объёма.
             */
            auto volume(auto idx) const
            {
                assert(idx < control_volumes.size());
                return control_volumes(idx);
            }

            /**
             * @brief Возвращает константную ссылку на весь массив объёмов контрольного объёма.
             * @return Контейнер объёмов контрольных объёмов.
             */
            const auto &volumes() const
            {
                return control_volumes;
            }

            auto size() const = delete; ///< Метод size() намеренно удалён — используйте dual_size() или mesh_size().

            const ControlVolumesContainer control_volumes; ///< Объёмы контрольных объёмов.
            const MeshStepsContainer mesh_steps;           ///< Шаги между соседними центрами контрольных объёмов.
        };
    } // Grids
} // GPN
