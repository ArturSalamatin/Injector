/**
 * @file make_water.hpp
 * @brief Фабричная функция для создания объекта воды с поправкой Джоуля–Томсона.
 */

#pragma once

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>

using json = nlohmann::json;

/**
 * @brief Создаёт объект PhasePropertiesJT (вода) из JSON-конфигурации.
 * @details Считывает вязкость, плотность, теплоёмкость, теплопроводность,
 *          коэффициент Джоуля–Томсона и адиабатический вес флюида.
 * @param data JSON-объект с разделом "fluid".
 * @return Объект PhasePropertiesJT, описывающий воду с поправкой Джоуля–Томсона.
 */
GPN::PhasePropertiesJT make_water(const json &data)
{
  using namespace GPN;
  using namespace GPN::Phases;

  /*fluid*/
  RealType
      viscosity{data["fluid"]["viscosity"]},
      density{data["fluid"]["density"]},
      capacity{data["fluid"]["specific_heat_capacity"]},
      heat_conductivity{data["fluid"]["heat_conductivity"]},
      joule_thomson{data["fluid"]["joule_thomson"]},
      adiabatic_weight{data["fluid"]["adiabatic_weight"]};

  return PhasePropertiesJT{
      FluidFactory::create_water_JT(
          Viscosity{viscosity},
          GPN::Density{density},
          GPN::SpecificHeatCapacity{capacity},
          GPN::HeatConductivity{heat_conductivity},
          JouleThomson{joule_thomson},
          adiabatic_weight)};
}