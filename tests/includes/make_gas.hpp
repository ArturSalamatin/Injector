#pragma once

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/GasFactory.hpp>

using json = nlohmann::json;

auto make_point_gas(const json &data)
{
    using namespace GPN;
    using namespace GPN::Phases;

    /*fluid*/
    RealType
        viscosity{data["fluid"]["viscosity"]},
        density{data["fluid"]["density"]},
        specific_heat_capacity{data["fluid"]["specific_heat_capacity"]}
    //   ,
    //   heat_conductivity{data["fluid"]["heat_conductivity"]},
    //   joule_thomson{data["fluid"]["joule_thomson"]},
    //   adiabatic_weight{data["fluid"]["adiabatic_weight"]}
    ;

    return GasPhase::GasPointFactory::create(
        PhasePointProperties::Viscosity{viscosity},
        PhasePointProperties::Density{density},
        PhasePointProperties::SpecificHeatCapacity{specific_heat_capacity});
}

auto make_field_gas(const json &data)
{
    using namespace GPN;
    using namespace GPN::Phases;

    /*fluid*/
    // RealType
    //     viscosity{data["fluid"]["viscosity"]},
    //     density{data["fluid"]["density"]}
    //,
    //   capacity{data["fluid"]["specific_heat_capacity"]},
    //   heat_conductivity{data["fluid"]["heat_conductivity"]},
    //   joule_thomson{data["fluid"]["joule_thomson"]},
    //   adiabatic_weight{data["fluid"]["adiabatic_weight"]}
    ;

    GasPhase::TableLinearPropertyFactory factory{
        -2.15, 1.0, -7.123351235, 4.4564561346, 1.0, 2.0, 3.0};
    const auto viscosity{
        factory.create_linear(15ll, 31ll)};
    const auto density{
        factory.create_linear(35ll, 71ll)};
    const auto specific_heat_capacity{
        factory.create_linear(35ll, 71ll)};

    return GasPhase::GasFieldFactory::create(
        PhaseFieldProperties::Viscosity{viscosity},
        PhaseFieldProperties::Density{density},
        PhaseFieldProperties::SpecificHeatCapacity{specific_heat_capacity});
}