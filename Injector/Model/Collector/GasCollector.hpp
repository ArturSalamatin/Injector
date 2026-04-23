/**
 * @file GasCollector.hpp
 * @brief Свойства горной породы и граней контрольных объёмов для газового коллектора.
 * @details Определяет структуры GasRocksProps, RocksProps и RocksFaceProps,
 *          используемые при расчёте фильтрации газа в пористой среде.
 */
#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

namespace GPN
{
    namespace GasLogs
    {
        namespace Hydrodynamics
        {
            /**
             * @brief Псевдоним базового набора каротажных данных для газового коллектора.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            using BaseHydrodynamics =
                Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>;

            /**
             * @brief Псевдоним расширенного набора каротажных данных (с скин-фактором) для газа.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            using Hydrodynamics =
                Logs::Hydrodynamics::Hydrodynamics<Grid1D_t,
                                                   GasLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>>;
        } // Hydrodynamics
    } // GasLogs

    namespace GasProperties
    {
        namespace Rocks
        {
            /**
             * @brief Свойства горной породы для газового коллектора на узлах двумерной сетки.
             * @details Расширяет CommonBaseRocksProps проницаемостью по второй оси (радиальной).
             * @tparam Grid2D_t Тип двумерной сетки.
             * @tparam Base_t Тип базового набора каротажных данных.
             */
            template <typename Grid2D_t, typename Base_t /*Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>*/>
            struct GasRocksProps : public Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>
            {
                using Base = Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>;
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                /**
                 * @brief Конструктор свойств горной породы для газа.
                 * @param base_hydrodynamics Базовый набор каротажных данных.
                 * @param grid2D Двумерная сетка расчётной области.
                 */
                GasRocksProps(
                    const Base_t &base_hydrodynamics,
                    const cptr<Grid2D_t> grid2D)
                    : Base{base_hydrodynamics, grid2D},
                      permeability_axes2{Properties::FieldFactory::create(base_hydrodynamics.permeability, grid2D)}
                {
                    assert(permeability_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability_axes2.cols() == grid2D->second_coord().mesh_size());
                }

                /** @brief Проницаемость на узлах сетки по второй (радиальной) оси. */
                Properties::Permeability<Grid2D_t>
                    permeability_axes2;
            };

            /**
             * @brief Псевдоним `GasRocksProps` с конкретными типами для газового коллектора.
             * @tparam Grid2D_t Тип двумерной сетки.
             */
            template <typename Grid2D_t>
            using RocksProps = GasProperties::Rocks::GasRocksProps<
                Grid2D_t,
                GasLogs::Hydrodynamics::BaseHydrodynamics<
                    std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
        } // Rocks
    } // GasProperties

    namespace GasFaceProperties
    {
        namespace Rocks
        {
            /**
             * @brief Свойства горной породы газового коллектора на гранях контрольных объёмов.
             * @details Хранит интерполированную проницаемость на внутренних гранях
             *          по обоим направлениям двумерной сетки.
             * @tparam Grid2D_t Тип двумерной сетки.
             */
            template <typename Grid2D_t>
            struct RocksFaceProps
            {
                /**
                 * @brief Конструктор из узловых свойств горной породы.
                 * @param props Узловые свойства горной породы (mobility_axes1, permeability_axes2).
                 * @param grid2D Двумерная сетка расчётной области.
                 */
                RocksFaceProps(
                    const auto /*Properties::Rocks::BaseRocksProps<Grid2D_t, Base_t>*/ &props,
                    const cptr<Grid2D_t> grid2D)
                    : permeability{
                          FaceProperties::FaceInterpolatedFieldFactory::create(
                              props.mobility_axes1,
                              props.permeability_axes2,
                              grid2D)},
                      grid2D{grid2D}
                {
                    assert(permeability.face_vals_axes1.rows() == grid2D->first_coord().dual_size() - 2ll);
                    assert(permeability.face_vals_axes1.cols() == grid2D->second_coord().mesh_size());
                    assert(permeability.face_vals_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability.face_vals_axes2.cols() == grid2D->second_coord().dual_size() - 2ll);
                }

                /** @brief Проницаемость, интерполированная на внутренние грани контрольных объёмов. */
                const FaceProperties::Permeability<Grid2D_t> permeability;
                /** @brief Двумерная сетка расчётной области. */
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // GasFaceProperties
} // GPN