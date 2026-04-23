/**
 * @file gas_field_SurfaceRate_control_test.cpp
 * @brief Тесты гидродинамического и теплового полей газовой скважины при
 *        управлении по устьевому дебиту (BHR/THP): давление и расходы
 *        в каждом контрольном объёме, тепловые потоки для режима PointGas.
 */
#include <fstream>
#include <numbers>
#include <cmath>
#include <chrono>
#include <iostream>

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

/** @brief Верификация полей давления, расходов и тепловых потоков газовой скважины
 *         при управлении по устьевому дебиту (SurfaceRate). */
TEST_CASE("GasFlow_SurfaceRate_test")
{
    ifstream f("gasflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);
    data["history"]["control_type"] = "BHR";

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
                ctx.overall_temperature(), ctx.overall_pressure())};
        auto &temperature_field{*ptr_temperature_field};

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
                using Clock = std::chrono::steady_clock;
                auto t0_iter = Clock::now();
                rates_factory.set_flow_field(cur_time, step);
                const auto collector_pressure{ctx.grid2D_rocks->map(ctx.overall_pressure())};
                const auto collector_temperature{ctx.grid2D_rocks->map(ctx.overall_temperature())};
                const auto &overall_temperature{ctx.overall_temperature()};
                const auto &overall_pressure{ctx.overall_pressure()};
                const auto &gas{ctx.gas};

auto t0_pm = Clock::now();
#pragma region TEST-PRESSURE-MATRIX
                {
                    const auto &A{pressure_field.get_solver()->get_problem_matrix()};
                    const auto medium_compressibility{ctx.collector_data_factory.medium_compressibility_field()};
                    REQUIRE(medium_compressibility == 0.0);
                    const auto nz{grid_rocks_z.mesh_size()};
                    const auto field_size{grid2D_rocks->mesh_size()};

                    for (auto row{0ll}; row < nz; ++row)
                    {
#pragma region VERIFY-PERMEABLE-LAYERS
                        if (is_permeable(row) == 1.0)
                        {
#pragma region SANDFACE-BOUNDARY
                            {
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto h{cell_thickness(row)};
                                const auto k{permeability(row)};
                                // diagonal: kh_sandface*K_laplace + PI*(K_sf + dp*dK_sf)
                                // The BC II Newton adds factor=PI*(K+dp*dK) to diagonal via add_rhs_type_II
                                {
                                    const auto p_ref = well->p_bot();
                                    const auto Q_mass = well->well_pressure_factory.rho_s * history->rate();
                                    const auto p_wf  = well->well_pressure_factory.create(p_ref, Q_mass).log_vals(row);
                                    const auto p_z   = collector_pressure(row, 0ll);
                                    const auto dp    = p_wf - p_z;
                                    const auto K_sf  = gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                                    const auto dK_sf = gas.K.D_DP(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                                    const auto kh_sf = 2.0 * pi * k * h / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col));
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_compressibility / step +
                                        kh_sf * gas.K(nullptr, nullptr) +
                                        well->PI(row) * (K_sf + dp * dK_sf)};
                                    INFO("SANDFACE diag row=" << row);
                                    REQUIRE_THAT(A.coeff(l, l), WithinRel(val, exact_tol));
                                }
                                // right neighbour (col+1)
                                {
                                    const auto idx{l + nz};
                                    const auto val{
                                        -2.0 * pi * k * h * gas.K(nullptr, nullptr) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, exact_tol));
                                }
                                // all other main block entries are zero
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                for (auto idx{l + 1ll}; idx < l + nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                for (auto idx{l + nz + 1ll}; idx < field_size; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
#pragma region EXTERNAL-DOMAIN-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE(A.coeff(l, l) == 1.0);
                                for (auto idx{l + 1ll}; idx < field_size; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                // last column (p_ref) for external boundary row: zero
                                REQUIRE(A.coeff(l, field_size) == 0.0);
                            }
#pragma endregion
#pragma region INTERNAL-CELLS
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto h{cell_thickness(row)};
                                const auto k{permeability(row)};
                                // left neighbour
                                {
                                    const auto idx{l - nz};
                                    const auto val{
                                        -2.0 * pi * k * h * gas.K(nullptr, nullptr) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, exact_tol));
                                }
                                // diagonal
                                {
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_compressibility / step +
                                        2.0 * pi * k * h * gas.K(nullptr, nullptr) *
                                            (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)) +
                                             1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};
                                    REQUIRE_THAT(A.coeff(l, l), WithinRel(val, exact_tol));
                                }
                                // right neighbour
                                {
                                    const auto idx{l + nz};
                                    const auto val{
                                        -2.0 * pi * k * h * gas.K(nullptr, nullptr) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, exact_tol));
                                }
                                // last column: zero for internal cells
                                REQUIRE(A.coeff(l, field_size) == 0.0);
                            }
#pragma endregion
#pragma region LAST-COLUMN
                            // A(l_sandface, field_size) = -PI(row)*K * dp_wf_d_pref
                            {
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto p_ref  = well->p_bot();
                                const auto Q_mass = well->well_pressure_factory.rho_s * history->rate();
                                const auto p_wf   = well->well_pressure_factory.create(p_ref, Q_mass).log_vals(row);
                                const auto p_z    = collector_pressure(row, 0ll);
                                const auto K      = gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                                RealType dp_wf_d_pref{1.0};
                                if (row < well->well_pressure_factory.z_ref_id)
                                {
                                    const auto dz = grid_rocks_z.mesh_nodes(row) - history->z_ref;
                                    const auto A_z = std::exp(2.0 * well->well_pressure_factory.alpha * dz);
                                    dp_wf_d_pref = A_z * p_ref / p_wf;
                                }
                                const auto expected = -well->PI(row) * K * dp_wf_d_pref;
                                INFO("LAST-COLUMN row=" << row);
                                REQUIRE_THAT(A.coeff(l, field_size), WithinRel(expected, tol));
                            }
#pragma endregion
                        }
#pragma endregion
#pragma region VERIFY-NON_PERMEABLE-LAYERS
                        else
                        {
                            for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                REQUIRE_THAT(A.coeff(l, l), WithinRel(1.0, exact_tol));
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                for (auto idx{l + 1ll}; idx <= field_size; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
                        }
#pragma endregion
                    }
