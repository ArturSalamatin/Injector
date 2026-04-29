/**
 * @file get_completion.hpp
 * @brief Фабричные функции для создания обсадной колонны скважины из JSON-конфигурации.
 */

#pragma once

#include <vector>
#include <map>
#include <limits>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/GridsFactory.hpp>

#include <Injector/Model/Completion.hpp>

#include "set_is_permeable_stencils.hpp"

using json = nlohmann::json;

using VR = std::vector<GPN::RealType>;

/**
 * @brief Создаёт обсадную колонну по JSON-конфигурации и одномерной вертикальной сетке.
 * @details Строит все элементы конструкции: колонну, трубу, текущий флюид, кольцевое пространство и цемент.
 * @param data   JSON-объект с параметрами скважины и флюида.
 * @param grid_z Одномерная вертикальная сетка (ось z).
 * @return Карта MaterialType → VarRing, описывающая обсадную колонну.
 */
const auto get_completion(const json &data, const auto &grid_z)
{
    using namespace std;

    using namespace GPN;
    using namespace GPN::Grids;
    using namespace GPN::Completion;

    map<MaterialType::material_type, VarRing> casing;

    { // column
        const auto &data2 = data["completion"]["column"];
        casing.emplace(
            Completion::MaterialType::Column,
            FactoryVarRing::create_column(
                VarRing{
                    VarRingSimple{
                        VarColumn{
                            Completion::Density{data2["density"].get<VR>()},
                            Completion::SpecificHeatCapacity{data2["specific_heat_capacity"].get<VR>()},
                            Completion::HeatConductivity{data2["heat_conductivity"].get<VR>()}},
                        Completion::VarThickness{data2["radial_thickness"].get<VR>()},
                        Completion::VarDepth{data2["depth_interval"].get<VR>()}},
                    Completion::VarInnerRadius{data2["inner_radius"].get<VR>()}},
                grid_z));
    }
    { // tube
        const auto &data2 = data["completion"]["tube"];
        casing.emplace(
            Completion::MaterialType::Tube,
            FactoryVarRing::create_tube(
                VarRing{
                    VarRingSimple{
                        VarTube{
                            Completion::Density{data2["density"].get<VR>()},
                            Completion::SpecificHeatCapacity{data2["specific_heat_capacity"].get<VR>()},
                            Completion::HeatConductivity{data2["heat_conductivity"].get<VR>()}},
                        Completion::VarThickness{data2["radial_thickness"].get<VR>()},
                        Completion::VarDepth{data2["depth_interval"].get<VR>()}},
                    Completion::VarInnerRadius{data2["inner_radius"].get<VR>()}},
                casing.at(MaterialType::Column),
                grid_z));
    }
    { // flowing fluid
        const auto &data2 = data["fluid"];

        const Flow flow_ring_props{
            GPN::Density{data2.value<RealType>("density", std::numeric_limits<double>::quiet_NaN())},
            GPN::SpecificHeatCapacity{data2.value<RealType>("specific_heat_capacity", std::numeric_limits<double>::quiet_NaN())},
            GPN::HeatConductivity{data2.value<RealType>("heat_conductivity", std::numeric_limits<double>::quiet_NaN())}};

        casing.emplace(
            Completion::MaterialType::Flow,
            FactoryVarRing::create_flow(
                flow_ring_props,
                casing.at(MaterialType::Tube),
                casing.at(MaterialType::Column),
                grid_z));
    }

    { // annulus
        const auto &data2 = data["completion"]["annulus"];

        const VarAnnulus annulus_ring_props{
            Completion::Density{data2["density"].get<VR>()},
            Completion::SpecificHeatCapacity{data2["specific_heat_capacity"].get<VR>()},
            Completion::HeatConductivity{data2["heat_conductivity"].get<VR>()}};

        casing.emplace(
            Completion::MaterialType::Annulus,
            FactoryVarRing::create_annulus(
                annulus_ring_props,
                Completion::VarDepth{data2["depth_interval"].get<VR>()},
                casing.at(MaterialType::Tube),
                casing.at(MaterialType::Column),
                grid_z));
    }

    { // cement
        const auto &data2 = data["completion"]["cement"];
        casing.emplace(Completion::MaterialType::Cement,
                       FactoryVarRing::create_cement(
                           VarRingSimple{
                               VarCement{
                                   Completion::Density{data2["density"].get<VR>()},
                                   Completion::SpecificHeatCapacity{data2["specific_heat_capacity"].get<VR>()},
                                   Completion::HeatConductivity{data2["heat_conductivity"].get<VR>()}},
                               Completion::VarThickness{data2["radial_thickness"].get<VR>()},
                               Completion::VarDepth{data2["depth_interval"].get<VR>()}},
                           casing.at(MaterialType::Column),
                           grid_z));
    }

    return casing;
}


/**
 * @brief Создаёт обсадную колонну из JSON-конфигурации с автоматической генерацией сетки.
 * @details Сетка по z строится по параметрам z_minor_step и толщинам пластов из data.
 * @param data JSON-объект с параметрами сетки, коллектора и скважины.
 * @return Карта MaterialType → VarRing, описывающая обсадную колонну.
 */
const auto get_completion(const json &data)
{
    using namespace GPN;

    const auto
        z_minor_step{data["grid"]["z_minor_step"].get<RealType>()}; // m  
    const auto is_permeable_stencils{set_is_permeable_stencils(data)};  
    const auto thickness{data["collector"]["thickness"].get<VR>()};

    const auto z_stencils{Grids::Factory::generate_dual_grid_stencils_from_steps(
        0.0, thickness)};
    Grids::RefinerVerticle z_refiner{z_minor_step, is_permeable_stencils};
    const auto temp_grid_z{
        Grids::Factory::create_axes<CoordinateTypes::Z>(
            z_refiner, z_stencils)};

            return get_completion(data, temp_grid_z);
}

/**
 * @brief Создаёт экструдированную обсадную колонну из JSON-конфигурации.
 * @details Вызывает get_completion(data) и передаёт результат в VarExtrudedCasingFactory::create.
 * @param data JSON-объект с параметрами скважины.
 * @return Объект ExtrudedCasing — обсадная колонна, экструдированная вдоль оси z.
 */
const auto get_extr_completion(const json &data)
{
        return GPN::Completion::VarExtrudedCasingFactory::create(get_completion(data));
}