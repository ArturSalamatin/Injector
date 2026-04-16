/**
 * @file CapacityTerm.hpp
 * @brief Ёмкостной член (временной член) для метода контрольных объёмов.
 * @details Содержит структуру TemporalTerm, хранящую произведение ёмкостного коэффициента
 *          уравнения на объёмы контрольных объёмов сетки.
 */

#pragma once

#include <Injector/Grids/Defines.h>

#include <Eigen/Core>

namespace GPN
{
    namespace EqSolver
    {
        /**
         * @brief Ёмкостной (временной) член, умножающий численное приближение производной по времени.
         * @details Учитывает ёмкостной коэффициент дифференциального уравнения и объёмы контрольных объёмов
         *          в аппроксимации методом конечных объёмов. Перед сборкой СЛАУ необходимо вызвать
         *          divide_by_time_step(tau), чтобы разделить накопленный коэффициент на шаг по времени.
         */
        struct TemporalTerm
            {
                /** @brief Тип двумерного поля значений (матрица Eigen). */
                using Field_t = Eigen::ArrayXX<RealType>;

                /**
                 * @brief Конструктор: вычисляет произведение ёмкостного коэффициента на объёмы контрольных объёмов.
                 * @tparam Capacity_t Тип объекта, предоставляющего метод values() с ёмкостными коэффициентами.
                 * @tparam Grid_t Тип двумерной расчётной сетки, предоставляющей метод volumes().
                 * @param factor Ёмкостной коэффициент уравнения (например, rho*c или phi*rho).
                 * @param grid Расчётная сетка, из которой берутся объёмы контрольных объёмов.
                 */
                template <typename Capacity_t, typename Grid_t>
                TemporalTerm(
                    const Capacity_t &factor,
                    const Grid_t &grid)
                    : capacity{grid.volumes() * factor.values()} // volumes are taken into account
                {
                    for (auto j{0ll}; j < this->capacity.cols(); ++j)
                        for (auto i{0ll}; i < this->capacity.rows(); ++i)
                        {
                            assert(!std::isinf(this->capacity(i, j)));
                            assert(!std::isnan(this->capacity(i, j)));
                        }
                }

                /**
                 * @brief Возвращает поле capacity, делённое на заданный шаг по времени.
                 * @param tau Шаг интегрирования по времени (должен быть > 0).
                 * @return Поле capacity / tau.
                 */
                auto Divide(const RealType tau) const
                {
                    assert(tau > 0.0);
                    return (static_cast<RealType>(1.0) / tau) * capacity;
                }

                /**
                 * @brief Вычисляет и сохраняет поле capacity_by_dt = capacity / tau.
                 * @param tau Шаг интегрирования по времени.
                 */
                void divide_by_time_step(const RealType tau)
                {
                    const_cast<Field_t&>(capacity_by_dt) = Divide(tau);
                }

                /** @brief Ёмкостной коэффициент, умноженный на объём контрольного объёма (capacity = volume * factor). */
                const Field_t capacity;
                /** @brief Ёмкостной коэффициент, делённый на шаг по времени и умноженный на объём контрольного объёма. */
                const Field_t capacity_by_dt;
            };
    } // EqSolver
} // GPN