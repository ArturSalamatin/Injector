/**
 * @file get_dist.hpp
 * @brief Утилита для поиска индекса ячейки, содержащей заданное значение, в отсортированном массиве.
 */

#pragma once

#include <algorithm>

#include <Injector/Grids/Defines.h>

/**
 * @brief Возвращает индекс последнего элемента, не превышающего val.
 * @details Использует upper_bound для нахождения первого элемента, строго большего val,
 *          и возвращает индекс предыдущего элемента. Применяется для определения
 *          контрольного объёма, в котором находится точка val.
 * @param data Отсортированный по возрастанию диапазон (узлы или стенсилы сетки).
 * @param val  Искомое значение координаты.
 * @return Индекс ячейки (интервала), содержащей val.
 */
std::ptrdiff_t get_dist(const auto &data, GPN::RealType val)
{
    const auto it =
        std::upper_bound(
            data.cbegin(),
            data.cend(),
            val);
    return std::distance(data.cbegin(), it) - 1ll;
}