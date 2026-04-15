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
    const RealType
        viscosity{data["fluid"]["viscosity"]},
        density{data["fluid"]["density"]},
        specific_heat_capacity{data["fluid"]["specific_heat_capacity"]},
        heat_conductivity{data["fluid"]["heat_conductivity"]},
        joule_thomson{data["fluid"]["joule_thomson"]},
        adiabatic_factor{data["fluid"]["adiabatic_factor"]};

    return GasPhase::GasPointFactory::create(
        PhasePointProperties::Viscosity{viscosity},
        PhasePointProperties::Density{density},
        PhasePointProperties::SpecificHeatCapacity{specific_heat_capacity},
        PhasePointProperties::JouleThomson{joule_thomson},
        PhasePointProperties::AdiabaticFactor{adiabatic_factor},
        PhasePointProperties::HeatConductivity{heat_conductivity}
        );
}

auto make_field_gas(const json &data)
{
    using namespace GPN;
    using namespace GPN::Phases;
    
    const RealType heat_conductivity{data["fluid"]["heat_conductivity"]};
    const RealType joule_thomson{data["fluid"]["joule_thomson"]};
    const RealType adiabatic_weight{data["fluid"]["adiabatic_weight"]};
    const RealType adiabatic_factor{data["fluid"]["adiabatic_factor"]};

    return GasPhase::GasFieldFactory::create(
        data["fluid"]["viscosity_path"],
        data["fluid"]["density_path"],
        data["fluid"]["specific_heat_capacity_path"],
        data["fluid"]["joule_thomson_path"],
        data["fluid"]["adiabatic_factor_path"],
        PhasePointProperties::HeatConductivity{heat_conductivity});
}