/**
 * @file make_core_logs.hpp
 * @brief The file describes the Logs::Rocks::CoreSampleLogs and Logs::Rocks::HeatSolidLogs objects creation from a json data
 *
 * @author Arthur Salamatin
 * @date 2026-01-21
 */

#pragma once

#include <vector>
#include <string>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Collector/SomeCollector.hpp>
#include <Injector/Model/Collector/MediumProperties.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "set_is_permeable_stencils.hpp"

using VR = std::vector<GPN::RealType>;

/**
 * @brief Считывает опорные знчения сжимаемости среды из JSON-конфигурации.
 * @param data JSON-объект с параметрами коллектора.
 * @return Eigen-массив значений сжимаемости среды (LogValuesContainer).
 */
auto read_compressibility_stensils(const json &data)
{
    using namespace GPN;
    return transfer_to_eigen(data["collector"]["medium_compressibility"].get<VR>());
}

/**
 * @brief Создаёт объект сжимаемости среды из JSON и лога.
 * @param data      JSON-объект с параметрами коллектора.
 * @param core_logs Лог пород (содержит is_permeable_stencils и ссылку на сетку).
 * @return Объект MediumCompressibility, построенный по стенсилам и признаку проницаемости.
 */
auto make_compressibility(const json &data, const auto &core_logs)
{
    using namespace GPN;
    return GPN::Logs::MediumCompressibilityFactory::create(
        read_compressibility_stensils(data), core_logs.is_permeable_stencils, core_logs.grid);
}

/**
 * @brief Создаёт лог пород CoreSampleLogs из JSON-конфигурации.
 * @details Считывает признак проницаемости, перфорации, пористость, проницаемость
 *          и внешнее давление, затем строит объект CoreSampleLogs на заданной сетке.
 * @param data   JSON-объект с параметрами коллектора.
 * @param grid_z Одномерная вертикальная сетка (ось z).
 * @return Объект CoreSampleLogs<AxesGrid<Z>>.
 */
auto make_core_logs(const json &data, const GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z> &grid_z)
{
    using namespace GPN;
    const auto is_permeable_stencils{set_is_permeable_stencils(data)};
    const auto is_perforated_stencils{transfer_to_eigen(data["collector"]["is_perforated"].get<VR>())};
    const auto porosity_stencils{transfer_to_eigen(data["collector"]["porosity"].get<VR>())};
    const auto permeability_stencils{transfer_to_eigen(data["collector"]["permeability"].get<VR>())};
    const auto ext_pressure_stencils{transfer_to_eigen(data["collector"]["external_pressure"].get<VR>(), 1e5)};

    return Logs::Rocks::CoreSampleLogs{
        is_permeable_stencils,
        is_perforated_stencils,
        porosity_stencils,
        permeability_stencils,
        ext_pressure_stencils,
        grid_z};
}

/**
 * @brief Создаёт свойства среды для полевого газа (FieldGas) на двумерной сетке пород.
 * @tparam Grid2D_Rocks_t Тип двумерной сетки пород.
 * @param log_properties     Лог пород (пористость, проницаемость и др.).
 * @param field_gas          Свойства полевого газа (зависящие от T и P).
 * @param grid2D_rocks       Указатель на двумерную сетку пород.
 * @param overall_temperature Поле температуры в узлах сетки.
 * @param overall_pressure    Поле давления в узлах сетки.
 * @return Объект MediumProperties<FieldGas, Grid2D_Rocks_t>.
 */
template <typename Grid2D_Rocks_t>
auto make_field_gas_medium_properties(
    const auto &log_properties,
    const GPN::PhaseFieldProperties::FieldGas &field_gas,
    const GPN::cptr<Grid2D_Rocks_t> &grid2D_rocks,
    const GPN::GridNodeValues2D &overall_temperature,
    const GPN::GridNodeValues2D &overall_pressure)
{
    using namespace GPN;

    return GPN::MediumProperties::MediumProperties<
        PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>(
        log_properties,
        field_gas,
        grid2D_rocks,
        overall_temperature,
        overall_pressure);
}

/**
 * @brief Создаёт свойства среды для точечного газа (PointGas) на двумерной сетке пород.
 * @tparam Grid2D_Rocks_t Тип двумерной сетки пород.
 * @param log_properties     Лог пород.
 * @param point_gas          Свойства точечного газа (постоянные).
 * @param grid2D_rocks       Указатель на двумерную сетку пород.
 * @param overall_temperature Поле температуры в узлах сетки.
 * @param overall_pressure    Поле давления в узлах сетки.
 * @return Объект MediumProperties<PointGas, Grid2D_Rocks_t>.
 */
template <typename Grid2D_Rocks_t>
auto make_point_gas_medium_properties(
    const auto &log_properties,
    const GPN::PhasePointProperties::PointGas &point_gas,
    const GPN::cptr<Grid2D_Rocks_t> &grid2D_rocks,
    const GPN::GridNodeValues2D &overall_temperature,
    const GPN::GridNodeValues2D &overall_pressure)
{
    using namespace GPN;

    return GPN::MediumProperties::MediumProperties<
        PhasePointProperties::PointGas, Grid2D_Rocks_t>{
        log_properties,
        point_gas,
        grid2D_rocks,
        overall_temperature,
        overall_pressure};
}

/**
 * @brief Создаёт лог тепловых свойств твёрдой матрицы HeatSolidLogs из JSON.
 * @details Считывает теплопроводность, плотность и теплоёмкость скелета породы.
 * @param data      JSON-объект с параметрами коллектора.
 * @param core_logs Лог пород (содержит ссылку на одномерную сетку).
 * @return Объект HeatSolidLogs<AxesGrid<Z>>.
 */
auto make_core_heat_logs(
    const json &data,
    const GPN::Logs::Rocks::CoreSampleLogs<
        GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>> &
        core_logs)
{
    using namespace GPN;
    const auto solid_heatconductivity_stencils{transfer_to_eigen(data["collector"]["heatConductivity"].get<VR>())};
    const auto solid_density_stencils{transfer_to_eigen(data["collector"]["solidDensity"].get<VR>())};
    const auto solid_specific_heatcapacity_stencils{transfer_to_eigen(data["collector"]["solidSpecificHeatCapacity"].get<VR>())};

    return Logs::Rocks::HeatSolidLogs<
        GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>>{
        solid_density_stencils,
        solid_specific_heatcapacity_stencils,
        solid_heatconductivity_stencils,
        core_logs.grid};
}
