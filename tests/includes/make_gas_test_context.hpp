#pragma once

#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>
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

template <typename Gas_t>
struct GasTestContext
{
    using Grid1D_t = GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>;
    using RockGrid_t = GPN::Grids::CylinderGridRock;

    // Full construction from data: grid, logs, gas, T/P all from the same json
    GasTestContext(const Gas_t &gas_, const json &data)
        : gas{gas_},
          grid2D{make_cylinder_grid2D(data)},
          grid2D_rocks{make_cylinder_grid2D_rocks(grid2D)},
          extr_completion{get_extr_completion(data)},
          core_logs{make_core_logs(data, grid2D->first_coord())},
          core_heat_logs{make_core_heat_logs(data, core_logs)},
          geotherma{make_geotherma_uptr(data, grid2D->first_coord())},
          initial_temperature_ptr{make_temperature_field_ptr(data, geotherma, grid2D)},
          initial_temperature{*initial_temperature_ptr},
          initial_pressure_ptr{make_pressure_field_ptr(data, core_logs.ext_pressure, grid2D)},
          initial_pressure{*initial_pressure_ptr},
          overall_temperature{&initial_temperature.cur_state},
          overall_pressure{&initial_pressure.cur_state},
          collector_data_factory{gas, core_logs, grid2D_rocks,
                                 *overall_temperature, *overall_pressure},
          collector_heat_data_factory{gas, core_logs, core_heat_logs, extr_completion,
                                      grid2D, *overall_temperature, *overall_pressure}
    {
    }

    // Partial construction: reuses grid/logs/completion from base_ctx,
    // but builds its own gas, geotherma, T/P from data_own.
    // Used when FIELD-GAS shares structural context with POINT-GAS.
    template <typename BaseGas_t>
    GasTestContext(const Gas_t &gas_, const GasTestContext<BaseGas_t> &base_ctx, const json &data_own)
        : gas{gas_},
          grid2D{base_ctx.grid2D},
          grid2D_rocks{base_ctx.grid2D_rocks},
          extr_completion{base_ctx.extr_completion},
          core_logs{base_ctx.core_logs},
          core_heat_logs{base_ctx.core_heat_logs},
          geotherma{make_geotherma_uptr(data_own, grid2D->first_coord())},
          initial_temperature_ptr{make_temperature_field_ptr(data_own, geotherma, grid2D)},
          initial_temperature{*initial_temperature_ptr},
          initial_pressure_ptr{make_pressure_field_ptr(data_own, base_ctx.core_logs.ext_pressure, grid2D)},
          initial_pressure{*initial_pressure_ptr},
          overall_temperature{&initial_temperature.cur_state},
          overall_pressure{&initial_pressure.cur_state},
          collector_data_factory{gas, core_logs, grid2D_rocks,
                                 *overall_temperature, *overall_pressure},
          collector_heat_data_factory{gas, core_logs, core_heat_logs, extr_completion,
                                      grid2D, *overall_temperature, *overall_pressure}
    {
    }

    GasTestContext(const GasTestContext &) = delete;
    GasTestContext(GasTestContext &&) = default;

    Gas_t gas;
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
    GPN::GridNodeValues2D *overall_temperature;
    GPN::GridNodeValues2D *overall_pressure;
    GPN::CollectorDataFactory<Gas_t, RockGrid_t> collector_data_factory;
    GPN::CollectorHeatDataFactory<Gas_t, GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
        collector_heat_data_factory;
};

template <typename Gas_t>
auto make_gas_test_context(const Gas_t &gas, const json &data)
{
    return GasTestContext<Gas_t>{gas, data};
}

template <typename Gas_t, typename BaseGas_t>
auto make_gas_test_context(const Gas_t &gas, const GasTestContext<BaseGas_t> &base_ctx, const json &data_own)
{
    return GasTestContext<Gas_t>{gas, base_ctx, data_own};
}
