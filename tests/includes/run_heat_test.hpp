#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/History/History.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleRatesFactory.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluid.hpp>
#include <Injector/Solver/SolverManager.hpp>

#include "make_heat_test_context.hpp"
#include "IC_BC.hpp"
#include "make_pressure_field_manager.hpp"
#include "make_temperature_field_manager.hpp"
#include "make_history.hpp"
#include "make_cross_flow.hpp"
#include "make_well.hpp"

const GPN::RealType make_standard_fluid_density(const nlohmann::json &data)
{
    return data["fluid"]["density"];
}

template <
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    template <typename, typename> typename CollectorDataFactory_t,
    typename Well_t>
auto run_heat_test(
    HeatTestContext<GPN::Grids::CylinderGridRock> &ctx,
    const GPN::cptr<Well_t> well,
    const GPN::cptr<GPN::History> history,
    const GPN::RealType start_time,
    const GPN::RealType t_minor_step)
{
    auto ptr_pressure_field{
        make_pressure_field_manager<PressureField_t>(
            start_time, ctx.collector_data_factory,
            well, history, ctx.grid2D_rocks,
            ctx.overall_temperature(), ctx.overall_pressure())};
    using CompressibleFluidField_t = std::decay_t<decltype(*ptr_pressure_field)>;

    auto ptr_rates_factory{
        make_rates_field_manager<GPN::FaceProperties::CompressibleRatesFactory>(
            ptr_pressure_field,
            ctx.grid2D_rocks, well, history, ctx.water)};
    using RatesFactory_t = std::decay_t<decltype(*ptr_rates_factory)>;

    const GPN::Heat::HeatBC bc{
        ctx.grid2D,
        std::make_shared<GPN::FunctorBC<
            GPN::History,
            CompressibleFluidField_t,
            RatesFactory_t>>(
            history, ptr_rates_factory, *ctx.geotherma, ctx.grid2D),
        ptr_rates_factory};

    auto ptr_temperature_field{
        make_temperature_field_manager(
            start_time, ctx.collector_heat_data_factory,
            ptr_rates_factory, bc, history, ctx.grid2D,
            ctx.overall_temperature(), ctx.overall_pressure())};

    GPN::EqSolver::SolverManagerGas solver_manager{history, ptr_rates_factory, ptr_temperature_field};
    solver_manager.run(t_minor_step);

    return std::make_pair(ptr_rates_factory, ptr_temperature_field);
}

template <
    template <typename, typename, typename, typename> typename Well_t,
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    template <typename, typename> typename CollectorDataFactory_t>
auto make_well_pressure_and_rates(
    HeatTestContext<GPN::Grids::CylinderGridRock> &ctx,
    const nlohmann::json &data)
{
    const GPN::RealType standard_density{make_standard_fluid_density(data)};
    const auto history{make_history_ptr(data)};
    const auto start_time{read_start_time(data)};
    const auto cross_flows{make_cross_flow(data, standard_density, ctx.core_logs)};
    const auto well{make_well<Well_t>(ctx.rock_field_props, cross_flows, history, ctx.water, ctx.grid2D_rocks)};

    auto ptr_pressure_field{
        make_pressure_field_manager<PressureField_t>(
            start_time, ctx.collector_data_factory,
            well, history, ctx.grid2D_rocks,
            ctx.overall_temperature(), ctx.overall_pressure())};

    auto ptr_rates_factory{
        make_rates_field_manager<GPN::FaceProperties::CompressibleRatesFactory>(
            ptr_pressure_field,
            ctx.grid2D_rocks, well, history, ctx.water)};

    return std::make_tuple(well, ptr_pressure_field, ptr_rates_factory, history);
}

template <
    template <typename, typename, typename, typename> typename Well_t,
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    template <typename, typename> typename CollectorDataFactory_t>
auto make_well_and_run(
    HeatTestContext<GPN::Grids::CylinderGridRock> &ctx,
    const nlohmann::json &data)
{
    const GPN::RealType standard_density{make_standard_fluid_density(data)};

    const auto history{make_history_ptr(data)};
    const auto t_minor_step{read_minor_step(data)};
    const auto start_time{read_start_time(data)};
    const auto cross_flows{make_cross_flow(data, standard_density, ctx.core_logs)};
    const auto well{make_well<Well_t>(ctx.rock_field_props, cross_flows, history, ctx.water, ctx.grid2D_rocks)};
    auto [ptr_rates_factory, ptr_temperature_field] = run_heat_test<PressureField_t, CollectorDataFactory_t>(
        ctx, well, history, start_time, t_minor_step);
    return std::make_tuple(ptr_rates_factory, ptr_temperature_field, history);
}
