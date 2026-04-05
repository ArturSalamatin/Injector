#pragma once

#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/History/History.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasFluid.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp>
#include <Injector/Solver/SolverManager.hpp>

#include "make_gas_test_context.hpp"
#include "make_history.hpp"
#include "make_cross_flow.hpp"
#include "make_well.hpp"
#include "make_pressure_field_manager.hpp"
#include "make_temperature_field_manager.hpp"
#include "IC_BC.hpp"

// Primary overload: uses grid/logs/T/P from ctx (same data source as ctx)
template <
    template <typename, typename, typename, typename> typename Well_t,
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    typename Gas_t>
auto make_gas_well_pressure_and_rates(
    GasTestContext<Gas_t> &ctx,
    const nlohmann::json &data)
{
    const auto history{make_history_ptr(data)};
    const auto start_time{read_start_time(data)};
    const auto cross_flows{make_cross_flow(data, ctx.core_logs)};
    const auto well{make_well<Well_t>(
        ctx.core_logs, cross_flows, history, ctx.gas,
        ctx.grid2D_rocks, *ctx.overall_temperature, *ctx.overall_pressure)};

    auto ptr_pressure_field{
        make_pressure_field_manager<PressureField_t>(
            start_time, ctx.collector_data_factory,
            well, history, ctx.grid2D_rocks,
            *ctx.overall_temperature, *ctx.overall_pressure)};

    auto ptr_rates_factory{
        make_rates_field_manager<GPN::GasFaceProperties::CompressibleGasRatesFactory>(
            ptr_pressure_field,
            ctx.grid2D_rocks, well, history, ctx.gas,
            *ctx.overall_temperature)};

    return std::make_tuple(well, ptr_pressure_field, ptr_rates_factory, history);
}

// Secondary overload: reuses grid/logs from base_ctx, but uses its own gas/T/P/cross_flows
// Used for FIELD-GAS which shares structural context with POINT-GAS
template <
    template <typename, typename, typename, typename> typename Well_t,
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    typename Gas_t,
    typename BaseGas_t>
auto make_gas_well_pressure_and_rates(
    GasTestContext<Gas_t> &ctx,
    const GasTestContext<BaseGas_t> &base_ctx,
    const nlohmann::json &data)
{
    const auto history{make_history_ptr(data)};
    const auto start_time{read_start_time(data)};
    const auto cross_flows{make_cross_flow(data, base_ctx.core_logs)};
    const auto well{make_well<Well_t>(
        base_ctx.core_logs, cross_flows, history, ctx.gas,
        base_ctx.grid2D_rocks, *ctx.overall_temperature, *ctx.overall_pressure)};

    auto ptr_pressure_field{
        make_pressure_field_manager<PressureField_t>(
            start_time, ctx.collector_data_factory,
            well, history, base_ctx.grid2D_rocks,
            *ctx.overall_temperature, *ctx.overall_pressure)};

    auto ptr_rates_factory{
        make_rates_field_manager<GPN::GasFaceProperties::CompressibleGasRatesFactory>(
            ptr_pressure_field,
            base_ctx.grid2D_rocks, well, history, ctx.gas,
            *ctx.overall_temperature)};

    return std::make_tuple(well, ptr_pressure_field, ptr_rates_factory, history);
}