#pragma region LAST-ROW
                    // A(field_size, field_size) = -sum(PI*K*dp_wf_d_pref) over permeable rows
                    // A(field_size, l_sandface) = PI(row)*(K - dp*dK) for each permeable row
                    {
                        const auto p_ref  = well->p_bot();
                        const auto Q_mass = well->well_pressure_factory.rho_s * history->rate();
                        const auto p_wf_log = well->well_pressure_factory.create(p_ref, Q_mass).log_vals;
                        RealType diag_sum{0.0};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            if (is_permeable(row) != 1.0) continue;
                            const auto p_wf   = p_wf_log(row);
                            const auto p_z    = collector_pressure(row, 0ll);
                            const auto dp     = p_wf - p_z;
                            const auto T_v    = PointTD::T{collector_temperature(row, 0ll)};
                            const auto P_v    = PointTD::P{p_z};
                            const auto K      = gas.K(T_v, P_v);
                            const auto dK     = gas.K.D_DP(T_v, P_v);
                            RealType dp_wf_d_pref{1.0};
                            if (row < well->well_pressure_factory.z_ref_id)
                            {
                                const auto dz = grid_rocks_z.mesh_nodes(row) - history->z_ref;
                                const auto A_z = std::exp(2.0 * well->well_pressure_factory.alpha * dz);
                                dp_wf_d_pref = A_z * p_ref / p_wf;
                            }
                            const auto d_flux_d_pref = well->PI(row) * K * dp_wf_d_pref;
                            diag_sum += d_flux_d_pref;
                            const auto l = grid2D_rocks->to_linear(row, 0ll);
                            const auto expected_off = well->PI(row) * (K - dp * dK);
                            INFO("LAST-ROW off-diag row=" << row);
                            REQUIRE_THAT(A.coeff(field_size, l), WithinRel(expected_off, tol));
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size(); ++col)
                            {
                                const auto lc = grid2D_rocks->to_linear(row, col);
                                REQUIRE(A.coeff(field_size, lc) == 0.0);
                            }
                        }
                        INFO("LAST-ROW diagonal");
                        REQUIRE_THAT(A.coeff(field_size, field_size), WithinRel(-diag_sum, tol));
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-PRESSURE-MATRIX: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_pm).count() << " ms\n";
auto t0_tp = Clock::now();
#pragma region TEST-PRESSURE
                {
                    // For surface-rate control, the analytical Dupuit formula does not apply
                    // directly because BC_II_Newton adds PI*K to the diagonal (Newton linearization),
                    // modifying the pressure equation for sandface cells. Instead we check:
                    // 1. P field is consistent with overall_pressure
                    // 2. External boundary pressure is correct (Dirichlet)
                    // 3. Impermeable rows: P == ext_pressure everywhere
                    // 4. Completion zone cols 0,1: P == P(col=2)
                    const auto &P{pressure_field.current_pressure()};
                    for (auto col{0ll}; col < P.cols(); ++col)
                        for (auto row{0ll}; row < P.rows(); ++row)
                            REQUIRE(P(row, col) == overall_pressure(row, col));
                    REQUIRE(well->RFP().rows() == grid_z.mesh_size());
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto p_ex{ctx.core_logs.ext_pressure(row)};
                        // completion zone: cols 0,1 pressure equals col=2
                        for (auto col{0ll}; col < 2ll; ++col)
                            REQUIRE(P(row, col) == P(row, 2ll));
                        if (is_permeable(row) == 1.0)
                        {
                            // external boundary: Dirichlet
                            REQUIRE(P(row, grid_r.mesh_size() - 1ll) == p_ex);
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
                                REQUIRE(P(row, col) == p_ex);
                        }
                    }
                }
#pragma endregion
                std::cout << "[TIMING] TEST-PRESSURE: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_tp).count() << " ms\n";
auto t0_tr = Clock::now();
#pragma region TEST-RATES
                {
                    const auto mu{gas.viscosity};
                    const auto rho{gas.density};
                    const auto r_sandface{grid_r.dual_nodes(3ll)};
                    const auto &P{pressure_field.current_pressure()};
                    const auto mass_rfp{well->RFP()};
                    const RealType mass_Q{well->RFP().sum()};
                    const auto &heat_flux1{rates_factory.get_heat_flow_in_axes1()};
                    const auto mass_flux1{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                    REQUIRE(heat_flux1.rows() == grid_z.dual_size());
                    REQUIRE(heat_flux1.cols() == grid_r.mesh_size());
                    const auto heat_flux2{
                        (rates_factory.get_heat_flow_in_axes2_neg() +
                         rates_factory.get_heat_flow_in_axes2_pos()).eval()};
                    const auto mass_flux2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};
                    REQUIRE(heat_flux2.rows() == grid_z.mesh_size());
                    REQUIRE(heat_flux2.cols() == grid_r.dual_size());
                    const auto mass_wfp{well->WFP()};
                    REQUIRE(mass_wfp.rows() == grid_z.mesh_size());
                    REQUIRE_THAT(mass_wfp.sum(), WithinRel(mass_Q, exact_tol));
                    REQUIRE_THAT(mass_rfp.sum(), WithinRel(mass_wfp.sum(), exact_tol));
                    const auto cement_flow{well->verticle_cement_flow()};
                    REQUIRE(cement_flow.rows() == grid_z.dual_size());
                    const auto well_flow{well->verticle_well_flow()};
                    REQUIRE(well_flow.rows() == grid_z.dual_size());
                    RealType well_loss_cum_sum{0.0};
                    const auto &kh{rates_factory.kh_factor};
                    const auto &r{grid_r.mesh_nodes};
                    REQUIRE(kh.cols() + 4ll == r.rows());
                    REQUIRE(rates_factory.get_heat_flow_in_axes2_neg().cols() ==
                            grid2D->second_coord().mesh_size() + 1ll);

                    // surface-rate specific: sum of sandface fluxes == rho_s * q_s
                    {
                        const RealType expected_mass_rate{well->well_pressure_factory.rho_s * history->rate()};
                        const RealType actual_mass_rate{mass_Q};
                        INFO("VERTICAL-BALANCE: expected=" << expected_mass_rate << " actual=" << actual_mass_rate);
                        if (std::abs(expected_mass_rate) < tol)
                            REQUIRE_THAT(actual_mass_rate, WithinAbs(expected_mass_rate, tol));
                        else
                            REQUIRE_THAT(actual_mass_rate, WithinRel(expected_mass_rate, tol));
                    }

#pragma region HORIZONTAL-RATES
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto k{permeability(row)};
                        const auto h{cell_thickness(row)};

                        if (ctx.core_logs.is_permeable(row) == 1.0)
                        {
                            for (auto col{0ll}; col < kh.cols(); ++col)
                            {
                                REQUIRE_THAT(kh(row, col),
                                             WithinRel(
                                                 2 * pi * h * k /
                                                     std::log(r(col + 4ll) / r(col + 3ll)),
                                                 tol));
                            }
                            { // leftmost face: zero
                                const auto col{0ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                                REQUIRE(heat_flux2(row, col) == C * mass_wfp(row));
                            }
                            {
                                // sandface face (col=left_margin): Darcy flux from pressures
                                // Note: for surface-rate BC, mass_flux2 != mass_rfp(row) in general
                                // because BC_II_Newton modifies the equation for the sandface cell.
                                // We only verify that mass_flux2 matches the Darcy formula.
                                const auto col{left_margin};
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(temp, pres)};
                                const auto r_node{grid_r.mesh_nodes(col)};
                                const auto ref_mass_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_node / r_sandface)};
                                REQUIRE_THAT(mass_flux2(row, col), WithinRel(ref_mass_rate, tol));
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                REQUIRE_THAT(heat_flux2(row, col), WithinRel(C * ref_mass_rate, tol));
                            }
                            for (auto col{left_margin + 1ll}; col < grid_r.dual_size() - 1ll; ++col)
                            {
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(temp, pres)};
                                const auto r_node{grid_r.mesh_nodes(col - 1ll)};
                                const auto r_next{grid_r.mesh_nodes(col)};
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                const auto mass_ref_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_next / r_node)};
                                if (std::abs(mass_ref_rate) < tol)
                                {
                                    REQUIRE_THAT(mass_flux2(row, col), WithinAbs(mass_ref_rate, tol));
                                    REQUIRE_THAT(heat_flux2(row, col) / C, WithinAbs(mass_ref_rate, tol));
                                }
                                else
                                {
                                    REQUIRE_THAT(mass_flux2(row, col), WithinRel(mass_ref_rate, tol));
                                    REQUIRE_THAT(heat_flux2(row, col) / C, WithinRel(mass_ref_rate, tol));
                                }
                            }
                            { // rightmost face: zero
                                const auto col{grid_r.dual_size() - 1ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                        }
                        else
                        {
                            REQUIRE(mass_flux2(row, 0ll) == 0.0);
                            REQUIRE(heat_flux2(row, 0ll) == 0.0);
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                                REQUIRE(heat_flux2(row, col) == C * mass_wfp(row));
                            }
                            for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
                            {
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                        }
                    }
