/**
 * @file make_steps.hpp
 * @brief Утилита для вычисления шагов между соседними узлами массива координат.
 */

#pragma once

#include <vector>

#include <Injector/Grids/Defines.h>

using VR = std::vector<GPN::RealType>;

/**
 * @brief Вычисляет шаги между соседними элементами массива координат узлов.
 * @details Результирующий вектор имеет длину на 1 меньше входного.
 *          out[i] = data[i+1] - data[i].
 * @param data Вектор координат узлов (стенсилов).
 * @return Вектор шагов между соседними узлами.
 */
VR make_steps(const VR &data)
{
    VR out(data.size() - 1ull);
    for (auto i{1ull}; i < data.size(); ++i)
        out[i - 1ull] = data[i] - data[i - 1ull];

    return out;
}