/**
 * @file Grids2D.hpp
 * @brief Двумерные структурированные сетки и фабрики для их создания.
 *
 * Содержит:
 * - StructuredGrid2D — шаблонная двумерная структурированная сетка;
 * - StructuredCylinderGrid2DAxisymmetric — цилиндрическая осесимметричная сетка (Z×R);
 * - StructuredXYGrid2D — декартова двумерная сетка (X×Y);
 * - CylinderGridFactory — фабрика цилиндрических сеток.
 */

#pragma once

#include <vector>
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <numbers>

#include <Eigen/Core>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateSystem.hpp>
#include <Injector/Grids/ConcreteGrids.hpp>
#include <Injector/Grids/GridsFactory.hpp>

namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Двумерная структурированная сетка.
         *
         * @details Хранит две одномерные осевые сетки (по первой и второй координатам)
         * и матрицу объёмов двумерных ячеек (произведение объёмов по каждой оси с учетом третьей симметрии по третьей координате).
         * Предоставляет методы для линейной и двухиндексной адресации узлов,
         * доступа к координатам и объёмам.
         *
         * @tparam CoordinateSystem_t Тип двумерной системы координат, удовлетворяющий
         *         концепту IStructuredGrid2D (должен предоставлять Axes1, Axes2, Dim()).
         */
        template <typename CoordinateSystem_t>
            requires IStructuredGrid2D<CoordinateSystem_t>
        struct StructuredGrid2D : public CoordinateSystem_t
        {
            static_assert(
                !std::is_same<
                    typename CoordinateSystem_t::Axes1,
                    typename CoordinateSystem_t::Axes2>::value);

            using typename CoordinateSystem_t::Axes1;
            using typename CoordinateSystem_t::Axes2;
            using CoordinateSystem = CoordinateSystem_t;

        public:
            /** @brief Тип контейнера площадей граней, нормальных к первой оси (столбец). */
            using FaceAreaAxes1 = Eigen::ArrayX<RealType>;

            /** @brief Тип контейнера площадей граней, нормальных к второй оси (строка). */
            using FaceAreaAxes2 = Eigen::Array<RealType, 1, -1>;

            /**
             * @brief Двумерная точка в пространстве первой и второй координат.
             */
            struct Point
            {
                RealType x; ///< Координата по первой оси.
                RealType y; ///< Координата по второй оси.
            };

            /**
             * @brief Возвращает общее количество контрольных объёмов сетки.
             * @return Произведение числа контрольных объёмов по первой и второй осям.
             */
            auto mesh_size() const
            {
                return first_coord().mesh_size() * second_coord().mesh_size();
            }

            /**
             * @brief Возвращает константную ссылку на осевую сетку по заданному типу оси.
             *
             * @tparam Axes_t Тип координатной оси (Axes1 или Axes2).
             * @return Константная ссылка на соответствующую осевую сетку.
             */
            template <typename Axes_t>
            const auto &coordinate() const
            {
                if constexpr (std::is_same<Axes_t, Axes1>::value)
                    return first_coord();

                if constexpr (std::is_same<Axes_t, Axes2>::value)
                    return second_coord();
            }

            /**
             * @brief Вычисляет линейный (column-major) индекс узла по двум координатным индексам.
             *
             * @details Нумерация: first — быстрый индекс (строки), second — медленный (столбцы).
             * Линейный индекс = first + second * mesh_size_first.
             *
             * @param first  Индекс узла по первой координате (0 ≤ first < mesh_size_first).
             * @param second Индекс узла по второй координате (0 ≤ second < mesh_size_second).
             * @return Линейный индекс узла в двумерной сетке.
             */
            auto to_linear(const ptrdiff_t first, const ptrdiff_t second) const
            {
                assert(first >= 0ll);
                assert(second >= 0ll);
                assert(first < first_coord().mesh_size());
                assert(second < second_coord().mesh_size());
                return first + second * first_coord().mesh_size();
            }

            /**
             * @brief Вычисляет пару координатных индексов из линейного индекса узла.
             *
             * @details Обратная операция к to_linear. Возвращает пару {id_first, id_second}.
             *
             * @param linear Линейный индекс узла (0 ≤ linear < mesh_size()).
             * @return Пара индексов: {индекс по первой оси, индекс по второй оси}.
             */
            auto to_twin(const ptrdiff_t linear) const
            {
                assert(linear >= 0ll);
                assert(linear < mesh_size());
                return {linear % first_coord().mesh_size(), linear / first_coord().mesh_size()};
            }

            /**
             * @brief Конструктор двумерной структурированной сетки.
             *
             * @details Объёмы контрольных объёмов вычисляются как внешнее произведение векторов объёмов
             * по первой и второй осям.
             *
             * @param first_coord  Одномерная осевая сетка по первой оси.
             * @param second_coord Одномерная осевая сетка по второй оси.
             */
            StructuredGrid2D(
                const AxesGrid<Axes1> &first_coord,
                const AxesGrid<Axes2> &second_coord)
                : its_first_coord{first_coord},
                  its_second_coord{second_coord},
                  its_volumes(
                      first_coord.volumes().matrix() *
                      second_coord.volumes().transpose().matrix())
            {
            }

            /**
             * @brief Возвращает координаты центра контрольного объёма по двум индексам.
             * @param id1 Индекс по первой оси.
             * @param id2 Индекс по второй оси.
             * @return Точка с координатами центра контрольного объёма.
             */
            auto coordinates(auto id1, auto id2) const
            {
                return Point{first_coord().mesh_nodes(id1), second_coord().mesh_nodes(id2)};
            }

            /**
             * @brief Возвращает объём контрольного объёма по двум индексам.
             * @param id1 Индекс по первой оси.
             * @param id2 Индекс по второй оси.
             * @return Объём контрольного объёма.
             */
            auto volume(const auto id1, const auto id2) const
            {
                return volumes()(id1, id2);
            }

            /**
             * @brief Возвращает константную ссылку на матрицу объёмов контрольных объёмов.
             * @return Двумерный массив объёмов (размер: mesh_size_first × mesh_size_second).
             */
            const auto &volumes() const
            {
                return its_volumes;
            }

            /**
             * @brief Возвращает константную ссылку на осевую сетку по первой координате.
             * @return Осевая сетка AxesGrid<Axes1>.
             */
            const auto &first_coord() const
            {
                return its_first_coord;
            }

            /**
             * @brief Возвращает константную ссылку на осевую сетку по второй координате.
             * @return Осевая сетка AxesGrid<Axes2>.
             */
            const auto &second_coord() const
            {
                return its_second_coord;
            }

        protected:
            const AxesGrid<Axes1> its_first_coord; ///< Осевая сетка по первой координате.
            const AxesGrid<Axes2> its_second_coord; ///< Осевая сетка по второй координате.
            CellVolumeContainer2D its_volumes;      ///< Матрица объёмов контрольных объёмов (nz × nr).

        public:
            using Axes1Coordinate_t = decltype(its_first_coord); ///< Тип осевой сетки по первой оси.
            using Axes2Coordinate_t = decltype(its_second_coord); ///< Тип осевой сетки по второй оси.
        };

        /**
         * @brief Двумерная цилиндрическая осесимметричная сетка (Z × R).
         *
         * @details Расширяет StructuredGrid2D<CylinderCoordinates>, добавляя:
         * - площади граней, нормальных к первой оси (face_area_axes1, по оси Z);
         * - площади граней, нормальных к второй оси (face_area_axes2, по оси R);
         * - умножение объёмов контрольного объёма на 2π для учёта осевой симметрии.
         *
         * Объёмы хранятся в виде V = V_zr * 2π, что соответствует полному объёму
         * тороидального кольца при интегрировании по углу φ от 0 до 2π.
         */
        struct StructuredCylinderGrid2DAxisymmetric
            : public StructuredGrid2D<CylinderCoordinates>
        {
            using StructuredGrid2D<CylinderCoordinates>::coordinate;

            /**
             * @brief Конструктор цилиндрической осесимметричной сетки.
             *
             * @details Вычисляет площади граней по обеим осям и умножает
             * объёмы контрольного объёма на 2π для учёта интегрирования по углу φ.
             *
             * @param first_coord  Осевая сетка по оси Z.
             * @param second_coord Осевая сетка по оси R.
             */
            StructuredCylinderGrid2DAxisymmetric(
                const AxesGrid<Axes1> &first_coord,
                const AxesGrid<Axes2> &second_coord)
                : StructuredGrid2D<CylinderCoordinates>{
                    first_coord,
                    second_coord},
                  face_area_axes1{set_axes1_area(second_coord)},
                  face_area_axes2{set_axes2_area(first_coord)}
            {
                // take axial symmetry into account,
                // multiply 2D-volumes by 2Pi
                its_volumes = its_volumes * TwoPI();
            }

            const FaceAreaAxes1 face_area_axes1; ///< Площади граней, нормальных к оси Z (по оси R), умноженные на 2π.
            const FaceAreaAxes2 face_area_axes2; ///< Площади граней, нормальных к оси R (по оси Z), умноженные на 2π.

        private:
            /**
             * @brief Вычисляет площади граней, нормальных к первой оси (Z).
             *
             * @details Площадь грани = объём кольцевого контрольного объёма по R, умноженный на 2π.
             *
             * @param second_coord Осевая сетка по оси R.
             * @return Вектор площадей граней по оси Z.
             */
            static FaceAreaAxes1 set_axes1_area(const auto &second_coord)
            {
                return FaceAreaAxes1{second_coord.volumes() * TwoPI()};
            }

            /**
             * @brief Вычисляет площади граней, нормальных к второй оси (R).
             *
             * @details Площадь грани = объём контрольного объёма по Z, умноженный на 2π.
             *
             * @param first_coord Осевая сетка по оси Z.
             * @return Вектор площадей граней по оси R.
             */
            static FaceAreaAxes2 set_axes2_area(const auto &first_coord)
            {
                return FaceAreaAxes1{first_coord.volumes() * TwoPI()};
            }

            /**
             * @brief Возвращает значение 2π.
             * @return 2π как RealType.
             */
            constexpr static RealType TwoPI()
            {
                return static_cast<RealType>(2.0 * std::numbers::pi);
            }
        };

        /**
         * @brief Двумерная декартова сетка (X × Y).
         *
         * @details Специализация StructuredGrid2D для декартовых координат.
         * Наследует конструктор базового класса.
         */
        struct StructuredXYGrid2D : public StructuredGrid2D<Cartesian2DCoordinates>
        {
            using StructuredGrid2D<Cartesian2DCoordinates>::StructuredGrid2D;
        };

        /**
         * @brief Фабрика цилиндрических двумерных сеток.
         *
         * @details Предоставляет статические методы для создания объектов
         * StructuredCylinderGrid2DAxisymmetric по заданным опорным узлам или прямоугольной области.
         * Поддерживает создание сеток с измельчением по оси Z.
         */
        struct CylinderGridFactory
        {
            /**
             * @brief Создаёт цилиндрическую сетку по прямоугольной области и числу узлов.
             *
             * @param box Прямоугольная область (axes1 — по Z, axes2 — по R).
             * @param n1  Количество узлов по первой оси (Z).
             * @param n2  Количество узлов по второй оси (R).
             * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
             */
            static auto create(const Box &box, ptrdiff_t n1, ptrdiff_t n2)
            {
                return create(GPN::Grids::Factory::generate_dual_grid_stencils_uniform(box.axes1, n1),
                              GPN::Grids::Factory::generate_dual_grid_stencils_uniform(box.axes2, n2));
            }

            /**
             * @brief Создаёт цилиндрическую сетку по заданным опорным узлам.
             *
             * @param z_stencils Опорные узлы по оси Z.
             * @param r_stencils Опорные узлы по оси R.
             * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
             */
            static auto create(const auto &z_stencils, const auto &r_stencils)
            {
                return create_cylinder_grid_2D_ptr(
                    z_stencils, r_stencils);
            }

            /**
             * @brief Создаёт цилиндрическую сетку с измельчением по оси Z.
             *
             * @tparam Refiner_t Тип политики измельчения.
             * @param refiner    Объект политики измельчения (применяется к z-опорным узлам).
             * @param z_stencils Опорные узлы по оси Z.
             * @param r_stencils Опорные узлы по оси R.
             * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
             */
            template <typename Refiner_t>
            static auto create(Refiner_t &&refiner, const auto &z_stencils, const auto &r_stencils)
            {
                return create_cylinder_grid_2D_ptr(
                    std::move(refiner),
                    z_stencils, r_stencils);
            }

        protected:
            /**
             * @internal
             * @brief Создаёт декартову квадратную сетку n×n на единичном квадрате.
             * @param n Количество узлов по каждой оси.
             * @return shared_ptr на StructuredXYGrid2D.
             */
            static auto create_cartesian_grid_2D_ptr(ptrdiff_t n)
            {
                auto stencils{Factory::generate_dual_grid_stencils_uniform(0, 1, n)};

                auto nodes{GridDual{stencils, CoordinateTypes::X{}}};

                auto x_grid{
                    AxesGrid<CoordinateTypes::X>{nodes}};

                auto y_grid{
                    AxesGrid<CoordinateTypes::Y>{nodes}};

                return std::make_shared<StructuredXYGrid2D>(x_grid, y_grid);
            }

            /**
             * @brief Внутренний метод: создаёт цилиндрическую сетку по Box и числу узлов.
             * @param box Прямоугольная область.
             * @param n1  Количество узлов по Z.
             * @param n2  Количество узлов по R.
             * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
             */
            static auto create_cylinder_grid_2D_ptr(const Box &box, ptrdiff_t n1, ptrdiff_t n2)
            {
                auto z_stencils{Factory::generate_dual_grid_stencils_uniform(box.axes1, n1)};
                auto r_stencils{Factory::generate_dual_grid_stencils_uniform(box.axes2, n2)};
                return create_cylinder_grid_2D_ptr(z_stencils, r_stencils);
            }

            /**
             * @brief Внутренний метод: создаёт цилиндрическую сетку по опорным узлам.
             * @param z_stencils Опорные узлы по Z.
             * @param r_stencils Опорные узлы по R.
             * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
             */
            static auto create_cylinder_grid_2D_ptr(const auto &z_stencils, const auto &r_stencils)
            {
                auto z_grid{Factory::create_axes<CoordinateTypes::Z>(z_stencils)};
                auto r_grid{Factory::create_axes<CoordinateTypes::R_CylCoord>(r_stencils)};

                return std::make_shared<StructuredCylinderGrid2DAxisymmetric>(z_grid, r_grid);
            }

            /**
             * @brief Внутренний метод: создаёт цилиндрическую сетку с измельчением по Z.
             *
             * @tparam Refiner_t Тип политики измельчения.
             * @param refiner    Объект политики измельчения.
             * @param z_stencils Опорные узлы по Z.
             * @param r_stencils Опорные узлы по R.
             * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
             */
            template <typename Refiner_t>
            static auto create_cylinder_grid_2D_ptr(
                Refiner_t &&refiner,
                const auto &z_stencils,
                const auto &r_stencils)
            {
                auto z_grid{Factory::create_axes<CoordinateTypes::Z>(refiner, z_stencils)};
                auto r_grid{Factory::create_axes<CoordinateTypes::R_CylCoord>(r_stencils)};

                return std::make_shared<StructuredCylinderGrid2DAxisymmetric>(z_grid, r_grid);
            }
        };

    } // Grids
} // GPN