/**
 * @file GridRefiners.hpp
 * @brief Политики измельчения одномерных сеток.
 *
 * Содержит:
 * - EmptyRefiner — заглушка без измельчения;
 * - RefinerVerticle — измельчение вертикальной сетки в непроницаемых слоях;
 * - RefinerVerticle_CrossFlow — то же, с дополнительным сгущением в точках перетока;
 * - AbstractRefinerRadial — базовый класс радиальных измельчителей;
 * - RefinerRadial_UniformWellHoles — равномерная радиальная сетка в зоне скважины;
 * - RefinerRadial_LogWellHoles — геометрически прогрессирующая радиальная сетка.
 */

#pragma once

#include <vector>
#include <cassert>
#include <algorithm>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>

namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Заглушка политики измельчения — возвращает узлы без изменений.
         *
         * @details Используется когда измельчение сетки не требуется.
         * Соответствует интерфейсу политики измельчения для GridDual.
         */
        struct EmptyRefiner
        {
            /**
             * @brief Возвращает опорные узлы сопряжённой сетки без изменений.
             * @param dual_nodes_stencils Координаты опорных узлов сопряжённой сетки.
             * @return Копия узлов трафарета.
             */
            DualNodesContainer refine(
                const GridDualStencils &dual_nodes_stencils) noexcept
            {
                return refine(dual_nodes_stencils.dual_nodes);
            }

            /**
             * @brief Возвращает узлы сопряжённой сетки без изменений.
             * @param dual_nodes Узлы сопряжённой сетки.
             * @return Копия узлов.
             */
            DualNodesContainer refine(
                const DualNodesContainer &dual_nodes) noexcept
            {
                return dual_nodes;
            }

            /**
             * @brief Возвращает узлы из std::vector без изменений.
             * @param buf Вектор координат узлов.
             * @return DualNodesContainer с теми же значениями.
             */
            DualNodesContainer refine(
                const std::vector<RealType> &buf) noexcept
            {
                DualNodesContainer out(buf.size());
                std::copy(buf.cbegin(), buf.cend(), out.begin());
                return out;
            }
        };

        /**
         * @brief Измельчение вертикальной сетки в непроницаемых слоях.
         *
         * @details Для каждого слоя проверяет признак проницаемости (is_permeable):
         * - проницаемый слой (1.0) — добавляет только границу слоя, без дополнительных узлов;
         * - непроницаемый слой (0.0) — равномерно измельчает слой с шагом не более step.
         *
         * Размер is_permeable должен быть равен числу слоёв (nodes.size() - 1).
         */
        struct RefinerVerticle
        {
            /**
             * @brief Конструктор с перемещением массива проницаемости.
             * @param step          Максимальный шаг сетки в непроницаемых слоях.
             * @param is_permeable  Массив признаков проницаемости слоёв (0.0 или 1.0).
             */
            RefinerVerticle(
                const RealType step,
                LogValuesContainer &&is_permeable)
                : is_permeable{std::move(is_permeable)},
                  step{step}
            {
            }

            /**
             * @brief Конструктор с копированием массива проницаемости.
             * @param step          Максимальный шаг сетки в непроницаемых слоях.
             * @param is_permeable  Массив признаков проницаемости слоёв (0.0 или 1.0).
             */
            RefinerVerticle(
                const RealType step,
                const LogValuesContainer &is_permeable)
                : is_permeable{is_permeable},
                  step{step}
            {
            }

            /**
             * @brief Измельчает сетку по опорным узлам.
             * @param dual_nodes_stencils Опорные узлы сопряжённой сетки.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const GridDualStencils &dual_nodes_stencils) noexcept
            {
                return refine(dual_nodes_stencils.dual_nodes);
            }

            /**
             * @brief Измельчает сетку по узлам сопряжённой сетки.
             * @param dual_nodes Узлы сопряжённой сетки.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const DualNodesContainer &dual_nodes) noexcept
            {
                std::vector<RealType> buf(dual_nodes.size());
                std::copy(dual_nodes.cbegin(), dual_nodes.cend(), buf.begin());
                return refine(buf);
            }

            /**
             * @brief Измельчает сетку по вектору узлов.
             *
             * @details Проходит по всем слоям. Непроницаемые слои делятся на равные
             * подслои с шагом не более step. Проницаемые слои не измельчаются.
             *
             * @param nodes Вектор координат границ слоёв (размер = is_permeable.size() + 1).
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const std::vector<RealType> &nodes) noexcept
            {
                for (auto i{0ll}; i < is_permeable.size(); ++i)
                    assert((is_permeable(i) == 0.0) || (is_permeable(i) == 1.0));

                assert(nodes.size() == is_permeable.size() + 1ll);

                RealType top{nodes.front()},
                    bot{nodes.back()};
                ptrdiff_t layers{static_cast<ptrdiff_t>(std::ceil((bot - top) / step))};

                std::vector<RealType> buf;
                buf.reserve(layers + 1ll);

                // push the top node
                buf.push_back(top);
                for (auto i{0ll}; i < is_permeable.size(); ++i)
                {
                    if (is_permeable(i) == 1.0)
                        // perforated layer -- do nothing
                        buf.push_back(nodes[i + 1ull]);
                    else if (is_permeable(i) == 0.0)
                    {
                        // rocks -- refine grid
                        RealType l_top{nodes[i]}, l_bot{nodes[i + 1ll]};
                        RealType thickness{l_bot - l_top};
                        ptrdiff_t segm_nmbr{static_cast<ptrdiff_t>(std::ceil(thickness / step))};
                        RealType local_step{thickness / segm_nmbr};

                        for (auto j{0ll}; j < segm_nmbr - 1ll; ++j)
                            buf.push_back(buf.back() + local_step);
                        buf.push_back(l_bot);
                    }
                    else
                        // is_permeable should take only {0.0, 1.0} values
                        assert(false);
                }

                // nodes are in increasing order
                assert(buf[0ull] == nodes[0ull]);
                for (auto i{1ull}; i < buf.size(); ++i)
                    assert(buf[i - 1ull] < buf[i]);

                DualNodesContainer out(buf.size());
                std::copy(buf.cbegin(), buf.cend(), out.begin());
                return out;
            }

        protected:
            const LogValuesContainer is_permeable; ///< Признаки проницаемости слоёв (0.0 — порода, 1.0 — перфорация).
            const RealType step;                   ///< Максимальный шаг сетки в непроницаемых слоях.
        };

        /**
         * @brief Измельчение вертикальной сетки в непроницаемых слоях с учётом точек перетока.
         *
         * @details Расширяет RefinerVerticle: в непроницаемых слоях, вблизи координат перетока
         * (from_coord), добавляется тонкий подслой шириной min_spacing для точного разрешения
         * условий перетока. Остальные участки непроницаемых слоёв измельчаются
         * с шагом regular_step.
         *
         * Координаты перетока from_coord должны быть разделены не менее чем на min_spacing.
         */
        struct RefinerVerticle_CrossFlow
        {
            /**
             * @brief Конструктор измельчителя с учётом перетока.
             *
             * @param regular_step   Максимальный шаг сетки в непроницаемых слоях.
             * @param is_permeable   Признаки проницаемости слоёв (0.0 — порода, 1.0 — проницаемый слой).
             * @param from_coord     Координаты точек перетока (будут отсортированы).
             * @param crossflow_step Шаг сетки в подслое перетока (зарезервировано).
             */
            RefinerVerticle_CrossFlow(
                const RealType regular_step,
                const LogValuesContainer &is_permeable,
                const std::vector<RealType> &from_coord,
                const RealType crossflow_step)
                : is_permeable{is_permeable},
                  regular_step{regular_step},
                  from_coord{from_coord},
                  crossflow_step{crossflow_step}
            {
                std::sort(this->from_coord.begin(), this->from_coord.end());

                const auto& this_coord{this->from_coord};
                for (auto i{1ull}; i < this_coord.size(); ++i)
                    assert(this_coord[i] >= this_coord[i - 1ull] + min_spacing);
            }

            /**
             * @brief Измельчает сетку по опорным узлам сопряжённой сетки.
             * @param dual_nodes_stencils Опорные узлы сопряжённой сетки.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const GridDualStencils &dual_nodes_stencils) noexcept
            {
                return refine(dual_nodes_stencils.dual_nodes);
            }

            /**
             * @brief Измельчает сетку по узлам сопряжённой сетки.
             * @param dual_nodes Узлы сопряжённой сетки.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const DualNodesContainer &dual_nodes) noexcept
            {
                std::vector<RealType> buf(dual_nodes.size());
                std::copy(dual_nodes.cbegin(), dual_nodes.cend(), buf.begin());
                return refine(buf);
            }

            /**
             * @brief Измельчает сетку по вектору узлов с учётом точек перетока.
             *
             * @details Алгоритм:
             * 1. Проницаемые слои — добавляется только нижняя граница.
             * 2. Непроницаемые слои — внутри слоя проверяются точки перетока:
             *    - вблизи каждой точки перетока вставляется подслой шириной min_spacing;
             *    - участки породы между подслоями измельчаются с шагом regular_step.
             *
             * @param dual_nodes Вектор координат узлов (размер = is_permeable.size() + 1).
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const std::vector<RealType> &dual_nodes) noexcept
            {
                std::vector<RealType> buf;
                buf.reserve(dual_nodes.size() + from_coord.size() + 2ull);

                RealType top{dual_nodes.front()},
                    bot{dual_nodes.back()};
                ptrdiff_t layers{static_cast<ptrdiff_t>(std::ceil((bot - top) / regular_step))};

                auto cf_id{0ull};
                // push the top node
                buf.push_back(top);
                for (auto i{0ll}; i < is_permeable.size(); ++i)
                {
                    const RealType l_top{dual_nodes[i]};
                    const RealType l_bot{dual_nodes[i + 1ll]};
                    if (is_permeable(i) == 1.0)
                    {
                        // perforated layer -- do nothing
                        buf.push_back(l_bot);
                        // skip cross_flow coords above the current layer bottom
                        while (from_coord[cf_id] < l_bot)
                            ++cf_id;
                    }
                    else if (is_permeable(i) == 0.0)
                    {
                        // rocks -- refine grid
                        // treat the cross_flow coords which are within the current layer
                        while (
                            (cf_id < from_coord.size()) &&
                            (from_coord[cf_id] < l_bot))
                        {
                            const RealType cf_top{std::max(l_top, from_coord[cf_id] - min_spacing / 2.0)};
                            assert(cf_top >= l_top);
                            assert(cf_top < l_bot);
                            assert(buf.back() <= cf_top);
                            if (buf.back() < cf_top)
                            {
                                // rock layer top is above the cross-flow sublayer top.
                                // refine rock sublayer and push the refined segments into the buf
                                insert_rock_sublayers(buf, buf.back(), cf_top);
                            }

                            const RealType cf_bot{cf_top + min_spacing};
                            assert(cf_bot <= l_bot);
                            assert(cf_bot > l_top);
                            assert(buf.back() < cf_bot);
                            buf.push_back(cf_bot);

                            ++cf_id;
                        }
                        // push bottom boundary only
                        // if it is below the current cross_flow coordinate
                        if (buf.back() < l_bot)
                            insert_rock_sublayers(buf, buf.back(), l_bot);
                    }
                    else
                    {
                        // is_permeable should take only {0.0, 1.0} values
                        assert(false);
                    }
                }

                // nodes must be in STRICTLY increasing order
                for (auto i{1ull}; i < buf.size(); ++i)
                    assert(buf[i - 1ull] < buf[i]);
                assert(buf.back() == dual_nodes.back());

                DualNodesContainer out(buf.size());
                std::copy(buf.cbegin(), buf.cend(), out.begin());
                return out;
            }

        protected:
            const LogValuesContainer is_permeable; ///< Признаки проницаемости слоёв (0.0 — порода, 1.0 — проницаемый слой).
            const RealType regular_step;           ///< Максимальный шаг в непроницаемых слоях.
            std::vector<RealType> from_coord;      ///< Отсортированные координаты точек перетока.
            const RealType crossflow_step;         ///< Шаг в подслое с перетоком (зарезервировано).
            const RealType min_spacing{1.0};       ///< Минимальное расстояние между соседними точками перетока.

        private:
            /**
             * @brief Вставляет равномерно измельчённые узлы породы в интервале [top, bot].
             *
             * @param buf Результирующий буфер узлов (добавляет в конец).
             * @param top Начало интервала (должен совпадать с buf.back()).
             * @param bot Конец интервала.
             */
            void insert_rock_sublayers(std::vector<RealType> &buf, const RealType top, const RealType bot)
            {
                const RealType thickness{bot - top};
                assert(thickness > 0.0);
                const ptrdiff_t segm_nmbr{static_cast<ptrdiff_t>(std::ceil(thickness / regular_step))};
                const RealType local_step{thickness / segm_nmbr};
                for (auto j{0ll}; j < segm_nmbr - 1ll; ++j)
                    buf.push_back(buf.back() + local_step);
                buf.push_back(bot);
            }
        };

        /**
         * @brief Абстрактный базовый класс радиальных измельчителей сетки.
         *
         * @details Предоставляет перегрузки refine() для GridDualStencils и DualNodesContainer,
         * делегируя реализацию виртуальному методу refine(std::vector<RealType>).
         * Также содержит вспомогательные методы для инициализации сетки скважины
         * и генерации равномерной радиальной сетки.
         */
        struct AbstractRefinerRadial
        {
            /**
             * @brief Измельчает сетку по опорным узлам сопряжённой сетки.
             * @param dual_nodes_stencils Опорные узлы сопряжённой сетки.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const GridDualStencils &dual_nodes_stencils) const noexcept
            {
                return refine(dual_nodes_stencils.dual_nodes);
            }

            /**
             * @brief Измельчает сетку по узлам сопряжённой сетки.
             * @param dual_nodes Узлы сопряжённой сетки.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const DualNodesContainer &dual_nodes) const noexcept
            {
                std::vector<RealType> buf(dual_nodes.size());
                std::copy(dual_nodes.cbegin(), dual_nodes.cend(), buf.begin());
                return refine(buf);
            }

            /**
             * @brief Виртуальный метод измельчения радиальной сетки по опорным узлам.
             *
             * @param r_stencils Опорные радиусы (r=0, радиусы слоёв скважины, r_max).
             * @return Измельчённые узлы сопряжённой сетки.
             */
            virtual DualNodesContainer refine(
                const std::vector<RealType> &r_stencils) const noexcept = 0;

        protected:
            /**
             * @brief Инициализирует буфер выходных узлов из опорных точек, исключая r_max.
             *
             * @details Копирует все опорные узлы, кроме последнего (r_max),
             * так как дальнейшие узлы добавляются алгоритмом измельчения.
             *
             * @param r_stencils Опорные радиусы.
             * @param r_nodes    Ожидаемое число узлов (используется для резервирования памяти).
             * @return Вектор узлов без r_max.
             */
            std::vector<RealType> init_grid(
                const std::vector<RealType> &r_stencils,
                const std::ptrdiff_t r_nodes) const
            {
                assert(r_stencils.size() >= 2ll);
                std::vector<RealType> out;
                out.reserve(r_nodes + 5ull);
                // forget the r_max
                for (auto i{0ull}; i < r_stencils.size() - 1ull; ++i)
                    out.push_back(r_stencils[i]);
                return out;
            }

            /**
             * @brief Генерирует равномерную радиальную сетку в зоне пласта [sandface_radius, r_max].
             *
             * @details Узлы скважины берутся из опорных узлов. В зоне пласта добавляются
             * r_nodes равноотстоящих узлов от sandface_radius до r_max.
             *
             * @param r_stencils Опорные радиусы (r_min=0, ..., sandface_radius, r_max).
             * @param r_nodes    Количество узлов в зоне пласта (включая граничный узел sandface_radius).
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer generate_uniform_radial_grid(
                const std::vector<RealType> &r_stencils,
                const ptrdiff_t r_nodes) const
            {
                assert(r_stencils.size() >= 2ull);

                const RealType r_max{r_stencils.back()};
                const RealType r_min{r_stencils.front()};
                const auto sandface_radius{r_stencils[r_stencils.size() - 2ll]};

                assert(r_min == 0.0);
                assert(r_max > sandface_radius);
                assert(r_nodes > 1ll);

                std::vector<RealType> out{init_grid(r_stencils, r_nodes)};
                const RealType step{(r_max - sandface_radius) / (r_nodes - 1ll)};
                for (auto i{2ll}; i < r_nodes; ++i)
                    out.push_back(out.back() + step);
                out.push_back(r_max);

                assert(out.front() == r_min);
                for (auto i{1ull}; i < out.size(); ++i)
                    assert(out[i] > out[i - 1ull]);
                assert(out.back() == r_max);

                DualNodesContainer buf(out.size());
                std::copy(out.cbegin(), out.cend(), buf.begin());
                return buf;
            }
        };

        /**
         * @brief Равномерная радиальная сетка в зоне скважины.
         *
         * @details Трафарет должен содержать ровно 5 радиусов:
         * r=0, внутренний радиус трубы, внешний радиус колонны, внешний радиус цемента, радиус контура питания.
         * В зоне пласта генерируется равномерная сетка из r_nodes_nmbr узлов.
         */
        struct RefinerRadial_UniformWellHoles
            : public AbstractRefinerRadial
        {
            /**
             * @brief Конструктор с заданным числом радиальных узлов в зоне пласта.
             * @param r_nodes_nmbr Количество узлов в зоне пласта [sandface_radius, r_max].
             */
            RefinerRadial_UniformWellHoles(
                const std::ptrdiff_t r_nodes_nmbr)
                : r_nodes_nmbr{r_nodes_nmbr}
            {
            }

            /**
             * @brief Генерирует равномерную радиальную сетку по 5 опорным радиусам.
             *
             * @param r_stencils 5 опорных радиусов: r=0, r_tube_in, r_col_out, r_sandface, r_max.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const std::vector<RealType> &r_stencils) const noexcept override
            {
                assert(r_stencils.size() == 5ull);

                const auto r_min{r_stencils.front()},
                    tube_inner_radius{r_stencils[1ull]},
                    column_outer_radius{r_stencils[2ull]},
                    sandface_radius{r_stencils[3ull]},
                    r_max{r_stencils.back()};

                assert(r_min == 0.0);
                assert(r_min < tube_inner_radius);
                assert(tube_inner_radius < column_outer_radius);
                assert(column_outer_radius < sandface_radius);
                assert(sandface_radius < r_max);

                return generate_uniform_radial_grid(r_stencils, r_nodes_nmbr);
            }

        protected:
            const std::ptrdiff_t r_nodes_nmbr; ///< Количество узлов в зоне пласта.
        };

        /**
         * @brief Геометрически прогрессирующая радиальная сетка в зоне скважины.
         *
         * @details Опорные узлы должны содержать ровно 5 радиусов (как у RefinerRadial_UniformWellHoles).
         * В зоне пласта [sandface_radius, r_max] шаги возрастают с коэффициентом q:
         * - q = 1.0 — вырождается в равномерную сетку;
         * - q > 1.0 — геометрическая прогрессия шагов, ограниченная max_step.
         */
        struct RefinerRadial_LogWellHoles
            : public AbstractRefinerRadial
        {
            /**
             * @brief Конструктор измельчителя с геометрической прогрессией шагов.
             *
             * @param q        Знаменатель геометрической прогрессии шагов (q ≥ 1.0). Равен отношению сосдних отрезков.
             * @param max_step Максимально допустимый шаг сетки в зоне пласта.
             */
            RefinerRadial_LogWellHoles(
                const RealType q,
                const RealType max_step)
                : q{q},
                  max_step{max_step}
            {
                assert(q >= 1.0);
            }

            /**
             * @brief Генерирует радиальную сетку с геометрически возрастающими шагами.
             *
             * @details При q=1.0 генерирует равномерную сетку.
             * При q>1.0 шаги в зоне пласта возрастают как hx * q^i,
             * но не превышают max_step (дальние узлы добиваются равномерно).
             *
             * @param r_stencils 5 опорных радиусов: r=0, r_tube_in, r_col_out, r_sandface, r_max.
             * @return Измельчённые узлы сопряжённой сетки.
             */
            DualNodesContainer refine(
                const std::vector<RealType> &r_stencils) const noexcept override
            {
                assert(r_stencils.size() == 5ull);

                const auto r_min{r_stencils.front()},
                    tube_inner_radius{r_stencils[1ull]},
                    column_outer_radius{r_stencils[2ull]},
                    sandface_radius{r_stencils[3ull]},
                    r_max{r_stencils.back()};

                assert(r_min == 0.0);
                assert(r_min < tube_inner_radius);
                assert(tube_inner_radius < column_outer_radius);
                assert(column_outer_radius < sandface_radius);
                assert(sandface_radius < r_max);
                // base, minimum step for geometric progression
                const auto base_step{sandface_radius - column_outer_radius};

                if (q == 1.0)
                {
                    // uniform grid
                    return generate_uniform_radial_grid(
                        r_stencils,
                        static_cast<ptrdiff_t>(
                            std::ceil((r_max - r_min) / base_step)));
                }
                else
                {
                    // non-uniform grid
                    // nmbr of steps within segment [sandface_radius; r_max],
                    // which increase geometrically
                    ptrdiff_t nx{
                        (ptrdiff_t)std::ceil(
                            std::log(1.0 + (r_max - sandface_radius) / base_step * (q - 1.0)) /
                            std::log(q))};

                    std::vector<RealType> out{init_grid(r_stencils, nx)};

                    const RealType hx{base_step};
                    assert(hx <= base_step);
                    assert(hx > 0.0);

                    if (max_step < hx * (std::pow(q, nx - 1ll)))
                    {
                        // the furthest steps are too large
                        for (auto i{0ll}; i < nx; ++i)
                            out.push_back(out.back() + std::min(max_step, hx * std::pow(q, i)));
                        // tail of the segment where the geometric steps are too large
                        while (out.back() < r_max)
                            out.push_back(out.back() + max_step);
                    }
                    else
                    {
                        // the furthest steps are fine
                        for (auto i{0ll}; i < nx; ++i)
                            out.push_back(out.back() + hx * std::pow(q, i));
                    }
                    for (auto i{1ull}; i < out.size(); ++i)
                        assert(out[i] > out[i - 1ull]);
                    assert(out.back() >= r_max);

                    DualNodesContainer buf(out.size());
                    std::copy(out.cbegin(), out.cend(), buf.begin());
                    return buf;
                }
            }

        protected:
            const RealType q;        ///< Знаменатель геометрической прогрессии шагов.
            const RealType max_step; ///< Максимально допустимый шаг сетки.
        };
    } // Grids
} // GPN