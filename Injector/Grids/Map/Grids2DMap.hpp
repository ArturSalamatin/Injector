/**
 * @file Grids2DMap.hpp
 * @brief Eigen::Map-обёртка двумерной сетки с отступом по второй оси.
 *
 * Содержит:
 * - Grid2DMap — отображение двумерной сетки Grid2D_t, начиная с left_margin по второй оси;
 * - псевдоним CylinderGridRock — сетка породы (первые 3 ячейки по R исключены как скважина).
 *
 * Используется для создания вырезов из расчётной области без копирования данных,
 * например, для отделения ячеек скважины от ячеек коллектора.
 */

#pragma once

#include <Eigen/Core>

#include <Injector/Grids/CoordinateSystem.hpp>
#include <Injector/Grids/Map/Grids1DMap.hpp>
#include <Injector/Grids/Grids2D.hpp>

namespace GPN
{
    namespace Grids
    {
        /**
         * @brief Eigen::Map-обёртка двумерной сетки с отступом left_margin по второй оси.
         *
         * @details Предоставляет доступ к подобласти двумерной сетки Grid2D_t,
         * исключая первые left_margin ячеек по второй оси (например, ячейки скважины по R).
         * Данные не копируются — используются Eigen::Map на исходные массивы.
         *
         * Интерфейс совместим с StructuredGrid2D: предоставляет те же методы
         * first_coord(), second_coord(), to_linear(), volumes(), map(), face_area_axes1/2.
         *
         * @tparam left_margin Количество ячеек, пропускаемых с начала второй оси.
         * @tparam Grid2D_t    Тип исходной двумерной сетки (должен предоставлять Axes1, Axes2,
         *                     face_area_axes1, face_area_axes2, volumes(), first_coord(), second_coord()).
         */
        template <ptrdiff_t left_margin, typename Grid2D_t>
        struct Grid2DMap : public CoordinateSystem2D<typename Grid2D_t::Axes1, typename Grid2D_t::Axes2>
        {

        private:
            using cMarginMap2D   = Eigen::Map<const CellVolumeContainer2D>;
            using cMarginMap1D   = Eigen::Map<const typename Grid2D_t::FaceAreaAxes1>;
            using cMarginMap1D_T = Eigen::Map<const typename Grid2D_t::FaceAreaAxes2>;

        public:
            using Base = CoordinateSystem2D<typename Grid2D_t::Axes1, typename Grid2D_t::Axes2>;
            using typename Base::Axes1;
            using typename Base::Axes2;

            using OriginalGrid = Grid2D_t; ///< Тип исходной двумерной сетки.

            const static ptrdiff_t l_margin{left_margin}; ///< Отступ по второй оси (копия шаблонного параметра).

            /**
             * @brief Конструктор из shared_ptr на исходную двумерную сетку.
             *
             * @details Создаёт Eigen::Map для объёмов контрольного объёма и площадей граней,
             * начиная с left_margin по второй оси.
             * Первая координата (AxesGrid<Axes1>) не обрезается — используется полностью.
             *
             * @param grid2D shared_ptr на исходную двумерную сетку.
             */
            Grid2DMap(const cptr<Grid2D_t> grid2D)
                : grid2D{grid2D},
                  its_volumes{
                      grid2D->volumes().data() + left_margin * grid2D->first_coord().mesh_size(),
                      grid2D->first_coord().mesh_size(),
                      grid2D->second_coord().mesh_size() - left_margin},
                  its_first_coord{grid2D->first_coord()},
                  its_second_coord{AxesGridMap<Axes2, left_margin>{grid2D->second_coord()}},
                  face_area_axes1{grid2D->face_area_axes1.data() + left_margin, grid2D->face_area_axes1.size() - left_margin},
                  face_area_axes2{grid2D->face_area_axes2}
            {
            }

