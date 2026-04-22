/**
 * @file water_test.cpp
 * @brief Тест создания объектов воды (PhaseProperties) через FluidFactory:
 *        проверка конструирования с нулевыми, заданными и JT-параметрами.
 */
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>

#include <catch2/catch_test_macros.hpp>

using namespace GPN;
using namespace GPN::Phases;

RealType viscosity{6e-4}, density{1000}, capacity{4200}, heat_conductivity{0.6}, joule_thomson{-0.02};

/** @brief Тест фабрики воды: создаёт объекты FluidFactory::create_water и
 *         FluidFactory::create_water_JT с различными параметрами и проверяет
 *         отсутствие ошибок при конструировании. */
TEST_CASE("water_test")
{
    auto water1{FluidFactory::create_water(0.0, 0.0)};
    const auto water2{
        FluidFactory::create_water(
            Viscosity{viscosity},
            Density{density},
            SpecificHeatCapacity{capacity},
            HeatConductivity{heat_conductivity})};

    const auto water_JT{
        FluidFactory::create_water_JT(
            Viscosity{viscosity},
            Density{density},
            SpecificHeatCapacity{capacity},
            HeatConductivity{heat_conductivity},
            JouleThomson{joule_thomson},
            1.0)};
}
