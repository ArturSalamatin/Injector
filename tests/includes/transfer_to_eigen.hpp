/**
 * @file transfer_to_eigen.hpp
 * @brief Утилита для преобразования std::vector в LogValuesContainer (Eigen-массив) с масштабированием.
 */

#pragma once

#include <vector>
#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>

using json = nlohmann::json;
using VR = std::vector<GPN::RealType>;

/**
 * @brief Копирует данные из std::vector в LogValuesContainer с опциональным масштабированием.
 * @param data   Входной вектор вещественных значений.
 * @param factor Коэффициент масштабирования (по умолчанию 1.0).
 * @return Eigen-массив LogValuesContainer с элементами factor * data[i].
 */
GPN::LogValuesContainer transfer_to_eigen(
    const VR &data,
    const GPN::RealType factor = 1.0)
{
    using namespace GPN;

    LogValuesContainer out(data.size());
    for (auto i{0ull}; i < data.size(); ++i)
        out(i) = factor * data[i];
    return out;
}