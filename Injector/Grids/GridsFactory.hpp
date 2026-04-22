/**
 * @file GridsFactory.hpp
 * @brief Фабрика для создания одномерных структурированных сеток.
 *
 * Содержит структуру Factory со статическими методами для генерации
 * опорных узлов сопряжённой сетки и построения объектов AxesGrid
 * по заданному типу координат.
 */

#pragma once

#include <vector>
#include <algorithm>
#include <numeric>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateTypes.h>
#include <Injector/Grids/Grids1D.hpp>

namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Фабрика одномерных сеток.
         *
         * @details Предоставляет статические методы для:
         * - генерации равномерных и неравномерных опорных узлов сопряжённой сетки;
         * - построения объектов AxesGrid с заданным типом координат и опциональным измельчителем.
         */
        struct Factory
        {
            /**
             * @brief Генерирует равномерные узлы сопряжённой сетки на отрезке [a, b].
             *
             * @details Создаёт вектор из n равноотстоящих узлов. Первый и последний
             * узлы задаются точно как a и b, чтобы избежать накопления ошибок округления.
             *
             * @param a Начало отрезка.
             * @param b Конец отрезка (должен быть больше a).
             * @param n Количество узлов (должно быть больше 1).
             * @return Вектор координат узлов сопряжённой сетки размера n.
             */
            static auto generate_dual_grid_stencils_uniform(RealType a, RealType b, ptrdiff_t n)
            {
                assert(n > 1);
                RealType step{(b - a) / (n - 1)};

                std::vector<RealType> result(n);

                result.front() = a;
                for (ptrdiff_t idx{1}; idx < n - 1; ++idx)
                    result[idx] = result[idx - 1] + step;
                result.back() = b;

                return result;
            }

            /**
             * @brief Вычисляет шаги (расстояния между соседними узлами) сопряжённой сетки.
             *
             * @param data Вектор координат узлов сопряжённой сетки.
             * @return Вектор шагов размера data.size() - 1.
             */
            static auto generate_dual_grid_steps(const std::vector<RealType> &data)
            {
                assert(data.size() > 1ull);
                std::vector<RealType> out(data.size() - 1ull);
                for (auto i{1ull}; i < data.size(); ++i)
                    out[i - 1] = data[i] - data[i - 1];
                return out;
            }

            /**
             * @brief Генерирует узлы сопряжённой сетки из заданных толщин слоёв.
             *
             * @details Узлы вычисляются как кумулятивные суммы толщин, начиная с координаты zTop.
             * Используется для построения геологически обоснованных сеток по каротажным данным.
             *
             * @param zTop      Координата верхней границы области.
             * @param thickness Вектор толщин слоёв (в порядке от верхнего к нижнему).
             * @return Вектор координат узлов сопряжённой сетки размера thickness.size() + 1.
             */
            static auto generate_dual_grid_stencils_from_steps(RealType zTop, std::vector<RealType> thickness)
            {
                thickness.insert(thickness.begin(), zTop);
                std::vector<RealType> z_stencils(thickness.size(), 0.0);
                std::partial_sum(thickness.begin(), thickness.end(), z_stencils.begin(), std::plus<RealType>());

                return z_stencils;
            }

            /**
             * @brief Генерирует равномерные узлы сопряжённой сетки по заданному отрезку.
             *
             * @param axes Отрезок, задающий начало и конец области.
             * @param n    Количество узлов (должно быть больше 1).
             * @return Вектор координат узлов сопряжённой сетки размера n.
             */
            static auto generate_dual_grid_stencils_uniform(const Segment &axes, ptrdiff_t n)
            {
                return generate_dual_grid_stencils_uniform(axes.start, axes.end, n);
            }

            /**
             * @brief Создаёт объект AxesGrid по заданному типу координат и опорным узлам сопряжённой сетки.
             *
             * @tparam CoordinateType_t Тип координатной оси (X, Z, R_CylCoord и т.д.).
             * @param stencils Координаты опорных узлов сопряжённой сетки.
             * @return Объект AxesGrid<CoordinateType_t>, построенный по заданным опорным узлам.
             */
            template <typename CoordinateType_t>
            static auto create_axes(const auto &stencils)
            {
                auto nodes{GridDual{GridDualStencils{stencils}, CoordinateType_t{}}};
                return AxesGrid<CoordinateType_t>{nodes};
            }

            /**
             * @brief Создаёт объект AxesGrid с применением измельчителя сетки.
             *
             * @details Измельчитель (Refiner_t) применяется к опорным узлам сопряжённой сетки
             * перед построением AxesGrid, что позволяет локально сгустить узлы.
             *
             * @tparam CoordinateType_t Тип координатной оси.
             * @tparam Refiner_t        Тип измельчителя сетки.
             * @param refiner  Объект измельчителя.
             * @param stencils Исходные координаты узлов сопряжённой сетки.
             * @return Объект AxesGrid<CoordinateType_t> с измельчённой сеткой.
             */
            template <typename CoordinateType_t, typename Refiner_t>
            static auto create_axes(Refiner_t&& refiner, const auto &stencils)
            {
                auto nodes{GridDual{refiner, GridDualStencils{stencils}, CoordinateType_t{}}};
                return AxesGrid<CoordinateType_t>{nodes};
            }
        };
    } // Grids
} // GPN