/**
 * @file BCFunctor.hpp
 * @brief Простейший функтор граничных условий постоянного значения для тестов.
 */

#pragma once

#include <Injector/Grids/Defines.h>
#include <Injector/Solver/BoundaryConditions.hpp>

namespace GPN
{
    /**
     * @brief Функтор граничных условий, возвращающий фиксированное значение первого рода.
     * @details Используется в тестах как заглушка для граничных условий:
     *          на всех границах возвращает BC_I с константным значением val.
     */
    struct BCFunctor : public GPN::BoundaryConditions::GeneralBC::BCFunctorBase
    {
        /**
         * @brief Конструктор.
         * @param val Константное значение граничного условия первого рода.
         */
        BCFunctor(const RealType val) : out{BC_descriptor::BC_I(val)} {}

        /**
         * @brief Граничное условие на West/East границах (по оси r).
         * @param[in] z_id Индекс узла по вертикальной оси (не используется).
         * @param[in] r    Радиальная координата (не используется).
         * @param[in] t    Текущее время (не используется).
         * @param[in] bc_type Тип граничного условия (не используется).
         * @return Дескриптор граничного условия первого рода с константным значением.
         */
        BC_descriptor operator()(const ptrdiff_t, const RealType, const RealType,
                            const BCType) const override
        {
            return out;
        }

        /**
         * @brief Граничное условие на South/North границах (по оси z).
         * @param[in] z    Вертикальная координата (не используется).
         * @param[in] r_id Индекс узла по радиальной оси (не используется).
         * @param[in] t    Текущее время (не используется).
         * @param[in] bc_type Тип граничного условия (не используется).
         * @return Дескриптор граничного условия первого рода с константным значением.
         */
        BC_descriptor operator()(const RealType, const ptrdiff_t, const RealType,
                            const BCType) const override
        {
            return out;
        }

    protected:
        /** @brief Хранимый дескриптор граничного условия первого рода. */
        const BC_descriptor out;
    };
} // GPN