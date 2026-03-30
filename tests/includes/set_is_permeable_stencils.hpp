#pragma once

#include <vector>

#include <Injector/Grids/Defines.h>

#include "transfer_to_eigen.hpp"

#include <nlohmann/json.hpp>
using json = nlohmann::json;

using VR = std::vector<GPN::RealType>;


GPN::LogValuesContainer set_is_permeable_stencils(
    const GPN::LogValuesContainer &perforated_data, 
    const std::vector<std::ptrdiff_t> &ids)
{
    using namespace GPN;

    LogValuesContainer out(perforated_data);
    for (const auto i : ids)
    {    
        out(i) = 1.0;
    }

    return out;
}

GPN::LogValuesContainer set_is_permeable_stencils(const json &data)
{
    const auto is_perforated_stencils{transfer_to_eigen(data["collector"]["is_perforated"].get<VR>())};
    const auto to_layers{data["collector"]["cross_flow"]["to_layers"].get<std::vector<std::ptrdiff_t>>()};
    return set_is_permeable_stencils(is_perforated_stencils, to_layers);
}