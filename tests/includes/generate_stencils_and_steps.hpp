/**
 * @file generate_stencils_and_steps.hpp
 * @brief Утилиты для генерации массивов координат узлов (стенсилов) и шагов между ними.
 */

#pragma once

#include <vector>

#include <Injector/Grids/Defines.h>

using VR = std::vector<GPN::RealType>;

/**
 * @brief Генерирует массив координат узлов из массива шагов.
 * @details Первый элемент равен top, каждый следующий — предыдущий плюс шаг.
 * @param steps Вектор шагов между узлами.
 * @param top   Координата первого узла (по умолчанию 0.0).
 * @return Вектор координат узлов длиной `steps.size() + 1`.
 */
VR generate_stencils(const VR &steps, const GPN::RealType top = 0.0)
{
    VR out;
    out.reserve(steps.size() + 1ull);
    out.push_back(top);

    for (auto i{0ull}; i < steps.size(); ++i)
        out.push_back(out.back() + steps[i]);
    return out;
}

/**
 * @brief Генерирует равномерный массив координат узлов на интервале [t0, t1].
 * @details Количество отрезков определяется делением (t1 - t0) на t_step_major с округлением вверх.
 * @param t0           Левая граница интервала.
 * @param t1           Правая граница интервала.
 * @param t_step_major Ориентировочный размер шага.
 * @return Равномерный вектор координат узлов длиной `segm_count + 1`.
 */
VR generate_stencils(GPN::RealType t0, GPN::RealType t1, GPN::RealType t_step_major)
{
  auto segm_count{static_cast<size_t>(std::ceil(t1 - t0) / t_step_major)};
  double step = (t1 - t0) / (segm_count);
  VR out(segm_count + 1ll);

  for (auto i{0ull}; i < out.size(); ++i)
    out[i] = t0 + i * step;
  return out;
}

/**
 * @brief Вычисляет шаги между соседними сопряжёнными узлами.
 * @details Результат имеет длину на 1 меньше, чем входной вектор.
 * @param dual_nodes Вектор координат сопряжённых узлов.
 * @return Вектор шагов между соседними сопряжёнными узлами.
 */
VR generate_steps(const VR &dual_nodes)
{
  VR out(dual_nodes.size() - 1ll);

  for (auto i{0ull}; i < out.size(); ++i)
    out[i] = dual_nodes[i + 1] - dual_nodes[i];
  return out;
}