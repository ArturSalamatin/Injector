/**
 * @file make_heat_test_context.hpp
 * @brief Aggregates all shared initialization objects for HeatFlow_test.
 *
 * @author Arthur Salamatin
 * @date 2026-04-01
 */

#pragma once

#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluid.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>
#include <Injector/Model/Completion.hpp>
#include <Injector/Model/ExtrudedCasingFactory.hpp>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/FlowField.hpp>
#include <Injector/Solver/State2D.hpp>

#include "make_grid2D.hpp"
#include "make_core_logs.hpp"
#include "make_water.hpp"
#include "make_geotherma.hpp"
#include "get_completion.hpp"
#include "IC_BC.hpp"
#include "generate_stencils_and_steps.hpp"

using json = nlohmann::json;

template <typename RockGrid_t>
struct HeatTestContext
{
    using Grid1D_t = GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>;

    HeatTestContext(const json &data)
        : water{make_water(data)},
          grid2D{make_cylinder_grid2D(data)},
          grid2D_rocks{make_cylinder_grid2D_rocks(grid2D)},
          extr_completion{get_extr_completion(data)},
          core_logs{make_core_logs(data, grid2D->first_coord())},
          base_hydrodynamics{core_logs, read_compressibility_stensils(data)},
          rock_field_props{base_hydrodynamics, water, grid2D_rocks},
          core_heat_logs{make_core_heat_logs(data, core_logs)},
          heat_logs{core_heat_logs, core_logs.porosity, water},
          heat_props{heat_logs, grid2D},
          heat_face_props{heat_props, grid2D},
          geotherma{make_geotherma_uptr(data, grid2D->first_coord())},
          initial_temperature_ptr{make_temperature_field_ptr(data, geotherma, grid2D)},
          initial_temperature{*initial_temperature_ptr},
          initial_pressure_ptr{make_pressure_field_ptr(data, core_logs.ext_pressure, grid2D)},
          initial_pressure{*initial_pressure_ptr},
          overall_temperature{&initial_temperature.cur_state},
          overall_pressure{&initial_pressure.cur_state},
          collector_data_factory{water, core_logs, make_compressibility(data, core_logs),
                                 grid2D_rocks, *overall_temperature, *overall_pressure},
          collector_heat_data_factory{water, core_logs, core_heat_logs, extr_completion,
                                      grid2D, *overall_temperature, *overall_pressure}
    {
        heat_props.apply_well(extr_completion);
        heat_face_props.apply_well(extr_completion);
    }

    HeatTestContext(const HeatTestContext &) = delete;
    HeatTestContext(HeatTestContext &&) = default;

    GPN::PhasePropertiesJT water;
    GPN::cptr<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> grid2D;
    GPN::cptr<RockGrid_t> grid2D_rocks;
    GPN::Completion::ExtrudedCasing extr_completion;
    GPN::Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
    GPN::LiquidLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t> base_hydrodynamics;
    GPN::LiquidProperties::Rocks::RocksProps<RockGrid_t> rock_field_props;
    GPN::Logs::Rocks::HeatSolidLogs<Grid1D_t> core_heat_logs;
    GPN::Logs::Rocks::HeatLogs<Grid1D_t> heat_logs;
    GPN::Properties::Rocks::HeatProps<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> heat_props;
    GPN::FaceProperties::Rocks::HeatFaceProps<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> heat_face_props;
    std::unique_ptr<const GPN::Logs::Geotherma> geotherma;
    GPN::cptr<GPN::EqSolver::State::State2D> initial_temperature_ptr;
    GPN::EqSolver::State::State2D initial_temperature;
    GPN::cptr<GPN::EqSolver::State::State2D> initial_pressure_ptr;
    GPN::EqSolver::State::State2D initial_pressure;
    GPN::GridNodeValues2D *overall_temperature;
    GPN::GridNodeValues2D *overall_pressure;
    GPN::CollectorDataFactory<GPN::PhasePropertiesJT, RockGrid_t> collector_data_factory;
    GPN::CollectorHeatDataFactory<GPN::PhasePropertiesJT, GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
        collector_heat_data_factory;
};

auto make_heat_test_context(const json &data)
{
    return HeatTestContext<GPN::Grids::CylinderGridRock>{data};
}
