/**
 * @file LiquidCollector.hpp
 * @brief Свойства горной породы и граней контрольных объёмов для жидкостного коллектора.
 * @details Расширяет базовый набор каротажных данных сжимаемостью среды и подвижностью жидкости,
 *          предоставляет типы LiquidRocksProps и RocksFaceProps для несжимаемой фильтрации.
 */
#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

namespace GPN
{
    namespace LiquidLogs
    {
        namespace Hydrodynamics
        {
            /**
             * @brief Расширяет BaseHydrodynamics<Grid1D_t> логом сжимаемости пористой среды.
             * @details Добавляет поле medium_compressibility, необходимое для учёта упругих свойств
             *          пласта в уравнении фильтрации несжимаемой жидкости.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template<typename Grid1D_t>
            struct BaseHydrodynamics
                : public Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>
            {
                using Base = Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>;
                using Base::is_permeable;
                using Base::grid;

                /**
                 * @brief Конструктор базового набора логов для жидкости.
                 * @param core_logs Логи горной породы (проницаемость, пористость и т.д.).
                 * @param medium_compressibility_stencils Опорные значения сжимаемости среды.
                 */
                BaseHydrodynamics(
                    const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                    const auto &medium_compressibility_stencils)
                    : Base{core_logs},
                      medium_compressibility{Logs::MediumCompressibilityFactory::create(
                          medium_compressibility_stencils, core_logs.is_permeable_stencils, core_logs.grid)}
                {
                    assert(medium_compressibility_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(medium_compressibility.size() == grid.dual_nodes.size() - 1ll);
                    for (auto i{0ll}; i < is_permeable.size(); ++i)
                    {
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (medium_compressibility(i) == 0.0)));
                    }
                }

                /** @brief Лог сжимаемости пористой среды (обнуляется в непроницаемых слоях). */
                const Logs::MediumCompressibility medium_compressibility;
            };
        
            /**
             * @brief Псевдоним расширенного набора логов (с скин-фактором) для жидкостного коллектора.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template<typename Grid1D_t>
            using Hydrodynamics =
                Logs::Hydrodynamics::Hydrodynamics<Grid1D_t,
                    LiquidLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>>;
        } // LiquidHydrodynamics
    } // LiquidLogs

    namespace LiquidProperties
    {
        namespace Rocks
        {
            /**
             * @brief Свойства горной породы жидкостного коллектора на узлах двумерной сетки.
             * @details Расширяет CommonBaseRocksProps сжимаемостью среды и подвижностью жидкости
             *          по второй (радиальной) оси.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @tparam Base_t Тип базового набора логов.
             */
            template <typename Grid2D_t, typename Base_t /*Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>*/>
            struct LiquidRocksProps : public Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>
            {
                using Base = Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>;
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                /**
                 * @brief Конструктор свойств горной породы для жидкости.
                 * @param base_hydrodynamics Базовый набор логов (с полем medium_compressibility).
                 * @param fluid Свойства жидкости (вязкость).
                 * @param grid2D Двумерная сетка расчётной области.
                 */
                LiquidRocksProps(
                    const Base_t &base_hydrodynamics,
                    const PhaseProperties &fluid,
                    const cptr<Grid2D_t> grid2D)
                                    : Base{base_hydrodynamics, grid2D},
                      medium_compressibility{Properties::FieldFactory::create(base_hydrodynamics.medium_compressibility, grid2D)},
                      mobility_axes2{Properties::FieldFactory::create(base_hydrodynamics.permeability / fluid.viscosity, grid2D)}
                {
                    assert(medium_compressibility.rows() == grid2D->first_coord().mesh_size());
                    assert(medium_compressibility.cols() == grid2D->second_coord().mesh_size());
                    assert(mobility_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility_axes2.cols() == grid2D->second_coord().mesh_size());
                }

                /** @brief Сжимаемость пористой среды на узлах двумерной сетки. */
                Properties::MediumCompressibility<Grid2D_t>
                    medium_compressibility;
                /** @brief Подвижность жидкости (k/μ) по второй (радиальной) оси на узлах сетки. */
                Properties::Mobility<Grid2D_t>
                    mobility_axes2;
            };

            /**
             * @brief Псевдоним набора логов горной породы для жидкости.
             * @tparam Grid2D_t Тип двумерной сетки.
             */
            template <typename Grid2D_t>
            using RocksProps = LiquidProperties::Rocks::LiquidRocksProps<Grid2D_t,
                LiquidLogs::Hydrodynamics::BaseHydrodynamics<
                    std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
        } // Rocks
    } // LiquidProperties

    namespace LiquidFaceProperties
    {
        namespace Rocks
        {
            /**
             * @brief Свойства горной породы жидкостного коллектора на гранях контрольных объёмов.
             * @details Хранит интерполированную подвижность жидкости на внутренних гранях
             *          по обоим направлениям двумерной сетки.
             * @tparam Grid2D_t Тип двумерной сетки.
             */
            template <typename Grid2D_t>
            struct RocksFaceProps
            {
                /**
                 * @brief Конструктор из узловых свойств горной породы.
                 * @param props Узловые свойства горной породы (mobility_axes1, mobility_axes2).
                 * @param grid2D Двумерная сетка расчётной области.
                 */
                RocksFaceProps(
                    const auto /*Properties::Rocks::BaseRocksProps<Grid2D_t, Base_t>*/ &props,
                    const cptr<Grid2D_t> grid2D)
                    : mobility{
                          FaceProperties::FaceInterpolatedFieldFactory::create(
                              props.mobility_axes1,
                              props.mobility_axes2,
                              grid2D)},
                      grid2D{grid2D}
                {
                    assert(mobility.face_vals_axes1.rows() == grid2D->first_coord().dual_size()-2ll);
                    assert(mobility.face_vals_axes1.cols() == grid2D->second_coord().mesh_size());
                    assert(mobility.face_vals_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility.face_vals_axes2.cols() == grid2D->second_coord().dual_size()-2ll);
                }

                /** @brief Подвижность жидкости, интерполированная на внутренние грани контрольных объёмов. */
                const FaceProperties::Mobility<Grid2D_t> mobility;
                /** @brief Двумерная сетка расчётной области. */
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // LiquidFaceProperties
} // GPN