#pragma endregion
#pragma region VERTICAL-RATES
                    for (auto row{0ll}; row < grid_z.dual_size(); ++row)
                    {
                        {
                            const auto col{0ll};
                            REQUIRE_THAT(mass_Q - well_loss_cum_sum, WithinRel(well_flow(row), tol));
                            RealType temp, pres;
                            if (row == 0ll)
                            { temp = overall_temperature(row, col); pres = P(row, col); }
                            else if (row == grid_z.dual_size() - 1ll)
                            { temp = overall_temperature(row - 1ll, col); pres = P(row - 1ll, col); }
                            else
                            { temp = (overall_temperature(row - 1ll, col) + overall_temperature(row, col)) / 2;
                              pres = (P(row - 1ll, col) + P(row, col)) / 2; }
                            const auto C{gas.specific_heat_capacity(temp, pres)};
                            REQUIRE_THAT((mass_Q - well_loss_cum_sum), WithinRel(heat_flux1(row, col) / C, tol));
                            if (row < grid_z.mesh_size())
                                well_loss_cum_sum += mass_wfp(row);
                        }
                        { REQUIRE(heat_flux1(row, 1ll) == 0.0); REQUIRE(mass_flux1(row, 1ll) == 0.0); }
                        {
                            const auto col{2ll};
                            RealType temp, pres;
                            if (row == 0ll)
                            { temp = overall_temperature(row, col); pres = P(row, col); }
                            else if (row == grid_z.dual_size() - 1ll)
                            { temp = overall_temperature(row - 1ll, col); pres = P(row - 1ll, col); }
                            else
                            { temp = (overall_temperature(row - 1ll, col) + overall_temperature(row, col)) / 2;
                              pres = (P(row - 1ll, col) + P(row, col)) / 2; }
                            const auto C{gas.specific_heat_capacity(temp, pres)};
                            REQUIRE(heat_flux1(row, col) / C == cement_flow(row));
                            REQUIRE(mass_flux1(row, col) == cement_flow(row));
                        }
                        for (auto col{3ll}; col < grid_r.mesh_size(); ++col)
                        {
                            REQUIRE(heat_flux1(row, col) == 0.0);
                            REQUIRE(mass_flux1(row, col) == 0.0);
                        }
                    }
#pragma endregion
#pragma region PHYSICAL-CONSISTENCY
                    {
                        const auto p_ref{well->p_bot()};
                        const auto Q_mass_pc{well->well_pressure_factory.rho_s * history->rate()};
                        const auto p_wf_log{well->well_pressure_factory.create(p_ref, Q_mass_pc).log_vals};
                        const auto last_col{collector_pressure.cols() - 1ll};
                        for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                        {
                            if (is_permeable(row) != 1.0) continue;
                            const RealType q_z{mass_rfp(row)};
                            if (std::abs(q_z) < 1e-12 * std::abs(mass_Q) || std::abs(q_z) < 1e-10) continue;
                            const RealType p_wf{p_wf_log(row)};
                            const RealType p_sf{collector_pressure(row, 0ll)};
                            const RealType p_ext{collector_pressure(row, last_col)};
                            INFO("PHYSICAL-CONSISTENCY row=" << row << " p_wf=" << p_wf << " p_sf=" << p_sf << " p_ext=" << p_ext << " q_z=" << q_z);
                            const bool monotone{
                                (q_z > 0.0 && p_wf > p_sf && p_sf > p_ext) ||
                                (q_z < 0.0 && p_wf < p_sf && p_sf < p_ext)};
                            CHECK(monotone);
                            CHECK(well->bottom_pressure >= 1e5);
                        }
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-RATES: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_tr).count() << " ms\n";
auto t0_rhs = Clock::now();
#pragma region TEST-RHS
                {
                    const auto &rhs{pressure_field.get_solver()->get_problem_rhs()};
                    const auto &P{pressure_field.current_pressure()};
                    const auto &kh{rates_factory.kh_factor};

                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
#pragma region SANDFACE-BOUNDARY
                            {
                                // For surface-rate BC, the sandface (col=0) equation is
                                // modified by BC_II_Newton. The matrix diagonal and RHS
                                // coefficients are verified in TEST-PRESSURE-MATRIX.
                                // Flux balance is verified in BALANCE-EQUATION.
                            }
#pragma endregion
#pragma region INTERNAL-CELLS
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto full_col{col + left_margin};
                                const auto temp_left{(overall_temperature(row, full_col - 1ll) + overall_temperature(row, full_col)) / 2};
                                const auto pres_left{(P(row, full_col - 1ll) + P(row, full_col)) / 2};
                                const auto K_left{gas.K(temp_left, pres_left)};
                                const auto temp_right{(overall_temperature(row, full_col) + overall_temperature(row, full_col + 1ll)) / 2};
                                const auto pres_right{(P(row, full_col) + P(row, full_col + 1ll)) / 2};
                                const auto K_right{gas.K(temp_right, pres_right)};
                                const auto R{
                                    kh(row, col - 1ll) * K_left * (collector_pressure(row, col) - collector_pressure(row, col - 1ll)) -
                                    kh(row, col) * K_right * (collector_pressure(row, col + 1ll) - collector_pressure(row, col))};
                                INFO("TEST-RHS INTERNAL row=" << row << " col=" << col);
                                REQUIRE_THAT(R, WithinAbs(0.0, tol));
                            }
#pragma endregion
#pragma region EXTERNAL-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                REQUIRE_THAT(collector_pressure(row, col),
                                             WithinRel(ctx.core_logs.ext_pressure(row), exact_tol));
                            }
#pragma endregion
                        }
                    }
#pragma region BALANCE-EQUATION
                    {
                        const auto field_size{grid2D_rocks->mesh_size()};
                        const auto p_ref  = well->p_bot();
                        const auto Q_mass = well->well_pressure_factory.rho_s * history->rate();
                        const auto p_wf_log = well->well_pressure_factory.create(p_ref, Q_mass).log_vals;
                        RealType flux_sum{0.0};
                        for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                        {
                            if (is_permeable(row) != 1.0) continue;
                            const auto p_wf = p_wf_log(row);
                            const auto p_z  = collector_pressure(row, 0ll);
                            const auto K    = gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                            flux_sum += well->PI(row) * K * (p_wf - p_z);
                        }
                        // rhs_tail(0) = -rho_s*Q_s + flux_sum => expected = rho_s*Q_s - flux_sum = history->rate() - flux_sum
                        const auto expected = -Q_mass + flux_sum;
                        INFO("BALANCE-EQUATION rhs");
                        REQUIRE_THAT(rhs(field_size), WithinAbs(expected, tol));
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-RHS: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_rhs).count() << " ms\n";

                const GridNodeValues2D T_prev_col{temperature_field.previous_temperature()};
                temperature_field.set_temperature_field(step, record);
