/**
 * @file HeatFlow_test.cpp
 * @brief Тесты сквозного расчёта теплового и гидродинамического полей
 *        (CompressibleFluidField) для трёх режимов управления скважиной:
 *        RFP, BHP и BHR.
 */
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

/** @brief Проверка полного цикла расчёта при трёх режимах управления скважиной. */
TEST_CASE("HeatFlow_test")
{
    ifstream f("heatflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);

    /** @brief Режим управления по профилю притока из пласта (RFP). */
    SECTION("WellReservoirFlowProfileControl")
    {
        data["history"]["control_type"] = "RFP";
        auto ctx{make_heat_test_context(data)};
        auto [ptr_rates_factory, ptr_temperature_field, history] =
            make_well_and_run<Wells::ResFlowProfileControl::WellReservoirFlowProfileControl,
                              Hydrodynamic::CompressibleFluidField,
                              CollectorDataFactory>(ctx, data);

        const auto &[p_times, p_states] = ptr_rates_factory->solution;
        const auto &[times, states] = ptr_temperature_field->solution;
    }
    /** @brief Режим управления по забойному давлению (BHP). */
    SECTION("WellBottomHolePressureControl")
    {
        data["history"]["control_type"] = "BHP";
        auto ctx{make_heat_test_context(data)};
        auto [ptr_rates_factory, ptr_temperature_field, history] =
            make_well_and_run<Wells::BotHolePresControl::WellBottomHolePressureControl,
                              Hydrodynamic::CompressibleFluidField,
                              CollectorDataFactory>(ctx, data);

        const auto &[p_times, p_states] = ptr_rates_factory->solution;
        const auto &[times, states] = ptr_temperature_field->solution;
    }
    /** @brief Режим управления по забойному дебиту (BHR). */
    SECTION("WellBottomHoleRateControl")
    {
        data["history"]["control_type"] = "BHR";
        auto ctx{make_heat_test_context(data)};
        auto [ptr_rates_factory, ptr_temperature_field, history] =
            make_well_and_run<Wells::BotHoleRateControl::WellBottomHoleRateControl,
                              Hydrodynamic::CompressibleFluidField,
                              CollectorDataFactory>(ctx, data);

        const auto &[p_times, p_states] = ptr_rates_factory->solution;
        const auto &[times, states] = ptr_temperature_field->solution;
    }
}
