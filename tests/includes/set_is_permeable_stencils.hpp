/**
 * @file set_is_permeable_stencils.hpp
 * @brief Утилиты для формирования маски проницаемых пластов (is_permeable) из перфорационных данных.
 */

#pragma once

#include <vector>

#include <Injector/Grids/Defines.h>

#include "transfer_to_eigen.hpp"

#include <nlohmann/json.hpp>
using json = nlohmann::json;

using VR = std::vector<GPN::RealType>;

/**
 * @brief Строит маску проницаемых пластов, выставляя 1.0 в указанных индексах.
 * @details Копирует perforated_data и устанавливает значение 1.0 для каждого индекса из ids,
 *          добавляя к перфорированным пластам дополнительные проницаемые (например, пласты перетока).
 * @param perforated_data Исходный массив перфорации (0.0 / 1.0 по пластам).
 * @param ids             Индексы дополнительных проницаемых пластов (пласты перетока).
 * @return Массив LogValuesContainer, где проницаемые пласты помечены 1.0.
 */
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

/**
 * @brief Перегрузка: строит маску проницаемых пластов из JSON-конфигурации.
 * @details Считывает перфорацию из "collector.is_perforated" и индексы пластов перетока
 *          из "collector.cross_flow.to_layers", затем вызывает основную перегрузку.
 * @param data JSON-объект с разделами "collector.is_perforated" и "collector.cross_flow.to_layers".
 * @return Массив LogValuesContainer с маской проницаемых пластов.
 */
GPN::LogValuesContainer set_is_permeable_stencils(const json &data)
{
    const auto is_perforated_stencils{transfer_to_eigen(data["collector"]["is_perforated"].get<VR>())};
    const auto to_layers{data["collector"]["cross_flow"]["to_layers"].get<std::vector<std::ptrdiff_t>>()};
    return set_is_permeable_stencils(is_perforated_stencils, to_layers);
}