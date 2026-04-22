/**
 * @file FaceProperties.hpp
 * @brief Интерполяция физических свойств коллектора на грани контрольных объёмов двумерной сетки.
 * @details Содержит структуры для интерполяции скалярных полей со значений в узлах сетки на внутренние грани
 *          вдоль каждой из осей координат. Используется для построения тепло- и гидродинамических потоков.
 */
#pragma once

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateTypes.h>

#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace Logs
    {
        /**
         * @brief Вспомогательная структура для одномерной интерполяции значений свойств на грани.
         * @details Используется внутри FaceProperties::FaceInterpolator для построения значений
         *          на внутренних гранях сопряжённой сетки вдоль осей Z и R.
         */
        struct FaceInterpolator
        {
            /**
             * @brief Интерполирует значения вдоль оси Z (первая координата) на внутренние грани сопряжённой сетки.
             * @tparam Grid_t Тип одномерной сетки.
             * @param prop Значения свойства в узлах сетки (по количеству контрольных объёмов).
             * @param grid Одномерная сетка, содержащая узлы и грани.
             * @return Вектор значений свойства на внутренних гранях сопряжённой сетки.
             */
            template <typename Grid_t>
            static auto interpolate1D_z(
                const MeshNodesContainer &prop, const Grid_t &grid)
            {
                using CoordinateType_t = typename Grid_t::Axes;
                //    const auto &grid{log.grid};
                // if dual_size() == 2 --- no internal faces, only single cell exists
                assert(grid.dual_size() > 2ll);

                InternalFaceValues out(
                    grid.dual_size() - 2ll);

                for (auto id{0ll}; id < out.size(); ++id)
                    out(id) = CoordinateType_t::face_interpolator(
                        grid.mesh_nodes(id), grid.mesh_nodes(id + 1ll), grid.dual_nodes(id + 1ll), prop(id), prop(id + 1ll));

                return out;
            }

            /**
             * @brief Интерполирует значения вдоль оси R (вторая координата) на внутренние грани сопряжённой сетки.
             * @tparam Grid_t Тип одномерной сетки.
             * @param prop Значения свойства в узлах сетки (по количеству контрольных объёмов).
             * @param grid Одномерная сетка, содержащая узлы и грани.
             * @return Вектор значений свойства на внутренних гранях сопряжённой сетки.
             */
            template <typename Grid_t>
            static auto interpolate1D_r(
                const MeshNodesContainerT &prop, const Grid_t &grid)
            {
                using CoordinateType_t = typename Grid_t::Axes;
                // if dual_size() == 2 --- no internal faces, only single cell exists
                assert(grid.dual_size() > 2ll);

                InternalFaceValuesT out(
                    grid.dual_size() - 2ll);

                for (auto id{0ll}; id < out.size(); ++id)
                    out(id) = CoordinateType_t::face_interpolator(
                        grid.mesh_nodes(id), grid.mesh_nodes(id + 1ll), grid.dual_nodes(id + 1ll), prop(id), prop(id + 1ll));

                return out;
            }
        };
    } // Logs

    namespace FaceProperties
    {
        /**
         * @brief Структура для двумерной интерполяции значений свойств на грани контрольных объёмов.
         * @details Делегирует одномерную интерполяцию вдоль каждой оси структуре Logs::FaceInterpolator.
         *          Результатом является матрица значений на внутренних гранях, нормальных к соответствующей оси.
         */
        struct FaceInterpolator
        {
            /**
             * @brief Интерполирует двумерное поле на грани, нормальные к первой оси (Z).
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param prop Значения свойства в узлах двумерной сетки (матрица nz×nr).
             * @param grid Двумерная сетка.
             * @return Матрица значений на внутренних гранях, нормальных к оси Z.
             */
            template <typename Grid2D_t>
            static auto interpolate2D_z(
                const CellNodesContainer2D &prop, const Grid2D_t &grid)
            {
                // if dual_size() == 2 --- no internal faces, only single cell exists
                assert(grid.coordinate<typename Grid2D_t::Axes1>().dual_size() > 2ll);

                FluxComponentContainer out(
                    grid.coordinate<typename Grid2D_t::Axes1>().dual_size() - 2ll,
                    grid.coordinate<typename Grid2D_t::Axes2>().mesh_size());

                for (auto id{0ll}; id < out.cols(); ++id)
                    out.col(id) = Logs::FaceInterpolator::interpolate1D_z(
                        prop.col(id),
                        grid.coordinate<typename Grid2D_t::Axes1>());

                return out;
            }

            /**
             * @brief Интерполирует двумерное поле на грани, нормальные к второй оси (R).
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param prop Значения свойства в узлах двумерной сетки (матрица nz×nr).
             * @param grid Двумерная сетка.
             * @return Матрица значений на внутренних гранях, нормальных к оси R.
             */
            template <typename Grid2D_t>
            static auto interpolate2D_r(
                const CellNodesContainer2D &prop, const Grid2D_t &grid)
            {
                // if dual_size() == 2 --- no internal faces, only single cell exists
                assert(grid.coordinate<typename Grid2D_t::Axes2>().dual_size() > 2ll);

                FluxComponentContainer out(
                    grid.coordinate<typename Grid2D_t::Axes1>().mesh_size(),
                    grid.coordinate<typename Grid2D_t::Axes2>().dual_size() - 2ll);

                for (auto id{0ll}; id < out.rows(); ++id)
                    // take a row of mesh-node values
                    // and interpolate at faces to get dual-node values
                    out.row(id) = Logs::FaceInterpolator::interpolate1D_r(
                        prop.row(id),
                        grid.coordinate<typename Grid2D_t::Axes2>());

                return out;
            }
        };

        /**
         * @brief Хранит проинтерполированные значения физического поля на гранях контрольных объёмов двумерной сетки.
         * @details Содержит два контейнера: значения на гранях, нормальных к первой оси (Axes1),
         *          и значения на гранях, нормальных к второй оси (Axes2).
         * @tparam Grid_t Тип двумерной сетки.
         */
        template <typename Grid_t>
        struct FaceInterpolatedField
        {
            /**
             * @brief Конструктор из двух контейнеров значений на гранях.
             * @param face_vals_axes1 Значения на гранях, нормальных к первой оси.
             * @param face_vals_axes2 Значения на гранях, нормальных к второй оси.
             */
            FaceInterpolatedField(
                const FaceValuesContainer &face_vals_axes1,
                const FaceValuesContainer &face_vals_axes2)
                : face_vals_axes1{face_vals_axes1},
                  face_vals_axes2{face_vals_axes2}
            {
                assert(face_vals_axes2.rows() > 0ll);
                assert(face_vals_axes1.cols() > 0ll);
            }

            /** @brief Проинтерполированные значения на гранях, нормальных к первой оси (Axes1). */
            FaceValuesContainer face_vals_axes1;
            /** @brief Проинтерполированные значения на гранях, нормальных к второй оси (Axes2). */
            FaceValuesContainer face_vals_axes2;
        };

        /**
         * @brief Фабрика для создания FaceInterpolatedField из двумерного поля свойств.
         * @details Поддерживает изотропные и анизотропные среды. В изотропном случае одно и то же
         *          поле используется для интерполяции вдоль обеих осей.
         */
        struct FaceInterpolatedFieldFactory
        {
            /**
             * @brief Создаёт FaceInterpolatedField для изотропной среды из GridNodeValues2D.
             * @tparam Grid_t Тип двумерной сетки.
             * @param property Двумерное поле значений свойства в узлах сетки.
             * @param grid Указатель на двумерную сетку.
             * @return Проинтерполированное поле на гранях.
             */
            // isotropic medium
            template <typename Grid_t>
            static auto create(
                const GridNodeValues2D &property,
                const cptr<Grid_t> grid)
            {
                return create(
                    Properties::Field<Grid_t>{property, grid},
                    Properties::Field<Grid_t>{property, grid},
                    grid);
            }

            /**
             * @brief Создаёт FaceInterpolatedField для изотропной среды из Properties::Field.
             * @tparam Grid_t Тип двумерной сетки.
             * @param property Поле значений свойства.
             * @param grid Указатель на двумерную сетку.
             * @return Проинтерполированное поле на гранях.
             */
            // isotropic medium
            template <typename Grid_t>
            static auto create(
                const Properties::Field<Grid_t> &property,
                const cptr<Grid_t> grid)
            {
                return create(property, property, grid);
            }

            /**
             * @brief Создаёт FaceInterpolatedField для анизотропной среды.
             * @tparam Grid_t Тип двумерной сетки.
             * @param property_axes1 Поле значений свойства вдоль первой оси.
             * @param property_axes2 Поле значений свойства вдоль второй оси.
             * @param grid Указатель на двумерную сетку.
             * @return Проинтерполированное поле на гранях с различными значениями по осям.
             */
            // anisotropic medium
            template <typename Grid_t>
            static auto create(
                const Properties::Field<Grid_t> &property_axes1,
                const Properties::Field<Grid_t> &property_axes2,
                const cptr<Grid_t> grid)
            {
                return FaceInterpolatedField<Grid_t>{
                    FaceValuesContainer{
                        FaceInterpolator::interpolate2D_z(
                            property_axes1.values(),
                            *grid)},
                    FaceValuesContainer{
                        FaceInterpolator::interpolate2D_r(
                            property_axes2.values(),
                            *grid)}};
            }
        };

        /** @brief Псевдоним для поля теплопроводности, проинтерполированного на грани контрольных объёмов. */
        template <typename Grid_t>
        using HeatConductivity = FaceInterpolatedField<Grid_t>;

        /** @brief Псевдоним для поля теплопроводности среды, проинтерполированного на грани контрольных объёмов. */
        template <typename Grid_t>
        using MediumHeatConductivity = FaceInterpolatedField<Grid_t>;

        /** @brief Псевдоним для поля подвижности флюида, проинтерполированного на грани контрольных объёмов. */
        template <typename Grid_t>
        using Mobility = FaceInterpolatedField<Grid_t>;

        /** @brief Псевдоним для поля проницаемости, проинтерполированного на грани контрольных объёмов. */
        template <typename Grid_t>
        using Permeability = FaceInterpolatedField<Grid_t>;
    } // FaceProperties
} // GPN