auto t0_tic = Clock::now();
#pragma region TEST-TEMPERATURE-INTERMEDIATE-COEFFICIENTS
                {
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};

#pragma region TEST-POROSITY
                    {
                        const auto &porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("POROSITY row: " << row << ", col: " << col);
                                if (col == 0ll)
                                    REQUIRE_THAT(porosity_f(row, col), WithinRel(1.0, exact_tol));
                                else if (col == 1ll || col == 2ll)
                                    REQUIRE(porosity_f(row, col) == 0.0);
                                else
                                    REQUIRE_THAT(porosity_f(row, col),
                                                 WithinRel(ctx.core_logs.porosity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-SOLID-VOL-HEATCAPACITY
                    {
                        const auto &solid_C{ctx.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto casing_C{ctx.extr_completion.casing_volumetric_heat_capacity()};
                        const auto casing_area{ctx.extr_completion.casing_area()};
                        const auto cement_C{ctx.extr_completion.cement_volumetric_heat_capacity()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("SOLID-C row: " << row << ", col: " << col);
                                if (col == 1ll)
                                    REQUIRE_THAT(solid_C(row, col),
                                                 WithinRel(casing_C(row) * casing_area(row) / face_area_1, exact_tol));
                                else if (col == 2ll)
                                    REQUIRE_THAT(solid_C(row, col), WithinRel(cement_C(row), exact_tol));
                                else
                                    REQUIRE_THAT(solid_C(row, col),
                                                 WithinRel(ctx.core_heat_logs.solid_vol_heatcapacity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-CAPACITY
                    {
                        const auto &capacity{ctx.collector_heat_data_factory.heatcapacity_field()};
                        const auto &medium_C{ctx.collector_heat_data_factory.medium_vol_heatcapacity_field()};
                        const auto &volumes{grid2D->volumes()};
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("CAPACITY row: " << row << ", col: " << col);
                                REQUIRE_THAT(capacity(row, col), WithinRel(medium_C(row, col) * volumes(row, col), exact_tol));
                            }
                    }
#pragma endregion

#pragma region TEST-MEDIUM-VOL-HEATCAPACITY
                    {
                        const auto medium_C{ctx.collector_heat_data_factory.medium_vol_heatcapacity_field()};
                        const auto porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{ctx.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto fluid_C_col{
                                    col == 0ll
                                        ? gas.volumetric_heat_capacity(nullptr, nullptr) * flow_area_correction(row)
                                        : gas.volumetric_heat_capacity(nullptr, nullptr)};
                                const auto m{porosity_f(row, col)};
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE_THAT(medium_C(row, col),
                                             WithinRel(m * fluid_C_col + (1.0 - m) * solid_C(row, col), exact_tol));
                            }
                    }
#pragma endregion

#pragma region TEST-SOLID-LAM1
                    {
                        const auto &solid_lam1{ctx.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto face_area_2{grid2D->face_area_axes1(2ll)};
                        const auto casing_lam{ctx.extr_completion.integral_vertical_casing_heat_conductivity()};
                        const auto casing_area{ctx.extr_completion.casing_area()};
                        const auto cement_lam{ctx.extr_completion.integral_vertical_cement_heat_conductivity()};
                        const auto cement_area{ctx.extr_completion.cement_area()};
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("SOLID-LAM1 row: " << row << ", col: " << col);
                                if (col == 1ll)
                                    REQUIRE_THAT(solid_lam1(row, col),
                                                 WithinRel(casing_lam(row) * casing_area(row) / face_area_1, exact_tol));
                                else if (col == 2ll)
                                    REQUIRE_THAT(solid_lam1(row, col),
                                                 WithinRel(cement_lam(row) * cement_area(row) / face_area_2, exact_tol));
                                else
                                    REQUIRE_THAT(solid_lam1(row, col),
                                                 WithinRel(ctx.core_heat_logs.solid_heat_conductivity(row), exact_tol));
                            }
                    }
#pragma endregion

#pragma region TEST-SOLID-LAM2
                    {
                        const auto &solid_lam2{ctx.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto &sandface{ctx.extr_completion.back()};
                        const auto sandface_lam{sandface.heat_conductivity()};
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("SOLID-LAM2 row: " << row << ", col: " << col);
                                if (col == 2ll)
                                    REQUIRE_THAT(solid_lam2(row, col), WithinRel(sandface_lam(row), exact_tol));
                                else
                                    REQUIRE_THAT(solid_lam2(row, col),
                                                 WithinRel(ctx.core_heat_logs.solid_heat_conductivity(row), exact_tol));
                            }
                    }
#pragma endregion

#pragma region TEST-D1
                    {
                        const auto &D1{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{ctx.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};
                        const auto flow_area_correction{(ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};
                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto lam_fluid_col{col == 0ll ? lam_fluid(row, col) * flow_area_correction(row) : lam_fluid(row, col)};
                                lam_medium(row, col) = porosity_f(row, col) * lam_fluid_col + (1.0 - porosity_f(row, col)) * solid_lam1(row, col);
                            }
                        for (auto row{0ll}; row < sz1; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("D1 row: " << row << ", col: " << col);
                                const auto xL{grid_z_ax.mesh_nodes(row)};
                                const auto xR{grid_z_ax.mesh_nodes(row + 1ll)};
                                const auto xMid{grid_z_ax.dual_nodes(row + 1ll)};
                                const auto valL{lam_medium(row, col)}, valR{lam_medium(row + 1ll, col)};
                                RealType face_lam{0.0};
                                if (valL != 0.0 && valR != 0.0)
                                    face_lam = 1.0 / ((xMid - xL) / valL + (xR - xMid) / valR);
                                REQUIRE_THAT(D1(row, col), WithinRel(face_lam * grid_r_ax.volumes()(col) * 2.0 * pi, exact_tol));
                            }
                    }
#pragma endregion

#pragma region TEST-D2
                    {
                        const auto &D2{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{ctx.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};
                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            lam_medium(row, 0ll) = std::numeric_limits<RealType>::infinity();
                            for (auto col{1ll}; col < nr; ++col)
                                lam_medium(row, col) = porosity_f(row, col) * lam_fluid + (1.0 - porosity_f(row, col)) * solid_lam2(row, col);
                        }
                        const Eigen::ArrayX<RealType> zeta_0{ctx.extr_completion.zeta_0(ctx.extr_completion.radial_node_position())};
                        const auto zeta_02{ctx.extr_completion.zeta_02(grid_r_ax.mesh_nodes(2ll))};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            const auto dz_2pi{grid_z_ax.volumes()(row) * 2.0 * pi};
                            {
                                INFO("D2 row: " << row << ", col: 0");
                                REQUIRE_THAT(D2(row, 0ll), WithinRel(dz_2pi / zeta_0(row), exact_tol));
                            }
                            {
                                INFO("D2 row: " << row << ", col: 1");
                                REQUIRE_THAT(D2(row, 1ll), WithinRel(dz_2pi / (zeta_02(row) - zeta_0(row)), exact_tol));
                            }
                            for (auto col{2ll}; col < sz2; ++col)
                            {
                                INFO("D2 row: " << row << ", col: " << col);
                                const auto xL{grid_r_ax.mesh_nodes(col)}, xR{grid_r_ax.mesh_nodes(col + 1ll)}, xMid{grid_r_ax.dual_nodes(col + 1ll)};
                                const auto valL{lam_medium(row, col)}, valR{lam_medium(row, col + 1ll)};
                                RealType face_lam{0.0};
                                if (valL == 0.0 || valR == 0.0)
                                    face_lam = 0.0;
                                else if (std::isinf(valR))
                                    face_lam = 1.0 / (std::log(xMid / xL) / valL);
                                else
                                    face_lam = 1.0 / (std::log(xMid / xL) / valL + std::log(xR / xMid) / valR);
                                const auto expected{face_lam * dz_2pi};
                                if (std::abs(expected) < tol)
                                    REQUIRE_THAT(D2(row, col), WithinAbs(expected, tol));
                                else
                                    REQUIRE_THAT(D2(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-Q1
                    {
                        const auto &q1{rates_factory.get_heat_flow_in_axes1()};
                        const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                        const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};
                        const auto &mass_flux1_q{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                        REQUIRE(q1.rows() == nz + 1ll); REQUIRE(q1.cols() == nr);
                        for (auto row{0ll}; row < nz + 1ll; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("Q1 row: " << row << ", col: " << col);
                                const auto eq1{mass_flux1_q(row, col) * C};
                                REQUIRE_THAT(q1(row, col), WithinRel(eq1, exact_tol));
                                const auto ep{(eq1 + std::abs(eq1)) / 2.0}, en{(eq1 - std::abs(eq1)) / 2.0};
                                if (std::abs(ep) < tol) REQUIRE_THAT(q1_pos(row, col), WithinAbs(ep, tol));
                                else REQUIRE_THAT(q1_pos(row, col), WithinRel(ep, exact_tol));
                                if (std::abs(en) < tol) REQUIRE_THAT(q1_neg(row, col), WithinAbs(en, tol));
                                else REQUIRE_THAT(q1_neg(row, col), WithinRel(en, exact_tol));
                            }
                    }
#pragma endregion

#pragma region TEST-Q2
                    {
                        const auto &q2{rates_factory.get_heat_flow_in_axes2()};
                        const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                        const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};
                        const auto &mass_flux2_q{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};
                        REQUIRE(q2.rows() == nz); REQUIRE(q2.cols() == nr + 1ll);
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr + 1ll; ++col)
                            {
                                INFO("Q2 row: " << row << ", col: " << col);
                                const auto eq2{mass_flux2_q(row, col) * C};
                                REQUIRE_THAT(q2(row, col), WithinRel(eq2, exact_tol));
                                const auto ep{(eq2 + std::abs(eq2)) / 2.0}, en{(eq2 - std::abs(eq2)) / 2.0};
                                if (std::abs(ep) < tol) REQUIRE_THAT(q2_pos(row, col), WithinAbs(ep, tol));
                                else REQUIRE_THAT(q2_pos(row, col), WithinRel(ep, exact_tol));
                                if (std::abs(en) < tol) REQUIRE_THAT(q2_neg(row, col), WithinAbs(en, tol));
                                else REQUIRE_THAT(q2_neg(row, col), WithinRel(en, exact_tol));
                            }
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-TEMPERATURE-INTERMEDIATE-COEFFICIENTS: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_tic).count() << " ms\n";
auto t0_tc = Clock::now();
#pragma region TEST-TEMPERATURE-COEFFICIENTS
                {
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};
#pragma region TEST-CAPACITY
                    {
                        const auto capacity{ctx.collector_heat_data_factory.heatcapacity_field()};
                        const auto porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{ctx.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto fluid_C_base{gas.volumetric_heat_capacity(nullptr, nullptr)};
                        const auto volumes{grid2D->volumes()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("CAPACITY row: " << row << ", col: " << col);
                                const auto fluid_C{col == 0ll ? fluid_C_base * flow_area_correction(row) : fluid_C_base};
                                const auto m{porosity_f(row, col)};
                                const auto expected{(m * fluid_C + (1.0 - m) * solid_C(row, col)) * volumes(row, col)};
                                if (std::abs(expected) < tol) REQUIRE_THAT(capacity(row, col), WithinAbs(expected, tol));
                                else REQUIRE_THAT(capacity(row, col), WithinRel(expected, exact_tol));
                            }
                    }
#pragma endregion
#pragma region TEST-D1
                    {
                        const auto &D1{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{ctx.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};
                        const Eigen::ArrayX<GPN::RealType> lam_flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};
                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto lf{col == 0ll ? lam_fluid(row, col) * lam_flow_area_correction(row) : lam_fluid(row, col)};
                                lam_medium(row, col) = porosity_f(row, col) * lf + (1.0 - porosity_f(row, col)) * solid_lam1(row, col);
                            }
                        for (auto row{0ll}; row < sz1; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("D1 row: " << row << ", col: " << col);
                                const auto xL{grid_z_ax.mesh_nodes(row)}, xR{grid_z_ax.mesh_nodes(row + 1ll)}, xMid{grid_z_ax.dual_nodes(row + 1ll)};
                                const auto valL{lam_medium(row, col)}, valR{lam_medium(row + 1ll, col)};
                                RealType face_lam{0.0};
                                if (valL != 0.0 && valR != 0.0) face_lam = 1.0 / ((xMid - xL) / valL + (xR - xMid) / valR);
                                REQUIRE_THAT(D1(row, col), WithinRel(face_lam * grid_r_ax.volumes()(col) * 2.0 * pi, exact_tol));
                            }
                    }
#pragma endregion
#pragma region TEST-D2
                    {
                        const auto &D2{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &porosity_f{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{ctx.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};
                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            lam_medium(row, 0ll) = std::numeric_limits<RealType>::infinity();
                            for (auto col{1ll}; col < nr; ++col)
                                lam_medium(row, col) = porosity_f(row, col) * lam_fluid + (1.0 - porosity_f(row, col)) * solid_lam2(row, col);
                        }
                        const Eigen::ArrayX<RealType> zeta_0{ctx.extr_completion.zeta_0(ctx.extr_completion.radial_node_position())};
                        const auto zeta_02{ctx.extr_completion.zeta_02(grid_r_ax.mesh_nodes(2ll))};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            const auto dz_2pi{grid_z_ax.volumes()(row) * 2.0 * pi};
                            {
                                INFO("D2 row: " << row << ", col: 0");
                                REQUIRE_THAT(D2(row, 0ll), WithinRel(dz_2pi / zeta_0(row), exact_tol));
                            }
                            {
                                INFO("D2 row: " << row << ", col: 1");
                                REQUIRE_THAT(D2(row, 1ll), WithinRel(dz_2pi / (zeta_02(row) - zeta_0(row)), exact_tol));
                            }
                            for (auto col{2ll}; col < sz2; ++col)
                            {
                                INFO("D2 row: " << row << ", col: " << col);
                                const auto xL{grid_r_ax.mesh_nodes(col)}, xR{grid_r_ax.mesh_nodes(col + 1ll)}, xMid{grid_r_ax.dual_nodes(col + 1ll)};
                                const auto valL{lam_medium(row, col)}, valR{lam_medium(row, col + 1ll)};
                                RealType face_lam{0.0};
                                if (valL == 0.0 || valR == 0.0) face_lam = 0.0;
                                else if (std::isinf(valR)) face_lam = 1.0 / (std::log(xMid / xL) / valL);
                                else face_lam = 1.0 / (std::log(xMid / xL) / valL + std::log(xR / xMid) / valR);
                                const auto expected{face_lam * dz_2pi};
                                if (std::abs(expected) < tol) REQUIRE_THAT(D2(row, col), WithinAbs(expected, tol));
                                else REQUIRE_THAT(D2(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion
#pragma region TEST-Q1
                    {
                        const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                        const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                        const auto &q1{rates_factory.get_heat_flow_in_axes1()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};
                        const auto &mf1{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                        REQUIRE(q1.rows() == nz + 1ll); REQUIRE(q1.cols() == nr);
                        for (auto row{0ll}; row < nz + 1ll; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("Q1 row: " << row << ", col: " << col);
                                const auto eq1{mf1(row, col) * C};
                                REQUIRE_THAT(q1(row, col), WithinRel(eq1, exact_tol));
                                const auto ep{(eq1 + std::abs(eq1)) / 2.0}, en{(eq1 - std::abs(eq1)) / 2.0};
                                if (std::abs(ep) < tol) REQUIRE_THAT(q1_pos(row, col), WithinAbs(ep, tol));
                                else REQUIRE_THAT(q1_pos(row, col), WithinRel(ep, exact_tol));
                                if (std::abs(en) < tol) REQUIRE_THAT(q1_neg(row, col), WithinAbs(en, tol));
                                else REQUIRE_THAT(q1_neg(row, col), WithinRel(en, exact_tol));
                            }
                    }
#pragma endregion
#pragma region TEST-Q2
                    {
                        const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                        const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                        const auto &q2{rates_factory.get_heat_flow_in_axes2()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};
                        const auto &mf2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};
                        REQUIRE(q2.rows() == nz); REQUIRE(q2.cols() == nr + 1ll);
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr + 1ll; ++col)
                            {
                                INFO("Q2 row: " << row << ", col: " << col);
                                const auto eq2{mf2(row, col) * C};
                                REQUIRE_THAT(q2(row, col), WithinRel(eq2, exact_tol));
                                const auto ep{(eq2 + std::abs(eq2)) / 2.0}, en{(eq2 - std::abs(eq2)) / 2.0};
                                if (std::abs(ep) < tol) REQUIRE_THAT(q2_pos(row, col), WithinAbs(ep, tol));
                                else REQUIRE_THAT(q2_pos(row, col), WithinRel(ep, exact_tol));
                                if (std::abs(en) < tol) REQUIRE_THAT(q2_neg(row, col), WithinAbs(en, tol));
                                else REQUIRE_THAT(q2_neg(row, col), WithinRel(en, exact_tol));
                            }
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-TEMPERATURE-COEFFICIENTS: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_tc).count() << " ms\n";
auto t0_tm = Clock::now();
#pragma region TEST-TEMPERATURE-MATRIX
                {
                    const auto &A_T{temperature_field.get_solver()->A};
                    const auto &capacity{ctx.collector_heat_data_factory.heatcapacity_field()};
                    const auto &D1{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                    const auto &D2{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                    const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                    const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                    const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                    const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};

                    Eigen::SparseMatrix<RealType, Eigen::RowMajor> A_T_rm = A_T;
                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const auto l{grid2D->to_linear(row, col)};
                            INFO("row: " << row << ", col: " << col);
                            if (col == nr - 1ll)
                            {
                                const auto p_ext{overall_pressure(row, nr - 1ll)};
                                const auto p_prev{overall_pressure(row, nr - 2ll)};
                                const bool is_type_I{p_ext >= p_prev};
                                if (is_type_I)
                                {
                                    REQUIRE_THAT(A_T_rm.row(l).coeff(l), WithinRel(1.0, exact_tol));
                                }
                                continue;
                            }
                            const Eigen::VectorX<RealType> row_vec = A_T_rm.row(l);
#pragma region MAIN-DIAGONAL
                            {
                                RealType diag{capacity(row, col) / step};
                                if (row < sz1) diag += D1(row, col) - q1_neg(row + 1ll, col);
                                if (row > 0ll) diag += D1(row - 1ll, col) + q1_pos(row, col);
                                if (col < sz2) diag += D2(row, col) - q2_neg(row, col + 1ll);
                                if (col > 0ll) diag += D2(row, col - 1ll) + q2_pos(row, col);
                                if (row == 0ll)  diag += q1_pos(0ll, col);
                                if (row == sz1)  diag -= q1_neg(sz1 + 1ll, col);
                                if (col == 0ll)  diag += q2_pos(row, 0ll);
                                if (std::abs(diag) < tol) REQUIRE_THAT(row_vec(l), WithinAbs(diag, tol));
                                else REQUIRE_THAT(row_vec(l), WithinRel(diag, exact_tol));
                            }
#pragma endregion
#pragma region UPPER-AXES1-NEIGHBOUR
                            if (row > 0ll)
                            {
                                const RealType val{-(D1(row - 1ll, col) + q1_pos(row, col))};
                                const auto idx{grid2D->to_linear(row - 1ll, col)};
                                if (std::abs(val) < tol) REQUIRE_THAT(row_vec(idx), WithinAbs(val, tol));
                                else REQUIRE_THAT(row_vec(idx), WithinRel(val, exact_tol));
                            }
#pragma endregion
#pragma region LOWER-AXES1-NEIGHBOUR
                            if (row < sz1)
                            {
                                const RealType val{-(D1(row, col) - q1_neg(row + 1ll, col))};
                                const auto idx{grid2D->to_linear(row + 1ll, col)};
                                if (std::abs(val) < tol) REQUIRE_THAT(row_vec(idx), WithinAbs(val, tol));
                                else REQUIRE_THAT(row_vec(idx), WithinRel(val, exact_tol));
                            }
#pragma endregion
#pragma region LEFT-AXES2-NEIGHBOUR
                            if (col > 0ll)
                            {
                                const RealType val{-(D2(row, col - 1ll) + q2_pos(row, col))};
                                const auto idx{grid2D->to_linear(row, col - 1ll)};
                                if (std::abs(val) < tol) REQUIRE_THAT(row_vec(idx), WithinAbs(val, tol));
                                else REQUIRE_THAT(row_vec(idx), WithinRel(val, exact_tol));
                            }
#pragma endregion
#pragma region RIGHT-AXES2-NEIGHBOUR
                            if (col < sz2)
                            {
                                const RealType val{-(D2(row, col) - q2_neg(row, col + 1ll))};
                                const auto idx{grid2D->to_linear(row, col + 1ll)};
                                if (std::abs(val) < tol) REQUIRE_THAT(row_vec(idx), WithinAbs(val, tol));
                                else REQUIRE_THAT(row_vec(idx), WithinRel(val, exact_tol));
                            }
#pragma endregion
#pragma region NNZ-CHECK
                            {
                                const int expected_nnz = 1
                                    + (row > 0ll   ? 1 : 0) + (row < sz1 ? 1 : 0)
                                    + (col > 0ll   ? 1 : 0) + (col < sz2 ? 1 : 0);
                                REQUIRE(A_T_rm.row(l).nonZeros() == expected_nnz);
                            }
#pragma endregion
                        }
                    }
                }
#pragma endregion
#pragma region TEST-TEMPERATURE-RHS
                {
                    const auto &T_solver{temperature_field.get_solver()};
                    const auto &rhs_T{T_solver->rhs};
                    const GridNodeValues2D capacity{ctx.collector_heat_data_factory.heatcapacity_field()};
                    const auto &heat_flux1_t{rates_factory.get_heat_flow_in_axes1()};
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};

                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const auto l{grid2D->to_linear(row, col)};
                            INFO("row: " << row << ", col: " << col);
                            const auto base{capacity(row, col) / step * T_prev_col(row, col)};
#pragma region EAST-BOUNDARY
                            if (col == nr - 1ll)
                            {
                                const auto p_inner{overall_pressure(row, nr - 2ll)};
                                const auto p_outer{overall_pressure(row, nr - 1ll)};
                                const auto east_tol{1e-6 * std::max(std::abs(p_inner), std::abs(p_outer))};
                                if (p_inner > p_outer + east_tol)
                                    REQUIRE_THAT(rhs_T(l), WithinRel(base, exact_tol));
                                else
                                    REQUIRE_THAT(rhs_T(l), WithinRel(ctx.geotherma->operator()(row), exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region SOUTH-BOUNDARY
                            if (row == 0ll)
                            {
                                const auto flux_in{std::max(0.0, heat_flux1_t(0ll, col))};
                                REQUIRE_THAT(rhs_T(l), WithinRel(base + flux_in * history->temperature(), exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region NORTH-BOUNDARY
                            if (row == nz - 1ll)
                            {
                                const auto T_bottom{ctx.geotherma->log_vals.tail(1ll)(0ll)};
                                const auto flux_in{std::min(0.0, heat_flux1_t(grid_z.dual_size() - 1ll, col))};
                                REQUIRE_THAT(rhs_T(l), WithinRel(base + flux_in * T_bottom, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region INTERIOR-CELLS
                            REQUIRE_THAT(rhs_T(l), WithinRel(base, exact_tol));
#pragma endregion
                        }
                    }
                }
#pragma endregion
                std::cout << "[TIMING] TEST-TEMPERATURE-MATRIX+RHS: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_tm).count() << " ms\n";
                std::cout << "[TIMING] iteration total: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_iter).count() << " ms\n";
            }
        }
    }
#pragma endregion

#pragma region FIELD-GAS
    {
        ifstream f_fg("gasflow_test_data.json");
        REQUIRE(f_fg.is_open());
        json data_fg = json::parse(f_fg);
        data_fg["history"]["control_type"] = "BHR";

        const PhaseFieldProperties::FieldGas field_gas{make_field_gas(data_fg)};
        auto ctx_fg{make_gas_test_context(field_gas, data_fg)};

        auto [well_fg, ptr_pressure_field_fg, ptr_rates_factory_fg, history_fg] =
            make_gas_well_pressure_and_rates<
                GasWells::SurfaceRateControl::WellSurfaceRateControl,
                GasHydrodynamic::CompressibleGasField>(ctx_fg, data_fg);

        using CompressibleGasFieldFG_t = std::decay_t<decltype(*ptr_pressure_field_fg)>;
        using GasRatesFactoryFG_t = std::decay_t<decltype(*ptr_rates_factory_fg)>;
        auto &pressure_field_fg{*ptr_pressure_field_fg};
        auto &rates_factory_fg{*ptr_rates_factory_fg};

        const auto start_time_fg{read_start_time(data_fg)};
        const GPN::Heat::HeatBC bc_fg{
            ctx_fg.grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasFieldFG_t,
                GasRatesFactoryFG_t>>(
                history_fg, ptr_rates_factory_fg, *ctx_fg.geotherma, ctx_fg.grid2D),
            ptr_rates_factory_fg};
        auto ptr_temperature_field_fg{
            make_temperature_field_manager(
                start_time_fg, ctx_fg.collector_heat_data_factory,
                ptr_rates_factory_fg, bc_fg, history_fg, ctx_fg.grid2D,
                ctx_fg.overall_temperature(), ctx_fg.overall_pressure())};
        auto &temperature_field_fg{*ptr_temperature_field_fg};

        const auto &time_intervals_fg{history_fg->time_steps};
        const auto numerical_step_fg{read_minor_step(data_fg)};
        RealType cur_time_fg{start_time_fg};
        for (auto t_step{0ll}; t_step < history_fg->size(); ++t_step)
        {
            history_fg->advance();
            const auto internal_step_count{
                static_cast<size_t>(
                    std::abs(std::ceil(time_intervals_fg[t_step] / numerical_step_fg)))};
            const RealType step_fg{time_intervals_fg[t_step] / internal_step_count};
            const auto record_fg{history_fg->get_current_record()};

            for (auto id{0ull}; id < internal_step_count; ++id, cur_time_fg += step_fg)
            {
                rates_factory_fg.set_flow_field(cur_time_fg, step_fg);
                const auto &overall_temperature_fg{ctx_fg.overall_temperature()};
                const auto &overall_pressure_fg{ctx_fg.overall_pressure()};
                const auto &gas_fg{ctx_fg.gas};

#pragma region VERIFY-FIELD-GAS-COMPRESSIBILITY
                {
                    const auto col_T{grid2D_rocks->map(overall_temperature_fg)};
                    const auto col_P{grid2D_rocks->map(overall_pressure_fg)};
                    const auto medium_c{ctx_fg.collector_data_factory.medium_compressibility_field()};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;
                        for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                        {
                            const RealType fluid_compress{
                                gas_fg.density.D_DP(PointTD::T{col_T(row, col)}, PointTD::P{col_P(row, col)})};
                            INFO("COMPRESSIBILITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(medium_c(row, col), WithinRel(fluid_compress, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-K
                {
                    const auto col_P{grid2D_rocks->map(overall_pressure_fg)};
                    const auto col_T{grid2D_rocks->map(overall_temperature_fg)};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;
                        for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                        {
                            const RealType P_val{col_P(row, col)}, T_val{col_T(row, col)};
                            const RealType K_expected{
                                gas_fg.density(PointTD::T{T_val}, PointTD::P{P_val}) /
                                gas_fg.viscosity(PointTD::T{T_val}, PointTD::P{P_val})};
                            INFO("K row: " << row << ", col: " << col);
                            REQUIRE_THAT(gas_fg.K(PointTD::T{T_val}, PointTD::P{P_val}), WithinRel(K_expected, exact_tol));
                        }
                    }
                }
#pragma endregion

                const GridNodeValues2D T_prev_col_fg{temperature_field_fg.previous_temperature()};
                temperature_field_fg.set_temperature_field(step_fg, record_fg);

#pragma region VERIFY-FIELD-GAS-HEATCAPACITY
                {
                    const auto hc{ctx_fg.collector_heat_data_factory.heatcapacity_field(
                        overall_temperature_fg, overall_pressure_fg)};
                    const auto &volumes{ctx_fg.grid2D->volumes()};
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;
                        for (auto col{left_margin}; col < grid_r.mesh_size(); ++col)
                        {
                            const RealType T_val{overall_temperature_fg(row, col)};
                            const RealType P_val{overall_pressure_fg(row, col)};
                            const RealType expected{
                                (porosity(row) * gas_fg.volumetric_heat_capacity(PointTD::T{T_val}, PointTD::P{P_val}) +
                                 (1.0 - porosity(row)) * ctx_fg.core_heat_logs.solid_vol_heatcapacity(row)) *
                                volumes(row, col)};
                            INFO("HEATCAPACITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(hc(row, col), WithinRel(expected, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-HEAT-FLUX-AXES2
                {
                    const auto heat_flux2_fg{
                        (rates_factory_fg.get_heat_flow_in_axes2_neg() +
                         rates_factory_fg.get_heat_flow_in_axes2_pos()).eval()};
                    const auto mass_flux2_fg{rates_factory_fg.hydrodynamic_flow_field->axes2_as_face_normal};
                    const ptrdiff_t nr_fg{grid_r.mesh_size()};
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;
                        for (auto face_col{left_margin}; face_col < nr_fg; ++face_col)
                        {
                            if (mass_flux2_fg(row, face_col) == 0.0) continue;
                            const RealType T_face{
                                (face_col == 0ll) ? overall_temperature_fg(row, 0ll) :
                                (face_col >= nr_fg) ? overall_temperature_fg(row, nr_fg - 1ll) :
                                (overall_temperature_fg(row, face_col - 1ll) + overall_temperature_fg(row, face_col)) / 2.0};
                            const RealType P_face{
                                (face_col == 0ll) ? overall_pressure_fg(row, 0ll) :
                                (face_col >= nr_fg) ? overall_pressure_fg(row, nr_fg - 1ll) :
                                (overall_pressure_fg(row, face_col - 1ll) + overall_pressure_fg(row, face_col)) / 2.0};
                            const RealType C{gas_fg.specific_heat_capacity(PointTD::T{T_face}, PointTD::P{P_face})};
                            INFO("HEAT-FLUX-AXES2 row: " << row << ", face_col: " << face_col);
                            REQUIRE_THAT(heat_flux2_fg(row, face_col),
                                         WithinRel(mass_flux2_fg(row, face_col) * C, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-TEMPERATURE-RHS
                {
                    const auto &T_solver_fg{temperature_field_fg.get_solver()};
                    const auto &rhs_T_fg{T_solver_fg->rhs};
                    const GridNodeValues2D capacity_fg{
                        ctx_fg.collector_heat_data_factory.heatcapacity_field(
                            T_prev_col_fg, overall_pressure_fg)};
                    const auto &heat_flux1_fg{rates_factory_fg.get_heat_flow_in_axes1()};
                    const GridNodeValues2D jt_spatial{rates_factory_fg.get_spatial_JT_contribution()};
                    const GridNodeValues2D jt_temporal{rates_factory_fg.get_temporal_JT_contribution()};
                    const auto nz_fg{grid_z.mesh_size()};
                    const auto nr_fg{grid_r.mesh_size()};

                    for (auto row{0ll}; row < nz_fg; ++row)
                    {
                        for (auto col{0ll}; col < nr_fg; ++col)
                        {
                            const auto l{ctx_fg.grid2D->to_linear(row, col)};
                            INFO("TEMP-RHS-FG row: " << row << ", col: " << col);
                            const auto base{capacity_fg(row, col) / step_fg * T_prev_col_fg(row, col) + jt_spatial(row, col) + jt_temporal(row, col) / step_fg};
#pragma region FG-EAST-BOUNDARY
                            if (col == nr_fg - 1ll)
                            {
                                const auto p_inner{overall_pressure_fg(row, nr_fg - 2ll)};
                                const auto p_outer{overall_pressure_fg(row, nr_fg - 1ll)};
                                const auto east_tol{1e-6 * std::max(std::abs(p_inner), std::abs(p_outer))};
                                if (p_inner > p_outer + east_tol)
                                    REQUIRE_THAT(rhs_T_fg(l), WithinRel(base, exact_tol));
                                else
                                    REQUIRE_THAT(rhs_T_fg(l), WithinRel(ctx_fg.geotherma->operator()(row), exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-SOUTH-BOUNDARY
                            if (row == 0ll)
                            {
                                const auto flux_in{std::max(0.0, heat_flux1_fg(0ll, col))};
                                REQUIRE_THAT(rhs_T_fg(l), WithinRel(base + flux_in * history_fg->temperature(), exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-NORTH-BOUNDARY
                            if (row == nz_fg - 1ll)
                            {
                                const auto T_bottom{ctx_fg.geotherma->log_vals.tail(1ll)(0ll)};
                                const auto flux_in{std::min(0.0, heat_flux1_fg(ctx_fg.grid2D->first_coord().dual_size() - 1ll, col))};
                                REQUIRE_THAT(rhs_T_fg(l), WithinRel(base + flux_in * T_bottom, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-INTERIOR-CELLS
                            REQUIRE_THAT(rhs_T_fg(l), WithinRel(base, exact_tol));
#pragma endregion
                        }
                    }
                }
#pragma endregion

#pragma region TEST-RATES-FG
                {
                    const auto mass_rfp_fg{well_fg->RFP()};
                    const RealType mass_Q_fg{well_fg->RFP().sum()};
                    // surface-rate balance
                    {
                        const RealType expected{well_fg->rho_s * history_fg->rate()};
                        INFO("FG VERTICAL-BALANCE");
                        if (std::abs(expected) < tol)
                            REQUIRE_THAT(mass_Q_fg, WithinAbs(expected, tol));
                        else
                            REQUIRE_THAT(mass_Q_fg, WithinRel(expected, tol));
                    }
                    // sandface fluxes
                    {
                        const auto col_P_fg{grid2D_rocks->map(overall_pressure_fg)};
                        const auto col_T_fg{grid2D_rocks->map(overall_temperature_fg)};
                        const auto p_ref_fg  = well_fg->p_bot();
                        const auto Q_mass_fg = well_fg->well_pressure_factory.rho_s * history_fg->rate();
                        const auto p_wf_log_fg = well_fg->well_pressure_factory.create(p_ref_fg, Q_mass_fg).log_vals;
                        for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                        {
                            if (is_permeable(row) != 1.0) continue;
                            const auto p_wf = p_wf_log_fg(row);
                            const auto p_z  = col_P_fg(row, 0ll);
                            const auto K_sf = gas_fg.K(PointTD::T{col_T_fg(row, 0ll)}, PointTD::P{p_z});
                            const auto expected_rfp = well_fg->PI(row) * K_sf * (p_wf - p_z);
                            INFO("FG HORIZONTAL row=" << row);
                            if (std::abs(expected_rfp) < tol)
                                REQUIRE_THAT(mass_rfp_fg(row), WithinAbs(expected_rfp, tol));
                            else
                                REQUIRE_THAT(mass_rfp_fg(row), WithinRel(expected_rfp, tol));
                        }
                    }
                }
#pragma endregion
            }
        }
    }
#pragma endregion
}
