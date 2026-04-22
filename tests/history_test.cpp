/**
 * @file history_test.cpp
 * @brief Тесты истории закачки: построение временной сетки, профилей дебита,
 *        температуры и давления через HistoryFactory.
 */
#include <Injector/History/TemporalGrid.hpp>
#include <Injector/History/History.hpp>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Properties/Factory.hpp>

#include <catch2/catch_test_macros.hpp>
#include <iostream>

using namespace GPN;
using namespace GPN::Grids;
using namespace GPN::Logs;

/** @brief Тест построения истории закачки на равномерной временной сетке за 12 месяцев;
 *         проверяется совпадение dual_nodes и dual_stencils узлов временной сетки. */
TEST_CASE("history_test", "[history]")
{
    const auto z_ref{100.0};
#pragma region MAKE-TIME-GRID
    const auto time_moments{
        Grids::Factory::generate_dual_grid_stencils_uniform(
            0, 31536000, 13 // seconds in 12 months
            )};

    const auto time_steps{
        DualStepsContainer{Grids::Factory::generate_dual_grid_steps(
            time_moments)}};

    const auto time_grid{
        TemporalGridDual{GridDualStencils{time_steps}, CoordinateTypes::Time{}}};
#pragma endregion

    const auto rates{
        InjectorRate{
            StepPropertyGrid{
                Logs::RawDataFactory::generate_rates(
                    time_moments),
                time_grid}}};

    const auto temps{
        InjectorRate{
            StepPropertyGrid{
                Logs::RawDataFactory::generate_temperatures(
                    time_moments),
                time_grid}}};

    const auto history_pressure{
        HistoryFactory::createFixedPressure(
            time_steps,
            Logs::RawDataFactory::generate_pressures(
                time_moments),
            Logs::RawDataFactory::generate_temperatures(
                time_moments), 100)};

    const auto history_rate{
        HistoryFactory::createFixedRate(
            time_steps,
            Logs::RawDataFactory::generate_rates(
                time_moments),
            Logs::RawDataFactory::generate_temperatures(
                time_moments), z_ref)};

    const auto &grid{history_rate.rates.grid};
    for (auto id{0ll}; id < grid.dual_nodes.size(); ++id)
        CHECK(grid.dual_nodes(id) == grid.dual_stencils(id));
}
