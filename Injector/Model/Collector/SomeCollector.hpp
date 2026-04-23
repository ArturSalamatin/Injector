/**
 * @file SomeCollector.hpp
 * @brief Общие типы контейнеров логов, свойств горной породы и тепловых свойств коллектора.
 * @details Содержит структуры для хранения и вычисления свойств горной породы и флюида
 *          на узлах и гранях двумерной сетки: логи, пористость, проницаемость,
 *          теплоёмкость, теплопроводность. Определяет фабрики CollectorDataFactory
 *          и CollectorHeatDataFactory для всех поддерживаемых типов флюидов.
 */
#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Completion.hpp>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/PhysicalField.hpp>
#include <Injector/Properties/FaceProperties.hpp>

namespace GPN
{
    namespace Logs
    {
        namespace Rocks
        {
            /**
             * @brief Лог признака проницаемости слоя.
             * @details Хранит бинарный вектор is_permeable: 1.0 — проницаемый слой, 0.0 — нет.
             */
            struct IsPermeableLog
            {
                /**
                 * @brief Конструктор каротажа проницаемости.
                 * @param is_permeable_stencils Опорные значения признака проницаемости.
                 * @param grid Одномерная сетка по вертикальной оси.
                 */
                IsPermeableLog(
                    const auto &is_permeable_stencils,
                    const auto &grid)
                    : is_permeable{IsPermeableFactory::create(is_permeable_stencils, grid)}
                {
                    assert(is_permeable_stencils.size() == grid.mesh_size());
                }
                /** @brief Вектор признаков проницаемости для каждого слоя (0.0 или 1.0). */
                IsPermeable is_permeable;
            };

            /**
             * @brief Агрегирует логи образца горной породы (керна).
             * @details Включает признаки проницаемости и перфорации, пористость,
             *          проницаемость и давление на внешней границе.
             *          Все поля обнуляются в непроницаемых слоях.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            struct CoreSampleLogs
            {
                /**
                 * @brief Конструктор логов керна.
                 * @param is_permeable_stencils Опорные значения признака проницаемости.
                 * @param is_perforated_stencils Опорные значения признака перфорации.
                 * @param porosity_stencils Опорные значения пористости.
                 * @param permeability_stencils Опорные значения проницаемости.
                 * @param ext_pressure_stencils Опорные значения внешнего давления.
                 * @param grid Одномерная сетка по вертикальной оси.
                 */
                CoreSampleLogs(
                    const auto &is_permeable_stencils,
                    const auto &is_perforated_stencils,
                    const auto &porosity_stencils,
                    const auto &permeability_stencils,
                    const auto &ext_pressure_stencils,
                    const Grid1D_t &grid)
                    : is_permeable{IsPermeableFactory::create(is_permeable_stencils, grid)},
                      is_perforated{IsPerforatedFactory::create(is_perforated_stencils, is_permeable_stencils, grid)},
                      permeability{PermeabilityFactory::create(permeability_stencils, is_permeable_stencils, grid)},
                      porosity{PorosityFactory::create(porosity_stencils, is_permeable_stencils, grid)},
                      ext_pressure{ExtPressureFactory::create(
                          ext_pressure_stencils, is_permeable_stencils, grid)},
                      is_permeable_stencils{is_permeable_stencils},
                      grid{grid}
                {
                    assert(is_permeable_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(porosity_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(permeability_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);

                    assert(is_permeable.size() == grid.dual_nodes.size() - 1ll);
                    assert(permeability.size() == grid.dual_nodes.size() - 1ll);
                    assert(porosity.size() == grid.dual_nodes.size() - 1ll);

                    for (auto i{0ll}; i < is_permeable.size(); ++i)
                    {
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (is_perforated(i) == 0.0) && (porosity(i) == 0.0) && (permeability(i) == 0.0) && (ext_pressure(i) == 0.0)));
                    }
                }

                /** @brief Вектор признаков проницаемости слоя (0.0 или 1.0). */
                const IsPermeable is_permeable;
                /** @brief Вектор признаков перфорации слоя (0.0 или 1.0). */
                const IsPerforated is_perforated;
                /** @brief Проницаемость горной породы по каждому слою (нулевая в непроницаемых). */
                const Permeability permeability;
                /** @brief Пористость горной породы по каждому слою (нулевая в непроницаемых). */
                const Porosity porosity;
                /** @brief Давление на внешней границе по каждому слою. */
                const ExternalPressure ext_pressure;
                /** @brief Исходные стенсильные значения признака проницаемости (сохраняются для дальнейшей обработки). */
                const LogValuesContainer is_permeable_stencils;
                /** @brief Одномерная сетка по вертикальной оси (ссылка). */
                const Grid1D_t &grid;
            };

