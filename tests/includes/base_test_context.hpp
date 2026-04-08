#pragma once

#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>
#include <Injector/Model/Completion.hpp>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Solver/State2D.hpp>

#include "make_grid2D.hpp"
#include "make_core_logs.hpp"
#include "make_geotherma.hpp"
#include "get_completion.hpp"
#include "IC_BC.hpp"

using json = nlohmann::json;

template <typename RockGrid_t>
struct BaseTestContext
{
    using Grid1D_t = GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>;

    explicit BaseTestContext(const json &data)
        : grid2D{make_cylinder_grid2D(data)},
          grid2D_rocks{make_cylinder_grid2D_rocks(grid2D)},
          extr_completion{get_extr_completion(data)},
          core_logs{make_core_logs(data, grid2D->first_coord())},
          core_heat_logs{make_core_heat_logs(data, core_logs)},
          geotherma{make_geotherma_uptr(data, grid2D->first_coord())},
          initial_temperature_ptr{make_temperature_field_ptr(data, geotherma, grid2D)},
          initial_temperature{*initial_temperature_ptr},
          initial_pressure_ptr{make_pressure_field_ptr(data, core_logs.ext_pressure, grid2D)},
          initial_pressure{*initial_pressure_ptr}
    {
    }

    BaseTestContext(const BaseTestContext &) = delete;
    BaseTestContext(BaseTestContext &&) = default;

    GPN::GridNodeValues2D &overall_temperature() { return initial_temperature.cur_state; }
    GPN::GridNodeValues2D &overall_pressure()    { return initial_pressure.cur_state; }
    const GPN::GridNodeValues2D &overall_temperature() const { return initial_temperature.cur_state; }
    const GPN::GridNodeValues2D &overall_pressure()    const { return initial_pressure.cur_state; }

    GPN::cptr<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> grid2D;
    GPN::cptr<RockGrid_t> grid2D_rocks;
    GPN::Completion::ExtrudedCasing extr_completion;
    GPN::Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
    GPN::Logs::Rocks::HeatSolidLogs<Grid1D_t> core_heat_logs;
    std::unique_ptr<const GPN::Logs::Geotherma> geotherma;
    GPN::cptr<GPN::EqSolver::State::State2D> initial_temperature_ptr;
    GPN::EqSolver::State::State2D initial_temperature;
    GPN::cptr<GPN::EqSolver::State::State2D> initial_pressure_ptr;
    GPN::EqSolver::State::State2D initial_pressure;
};
