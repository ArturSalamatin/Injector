#include <fstream>
#include <numbers>
#include <cmath>

#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasFluid.hpp>
#include <Injector/Solver/SolverManager.hpp>

#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/make_gas.hpp"
#include "includes/make_history.hpp"
#include "includes/make_temperature_field_manager.hpp"
#include "includes/run_gas_test.hpp"

using namespace Catch;
using namespace Catch::Matchers;
using json = nlohmann::json;

using namespace std;
using namespace GPN;
using namespace GPN::Grids;
using namespace GPN::Completion;
using namespace GPN::GasHydrodynamic;
using namespace GPN::Logs;
using namespace GPN::GasWells::SurfaceRateControl;
using namespace GPN::EqSolver;

const RealType exact_tol{1e-12};
const RealType tol{1e-8};
const RealType pi{std::numbers::pi};

TEST_CASE("GasFlow_SurfaceRate_test")
{
    ifstream f("gasflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);
    data["history"]["control_type"] = "surface_rate";
    // rho_s: standard conditions density (kg/m^3), e.g. 1.0 kg/m^3 for gas
    data["history"]["rho_s"] = 1.0;

    const PhasePointProperties::PointGas point_gas{make_point_gas(data)};
    auto ctx{make_gas_test_context(point_gas, data)};

    const auto &grid2D{ctx.grid2D};
    const auto &grid2D_rocks{ctx.grid2D_rocks};
    const auto &grid_z{ctx.grid2D->first_coord()};
    const auto &grid_r{ctx.grid2D->second_coord()};
    const auto &cell_thickness{ctx.grid2D->first_coord().volumes()};
    const auto &grid_rocks_z{ctx.grid2D_rocks->first_coord()};
    const auto &grid_rocks_r{ctx.grid2D_rocks->second_coord()};
    constexpr auto left_margin{3ll};
    const auto &is_permeable{ctx.core_logs.is_permeable};
    const auto &porosity{ctx.core_logs.porosity};
    const auto &permeability{ctx.core_logs.permeability};

#pragma region POINT-GAS
    {
        auto [well, ptr_pressure_field, ptr_rates_factory, history] =
            make_gas_well_pressure_and_rates<
                GasWells::SurfaceRateControl::WellSurfaceRateControl,
                GasHydrodynamic::CompressibleGasField>(ctx, data);

        using CompressibleGasField_t = std::decay_t<decltype(*ptr_pressure_field)>;
        using GasRatesFactory_t = std::decay_t<decltype(*ptr_rates_factory)>;
        auto &pressure_field{*ptr_pressure_field};
        auto &rates_factory{*ptr_rates_factory};

        const auto start_time{read_start_time(data)};
        const GPN::Heat::HeatBC bc{
            ctx.grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasField_t,
                GasRatesFactory_t>>(
                history, ptr_rates_factory, *ctx.geotherma, ctx.grid2D),
            ptr_rates_factory};
        auto ptr_temperature_field{
            make_temperature_field_manager(
                start_time, ctx.collector_heat_data_factory,
                ptr_rates_factory, bc, history, ctx.grid2D,
                *ctx.overall_temperature, *ctx.overall_pressure)};
        auto &temperature_field{*ptr_temperature_field};

        {
            SolverManagerGas solver_manager{
                history, ptr_rates_factory,
                ptr_temperature_field};
            solver_manager.run();
            history->reset();
            *ctx.overall_pressure    = ctx.initial_pressure.cur_state;
            *ctx.overall_temperature = ctx.initial_temperature.cur_state;
        }

        const auto &time_intervals{history->time_steps};
        const auto numerical_step{read_minor_step(data)};
        RealType cur_time{start_time};
        for (auto t_step{0ll}; t_step < history->size(); ++t_step)
        {
            history->advance();

            const auto internal_step_count{
                static_cast<size_t>(
                    std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
            const RealType step{time_intervals[t_step] / internal_step_count};
            const auto record{history->get_current_record()};

            for (auto id{0ull}; id < internal_step_count; ++id, cur_time += step)
            {
                rates_factory.set_flow_field(cur_time, step);
                const auto collector_pressure{ctx.grid2D_rocks->map(*ctx.overall_pressure)};
                const auto collector_temperature{ctx.grid2D_rocks->map(*ctx.overall_temperature)};
                const auto &gas{ctx.gas};

#pragma region TEST-MASS-BALANCE
                {
                    // Total mass rate from all permeable layers must equal rho_s * q_s
                    const RealType q_s{history->rate()};
                    const RealType rho_s{well->rho_s};
                    const RealType expected_mass_rate{rho_s * q_s};
                    const RealType actual_mass_rate{well->RFP().sum()};

                    INFO("expected_mass_rate=" << expected_mass_rate
                         << ", actual_mass_rate=" << actual_mass_rate);
                    if (std::abs(expected_mass_rate) < tol)
                        REQUIRE_THAT(actual_mass_rate, WithinAbs(expected_mass_rate, tol));
                    else
                        REQUIRE_THAT(actual_mass_rate, WithinRel(expected_mass_rate, tol));
                }
#pragma endregion

#pragma region TEST-SANDFACE-FLUXES
                {
                    const auto p_ref  = well->p_bot();
                    const auto T_ref  = well->T_ref;
                    const auto rho_h  = gas.density(PointTD::T{T_ref}, PointTD::P{p_ref});
                    const auto g      = Gravity::value();
                    const auto z_ref  = history->z_ref;

                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;

                        const auto dz   = grid_rocks_z.coordinate(row) - z_ref;
                        const auto p_wf = p_ref + rho_h * g * dz;
                        const auto p_z  = collector_pressure(row, 0ll);
                        const auto K_sf = gas.K(
                            PointTD::T{collector_temperature(row, 0ll)},
                            PointTD::P{p_z});
                        const auto expected_rfp = well->PI(row) * K_sf * (p_wf - p_z);
                        const auto actual_rfp   = well->RFP()(row);

                        INFO("row=" << row
                             << ", p_wf=" << p_wf
                             << ", p_z=" << p_z
                             << ", expected=" << expected_rfp
                             << ", actual=" << actual_rfp);

                        if (std::abs(expected_rfp) < tol)
                            REQUIRE_THAT(actual_rfp, WithinAbs(expected_rfp, tol));
                        else
                            REQUIRE_THAT(actual_rfp, WithinRel(expected_rfp, tol));
                    }
                }
#pragma endregion
            }
        }
    }
#pragma endregion
}