            /**
             * @brief Создаёт Eigen::Map на двумерное поле значений с тем же отступом left_margin.
             *
             * @details Позволяет получить подобласть поля GridNodeValues2D (например, температуры или давления)
             * для коллектора без копирования данных.
             *
             * @param field Исходное двумерное поле (размер: mesh_size_first × mesh_size_second_full).
             * @return Eigen::Map на подобласть поля (размер: mesh_size_first × (mesh_size_second - left_margin)).
             */
            auto map(const GridNodeValues2D &field) const
            {
                assert(field.rows() == grid2D->first_coord().mesh_size());
                assert(field.cols() == grid2D->second_coord().mesh_size());

                return Eigen::Map<const GridNodeValues2D>{
                    field.data() + left_margin * grid2D->first_coord().mesh_size(),
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size() - left_margin};
            }

            /**
             * @brief Возвращает объём контрольного объёма по двум индексам в отображении.
             * @param id1 Индекс по первой оси.
             * @param id2 Индекс по второй оси в отображении (0 соответствует left_margin в исходной сетке).
             * @return Объём контрольного объёма.
             */
            auto volume(const auto id1, const auto id2) const
            {
                return volumes()(id1, id2);
            }

            /**
             * @brief Возвращает константную ссылку на матрицу объёмов контрольных объёмов в отображении.
             * @return Eigen::Map на матрицу объёмов (nz × (nr - left_margin)).
             */
            const auto &volumes() const
            {
                return its_volumes;
            }

            /**
             * @brief Возвращает константную ссылку на осевую сетку по заданному типу оси.
             *
             * @tparam Axes_t Тип координатной оси (Axes1 или Axes2).
             * @return Константная ссылка на соответствующую осевую сетку (или её отображение).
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
             * @brief Вычисляет линейный (column-major) индекс узла в отображении.
             *
             * @param first  Индекс по первой оси (0 ≤ first < mesh_size_first).
             * @param second Индекс по второй оси в отображении (0 ≤ second < mesh_size_second - left_margin).
             * @return Линейный индекс узла в отображении.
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
             * @brief Возвращает константную ссылку на полную осевую сетку по первой оси.
             * @return AxesGrid<Axes1> исходной сетки (без обрезки).
             */
            const auto &first_coord() const
            {
                return its_first_coord;
            }

            /**
             * @brief Возвращает константную ссылку на отображение осевой сетки по второй оси.
             * @return AxesGridMap<Axes2, left_margin> — обрезанная сетка по второй оси.
             */
            const auto &second_coord() const
            {
                return its_second_coord;
            }

            /**
             * @brief Возвращает общее количество ячеек в отображении.
             * @return Произведение числа ячеек по первой и обрезанной второй осям.
             */
            auto mesh_size() const
            {
                return first_coord().mesh_size() * second_coord().mesh_size();
            }

            using FaceAreaAxes1 = cMarginMap1D;              ///< Тип отображения площадей граней по первой оси.
            using FaceAreaAxes2 = Grid2D_t::FaceAreaAxes2;  ///< Тип площадей граней по второй оси (без обрезки).

            const FaceAreaAxes1 face_area_axes1;   ///< Eigen::Map на площади граней по первой оси начиная с left_margin.
            const FaceAreaAxes2 &face_area_axes2;  ///< Ссылка на полный массив площадей граней по второй оси.
            const cptr<Grid2D_t> grid2D;           ///< shared_ptr на исходную двумерную сетку (удерживает время жизни).

        private:
            const AxesGrid<Axes1> &its_first_coord;            ///< Ссылка на полную осевую сетку по первой оси.
            const AxesGridMap<Axes2, left_margin> its_second_coord; ///< Отображение осевой сетки по второй оси.
            const cMarginMap2D its_volumes;                    ///< Eigen::Map на матрицу объёмов контрольных объёмов.

        public:
            using Axes1Coordinate_t = decltype(its_first_coord);  ///< Тип осевой сетки по первой оси.
            using Axes2Coordinate_t = decltype(its_second_coord); ///< Тип отображения осевой сетки по второй оси.
        };

        /**
         * @brief Отображение цилиндрической сетки для области породы.
         *
         * @details Исключает первые 3 ячейки по оси R (ячейки скважины),
         * оставляя только ячейки пласта-коллектора.
         */
        using CylinderGridRock =
            Grid2DMap<3ll, StructuredCylinderGrid2DAxisymmetric>;

    } // Grids

} // GPN