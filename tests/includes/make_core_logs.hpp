/**
 * @file make_history.hpp
 * @brief The file describes the History object creation from a json data
 *
 * 1. By default, an RFP pressure control is assumed. So, it is expected that the
 * nodes "collector->explicit->weights" and "history->rate" exist in the json file.
 *
 * 2. Bottomhole pressure control is introduced. So, instead of these two nodes one may expect
 * "history->control_type = bottomhole_pressure" and "history->dynamic->bottomhole_pressure".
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
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Collector/SomeCollector.hpp>
#include <Injector/Model/Collector/MediumProperties.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "set_is_permeable_stencils.hpp"

using VR = std::vector<GPN::RealType>;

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

auto make_log_properties(const json &data, const GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z> &grid_z)
{
    using namespace GPN;
    const auto is_permeable_stencils{set_is_permeable_stencils(data)};
    const auto is_perforated_stencils{transfer_to_eigen(data["collector"]["is_perforated"].get<VR>())};
    const auto porosity_stencils{transfer_to_eigen(data["collector"]["porosity"].get<VR>())};
    const auto permeability_stencils{transfer_to_eigen(data["collector"]["permeability"].get<VR>())};
    const auto ext_pressure_stencils{transfer_to_eigen(data["collector"]["external_pressure"].get<VR>(), 1e5)};

    return GPN::LogProperties::LogProperties(
        is_permeable_stencils,
        is_perforated_stencils,
        porosity_stencils,
        permeability_stencils,
        ext_pressure_stencils,
        grid_z);
}

template<typename Grid2D_Rocks_t>
auto make_field_gas_medium_properties(
    const GPN::LogProperties::LogProperties &log_properties,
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

template<typename Grid2D_Rocks_t>
auto make_point_gas_medium_properties(
    const GPN::LogProperties::LogProperties &log_properties,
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
