/**
 * @file print_vector.hpp
 * @brief Вспомогательная функция для вывода вектора вещественных чисел в стандартный поток.
 */

#pragma once

#include <vector>
#include <iostream>

#include <Injector/Grids/Defines.h>

using VR = std::vector<GPN::RealType>;

/**
 * @brief Выводит элементы вектора в стандартный поток вывода через "; ".
 * @param data Вектор вещественных значений для вывода.
 */
void print_vector(const VR &data)
{
    for (auto i{0ull}; i < data.size(); ++i)
        std::cout << data[i] << "; ";
    std::cout << std::endl;
}