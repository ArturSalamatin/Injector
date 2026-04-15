/**
 * @file transfer_to_vector.hpp
 * @brief Утилита для преобразования Eigen::ArrayX в std::vector.
 */

#pragma once

#include <vector>

#include <Injector/Grids/Defines.h>

using VR = std::vector<GPN::RealType>;

/**
 * @brief Копирует данные из Eigen::ArrayX в std::vector.
 * @param data Eigen-массив одномерных вещественных значений.
 * @return std::vector с теми же элементами в том же порядке.
 */
VR transfer_to_vector(
    const Eigen::ArrayX<GPN::RealType> &data)
{
    using namespace GPN;

    VR out(data.size());
    for (auto i{0ll}; i < data.size(); ++i)
        out[i] = data(i);
    return out;
}