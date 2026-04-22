/**
 * @file FluidFactory.hpp
 * @brief Фабрика физических свойств жидкой фазы (вода).
 * @details Предоставляет статические методы создания объектов Water и WaterJT
 *          с фиксированными или пользовательскими параметрами.
 */
#pragma once

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>

namespace GPN
{
    namespace Phases
    {
        /**
         * @brief Фабрика для создания объектов свойств воды.
         * @details Поддерживает два режима: создание с параметрами по умолчанию
         *          (по заданным T и P) и создание с явно указанными физическими свойствами.
         *          Также предоставляет метод для создания воды с коэффициентом Джоуля–Томсона.
         */
        struct FluidFactory
        {
            /**
             * @brief Конструктор с параметрами по умолчанию для воды.
             * @details Создаёт воду со стандартными свойствами (μ=6e-4, ρ=1000, Cp=4000, λ=0.6),
             *          параметры temperature и pressure в текущей реализации не используются.
             * @param temperature Температура [К] (зарезервировано).
             * @param pressure Давление [Па] (зарезервировано).
             */
            FluidFactory(RealType temperature, RealType pressure)
                : water{create_water(temperature, pressure)}
            {
            }
            /**
             * @brief Конструктор с явно заданными физическими свойствами воды.
             * @param viscosity Динамическая вязкость воды.
             * @param density Плотность воды.
             * @param mass_heat_capacity Удельная теплоёмкость воды.
             * @param heat_conductivity Теплопроводность воды.
             */
            FluidFactory(Viscosity viscosity,
                         Density density,
                         SpecificHeatCapacity mass_heat_capacity,
                         HeatConductivity heat_conductivity)
                : water{create_water(
                      viscosity,
                      density,
                      mass_heat_capacity,
                      heat_conductivity)}
            {
            }

            /** @brief Свойства воды, созданные при конструировании фабрики. */
            PhaseProperties water;

            /**
             * @brief Создаёт воду со стандартными свойствами (T и P не используются).
             * @param temperature Температура [К] (не используется).
             * @param pressure Давление [Па] (не используется).
             * @return Объект Water со стандартными свойствами.
             */
            static Water create_water(RealType temperature, RealType pressure)
            {
                return {
                    PhaseProperties{
                        Viscosity{6e-4},
                        Density{1000},
                        SpecificHeatCapacity{4000},
                        HeatConductivity{0.6}}};
            }

            /**
             * @brief Создаёт воду с пользовательскими физическими свойствами.
             * @param viscosity Динамическая вязкость воды.
             * @param density Плотность воды.
             * @param specific_heat_capacity Удельная теплоёмкость воды.
             * @param heat_conductivity Теплопроводность воды.
             * @return Объект Water с заданными свойствами.
             */
            static Water create_water(
                Viscosity viscosity,
                Density density,
                SpecificHeatCapacity specific_heat_capacity,
                HeatConductivity heat_conductivity)
            {
                return {
                    PhaseProperties{
                        viscosity,
                        density,
                        specific_heat_capacity,
                        heat_conductivity}};
            }

            /**
             * @brief Создаёт воду с учётом эффекта Джоуля–Томсона.
             * @param viscosity Динамическая вязкость воды.
             * @param density Плотность воды.
             * @param specific_heat_capacity Удельная теплоёмкость воды.
             * @param heat_conductivity Теплопроводность воды.
             * @param joule_thomson Коэффициент Джоуля–Томсона [К/бар].
             * @param adiabatic_weight Весовой коэффициент адиабатического члена.
             * @return Объект WaterJT с заданными свойствами и коэффициентом Джоуля–Томсона.
             */
            static WaterJT create_water_JT(
                Viscosity viscosity,
                Density density,
                SpecificHeatCapacity specific_heat_capacity,
                HeatConductivity heat_conductivity,
                JouleThomson joule_thomson,
                const RealType adiabatic_weight)
            {
                return WaterJT{
                    PhasePropertiesJT{
                        PhaseProperties{
                            viscosity,
                            density,
                            specific_heat_capacity,
                            heat_conductivity},
                        joule_thomson,
                        adiabatic_weight}};
            }
        };

    } // Phases
} // GPN
