/**
 * @file make_r_stencils.hpp
 * @brief Фабрика радиального рефайнера сетки для тестов.
 */

#pragma once

#include <vector>
#include <string>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/GridRefiners.hpp>

using json = nlohmann::json;
using VR = std::vector<GPN::RealType>;

/**
 * @brief Создаёт радиальный рефайнер сетки по типу, заданному в JSON.
 * @details Поддерживаемые типы ("r_grid_type"):
 *          - "uniform": равномерное разбиение (RefinerRadial_UniformWellHoles);
 *          - "log": логарифмическое разбиение (RefinerRadial_LogWellHoles).
 * @param data JSON-объект с разделом "grid".
 * @return Указатель на AbstractRefinerRadial (ответственность за удаление на вызывающей стороне).
 */
const GPN::Grids::AbstractRefinerRadial *make_r_refiner(
    const json &data)
{
    using namespace GPN;
    using namespace GPN::Grids;

    const std::string r_grid_type = data["grid"]["r_grid_type"];
    const RealType
        rMin{data["grid"]["r_start"].get<RealType>()},
        rMax{data["grid"]["r_end"].get<RealType>()};

    if (r_grid_type == "uniform")
    {
        const auto &data2 = data["grid"]["r_uniform_grid"];
        return new RefinerRadial_UniformWellHoles{data2["rNodes"].get<ptrdiff_t>()};
    }
    else if (r_grid_type == "log")
    {
        const auto &data2 = data["grid"]["r_log_grid"];
        return new RefinerRadial_LogWellHoles{
            data2["q"].get<RealType>(),
            data2["r_max_step"].get<RealType>()};
    }
    else
        throw std::runtime_error("Incorrect radial grid descriptor.");
}