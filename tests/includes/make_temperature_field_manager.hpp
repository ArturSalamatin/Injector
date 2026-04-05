/**
 * @file make_pressure_field_manager.hpp
 * @brief The file describes the well object creation from a json data
 *
 * 1. By default, an RFP pressure control is assumed. So, it is expected that the
 * nodes "collector->explicit->weights" and "history->rate" exist in the json file.
 *
 * 2. Bottomhole pressure control is introduced. So, instead of these two nodes one may expect
 * "history->control_type = bottomhole_pressure" and "history->dynamic->bottomhole_pressure".
 *
 * @author Arthur Salamatin
 * @date 2026-01-21
 */

#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/History/History.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

#include <Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp>
#include <Injector/Model/Heat/TemperatureField.hpp>

template <
    typename FlowFactory_t,
    typename Gas_t,
    typename CollectorGrid2D_t = GPN::Grids::StructuredCylinderGrid2DAxisymmetric,
    typename SolverGrid2D_t = GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
auto make_temperature_field_manager(
    const GPN::RealType start_time,
    const GPN::CollectorHeatDataFactory<Gas_t, CollectorGrid2D_t> &
        collector_heat_data_factory,
    const GPN::cptr<FlowFactory_t> mass_flux_factory,
    const GPN::Heat::HeatBC<FlowFactory_t> &bc,
    const GPN::cptr<GPN::History> history,
    const GPN::cptr<SolverGrid2D_t> grid2D_ptr,
    GPN::GridNodeValues2D &overall_temperature,
    const GPN::GridNodeValues2D &overall_pressure)
{
    using namespace GPN;

    return std::make_shared<Heat::TemperatureField<
        CollectorHeatDataFactory<Gas_t, CollectorGrid2D_t>,
        FlowFactory_t,
        SolverGrid2D_t, Gas_t,
        GPN::History>>(
        start_time,
        collector_heat_data_factory,
        mass_flux_factory,
        bc,
        history,
        grid2D_ptr,
        overall_temperature,
        overall_pressure);
}
