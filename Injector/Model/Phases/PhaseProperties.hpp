/**
 * @file PhaseProperties.hpp
 * @brief Базовые структуры физических свойств фаз флюида (вода, газ) и их фабрики.
 * @details Определяет скалярные свойства (вязкость, плотность, теплоёмкость,
 *          теплопроводность, коэффициент Джоуля–Томсона) и агрегирующие структуры
 *          StationaryPhaseProperties, PhaseProperties, PhasePropertiesJT.
 */
#pragma once

#include <Injector/Grids/Defines.h>

namespace GPN
{
    /**
     * @brief Базовый тег-обёртка над скалярным физическим свойством.
     * @details Предоставляет неявное преобразование к RealType,
     *          чтобы использовать значение непосредственно в арифметике.
     */
    struct SomeProperty
    {
        /** @brief Неявное преобразование к RealType. @return Численное значение свойства. */
        operator RealType() const { return value; }
        /** @brief Численное значение свойства в системных единицах. */
        RealType value;
    };
    /**
     * @brief Динамическая вязкость флюида [Па·с].
     */
    struct Viscosity : public SomeProperty
    {
    };
    /**
     * @brief Плотность флюида [кг/м³].
     */
    struct Density : public SomeProperty
    {
    };
    /**
     * @brief Удельная теплоёмкость флюида при постоянном давлении [Дж/(кг·К)].
     */
    struct SpecificHeatCapacity : public SomeProperty
    {
    };
    /**
     * @brief Коэффициент теплопроводности флюида [Вт/(м·К)].
     */
    struct HeatConductivity : public SomeProperty
    {
    };
    /**
     * @brief Коэффициент Джоуля–Томсона [К/Па].
     * @details При конструировании значение переводится из К/бар в К/Па
     *          умножением на 1e-5.
     */
    struct JouleThomson : public SomeProperty
    {
        // change units
        /**
         * @brief Конструктор с автоматическим переводом единиц.
         * @param value Коэффициент Джоуля–Томсона в К/бар.
         */
        JouleThomson(RealType value)
        : SomeProperty{value*1e-5}
        {}
    };
    /**
     * @brief Коэффициент адиабатического расширения флюида.
     */
    struct AdiabaticExpansion : public SomeProperty
    {
    };

    /**
     * @brief Тепловые свойства неподвижной (стационарной) фазы.
     * @details Хранит плотность, удельную и объёмную теплоёмкость, теплопроводность.
     *          Объёмная теплоёмкость вычисляется автоматически как произведение
     *          удельной теплоёмкости на плотность.
     */
    struct StationaryPhaseProperties
    {
        /** @brief Конструктор копирования (по умолчанию). */
        StationaryPhaseProperties(const StationaryPhaseProperties&) = default;
        /**
         * @brief Конструктор из отдельных физических свойств.
         * @param density Плотность фазы.
         * @param specific_heat_capacity Удельная теплоёмкость фазы.
         * @param heat_conductivity Коэффициент теплопроводности фазы.
         */
        StationaryPhaseProperties(
            Density density,
            SpecificHeatCapacity specific_heat_capacity,
            HeatConductivity heat_conductivity) noexcept
            : density{density},
              specific_heat_capacity{specific_heat_capacity},
              heat_conductivity{heat_conductivity},
              volumetric_heat_capacity{
                  specific_heat_capacity *
                  density}
        {
        }
        /** @brief Плотность фазы [кг/м³]. */
        const RealType density;
        /** @brief Удельная теплоёмкость фазы [Дж/(кг·К)]. */
        const RealType specific_heat_capacity;
        /** @brief Коэффициент теплопроводности фазы [Вт/(м·К)]. */
        const RealType heat_conductivity;
        /** @brief Объёмная теплоёмкость фазы [Дж/(м³·К)]; вычисляется как density × specific_heat_capacity. */
        const RealType volumetric_heat_capacity;
    };

    /**
     * @brief Физические свойства подвижной фазы флюида.
     * @details Расширяет StationaryPhaseProperties динамической вязкостью.
     */
    struct PhaseProperties : public StationaryPhaseProperties
    {
        /**
         * @brief Конструктор из полного набора физических свойств.
         * @param viscosity Динамическая вязкость фазы.
         * @param density Плотность фазы.
         * @param specific_heat_capacity Удельная теплоёмкость фазы.
         * @param heat_conductivity Коэффициент теплопроводности фазы.
         */
        PhaseProperties(
            Viscosity viscosity,
            Density density,
            SpecificHeatCapacity specific_heat_capacity,
            HeatConductivity heat_conductivity) noexcept
            : StationaryPhaseProperties{
                  density, specific_heat_capacity,
                  heat_conductivity},
              viscosity{viscosity}
        {
        }
        /** @brief Динамическая вязкость фазы [Па·с]. */
        const RealType viscosity;
    };

    /**
     * @brief Физические свойства фазы с учётом эффекта Джоуля–Томсона.
     * @details Расширяет PhaseProperties предвычисленным коэффициентом Джоуля–Томсона
     *          и адиабатическим множителем, используемыми в тепловом решателе.
     */
    struct PhasePropertiesJT
    : public PhaseProperties
    {
        /**
         * @brief Конструктор из базовых свойств и параметров Джоуля–Томсона.
         * @param props Базовые физические свойства фазы.
         * @param JT Коэффициент Джоуля–Томсона [К/Па].
         * @param adiabatic_weight Весовой коэффициент адиабатического члена.
         */
        PhasePropertiesJT(
            const PhaseProperties& props,
            const JouleThomson JT,
            const RealType adiabatic_weight) noexcept
            : PhaseProperties{props},
              JT_value{JT},
              adiabatic_factor_value{(1.0 + JT*props.volumetric_heat_capacity)*adiabatic_weight}
        {
        }

        /** @brief Предвычисленный коэффициент Джоуля–Томсона [К/Па]. */
        const RealType JT_value;
        /** @brief Адиабатический множитель для теплового члена уравнения энергии. */
        const RealType adiabatic_factor_value;

        /**
         * @brief Возвращает коэффициент Джоуля–Томсона (независимо от T и P).
         * @return Значение JT_value.
         */
        RealType JT(const auto& /*T*/, const auto& /*P*/) const noexcept
        {
            return JT_value;
        }
        /**
         * @brief Возвращает адиабатический множитель (независимо от T и P).
         * @return Значение adiabatic_factor_value.
         */
        RealType adiabatic_factor(const auto& /*T*/, const auto& /*P*/) const noexcept
        {
            return adiabatic_factor_value;
        }
    };

    /**
     * @brief Физические свойства воды без учёта эффекта Джоуля–Томсона.
     */
    struct Water : public PhaseProperties
    {
        /**
         * @brief Конструктор из базовых свойств фазы.
         * @param props Физические свойства фазы.
         */
        Water(const PhaseProperties &props) noexcept
            : PhaseProperties{props}
        {
        }
    };

    /**
     * @brief Физические свойства воды с учётом эффекта Джоуля–Томсона.
     */
    struct WaterJT : public PhasePropertiesJT
    {
        /**
         * @brief Конструктор из расширенных свойств фазы с коэффициентом Джоуля–Томсона.
         * @param props Свойства фазы, включающие коэффициент Джоуля–Томсона.
         */
        WaterJT(const PhasePropertiesJT &props) noexcept
            : PhasePropertiesJT{props}
        {
        }
    };
} // GPN