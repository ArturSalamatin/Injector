/**
 * @file make_geotherma.hpp
 * @brief Фабричные функции для создания геотермы и начальных полей температуры/давления.
 */

#pragma once

#include <vector>
#include <exception>
#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Solver/State2D.hpp>

#include "generate_stencils_and_steps.hpp"
#include "make_history.hpp"
#include "IC_BC.hpp"

using VR = std::vector<GPN::RealType>;

/**
 * @brief Создаёт объект геотермы из JSON-конфигурации.
 * @details Поддерживает два типа: "const" (постоянная температура) и
 *          "interpolate" (линейная интерполяция по заданным узлам).
 * @param data   JSON-объект с разделом "collector.geotherma".
 * @param grid_z Одномерная вертикальная сетка (ось z).
 * @return Объект Logs::Geotherma с распределением пластовой температуры.
 */
const GPN::Logs::Geotherma make_geotherma(const json &data, const auto grid_z)
{
    using namespace GPN;

    const auto &data1 = data["collector"]["geotherma"];

    const std::string geotherma_type{data1["type"].get<std::string>()};
    if (geotherma_type == "const")
    {
        return Logs::GeothermaFactory::create(data1["const"]["initTemperature"].get<RealType>(), grid_z);
    }
    else if (geotherma_type == "interpolate")
    {
        const auto &data2 = data1["interpolate"];
        const VR nodes = data2["z_nodes"].get<VR>();
        const VR vals = data2["t_vals"].get<VR>();
        const RealType z_top = data2["z_top"].get<RealType>();
        return Logs::GeothermaFactory::create(
            nodes,
            vals,
            z_top,
            grid_z);
    }
    else
        throw std::runtime_error("Incorrect radial grid descriptors.");
}

/**
 * @brief Создаёт геотерму и оборачивает её в unique_ptr.
 * @param data   JSON-объект с параметрами коллектора.
 * @param grid_z Одномерная вертикальная сетка (ось z).
 * @return unique_ptr на константный объект Logs::Geotherma.
 */
std::unique_ptr<const GPN::Logs::Geotherma> make_geotherma_uptr(const json &data, const auto grid_z)
{
    using namespace GPN;
    return std::make_unique<GPN::Logs::Geotherma>(make_geotherma(data, grid_z));
}

/**
 * @brief Создаёт начальное поле температуры, инициализированное геотермой.
 * @param data     JSON-объект (используется для считывания start_time).
 * @param geotherma unique_ptr на объект геотермы.
 * @param grid2D   Указатель на двумерную цилиндрическую сетку.
 * @return shared_ptr на State2D с начальным полем температуры.
 */
std::shared_ptr<GPN::EqSolver::State::State2D> make_temperature_field_ptr(
    const json &data,
    const std::unique_ptr<const GPN::Logs::Geotherma> &geotherma,
    const std::shared_ptr<const GPN::Grids::StructuredCylinderGrid2DAxisymmetric> grid2D)
{
    using namespace GPN;
    const auto start_time{read_start_time(data)};
    return std::make_shared<EqSolver::State::State2D>(
        GPN::ICFactory(start_time, grid2D, *geotherma));
}

/**
 * @brief Создаёт начальное поле давления, инициализированное внешним давлением пласта.
 * @param data         JSON-объект (используется для считывания start_time).
 * @param ext_pressure Распределение внешнего давления по пластам (каротаж).
 * @param grid2D       Указатель на двумерную цилиндрическую сетку.
 * @return shared_ptr на State2D с начальным полем давления.
 */
std::shared_ptr<GPN::EqSolver::State::State2D> make_pressure_field_ptr(
    const json &data,
    const GPN::Logs::ExternalPressure &ext_pressure,
    const std::shared_ptr<const GPN::Grids::StructuredCylinderGrid2DAxisymmetric> grid2D)
{
    using namespace GPN;
    const auto start_time{read_start_time(data)};
    return std::make_shared<EqSolver::State::State2D>(
        EqSolver::State::State2D::FillWithFunctor(*grid2D, FunctorIC{ext_pressure}, start_time));
}