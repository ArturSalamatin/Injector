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

#include "includes/transfer_to_eigen.hpp"
#include "set_is_permeable_stencils.hpp"

using VR = std::vector<GPN::RealType>;

auto make_core_logs(const json &data, const auto &grid_z)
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
