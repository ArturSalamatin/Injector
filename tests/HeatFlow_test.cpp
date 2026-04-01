#include <memory>
#include <iostream>
#include <fstream>
#include <string>

#include <Injector/Model/Well/WellReservoirFlowProfileControl.hpp>
#include <Injector/Model/Well/WellBottomHolePressureControl.hpp>
#include <Injector/Model/Well/WellBottomHoleRateControl.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluid.hpp>

#include <Injector/Solver/FullImplicit/Solver.hpp>

#include "includes/run_heat_test.hpp"
#include "includes/make_well.hpp"
#include "includes/make_history.hpp"
#include "includes/make_cross_flow.hpp"

#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace Catch;
using namespace Catch::Matchers;
using json = nlohmann::json;

using namespace std;
using namespace GPN;
using namespace GPN::Logs;
using namespace GPN::CrossFlow;
using namespace GPN::Grids;
using namespace GPN::Phases;
using namespace GPN::Completion;
using namespace GPN::Hydrodynamic;
using namespace GPN::Wells::ResFlowProfileControl;
using namespace GPN::Wells::BotHolePresControl;
using namespace GPN::Wells::BotHoleRateControl;
using namespace GPN::EqSolver;
using namespace GPN::EqSolver::FullImplicit;

TEST_CASE("HeatFlow_test")
{
    ifstream f("heatflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);

    const auto t_minor_step{read_minor_step(data)};
    const auto start_time{read_start_time(data)};

    auto ctx{make_heat_test_context(data)};

    SECTION("WellReservoirFlowProfileControl")
    {
        data["history"]["control_type"] = "RFP";
#pragma region MAKE-HISTORY
        const ptr<History> history{make_shared<History>(make_history(data))};
#pragma endregion
#pragma region MAKE-WELL
        const auto cross_flows{make_cross_flow(data, ctx.core_logs)};

        const auto well{
            make_well<Wells::ResFlowProfileControl::
                          WellReservoirFlowProfileControl>(
                ctx.rock_field_props,
                cross_flows,
                history,
                ctx.water,
                ctx.grid2D_rocks)};
#pragma endregion

        auto [ptr_rates_factory, ptr_temperature_field] =
            run_heat_test<Hydrodynamic::CompressibleFluidField, CollectorDataFactory>(
                ctx, well, history, start_time, t_minor_step);

        const auto &[p_times, p_states] = ptr_rates_factory->solution;

        // assert solution
        const double tol = 1E-11;
        const auto precision{1e-5};

        const auto &rates_factory{*ptr_rates_factory};
        // maximum principle
        const auto &[times, states] = ptr_temperature_field->solution;
        // overall heat balance
        RealType cur_heat_incr = 0.0;
        RealType cum_inlet_heat = 0.0;
        for (auto t{1ll}; t < (ptrdiff_t)times.size(); ++t)
        {
            cur_heat_incr +=
                ((states[t].cur_state - states[t - 1ll].cur_state) *
                 ctx.heat_props.medium_vol_heatcapacity.values() * ctx.grid2D->volumes())
                    .sum();
            cum_inlet_heat +=
                (times[t] - times[t - 1ll]) *
                history->rates(t - 1ll) *
                ctx.water.volumetric_heat_capacity * (history->temps(t - 1ll));

            RealType rel_tol = std::abs(2.0 * (cur_heat_incr - cum_inlet_heat) / (cur_heat_incr + cum_inlet_heat));
            //    CHECK(rel_tol < 0.05);
        }
    }
    SECTION("WellBottomHolePressureControl")
    {
        data["history"]["control_type"] = "bottomhole_pressure";
#pragma region MAKE-HISTORY
        const ptr<History> history{make_shared<History>(make_history(data))};
#pragma endregion
#pragma region MAKE-WELL
        const auto cross_flows{make_cross_flow(data, ctx.core_logs)};

        const auto well{
            make_well<WellBottomHolePressureControl>(
                ctx.rock_field_props,
                cross_flows,
                history,
                ctx.water,
                ctx.grid2D_rocks)};
#pragma endregion

        auto [ptr_rates_factory, ptr_temperature_field] =
            run_heat_test<CompressibleFluidField, CollectorDataFactory>(
                ctx, well, history, start_time, t_minor_step);

        const auto &[p_times, p_states] = ptr_rates_factory->solution;

        // assert solution
        const double tol = 1E-11;
        const auto precision{1e-5};

        const auto &rates_factory{*ptr_rates_factory};
        // maximum principle
        const auto &[times, states] = ptr_temperature_field->solution;
        // overall heat balance
        RealType cur_heat_incr = 0.0;
        RealType cum_inlet_heat = 0.0;
        for (auto t{1ll}; t < (ptrdiff_t)times.size(); ++t)
        {
            cur_heat_incr +=
                ((states[t].cur_state - states[t - 1ll].cur_state) *
                 ctx.heat_props.medium_vol_heatcapacity.values() * ctx.grid2D->volumes())
                    .sum();
            cum_inlet_heat +=
                (times[t] - times[t - 1ll]) *
                history->rates(t - 1ll) *
                ctx.water.volumetric_heat_capacity * (history->temps(t - 1ll));

            RealType rel_tol = std::abs(2.0 * (cur_heat_incr - cum_inlet_heat) / (cur_heat_incr + cum_inlet_heat));
            //    CHECK(rel_tol < 0.05);
        }
    }
    SECTION("WellBottomHoleRateControl")
    {
        data["history"]["control_type"] = "bottomhole_rate";
#pragma region MAKE-HISTORY
        const ptr<History> history{make_shared<History>(make_history(data))};
#pragma endregion
#pragma region MAKE-WELL
        const auto cross_flows{make_cross_flow(data, ctx.core_logs)};

        const auto well{
            make_well<WellBottomHoleRateControl>(
                ctx.rock_field_props,
                cross_flows,
                history,
                ctx.water,
                ctx.grid2D_rocks)};
#pragma endregion

        auto [ptr_rates_factory, ptr_temperature_field] =
            run_heat_test<CompressibleFluidField, CollectorDataFactory>(
                ctx, well, history, start_time, t_minor_step);

        const auto &[p_times, p_states] = ptr_rates_factory->solution;

        // assert solution
        const double tol = 1E-11;
        const auto precision{1e-5};

        const auto &rates_factory{*ptr_rates_factory};
        // maximum principle
        const auto &[times, states] = ptr_temperature_field->solution;
        // overall heat balance
        RealType cur_heat_incr = 0.0;
        RealType cum_inlet_heat = 0.0;
        for (auto t{1ll}; t < (ptrdiff_t)times.size(); ++t)
        {
            cur_heat_incr +=
                ((states[t].cur_state - states[t - 1ll].cur_state) *
                 ctx.heat_props.medium_vol_heatcapacity.values() * ctx.grid2D->volumes())
                    .sum();
            cum_inlet_heat +=
                (times[t] - times[t - 1ll]) *
                history->rates(t - 1ll) *
                ctx.water.volumetric_heat_capacity * (history->temps(t - 1ll));

            RealType rel_tol = std::abs(2.0 * (cur_heat_incr - cum_inlet_heat) / (cur_heat_incr + cum_inlet_heat));
            //    CHECK(rel_tol < 0.05);
        }
    }
}
