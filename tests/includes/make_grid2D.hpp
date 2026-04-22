/**
 * @file make_grid2D.hpp
 * @brief The file describes the 2D grid object creation from a json data
 * for both entire domain and its map for the collector only
 *
 * @author Arthur Salamatin
 * @date 2026-03-23
 */

#pragma once

#include <vector>
#include <string>
#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>

#include <Injector/Model/Well/WellHoles.hpp>
#include <Injector/Model/Well/WellFactory.hpp>
#include <Injector/Model/Completion.hpp>

#include "set_is_permeable_stencils.hpp"
#include "get_completion.hpp"
#include "make_r_stencils.hpp"

using VR = std::vector<GPN::RealType>;

/**
 * @brief Создаёт двумерную осесимметричную цилиндрическую сетку из JSON-конфигурации.
 * @details Строит вертикальный рефайнер по z_minor_step и признаку проницаемости,
 *          вычисляет радиальные стенсилы через WellHoles, применяет радиальный рефайнер
 *          (равномерный или логарифмический) и создаёт сетку через CylinderGridFactory.
 * @param data JSON-объект с параметрами сетки ("grid"), коллектора и скважины.
 * @return shared_ptr на StructuredCylinderGrid2DAxisymmetric.
 */
auto make_cylinder_grid2D(const json &data)
{
    using namespace GPN;
    /*completion*/
    // z-refiner
    const auto is_permeable_stencils{set_is_permeable_stencils(data)};
    const auto thickness{data["collector"]["thickness"].get<VR>()};
    const auto
        z_minor_step{data["grid"]["z_minor_step"].get<RealType>()}; // m
    const auto z_stencils{Grids::Factory::generate_dual_grid_stencils_from_steps(
        0.0, thickness)};
    Grids::RefinerVerticle z_refiner{z_minor_step, is_permeable_stencils};
    const auto temp_grid_z{
        Grids::Factory::create_axes<CoordinateTypes::Z>(
            z_refiner, z_stencils)};
    const Completion::Casing<Completion::VarRing> completion{get_completion(data, temp_grid_z)};
    /*END*/

    // r_stencils
    const auto well_holes{WellHoles{WellHolesFactory::create(completion)}};
    const VR r_stencils{
        well_holes.get_stencils(
            data["grid"]["r_start"].get<RealType>(),
            data["grid"]["r_end"].get<RealType>())};
    // r-refiner
    const Grids::AbstractRefinerRadial *r_refiner{
        make_r_refiner(data)};
    /*END*/

    const auto r_nodes{r_refiner->refine(r_stencils)};
    // the grid itself
    return Grids::CylinderGridFactory::create(
        z_refiner, z_stencils,
        r_nodes);
}

/**
 * @brief Создаёт сетку пород (CylinderGridRock) как отображение двумерной сетки на коллектор.
 * @param grid2D Указатель на двумерную цилиндрическую осесимметричную сетку.
 * @return shared_ptr на CylinderGridRock.
 */
auto make_cylinder_grid2D_rocks(const auto grid2D)
{
    using namespace GPN;
    return std::make_shared<Grids::CylinderGridRock>(grid2D);
}