            /**
             * @brief Логи твёрдой фазы коллектора для теплового баланса.
             * @details Хранит плотность, удельную теплоёмкость и теплопроводность скелета породы.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            struct HeatSolidLogs
            {
                HeatSolidLogs(const HeatSolidLogs &) noexcept = default;

                /**
                 * @brief Конструктор тепловых логов твёрдой фазы.
                 * @param solid_density Опорные значения плотности скелета породы.
                 * @param solid_specific_heatcapacity Опорные значения удельной теплоёмкости скелета.
                 * @param solid_heat_conductivity Опорные значения теплопроводности скелета.
                 * @param grid Одномерная сетка по вертикальной оси.
                 */
                HeatSolidLogs(
                    const auto &solid_density,
                    const auto &solid_specific_heatcapacity,
                    const auto &solid_heat_conductivity,
                    const Grid1D_t &grid)
                    : solid_density{
                          SolidDensityFactory::create(solid_density, grid)},
                      solid_specific_heatcapacity{SolidSpecificHeatCapacityFactory::create(solid_specific_heatcapacity, grid)}, solid_heat_conductivity{HeatConductivityFactory::create(solid_heat_conductivity, grid)}, solid_vol_heatcapacity{SolidVolumetricHeatCapacityFactory::create(solid_density, solid_specific_heatcapacity, grid)}, grid{grid}
                {
                    assert(solid_density.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(solid_specific_heatcapacity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(solid_heat_conductivity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);

                    assert(this->solid_density.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->solid_specific_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->solid_vol_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                }

                /** @brief Плотность скелета горной породы по каждому слою. */
                const Logs::SolidDensity solid_density;
                /** @brief Удельная теплоёмкость скелета горной породы по каждому слою. */
                const Logs::SolidSpecificHeatCapacity solid_specific_heatcapacity;
                /** @brief Теплопроводность скелета горной породы по каждому слою. */
                const Logs::HeatConductivity solid_heat_conductivity;
                /** @brief Объёмная теплоёмкость скелета горной породы (ρ * cp) по каждому слою. */
                const Logs::SolidVolumetricHeatCapacity solid_vol_heatcapacity;
                /** @brief Одномерная сетка по вертикальной оси (ссылка). */
                const Grid1D_t &grid;
            };

            /**
             * @brief Логи среды (флюид + скелет) для теплового баланса.
             * @details Расширяет HeatSolidLogs эффективными тепловыми свойствами смеси
             *          (теплопроводность и объёмная теплоёмкость насыщенной пористой среды).
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            struct HeatMediumLogs : public HeatSolidLogs<Grid1D_t>
            {
                using Base = HeatSolidLogs<Grid1D_t>;

                /**
                 * @brief Конструктор тепловых логов насыщенной пористой среды.
                 * @param core_heat_logs Логи твёрдой фазы скелета.
                 * @param porosity Пористость по каждому слою.
                 * @param fluid Флюид (предоставляет volumetric_heat_capacity и heat_conductivity).
                 */
                HeatMediumLogs(
                    const HeatSolidLogs<Grid1D_t> &core_heat_logs,
                    const Logs::Porosity &porosity,
                    const auto &fluid)
                    : Base{core_heat_logs},
                      medium_heat_conductivity{
                          HeatConductivity{
                              StepPropertyGrid{
                                  StepPropertyContainer{
                                      porosity * fluid.heat_conductivity +
                                      (1.0 - porosity) * Base::solid_heat_conductivity},
                                  Base::grid}}},
                      medium_vol_heatcapacity{
                          MediumHeatVolumetricCapacity{
                              StepPropertyGrid{
                                  StepPropertyContainer{
                                      porosity * fluid.volumetric_heat_capacity +
                                      (1.0 - porosity) * Base::solid_vol_heatcapacity},
                                  Base::grid}}}
                {
                    assert(this->medium_heat_conductivity.size() == Base::grid.dual_nodes.size() - 1ll);
                    assert(this->medium_vol_heatcapacity.size() == Base::grid.dual_nodes.size() - 1ll);
                }
                /** @brief Эффективная теплопроводность насыщенной пористой среды по каждому слою. */
                const HeatConductivity medium_heat_conductivity;
                /** @brief Объёмная теплоёмкость насыщенной пористой среды по каждому слою. */
                const MediumHeatVolumetricCapacity medium_vol_heatcapacity;
            };

            /**
             * @brief Псевдоним полного набора тепловых логов коллектора.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            using HeatLogs = HeatMediumLogs<Grid1D_t>;
        } // Rocks

        namespace Hydrodynamics
        {
            /**
             * @brief Псевдоним базового набора логов для гидродинамики
             *        (CoreSampleLogs, включает внешнее давление).
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             */
            template <typename Grid1D_t>
            using BaseHydrodynamics = Rocks::CoreSampleLogs<Grid1D_t>;

            /**
             * @brief Расширяет набор логов Base_t скин-фактором.
             * @details Скин-фактор используется при вычислении притока флюида из пласта в скважину.
             * @tparam Grid1D_t Одномерная сетка по вертикальной оси.
             * @tparam Base_t Базовый класс логов, дополняемый скин-фактором.
             */
            template <typename Grid1D_t, typename Base_t>
            struct Hydrodynamics
                : public Base_t /*BaseHydrodynamics<Grid1D_t>*/
            {
                using Base = Base_t /*BaseHydrodynamics<Grid1D_t>*/;
                using Base::is_permeable_stencils;

                /**
                 * @brief Конструктор логов с скин-фактором.
                 * @param base_hydrodynamics Базовый набор логов.
                 * @param skin_stencils Опорные значения скин-фактора.
                 */
                Hydrodynamics(
                    const Base &base_hydrodynamics,
                    const auto &skin_stencils)
                    : Base{base_hydrodynamics},
                      skin{SkinFactory::create(skin_stencils, base_hydrodynamics.is_permeable_stencils, base_hydrodynamics.grid)},
                      grid{base_hydrodynamics.grid}
                {
                    assert(is_permeable_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(skin_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(skin.size() == grid.dual_nodes.size() - 1ll);
                }

                /** @brief Скин-фактор по каждому проницаемому слою. */
                const SkinFactor skin;
                /** @brief Одномерная сетка по вертикальной оси (ссылка). */
                const Grid1D_t &grid;
            };
        } // Hydrodynamics
    } // Logs

    namespace Properties
    {
        namespace Rocks
        {
            /**
             * @brief Пористость и проницаемость коллектора на узлах двумерной сетки.
             * @details Используется как вспомогательный агрегат при конструировании
             *          более сложных фабрик свойств.
             * @tparam Grid2D_rocks_t Тип двумерной сетки горной породы.
             */
            template <typename Grid2D_rocks_t>
            struct CollectorPorosityPermeability
            {
                using Grid1D_t = std::decay_t<typename Grid2D_rocks_t::Axes1Coordinate_t>;

                /** @brief Проницаемость горной породы на узлах двумерной сетки. */
                const Properties::Permeability<Grid2D_rocks_t> permeability;
                /** @brief Пористость горной породы на узлах двумерной сетки. */
                const Properties::Porosity<Grid2D_rocks_t> porosity;
                /** @brief Двумерная сетка горной породы. */
                const cptr<Grid2D_rocks_t> grid2D;

                /**
                 * @brief Конструктор из логов.
                 * @param core_logs Логи горной породы.
                 * @param grid2D Двумерная сетка горной породы.
                 */
                CollectorPorosityPermeability(
                    const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                    const cptr<Grid2D_rocks_t> grid2D)
                    : permeability{
                          FieldFactory::create(
                              core_logs.permeability,
                              grid2D)},
                      porosity{FieldFactory::create(core_logs.porosity, grid2D)}, grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

                    assert(permeability.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability.cols() == grid2D->second_coord().mesh_size());
                }
            };

            /**
             * @brief Базовые свойства горной породы на узлах двумерной сетки.
             * @details Хранит подвижность по первой оси (инициализируется нулями),
             *          пористость и копию исходного набора логов.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @tparam Base_t Тип набора логов.
             */
            template <typename Grid2D_t, typename Base_t>
            struct CommonBaseRocksProps
            {
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                /** @brief Подвижность флюида по первой (вертикальной) оси (инициализируется нулями). */
                Properties::Mobility<Grid2D_t>
                    mobility_axes1;

                /** @brief Пористость горной породы на узлах двумерной сетки. */
                Properties::Porosity<Grid2D_t> porosity;

                /** @brief Двумерная сетка расчётной области. */
                const cptr<Grid2D_t> grid2D;

                /** @brief Копия базового набора логов. */
                const Base_t base_hydrodynamics;

                /**
                 * @brief Конструктор базовых свойств горной породы.
                 * @param base_hydrodynamics Базовый набор логов.
                 * @param grid2D Двумерная сетка расчётной области.
                 */
                CommonBaseRocksProps(
                    const Base_t &base_hydrodynamics,
                    const cptr<Grid2D_t> grid2D)
                    : base_hydrodynamics{base_hydrodynamics},
                      mobility_axes1{
                          GridNodeValues2D::Zero(
                              grid2D->first_coord().mesh_size(),
                              grid2D->second_coord().mesh_size()),
                          grid2D},
                      porosity{FieldFactory::create(base_hydrodynamics.porosity, grid2D)},
                      grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

                    assert(mobility_axes1.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility_axes1.cols() == grid2D->second_coord().mesh_size());
                    assert(mobility_axes1.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility_axes1.cols() == grid2D->second_coord().mesh_size());
                }
            };

            /**
             * @brief Тепловые свойства насыщенной пористой среды на узлах двумерной сетки.
             * @details Хранит объёмные теплоёмкости (среды и скелета) и теплопроводности
             *          по двум осям. Поддерживает метод apply_well для задания свойств скважинных колонок.
             * @tparam Grid2D_t Тип двумерной сетки.
             */
            template <typename Grid2D_t>
            struct HeatProps
            {
                /**
                 * @brief Конструктор из набора логов.
                 * @param logs Набор тепловых логов (HeatMediumLogs).
                 * @param grid2D Двумерная сетка.
                 */
                HeatProps(
                    const auto &logs,
                    const cptr<Grid2D_t> grid2D)
                    : HeatProps{
                          logs.medium_vol_heatcapacity,
                          logs.medium_heat_conductivity,
                          logs.solid_vol_heatcapacity,
                          grid2D}
                {
                }

                /**
                 * @brief Конструктор из набора логов.
                 * @param medium_vol_heatcapacity Лог объёмной теплоёмкости среды.
                 * @param heat_conductivity Лог теплопроводности.
                 * @param solid_vol_heatcapacity Лог объёмной теплоёмкости скелета.
                 * @param grid2D Двумерная сетка.
                 */
                HeatProps(
                    const Logs::MediumHeatVolumetricCapacity &medium_vol_heatcapacity,
                    const Logs::HeatConductivity &heat_conductivity,
                    const Logs::SolidVolumetricHeatCapacity &solid_vol_heatcapacity,
                    const cptr<Grid2D_t> grid2D)
                    : HeatProps{
                          FieldFactory::create(medium_vol_heatcapacity, grid2D),
                          FieldFactory::create(heat_conductivity, grid2D),
                          FieldFactory::create(solid_vol_heatcapacity, grid2D),
                          grid2D}
                {
                }

                /**
                 * @brief Основной конструктор из двумерных массивов Properties.
                 * @param a_medium_vol_heatcapacity Объёмная теплоёмкость среды на узлах сетки.
                 * @param a_medium_heat_conductivity Теплопроводность среды на узлах сетки.
                 * @param a_solid_vol_heatcapacity Объёмная теплоёмкость скелета на узлах сетки.
                 * @param grid2D Двумерная сетка.
                 */
                HeatProps(
                    const MediumHeatVolumetricCapacity<Grid2D_t> &a_medium_vol_heatcapacity,
                    const MediumHeatConductivity<Grid2D_t> &a_medium_heat_conductivity,
                    const SolidHeatVolumetricCapacity<Grid2D_t> &a_solid_vol_heatcapacity,
                    const cptr<Grid2D_t> grid2D)
                    : medium_vol_heatcapacity{a_medium_vol_heatcapacity},
                      medium_heat_conductivity_axes1{a_medium_heat_conductivity},
                      medium_heat_conductivity_axes2{a_medium_heat_conductivity},
                      solid_vol_heatcapacity{a_solid_vol_heatcapacity},
                      grid2D{grid2D}
                {
                }

                /**
                 * @brief Устанавливает тепловые свойства скважинных колонок.
                 * @details Перезаписывает значения для первых трёх столбцов сетки
                 *          (флюид внутри трубы, обсадная колонна, цементный камень).
                 * @tparam Completion_t Тип описания скважинной конструкции (Completion).
                 * @param completion Описание скважинной конструкции.
                 */
                template <
                    typename Completion_t>
                void apply_well(
                    const Completion_t &completion)
                {
#pragma region SET-HEAT-CAPACITY
                    // first column -- inside the tube, contains only water
                    medium_vol_heatcapacity.col(0ll) =
                        completion.flow().volumetric_heat_capacity() *
                        completion.flow().area() /
                        grid2D->face_area_axes1(0ll);
                    // second column -- from tube inner radius to column outer radius
                    medium_vol_heatcapacity.col(1ll) =
                        completion.casing_volumetric_heat_capacity() *
                        completion.casing_area() /
                        grid2D->face_area_axes1(1ll);
                    // third column -- cement cross-section
                    medium_vol_heatcapacity.col(2ll) =
                        completion.cement_volumetric_heat_capacity();
#pragma region SET-SOLID-HEAT-CAPACITY
                    // first column -- inside the tube, contains only water
                    solid_vol_heatcapacity.col(0ll) = 0.0;
                    // second column -- from tube inner radius to column outer radius
                    solid_vol_heatcapacity.col(1ll) = medium_vol_heatcapacity.col(1ll);
                    // third column -- cement cross-section
                    solid_vol_heatcapacity.col(2ll) = medium_vol_heatcapacity.col(2ll);
#pragma endregion
#pragma endregion
#pragma region SET-HEAT-CONDUCTIVITY
                    // heat conductivity of flowing water in r-direction is infinite
                    this->medium_heat_conductivity_axes2.col(0ll) =
                        std::numeric_limits<RealType>::infinity();
                    // put values for cementOuter at medium_vol_heatcapacity.col(1ll).
                    // CementOuter is a part of col(1ll)
                    //    const auto &grid_r = grid2D->second_coord;
                    const auto &sandface = completion.back();
                    medium_heat_conductivity_axes2.col(2ll) =
                        sandface.heat_conductivity();
                    // r_{1/2} is fixed at HeatFaceProps container

                    // interpolate verticle heat conductivity:
                    // (1) modify water heat conductivity in col(0ll)
                    const auto &flow = completion.front();
                    medium_heat_conductivity_axes1.col(0ll) =
                        flow.heat_conductivity() *
                        flow.area() / grid2D->face_area_axes1(0ll);
                    // (2) set casing heat conductivity in col(1ll)
                    medium_heat_conductivity_axes1.col(1ll) =
                        completion.integral_vertical_casing_heat_conductivity() *
                        completion.casing_area() / grid2D->face_area_axes1(1ll);
                    // (3) set cement heat conductivity in col(2ll)
                    medium_heat_conductivity_axes1.col(2ll) =
                        completion.integral_vertical_cement_heat_conductivity() *
                        completion.cement_area() / grid2D->face_area_axes1(2ll);
#pragma endregion
                }

                /** @brief Объёмная теплоёмкость насыщенной пористой среды на узлах сетки. */
                Properties::MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;
                /** @brief Объёмная теплоёмкость скелета горной породы на узлах сетки. */
                Properties::SolidHeatVolumetricCapacity<Grid2D_t> solid_vol_heatcapacity;
                /** @brief Теплопроводность ортотропной среды по первой (вертикальной) оси. */
                Properties::MediumHeatConductivity<Grid2D_t>
                    medium_heat_conductivity_axes1;
                /** @brief Теплопроводность ортотропной среды по второй (радиальной) оси. */
                Properties::MediumHeatConductivity<Grid2D_t>
                    medium_heat_conductivity_axes2;
                /** @brief Двумерная сетка расчётной области. */
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // Properties

    namespace FaceProperties
    {
        namespace Rocks
        {
            /**
             * @brief Проницаемость коллектора, интерполированная на грани контрольных объёмов.
             * @details Обнуляет проницаемость по первой (вертикальной) оси и использует
             *          узловую проницаемость по второй (радиальной) оси.
             * @tparam Grid2D_rocks_t Тип двумерной сетки горной породы.
             */
            template <typename Grid2D_rocks_t>
            struct CollectorFacePermeability
            {
                using Grid1D_t = std::decay_t<typename Grid2D_rocks_t::Axes1Coordinate_t>;

                /** @brief Проницаемость на внутренних гранях контрольных объёмов. */
                const FaceProperties::Permeability<Grid2D_rocks_t> permeability;
                /** @brief Двумерная сетка горной породы. */
                const cptr<Grid2D_rocks_t> grid2D;

                /**
                 * @brief Конструктор из узловой проницаемости.
                 * @param permeability Проницаемость на узлах сетки (axes1 обнуляется).
                 * @param grid2D Двумерная сетка горной породы.
                 */
                CollectorFacePermeability(
                    const Properties::Permeability<Grid2D_rocks_t> &
                        permeability,
                    const cptr<Grid2D_rocks_t> grid2D)
                    : permeability{
                          FaceInterpolatedFieldFactory::create(
                              0.0*permeability,
                              permeability,
                              grid2D)},
                      grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

                    assert(permeability.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability.cols() == grid2D->second_coord().mesh_size());

                    auto perm_axes1 = const_cast<FaceProperties::Permeability<Grid2D_rocks_t> &>(this->permeability).face_vals_axes1;
                    perm_axes1 = perm_axes1.rowwise() * grid2D->second_coord().volumes().transpose();
                    auto perm_axes2 = const_cast<FaceProperties::Permeability<Grid2D_rocks_t> &>(this->permeability).face_vals_axes2;
                    perm_axes2 = perm_axes2.colwise() * grid2D->first_coord().volumes();
                }
            };

            /**
             * @brief Теплопроводность пористой среды на внутренних гранях контрольных объёмов.
             * @details Хранит интерполированную теплопроводность и поддерживает метод apply_well
             *          для замены значений в первых двух столбцах радиальной оси (скважина).
             * @tparam Grid2D_t Тип двумерной сетки.
             */
            template <typename Grid2D_t>
            struct HeatFaceProps
            {
                /**
                 * @brief Конструктор из узловых тепловых свойств.
                 * @param props Узловые тепловые свойства (HeatProps).
                 * @param grid2D Двумерная сетка расчётной области.
                 */
                HeatFaceProps(
                    const Properties::Rocks::HeatProps<Grid2D_t> &props,
                    const cptr<Grid2D_t> grid2D)
                    : medium_heat_conductivity{
                          FaceProperties::FaceInterpolatedFieldFactory::create(
                              props.medium_heat_conductivity_axes1,
                              props.medium_heat_conductivity_axes2,
                              grid2D)},
                      grid2D{grid2D}
                {
                }

                /**
                 * @brief Устанавливает теплопроводность в колонках скважины.
                 * @details Заменяет значения для первых двух граней по второй оси (скважина):
                 *          col(0) — грань между флюидом и обсадной колонной,
                 *          col(1) — грань между обсадной колонной и цементом.
                 * @tparam Completion_t Тип описания скважинной конструкции.
                 * @param completion Описание скважинной конструкции.
                 */
                template <
                    typename Completion_t>
                void apply_well(
                    const Completion_t &completion)
                {
                    using namespace std;
                    const auto &grid_r{grid2D->second_coord()};
                    const auto r1{completion.radial_node_position()};
                    const auto &grid_z{grid2D->first_coord()};

#pragma region SET-HEAT-CONDUCTIVITY
                    const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(r1)};
                    medium_heat_conductivity.face_vals_axes2.col(0ll) =
                        1 / zeta_0;
                    const auto zeta_02{completion.zeta_02(grid_r.mesh_nodes(2ll))};
                    medium_heat_conductivity.face_vals_axes2.col(1ll) =
                        1 / (zeta_02 - zeta_0);
#pragma endregion
                }

                /** @brief Теплопроводность среды на внутренних гранях контрольных объёмов. */
                FaceProperties::MediumHeatConductivity<Grid2D_t> medium_heat_conductivity;
                /** @brief Двумерная сетка расчётной области. */
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // FaceProperties

    /**
     * @brief Первичный шаблон фабрики гидродинамических данных коллектора (не специализирован).
     * @tparam Gas_t Тип флюида.
     * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
     */
    template <typename Gas_t, typename Grid2D_Rocks_t>
    struct CollectorDataFactory
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = Gas_t;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/);
    };

    /**
     * @brief Специализация фабрики для флюида типа PhasePropertiesJT (слабосжимаемый с Джоулем–Томсоном).
     * @details Вычисляет проницаемость и подвижность на гранях контрольных объёмов
     *          для несжимаемой жидкости с постоянными свойствами.
     * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
     */
    template <typename Grid2D_Rocks_t>
    struct CollectorDataFactory<GPN::PhasePropertiesJT, Grid2D_Rocks_t>
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = GPN::PhasePropertiesJT;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::MediumCompressibility &medium_compressibility,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : core_logs{core_logs},
              medium_compressibility{medium_compressibility},
              gas{gas},
              first_coord_size{grid2D_rocks->first_coord().mesh_size()},
              second_coord_size{grid2D_rocks->second_coord().mesh_size()},
              permeability_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create permeability in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                  .rowwise() *
                              grid2D_rocks->face_area_axes1.transpose(),
                          grid2D_rocks},
                      // create permeability in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                                  .colwise() *
                              grid2D_rocks->face_area_axes2.transpose(),
                          grid2D_rocks},
                      grid2D_rocks)},
              mobility_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create axes1 mobility = k*mu in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                            //   .rowwise() *
                            //       grid2D_rocks->face_area_axes1.transpose()
                              / gas.viscosity,
                          grid2D_rocks},
                      // create axes2 mobility = k*mu in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                            //  .colwise() *
                            //     grid2D_rocks->face_area_axes2.transpose()
                              / gas.viscosity,
                          grid2D_rocks},
                      grid2D_rocks)},
              grid2D_rocks{grid2D_rocks}
        {
        }

        /// @brief Возвращает поле пористости коллектора (реплика 1D-каротажа по второй оси).
        const auto porosity_field() const
        {
            return core_logs.porosity.log_vals.replicate(1ll, second_coord_size);
        }
        /// @brief Возвращает объёмы контрольных объёмов двумерной сетки.
        const auto &volume_field() const
        {
            return grid2D_rocks.volumes();
        }
        /// @brief Возвращает поле сжимаемости среды (реплика 1D-каротажа по второй оси).
        const auto medium_compressibility_field() const
        {
            return medium_compressibility.log_vals.replicate(1ll, second_coord_size);
        }
        /// @brief Возвращает поле проницаемости коллектора (реплика 1D-каротажа по второй оси).
        const auto permeability_field() const
        {
            return core_logs.permeability.log_vals.replicate(1ll, second_coord_size);
        }

        /// @brief Возвращает проницаемость * площадь грани по первой оси.
        const auto &permeability_face_area_axes1() const
        {
            return permeability_area_face.face_vals_axes1;
        }
        /// @brief Возвращает проницаемость * площадь грани по второй оси.
        const auto &permeability_face_area_axes2() const
        {
            return permeability_area_face.face_vals_axes2;
        }

        /// @brief Возвращает подвижность жидкости на гранях контрольных объёмов по обоим направлениям.
        const auto &laplace_factor() const
        {
            return mobility_area_face;
        }
        /// @brief Возвращает подвижность * площадь грани по первой оси.
        const auto &laplace_factor_axes_1() const
        {
            const auto &out{mobility_area_face.face_vals_axes1};
            const auto &axes2_area{grid2D_rocks->second_coord().volumes()};
            const auto &axes1_nodes{grid2D_rocks->first_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) == 0.0 /*axes2_area(col)* permeability_log()(row)/(axes1_nodes(col)-axes1_nodes(col-1ll))*/);
                }
            }

            return mobility_area_face.face_vals_axes1;
        }
        /// @brief Возвращает подвижность * площадь грани по второй оси.
        const auto &laplace_factor_axes_2() const
        {
            const auto &out{mobility_area_face.face_vals_axes2};
            const auto &axes1_area{grid2D_rocks->first_coord().volumes()};
            const auto &axes2_nodes{grid2D_rocks->second_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) ==
                           axes1_area(row) * permeability_log()(row) / fluid.viscosity /
                               std::log(axes2_nodes(col) / axes2_nodes(col - 1ll)));
                }
            }

            return mobility_area_face.face_vals_axes2;
        }
        /// @brief Возвращает ссылку на флюид.
        const auto &fluid() const
        {
            return gas;
        }

        /// @brief Возвращает каротаж проницаемости коллектора.
        const auto &permeability_log() const
        {
            return core_logs.permeability;
        }
        /// @brief Возвращает каротаж пористости коллектора.
        const auto &porosity_log() const
        {
            return core_logs.porosity;
        }
        /// @brief Возвращает каротаж признака проницаемости слоёв.
        const auto &is_permeable_log() const
        {
            return core_logs.is_permeable;
        }
        /// @brief Возвращает каротаж давления на внешней границе коллектора.
        const auto &ext_pressure_log() const
        {
            return core_logs.ext_pressure;
        }

    protected:
        const ptrdiff_t first_coord_size, second_coord_size;
        const Logs::MediumCompressibility medium_compressibility;
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
        FaceProperties::Permeability<Grid2D_Rocks_t> permeability_area_face;
        FaceProperties::Mobility<Grid2D_Rocks_t> mobility_area_face;
        const fluid_type &gas;
        const cptr<Grid2D_Rocks_t> grid2D_rocks;
    };

    /**
     * @brief Специализация фабрики для газа с постоянными свойствами (PointGas).
     * @details Вычисляет проницаемость и массовую подвижность на гранях контрольных объёмов
     *          для газа с постоянными скалярными свойствами.
     * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
     */
    template <typename Grid2D_Rocks_t>
    struct CollectorDataFactory<PhasePointProperties::PointGas, Grid2D_Rocks_t>
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = PhasePointProperties::PointGas;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : core_logs{core_logs},
              gas{gas},
              first_coord_size{grid2D_rocks->first_coord().mesh_size()},
              second_coord_size{grid2D_rocks->second_coord().mesh_size()},
              permeability_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create permeability in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                  .rowwise() *
                              grid2D_rocks->face_area_axes1.transpose(),
                          grid2D_rocks},
                      // create permeability in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                                  .colwise() *
                              grid2D_rocks->face_area_axes2.transpose(),
                          grid2D_rocks},
                      grid2D_rocks)},
              mass_mobility_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create mass mobility = k*rho/mu*S in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                    .rowwise() *
                              grid2D_rocks->second_coord().volumes().transpose() *
                              gas.K(nullptr, nullptr),
                          grid2D_rocks},
                      // create mass mobility = k*rho/mu*S in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size()).colwise() *
                              grid2D_rocks->first_coord().volumes() *
                              gas.K(nullptr, nullptr),
                          grid2D_rocks},
                      grid2D_rocks)},
              grid2D_rocks{grid2D_rocks}
        {
        }

        /// @brief Возвращает поле пористости коллектора (реплика 1D-каротажа по второй оси).
        const auto porosity_field() const
        {
            return core_logs.porosity.log_vals.replicate(1ll, second_coord_size);
        }
        /// @brief Возвращает объёмы контрольных объёмов двумерной сетки.
        const auto &volume_field() const
        {
            return grid2D_rocks.volumes();
        }
        /// @brief Возвращает скалярное значение dρ/dP для газа с постоянными свойствами.
        const RealType medium_compressibility_field() const
        {
            return gas.density.D_DP(nullptr, nullptr);
        }
        /// @brief Возвращает поле проницаемости коллектора (реплика 1D-каротажа по второй оси).
        const auto permeability_field() const
        {
            return core_logs.permeability.log_vals.replicate(1ll, second_coord_size);
        }

        /// @brief Возвращает проницаемость * площадь грани по первой оси.
        const auto &permeability_face_area_axes1() const
        {
            return permeability_area_face.face_vals_axes1;
        }
        /// @brief Возвращает проницаемость * площадь грани по второй оси.
        const auto &permeability_face_area_axes2() const
        {
            return permeability_area_face.face_vals_axes2;
        }

        /// @brief Возвращает массовую подвижность на гранях контрольных объёмов по обоим направлениям.
        const auto &laplace_factor() const
        {
            return mass_mobility_area_face;
        }
        /// @brief Возвращает массовую подвижность * площадь грани по первой оси.
        const auto &laplace_factor_axes_1() const
        {
            const auto &out{mass_mobility_area_face.face_vals_axes1};
            const auto &axes2_area{grid2D_rocks->second_coord().volumes()};
            const auto &axes1_nodes{grid2D_rocks->first_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) == 0.0 /*axes2_area(col)* permeability_log()(row)/(axes1_nodes(col)-axes1_nodes(col-1ll))*/);
                }
            }

            return mass_mobility_area_face.face_vals_axes1;
        }
        /// @brief Возвращает массовую подвижность * площадь грани по второй оси.
        const auto &laplace_factor_axes_2() const
        {
            const auto &out{mass_mobility_area_face.face_vals_axes2};
            const auto &axes1_area{grid2D_rocks->first_coord().volumes()};
            const auto &axes2_nodes{grid2D_rocks->second_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) ==
                           gas.K(nullptr, nullptr) * axes1_area(row) * permeability_log()(row) /
                               std::log(axes2_nodes(col) / axes2_nodes(col - 1ll)));
                }
            }

            return mass_mobility_area_face.face_vals_axes2;
        }
        /// @brief Возвращает ссылку на флюид.
        const auto &fluid() const
        {
            return gas;
        }

        /// @brief Возвращает каротаж проницаемости коллектора.
        const auto &permeability_log() const
        {
            return core_logs.permeability;
        }
        /// @brief Возвращает каротаж пористости коллектора.
        const auto &porosity_log() const
        {
            return core_logs.porosity;
        }
        /// @brief Возвращает каротаж признака проницаемости слоёв.
        const auto &is_permeable_log() const
        {
            return core_logs.is_permeable;
        }

    protected:
        const ptrdiff_t first_coord_size, second_coord_size;
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
        FaceProperties::Permeability<Grid2D_Rocks_t> permeability_area_face;
        FaceProperties::Mobility<Grid2D_Rocks_t> mass_mobility_area_face;
        const fluid_type &gas;
        const cptr<Grid2D_Rocks_t> grid2D_rocks;
    };

    /**
     * @brief Специализация фабрики для газа с переменными свойствами (FieldGas).
     * @details Вычисляет лапласовый коэффициент фильтрации k*K(T,P) на гранях
     *          контрольных объёмов с учётом текущих полей температуры и давления.
     * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
     */
    template <typename Grid2D_Rocks_t>
    struct CollectorDataFactory<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = PhaseFieldProperties::FieldGas;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            const GPN::GridNodeValues2D &overall_temperature,
            const GPN::GridNodeValues2D &overall_pressure)
            : core_logs{core_logs},
              gas{gas},
              first_coord_size{grid2D_rocks->first_coord().mesh_size()},
              second_coord_size{grid2D_rocks->second_coord().mesh_size()},
              permeability_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create permeability in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                  .rowwise() *
                              grid2D_rocks->face_area_axes1.transpose(),
                          grid2D_rocks},
                      // create permeability in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                                  .colwise() *
                              grid2D_rocks->face_area_axes2.transpose(),
                          grid2D_rocks},
                      grid2D_rocks)},
              overall_temperature{overall_temperature},
              overall_pressure{overall_pressure},
              collector_temperature{grid2D_rocks->map(overall_temperature)},
              collector_pressure{grid2D_rocks->map(overall_pressure)},
              grid2D_rocks{grid2D_rocks}
        {
        }

        /// @brief Возвращает поле пористости коллектора (реплика 1D-каротажа по второй оси).
        const auto porosity_field() const
        {
            return core_logs.porosity.log_vals.replicate(1ll, second_coord_size);
        }
        /// @brief Возвращает объёмы контрольных объёмов двумерной сетки.
        const auto &volume_field() const
        {
            return grid2D_rocks.volumes();
        }
        /// @brief Возвращает поле dρ/dP по текущим T и P на узлах коллектора.
        const GridNodeValues2D medium_compressibility_field() const
        {
            return gas.density.D_DP(
                FieldTD::T{collector_temperature},
                FieldTD::P{collector_pressure});
        }
        /// @brief Возвращает поле проницаемости коллектора (реплика 1D-каротажа по второй оси).
        const auto permeability_field() const
        {
            return core_logs.permeability.log_vals.replicate(1ll, second_coord_size);
        }

        /// @brief Возвращает проницаемость * площадь грани по первой оси.
        const auto &permeability_face_area_axes1() const
        {
            return permeability_area_face.face_vals_axes1;
        }
        /// @brief Возвращает проницаемость * площадь грани по второй оси.
        const auto &permeability_face_area_axes2() const
        {
            return permeability_area_face.face_vals_axes2;
        }

        /// @brief Возвращает лапласовый коэффициент k*K(T,P) на гранях по обоим направлениям.
        const auto laplace_factor() const
        {
            const FieldTD::T T1{(collector_temperature.topRows(first_coord_size - 1ll) +
                                 collector_temperature.bottomRows(first_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P1{(collector_pressure.topRows(first_coord_size - 1ll) +
                                 collector_pressure.bottomRows(first_coord_size - 1ll)) /
                                2.0};

            const FieldTD::T T2{(collector_temperature.leftCols(second_coord_size - 1ll) +
                                 collector_temperature.rightCols(second_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P2{(collector_pressure.leftCols(second_coord_size - 1ll) +
                                 collector_pressure.rightCols(second_coord_size - 1ll)) /
                                2.0};

            return FaceProperties::Mobility<Grid2D_Rocks_t>{
                permeability_face_area_axes1() * gas.K(T1, P1),
                permeability_face_area_axes2() * gas.K(T2, P2),
                grid2D_rocks};
        }
        /// @brief Возвращает лапласовый коэффициент k*K(T,P) * площадь грани по первой оси.
        const auto &laplace_factor_axes_1() const
        {
            const FieldTD::T T1{(collector_temperature.topRows(first_coord_size - 1ll) +
                                 collector_temperature.bottomRows(first_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P1{(collector_pressure.topRows(first_coord_size - 1ll) +
                                 collector_pressure.bottomRows(first_coord_size - 1ll)) /
                                2.0};
            return permeability_face_area_axes1() * gas.K(T1, P1);
        }
        /// @brief Возвращает лапласовый коэффициент k*K(T,P) * площадь грани по второй оси.
        const auto &laplace_factor_axes_2() const
        {
            const FieldTD::T T2{(collector_temperature.leftCols(second_coord_size - 1ll) +
                                 collector_temperature.rightCols(second_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P2{(collector_pressure.leftCols(second_coord_size - 1ll) +
                                 collector_pressure.rightCols(second_coord_size - 1ll)) /
                                2.0};
            return permeability_face_area_axes2() * gas.K(T2, P2);
        }

        /// @brief Возвращает ссылку на флюид.
        const auto &fluid() const
        {
            return gas;
        }

        /// @brief Возвращает каротаж проницаемости коллектора.
        const auto &permeability_log() const
        {
            return core_logs.permeability;
        }
        /// @brief Возвращает каротаж пористости коллектора.
        const auto &porosity_log() const
        {
            return core_logs.porosity;
        }
        /// @brief Возвращает каротаж признака проницаемости слоёв.
        const auto &is_permeable_log() const
        {
            return core_logs.is_permeable;
        }

    protected:
        const ptrdiff_t first_coord_size, second_coord_size;
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
        FaceProperties::Permeability<Grid2D_Rocks_t> permeability_area_face;
        const GPN::GridNodeValues2D &overall_temperature;
        const GPN::GridNodeValues2D &overall_pressure;
        const cMapGridNodeValues2D collector_temperature;
        const cMapGridNodeValues2D collector_pressure;
        const fluid_type &gas;
        const cptr<Grid2D_Rocks_t> grid2D_rocks;
    };

    /**
     * @brief Базовая фабрика тепловых данных коллектора.
     * @details Хранит пористость, объёмную теплоёмкость и теплопроводность скелета породы
     *          на узлах двумерной сетки. Инициализирует значения для скважинных колонок
     *          (флюид, обсадная труба, цементный камень).
     * @tparam Grid2D_t Тип двумерной сетки.
     */
    template <typename Grid2D_t>
    struct BaseCollectorHeatDataFactory
    {
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

        /**
         * @brief Конструктор базовой фабрики тепловых данных.
         * @tparam Completion_t Тип описания скважинной конструкции.
         * @param core_logs Логи горной породы.
         * @param core_heat_logs Тепловые каротажные данные скелета породы.
         * @param completion Описание скважинной конструкции.
         * @param grid2D Двумерная сетка расчётной области.
         */
        template <typename Completion_t>
        BaseCollectorHeatDataFactory(
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
            : core_logs{core_logs},
              core_heat_logs{core_heat_logs},
              grid2D{grid2D},
              porosity{make_porosity_field(core_logs, grid2D), grid2D},
              solid_vol_heatcapacity{make_solid_vol_heatcapacity(core_heat_logs, completion, grid2D), grid2D},
              solid_heat_conductivity_axes1{make_solid_heat_conductivity_axes1(core_heat_logs, completion, grid2D), grid2D},
              solid_heat_conductivity_axes2{make_solid_heat_conductivity_axes2(core_heat_logs, completion, grid2D), grid2D},
              flow{completion.flow()}
        {
        }

        /** @brief Ссылка на каротажные данные горной породы. */
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs;
        /** @brief Ссылка на тепловые каротажные данные скелета породы. */
        const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs;
        /** @brief Пористость горной породы на узлах двумерной сетки. */
        const Properties::Porosity<Grid2D_t> porosity;
        /** @brief Объёмная теплоёмкость скелета породы на узлах сетки. */
        const Properties::SolidHeatVolumetricCapacity<Grid2D_t> solid_vol_heatcapacity;
        /** @brief Теплопроводность скелета породы по первой (вертикальной) оси. */
        const Properties::SolidHeatConductivity<Grid2D_t>
            solid_heat_conductivity_axes1;
        /** @brief Теплопроводность скелета породы по второй (радиальной) оси. */
        const Properties::SolidHeatConductivity<Grid2D_t>
            solid_heat_conductivity_axes2;
        /** @brief Двумерная сетка расчётной области. */
        const cptr<Grid2D_t> grid2D;

        /**
         * @brief Возвращает поле пористости на узлах сетки.
         * @return Константная ссылка на Properties::Porosity.
         */
        const auto &porosity_field() const
        {
            return porosity;
        }

        /**
         * @brief Возвращает объёмы контрольных объёмов.
         * @return Константная ссылка на двумерный массив объёмов.
         */
        const auto &volume_field() const
        {
            return grid2D->volumes();
        }

        /**
         * @brief Возвращает поле объёмной теплоёмкости скелета.
         * @return Константная ссылка на Properties::SolidHeatVolumetricCapacity.
         */
        const auto &solid_vol_heatcapacity_field() const
        {
            return solid_vol_heatcapacity;
        }
#pragma region MAKE-METHODS
    protected:
        const GPN::Completion::ExtrudedRing &flow;
        /** @internal @brief Строит поле пористости с учётом скважинных колонок. */
        const GridNodeValues2D static make_porosity_field(
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_porosity{
                core_logs.porosity.log_vals.replicate(1ll, grid2D->second_coord().mesh_size())};
            a_porosity.col(0ll) = 1.0;
            a_porosity.col(1ll) = 0.0;
            a_porosity.col(2ll) = 0.0;
            return a_porosity;
        }

        /** @internal @brief Строит поле объёмной теплоёмкости скелета с учётом скважинных колонок. */
        template <
            typename Completion_t>
        const GridNodeValues2D static make_solid_vol_heatcapacity(
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_solid_vol_heatcapacity{
                core_heat_logs.solid_vol_heatcapacity.log_vals
                    .replicate(1ll, grid2D->second_coord().mesh_size())};
            // first column -- flow in the tube
            // do nothing
            // second column -- from tube inner radius to column outer radius
            a_solid_vol_heatcapacity.col(1ll) =
                completion.casing_volumetric_heat_capacity() *
                completion.casing_area() /
                grid2D->face_area_axes1(1ll);
            // third column -- cement cross-section
            a_solid_vol_heatcapacity.col(2ll) =
                completion.cement_volumetric_heat_capacity();
            return a_solid_vol_heatcapacity;
        }

        /** @internal @brief Строит поле теплопроводности скелета по первой оси с учётом скважинных колонок. */
        template <
            typename Completion_t>
        const GridNodeValues2D static make_solid_heat_conductivity_axes1(
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_solid_heat_conductivity{
                core_heat_logs.solid_heat_conductivity.log_vals
                    .replicate(1ll, grid2D->second_coord().mesh_size())};
            // // interpolate verticle heat conductivity:
            // // (1) modify water heat conductivity in col(0ll)
            // const auto &flow = completion.front();
            // medium_heat_conductivity_axes1.col(0ll) =
            //     flow.heat_conductivity() *
            //     flow.area() / grid2D->face_area_axes1(0ll);
            // (2) set casing heat conductivity in col(1ll)
            a_solid_heat_conductivity.col(1ll) =
                completion.integral_vertical_casing_heat_conductivity() *
                completion.casing_area() / grid2D->face_area_axes1(1ll);
            // (3) set cement heat conductivity in col(2ll)
            a_solid_heat_conductivity.col(2ll) =
                completion.integral_vertical_cement_heat_conductivity() *
                completion.cement_area() / grid2D->face_area_axes1(2ll);
            return a_solid_heat_conductivity;
        }

        /** @internal @brief Строит поле теплопроводности скелета по второй оси с учётом скважинных колонок. */
        template <
            typename Completion_t>
        const GridNodeValues2D static make_solid_heat_conductivity_axes2(
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_solid_heat_conductivity{
                core_heat_logs.solid_heat_conductivity.log_vals
                    .replicate(1ll, grid2D->second_coord().mesh_size())};
            // solid heat conductivity in the zero column, inside the cell
            // is not used. So, does not change it at all
            // a_solid_heat_conductivity.col(0ll) = 1.0;
            // put values for cementOuter at medium_vol_heatcapacity.col(1ll).
            // CementOuter is a part of col(1ll)
            //    const auto &grid_r = grid2D->second_coord;
            const auto &sandface = completion.back();
            a_solid_heat_conductivity.col(2ll) =
                sandface.heat_conductivity();
            return a_solid_heat_conductivity;
        }
#pragma endregion
    };

    /**
     * @brief Вычисляет приближённые значения поля на гранях контрольных объёмов
     *        с нормалью, направленной вдоль второй координатной оси.
     * @details Используется как базовый класс для SomeLaplace и SomeConvection;
     *          реализует линейную интерполяцию (среднее соседних узлов).
     */
    struct FaceValueAxes2
    {
        FaceValueAxes2() noexcept = default;
        FaceValueAxes2(const FaceValueAxes2 &) noexcept = default;
        FaceValueAxes2(FaceValueAxes2 &&) noexcept = default;

    protected:
        /**
         * @brief Интерполирует поле на грани по второй оси (среднее левых и правых столбцов).
         * @param field Двумерное поле на узлах сетки.
         * @return Интерполированные значения на (cols-1) внутренних гранях по второй оси.
         */
        static auto face_value(const auto &field)
        {
            const ptrdiff_t size{field.cols() - 1ll};
            return ((field.leftCols(size) + field.rightCols(size)) / 2.0).eval();
        }

        /**
         * @brief Умножает поле теплопроводности на грани на площади граней по второй оси.
         * @param face_heat_conductivity Теплопроводность на гранях.
         * @param face_area Площади граней.
         * @return Поэлементное произведение.
         */
        static auto multiplier(
            const auto &face_heat_conductivity,
            const auto &face_area)
        {
            return face_heat_conductivity.array().colwise() * face_area.array();
        }
    };

    /**
     * @brief Вычисляет приближённые значения поля на гранях контрольных объёмов
     *        с нормалью, направленной вдоль первой координатной оси.
     * @details Используется как базовый класс для SomeLaplace и SomeConvection;
     *          реализует линейную интерполяцию (среднее соседних узлов).
     */
    struct FaceValueAxes1
    {
        FaceValueAxes1() noexcept = default;
        FaceValueAxes1(const FaceValueAxes1 &) noexcept = default;
        FaceValueAxes1(FaceValueAxes1 &&) noexcept = default;

    protected:
        /**
         * @brief Интерполирует поле на грани по первой оси (среднее верхних и нижних строк).
         * @param field Двумерное поле на узлах сетки.
         * @return Интерполированные значения на (rows-1) внутренних гранях по первой оси.
         */
        static auto face_value(const auto &field)
        {
            const ptrdiff_t size{field.rows() - 1ll};
            return ((field.topRows(size) + field.bottomRows(size)) / 2.0).eval();
        }

        /**
         * @brief Умножает поле теплопроводности на гранях на площади граней по первой оси.
         * @param face_heat_conductivity Теплопроводность на гранях.
         * @param face_area Площади граней.
         * @return Поэлементное произведение.
         */
        static auto multiplier(
            const auto &face_heat_conductivity,
            const auto &face_area)
        {
            return face_heat_conductivity.array().rowwise() * face_area.transpose().array();
        }
    };

    /**
     * @brief Фабрика тепловых данных коллектора для произвольного газообразного флюида Gas_t.
     * @details Вычисляет теплопроводность и теплоёмкость насыщенной пористой среды,
     *          включая скважинные колонки. Специализирована для PointGas, PhasePropertiesJT
     *          и переменных флюидов.
     * @tparam Gas_t Тип флюида.
     * @tparam Grid2D_t Тип двумерной сетки.
     */
    template <typename Gas_t, typename Grid2D_t>
    struct CollectorHeatDataFactory
        : public BaseCollectorHeatDataFactory<Grid2D_t>
    {
        using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
        using fluid_type = Gas_t;

        template <typename Completion_t>
        CollectorHeatDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : Base{core_logs, core_heat_logs, completion, grid2D},
              gas{gas},
              first_coord_size{grid2D->first_coord().mesh_size()},
              second_coord_size{grid2D->second_coord().mesh_size()},
              heat_conductivity_area_face{
                  make_medium_heat_conductivity_area_face(
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes1.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes1(gas, completion, grid2D),
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes2.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes2(gas, completion, grid2D),
                      grid2D)}
        {
            const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(completion.radial_node_position())};
            heat_conductivity_area_face.face_vals_axes2.col(0ll) =
                grid2D->face_area_axes2.transpose() / zeta_0;
            const auto zeta_02{completion.zeta_02(grid2D->second_coord().mesh_nodes(2ll))};
            heat_conductivity_area_face.face_vals_axes2.col(1ll) =
                grid2D->face_area_axes2.transpose() / (zeta_02 - zeta_0);
        }

        const auto static make_medium_heat_conductivity_area_face(
            GridNodeValues2D axes1,
            GridNodeValues2D axes2,
            const cptr<Grid2D_t> grid2D)
        {
            axes1 = axes1.rowwise() *
                    grid2D->face_area_axes1.transpose();
            axes2 = axes2.colwise() *
                    grid2D->face_area_axes2.transpose();

            return FaceProperties::FaceInterpolatedFieldFactory::create(
                Properties::Field{axes1, grid2D},
                Properties::Field{axes2, grid2D},
                grid2D);
        }

        /**
         * @brief Возвращает теплопроводность * площадь грани по обоим направлениям.
         * @return Константная ссылка на FaceProperties::HeatConductivity.
         */
        const auto &laplace_factor() const
        {
            return heat_conductivity_area_face;
        }

        /**
         * @brief Возвращает теплопроводность * площадь грани в заданном направлении.
         * @tparam Direction_t Направление: FaceValueAxes1 или FaceValueAxes2.
         * @return Массив значений на внутренних гранях в направлении Direction_t.
         */
        template <typename Direction_t>
        const auto directed_laplace_factor() const
        {
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes1>)
                return laplace_factor_axes_1();
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes2>)
                return laplace_factor_axes_2();
        }

        /**
         * @brief Возвращает ссылку на флюид.
         * @return Константная ссылка на объект флюида типа fluid_type.
         */
        const auto &fluid() const
        {
            return gas;
        }

        /**
         * @brief Вычисляет поле теплоёмкости среды C * V = (m*cp_gas + (1-m)*cp_solid) * V.
         * @param T Поле температуры на узлах сетки.
         * @param P Поле давления на узлах сетки.
         * @return Двумерный массив теплоёмкости на контрольных объёмах.
         */
        const GridNodeValues2D heatcapacity_field(const auto &T, const auto &P) const
        {
            return (this->porosity_field().values() * make_fluid_heat_capacity(FieldTD::T{T}, FieldTD::P{P})
                    + (1.0 - this->porosity_field().values()) * this->solid_vol_heatcapacity_field().values())
                   * Base::volume_field();
        }

    protected:
        /**
         * @brief Возвращает теплопроводность * площадь по первой (вертикальной) оси.
         * @return Константная ссылка на значения на внутренних гранях.
         */
        const auto &laplace_factor_axes_1() const
        {
            assert(heat_conductivity_area_face.face_vals_axes1.rows() == Base::grid2D->first_coord().mesh_size() - 1ll);
            assert(heat_conductivity_area_face.face_vals_axes1.cols() == Base::grid2D->second_coord().mesh_size());
            return heat_conductivity_area_face.face_vals_axes1;
        }

        /**
         * @brief Возвращает теплопроводность * площадь по второй (радиальной) оси.
         * @return Константная ссылка на значения на внутренних гранях.
         */
        const auto &laplace_factor_axes_2() const
        {
            assert(heat_conductivity_area_face.face_vals_axes2.rows() == Base::grid2D->first_coord().mesh_size());
            assert(heat_conductivity_area_face.face_vals_axes2.cols() == Base::grid2D->second_coord().mesh_size() - 1ll);
            return heat_conductivity_area_face.face_vals_axes2;
        }

        /** @brief Число ячеек по первой (вертикальной) оси. */
        const ptrdiff_t first_coord_size;
        /** @brief Число ячеек по второй (радиальной) оси. */
        const ptrdiff_t second_coord_size;
        /** @brief Теплопроводность * площадь грани на внутренних гранях контрольных объёмов. */
        FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
        /** @brief Ссылка на флюид. */
        const fluid_type &gas;

#pragma region MAKE-METHODS
        /**
         * @brief Вычисляет объёмную теплоёмкость флюида с поправкой на площадь трубы.
         * @param T Поле температуры.
         * @param P Поле давления.
         * @return Двумерный массив объёмной теплоёмкости флюида.
         */
        const GridNodeValues2D make_fluid_heat_capacity(
            const FieldTD::T &T, const FieldTD::P &P) const
        {
            GridNodeValues2D a_fluid_heat_capacity{
                gas.volumetric_heat_capacity(T, P)};
            a_fluid_heat_capacity.col(0ll) *=
                Base::flow.area() / Base::grid2D->face_area_axes1(0ll);
            return a_fluid_heat_capacity;
        }

        /** @internal @brief Строит поле теплопроводности флюида по первой оси с поправкой на площадь трубы. */
        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes1(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            const auto &flow = completion.front();
            a_fluid_heat_conductivity.col(0ll) =
                gas.heat_conductivity *
                flow.area() / grid2D->face_area_axes1(0ll);
            return a_fluid_heat_conductivity;
        }

        /** @internal @brief Строит поле теплопроводности флюида по второй оси (∞ в трубе). */
        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes2(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            a_fluid_heat_conductivity.col(0ll) =
                std::numeric_limits<RealType>::infinity();
            return a_fluid_heat_conductivity;
        }
#pragma endregion
    };

    /**
     * @brief Специализация фабрики тепловых данных для газа PointGas (постоянные свойства).
     * @details Вычисляет замороженные (не зависящие от T и P) теплоёмкость и теплопроводность среды.
     * @tparam Grid2D_t Тип двумерной сетки.
     */
    template <typename Grid2D_t>
    struct CollectorHeatDataFactory<PhasePointProperties::PointGas, Grid2D_t>
        : public BaseCollectorHeatDataFactory<Grid2D_t>
    {
        using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
        using fluid_type = PhasePointProperties::PointGas;

        template <
            typename Completion_t>
        CollectorHeatDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : Base{core_logs, core_heat_logs, completion, grid2D},
              gas{gas},
              first_coord_size{grid2D->first_coord().mesh_size()},
              second_coord_size{grid2D->second_coord().mesh_size()},
              fluid_vol_heatcapacity{make_fluid_vol_heatcapacity(gas, completion, grid2D), grid2D},
              medium_vol_heatcapacity{
                  make_medium_vol_heatcapacity(
                      gas, completion,
                      this->porosity_field().values(),
                      this->solid_vol_heatcapacity_field().values(), grid2D),
                  grid2D},
              heat_conductivity_area_face{
                  make_medium_heat_conductivity_area_face(
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes1.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes1(gas, completion, grid2D),
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes2.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes2(gas, completion, grid2D),
                      grid2D)}
        {
            const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(completion.radial_node_position())};
            heat_conductivity_area_face.face_vals_axes2.col(0ll) =
                grid2D->face_area_axes2.transpose() / zeta_0;
            const auto zeta_02{completion.zeta_02(grid2D->second_coord().mesh_nodes(2ll))};
            heat_conductivity_area_face.face_vals_axes2.col(1ll) =
                grid2D->face_area_axes2.transpose() / (zeta_02 - zeta_0);
        }

        const auto static make_medium_heat_conductivity_area_face(
            GridNodeValues2D axes1,
            GridNodeValues2D axes2,
            const cptr<Grid2D_t> grid2D)
        {
            axes1 = axes1.rowwise() *
                    grid2D->face_area_axes1.transpose();
            axes2 = axes2.colwise() *
                    grid2D->face_area_axes2.transpose();

            return FaceProperties::FaceInterpolatedFieldFactory::create(
                // create heat_conductivity_axes1*S in every cell
                Properties::Field{
                    axes1, grid2D},
                // create heat_conductivity_axes2*S in every cell
                Properties::Field{
                    axes2, grid2D},
                grid2D);
        }

        const auto &fluid_vol_heatcapacity_field() const
        {
            return fluid_vol_heatcapacity.values();
        }
        const auto &medium_vol_heatcapacity_field() const
        {
            return medium_vol_heatcapacity.values();
        }
        const auto heatcapacity_field() const
        {
            return medium_vol_heatcapacity_field() * Base::volume_field();
        }

        const auto heatcapacity_field(
            [[maybe_unused]] const auto & /*T*/,
            [[maybe_unused]] const auto & /*P*/) const
        {
            return heatcapacity_field();
        }

        const auto &laplace_factor() const
        {
            return heat_conductivity_area_face;
        }

        template <typename Direction_t>
        const auto directed_laplace_factor() const
        {
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes1>)
                return laplace_factor_axes_1();
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes2>)
                return laplace_factor_axes_2();
        }

        const auto &fluid() const
        {
            return gas;
        }

    protected:
        const auto &laplace_factor_axes_1() const
        {
            assert(heat_conductivity_area_face.face_vals_axes1.rows() == Base::grid2D->first_coord().mesh_size() - 1ll);
            assert(heat_conductivity_area_face.face_vals_axes1.cols() == Base::grid2D->second_coord().mesh_size());
            return heat_conductivity_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            assert(heat_conductivity_area_face.face_vals_axes2.rows() == Base::grid2D->first_coord().mesh_size());
            assert(heat_conductivity_area_face.face_vals_axes2.cols() == Base::grid2D->second_coord().mesh_size() - 1ll);
            return heat_conductivity_area_face.face_vals_axes2;
        }

        const ptrdiff_t first_coord_size, second_coord_size;
        const Properties::FluidHeatVolumetricCapacity<Grid2D_t> fluid_vol_heatcapacity;
        const Properties::MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;

        FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
        const fluid_type &gas;

#pragma region MAKE-METHODS
        /** @internal @brief Строит поле теплопроводности PointGas по первой оси с поправкой на площадь трубы. */
        template <
            typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes1(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            // // interpolate verticle heat conductivity:
            // // (1) modify fluid heat conductivity in col(0ll)
            const auto &flow = completion.front();
            a_fluid_heat_conductivity.col(0ll) =
                gas.heat_conductivity *
                flow.area() / grid2D->face_area_axes1(0ll);
            return a_fluid_heat_conductivity;
        }

        /** @internal @brief Строит поле теплопроводности PointGas по второй оси (∞ в трубе). */
        template <
            typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes2(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            // resistivity to heat transfer is negligible in radial direction
            // in the flowing fluid inside the well
            a_fluid_heat_conductivity.col(0ll) =
                std::numeric_limits<RealType>::infinity();

            return a_fluid_heat_conductivity;
        }

        /** @internal @brief Строит поле объёмной теплоёмкости PointGas с поправкой на площадь трубы. */
        template <
            typename Completion_t>
        static const GridNodeValues2D make_fluid_vol_heatcapacity(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_vol_heatcapacity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.volumetric_heat_capacity(nullptr, nullptr))};
            // first column -- inside the tube, contains only water
            a_fluid_vol_heatcapacity.col(0ll) =
                a_fluid_vol_heatcapacity.col(0ll) *
                completion.flow().area() /
                grid2D->face_area_axes1(0ll);
            return a_fluid_vol_heatcapacity;
        }

        /** @internal @brief Вычисляет поле объёмной теплоёмкости насыщенной пористой среды для PointGas. */
        template <
            typename Completion_t>
        static GridNodeValues2D make_medium_vol_heatcapacity(
            const fluid_type &gas,
            const Completion_t &completion,
            const auto &porosity_field,
            const auto &solid_vol_heatcapacity_field,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_vol_heatcapacity{
                make_fluid_vol_heatcapacity(
                    gas, completion, grid2D)};

            return (1.0 - porosity_field) * solid_vol_heatcapacity_field +
                   porosity_field * a_fluid_vol_heatcapacity;
        }
#pragma endregion
    };

    /**
     * @brief Специализация фабрики тепловых данных для флюида PhasePropertiesJT.
     * @details Аналогична специализации для PointGas: теплоёмкость и теплопроводность
     *          заморожены и не зависят от текущих полей T и P.
     * @tparam Grid2D_t Тип двумерной сетки.
     */
    template <typename Grid2D_t>
    struct CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>
        : public BaseCollectorHeatDataFactory<Grid2D_t>
    {
        using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
        using fluid_type = PhasePropertiesJT;

        template <typename Completion_t>
        CollectorHeatDataFactory(
            const fluid_type &fluid,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : Base{core_logs, core_heat_logs, completion, grid2D},
              fluid_ref{fluid},
              first_coord_size{grid2D->first_coord().mesh_size()},
              second_coord_size{grid2D->second_coord().mesh_size()},
              fluid_vol_heatcapacity{make_fluid_vol_heatcapacity(fluid, completion, grid2D), grid2D},
              medium_vol_heatcapacity{
                  make_medium_vol_heatcapacity(
                      fluid, completion,
                      this->porosity_field().values(),
                      this->solid_vol_heatcapacity_field().values(), grid2D),
                  grid2D},
              heat_conductivity_area_face{
                  make_medium_heat_conductivity_area_face(
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes1.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes1(fluid, completion, grid2D),
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes2.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes2(fluid, completion, grid2D),
                      grid2D)}
        {
        }

        const auto static make_medium_heat_conductivity_area_face(
            GridNodeValues2D axes1,
            GridNodeValues2D axes2,
            const cptr<Grid2D_t> grid2D)
        {
            axes1 = axes1.rowwise() * grid2D->face_area_axes1.transpose();
            axes2 = axes2.colwise() * grid2D->face_area_axes2.transpose();
            return FaceProperties::FaceInterpolatedFieldFactory::create(
                Properties::Field{axes1, grid2D},
                Properties::Field{axes2, grid2D},
                grid2D);
        }

        const auto &fluid_vol_heatcapacity_field() const
        {
            return fluid_vol_heatcapacity.values();
        }
        const auto &medium_vol_heatcapacity_field() const
        {
            return medium_vol_heatcapacity.values();
        }
        const auto heatcapacity_field() const
        {
            return medium_vol_heatcapacity_field() * Base::volume_field();
        }
        const auto heatcapacity_field(
            [[maybe_unused]] const auto & /*T*/,
            [[maybe_unused]] const auto & /*P*/) const
        {
            return heatcapacity_field();
        }

        const auto &laplace_factor() const
        {
            return heat_conductivity_area_face;
        }

        template <typename Direction_t>
        const auto directed_laplace_factor() const
        {
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes1>)
                return laplace_factor_axes_1();
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes2>)
                return laplace_factor_axes_2();
        }

        const auto &fluid() const { return fluid_ref; }

    protected:
        const auto &laplace_factor_axes_1() const
        {
            assert(heat_conductivity_area_face.face_vals_axes1.rows() == Base::grid2D->first_coord().mesh_size() - 1ll);
            assert(heat_conductivity_area_face.face_vals_axes1.cols() == Base::grid2D->second_coord().mesh_size());
            return heat_conductivity_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            assert(heat_conductivity_area_face.face_vals_axes2.rows() == Base::grid2D->first_coord().mesh_size());
            assert(heat_conductivity_area_face.face_vals_axes2.cols() == Base::grid2D->second_coord().mesh_size() - 1ll);
            return heat_conductivity_area_face.face_vals_axes2;
        }

        const ptrdiff_t first_coord_size, second_coord_size;
        const Properties::FluidHeatVolumetricCapacity<Grid2D_t> fluid_vol_heatcapacity;
        const Properties::MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;
        const FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
        const fluid_type &fluid_ref;

#pragma region MAKE-METHODS
        /** @internal @brief Строит поле теплопроводности PhasePropertiesJT по первой оси с поправкой на площадь трубы. */
        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes1(
            const fluid_type &fluid,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a{GridNodeValues2D::Constant(
                grid2D->first_coord().mesh_size(),
                grid2D->second_coord().mesh_size(),
                fluid.heat_conductivity)};
            const auto &flow = completion.front();
            a.col(0ll) = fluid.heat_conductivity * flow.area() / grid2D->face_area_axes1(0ll);
            return a;
        }

        /** @internal @brief Строит поле теплопроводности PhasePropertiesJT по второй оси (∞ в трубе). */
        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes2(
            const fluid_type &fluid,
            [[maybe_unused]] const Completion_t & /*completion*/,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a{GridNodeValues2D::Constant(
                grid2D->first_coord().mesh_size(),
                grid2D->second_coord().mesh_size(),
                fluid.heat_conductivity)};
            a.col(0ll) = std::numeric_limits<RealType>::infinity();
            return a;
        }

        /** @internal @brief Строит поле объёмной теплоёмкости PhasePropertiesJT с поправкой на площадь трубы. */
        template <typename Completion_t>
        static const GridNodeValues2D make_fluid_vol_heatcapacity(
            const fluid_type &fluid,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a{GridNodeValues2D::Constant(
                grid2D->first_coord().mesh_size(),
                grid2D->second_coord().mesh_size(),
                fluid.volumetric_heat_capacity)};
            a.col(0ll) = a.col(0ll) * completion.flow().area() / grid2D->face_area_axes1(0ll);
            return a;
        }

        /** @internal @brief Вычисляет поле объёмной теплоёмкости насыщенной пористой среды для PhasePropertiesJT. */
        template <typename Completion_t>
        static GridNodeValues2D make_medium_vol_heatcapacity(
            const fluid_type &fluid,
            const Completion_t &completion,
            const auto &porosity_field,
            const auto &solid_vol_heatcapacity_field,
            const cptr<Grid2D_t> grid2D)
        {
            return (1.0 - porosity_field) * solid_vol_heatcapacity_field +
                   porosity_field * make_fluid_vol_heatcapacity(fluid, completion, grid2D);
        }
#pragma endregion
    };
} // GPN