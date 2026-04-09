#pragma once

#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/History/History.hpp>
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>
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

const GPN::RealType make_standard_gas_density(
    const nlohmann::json &data, const auto &ctx)
{
    using namespace GPN;

    const RealType T_std{data["fluid"]["standard_temperature"]};
    const RealType P_std{data["fluid"]["standard_pressure"]*1e5};

    return ctx.gas.density(PointTD::T{T_std}, PointTD::P{P_std});
}

// Primary overload: uses grid/logs/T/P from ctx (same data source as ctx)
template <
    template <typename, typename, typename, typename> typename Well_t,
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    typename Gas_t>
auto make_gas_well_pressure_and_rates(
    GasTestContext<Gas_t> &ctx,
    const nlohmann::json &data)
{
    const GPN::RealType standard_density{make_standard_gas_density(data, ctx)};

    const auto history{make_history_ptr(data)};
    const auto start_time{read_start_time(data)};
    const auto cross_flows{make_cross_flow(data, standard_density, ctx.core_logs)};
    const auto well{make_well<Well_t>(
        ctx.core_logs, cross_flows, history, ctx.gas,
        ctx.grid2D_rocks, ctx.overall_temperature(), ctx.overall_pressure())};

    auto ptr_pressure_field{
        make_pressure_field_manager<PressureField_t>(
            start_time, ctx.collector_data_factory,
            well, history, ctx.grid2D_rocks,
            ctx.overall_temperature(), ctx.overall_pressure())};

    auto ptr_rates_factory{
        make_rates_field_manager<GPN::GasFaceProperties::CompressibleGasRatesFactory>(
            ptr_pressure_field,
            ctx.grid2D_rocks, well, history, ctx.gas,
            ctx.overall_temperature())};

    return std::make_tuple(well, ptr_pressure_field, ptr_rates_factory, history);
}
