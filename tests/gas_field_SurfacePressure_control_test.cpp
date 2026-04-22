/**
 * @file gas_field_SurfacePressure_control_test.cpp
 * @brief Тесты гидродинамического и теплового полей газовой скважины при
 *        управлении по устьевому давлению (THP): давление и расходы
 *        в каждом контрольном объёме, тепловые потоки для режима FieldGas.
 */
#include <fstream>
#include <numbers>
#include <cmath>
#include <chrono>
#include <iostream>

#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Model/Well/GasWell/WellSurfacePressureControl.hpp>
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
using namespace GPN::GasWells::SurfacePressureControl;
using namespace GPN::EqSolver;

const RealType exact_tol{1e-12};
const RealType tol{1e-8};
const RealType pi{std::numbers::pi};

/** @brief Верификация полей давления, расходов и тепловых потоков газовой скважины
 *         при управлении по устьевому давлению (THP). */
TEST_CASE("GasFlow_SurfacePressure_test")
{
    ifstream f("gasflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);
    data["history"]["control_type"] = "THP";

#pragma region FIELD-GAS
    {
        const PhaseFieldProperties::FieldGas field_gas{make_field_gas(data)};
        auto ctx{make_gas_test_context(field_gas, data)};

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

        auto [well, ptr_pressure_field, ptr_rates_factory, history] =
            make_gas_well_pressure_and_rates<
                GasWells::SurfacePressureControl::WellSurfacePressureControl,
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
                // Q_s is now an explicit unknown solved by Newton — no timing mismatch.
                const auto Q_s_solved{well->Q_s()};
                const auto Q_mass_solved{Q_s_solved * well->well_pressure_factory.rho_s};
                const auto collector_pressure{grid2D_rocks->map(ctx.overall_pressure())};
                const auto collector_temperature{grid2D_rocks->map(ctx.overall_temperature())};
                const auto &overall_temperature{ctx.overall_temperature()};
                const auto &overall_pressure{ctx.overall_pressure()};
                const auto &gas{ctx.gas};

auto t0_pm = Clock::now();
#pragma region TEST-PRESSURE-MATRIX
                {
                    const auto &A{pressure_field.get_solver()->get_problem_matrix()};
                    const auto medium_compressibility{ctx.collector_data_factory.medium_compressibility_field()};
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
                                {
                                    const auto p_ref  = well->p_bot();
                                    const auto p_wf   = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(row);
                                    const auto p_z    = collector_pressure(row, 0ll);
                                    const auto dp     = p_wf - p_z;
                                    const auto K_sf  = gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                                    const auto dK_sf = gas.K.D_DP(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                                    const auto kh_sf = 2.0 * pi * k * h / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col));
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_compressibility(row, col) / step +
                                        kh_sf * gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{collector_pressure(row, 0ll)}) +
                                        well->PI(row) * (K_sf + dp * dK_sf)};
                                    INFO("SANDFACE diag row=" << row);
                                    REQUIRE_THAT(A.coeff(l, l), WithinRel(val, exact_tol));
                                }
                                // right neighbour (col+1)
                                {
                                    const auto idx{l + nz};
                                    const auto val{
                                        -2.0 * pi * k * h * gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{collector_pressure(row, 0ll)}) *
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
                                REQUIRE(A.coeff(l, field_size) == 0.0);
                                REQUIRE(A.coeff(l, field_size + 1ll) == 0.0);
                            }
#pragma endregion
#pragma region INTERNAL-CELLS
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto h{cell_thickness(row)};
                                const auto k{permeability(row)};
                                const auto K_val = gas.K(PointTD::T{collector_temperature(row, col)}, PointTD::P{collector_pressure(row, col)});
                                // left neighbour
                                {
                                    const auto idx{l - nz};
                                    const auto val{
                                        -2.0 * pi * k * h * gas.K(PointTD::T{collector_temperature(row, col)}, PointTD::P{collector_pressure(row, col)}) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, exact_tol));
                                }
                                // diagonal
                                {
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_compressibility(row, col) / step +
                                        2.0 * pi * k * h * K_val *
                                            (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)) +
                                             1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};
                                    REQUIRE_THAT(A.coeff(l, l), WithinRel(val, exact_tol));
                                }
                                // right neighbour
                                {
                                    const auto idx{l + nz};
                                    const auto val{
                                        -2.0 * pi * k * h * K_val *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, exact_tol));
                                }
                                // last two columns: zero for internal cells
                                REQUIRE(A.coeff(l, field_size) == 0.0);
                                REQUIRE(A.coeff(l, field_size + 1ll) == 0.0);
                            }
#pragma endregion
#pragma region LAST-TWO-COLUMNS
                            // Column field_size:   d(flux_i)/d(p_ref) < 0 (flux increases with p_ref)
                            // Column field_size+1: d(flux_i)/d(Q_s)   < 0 (above z_ref only)
                            {
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto p_ref    = well->p_bot();
                                const auto z_ref_id = well->well_pressure_factory.z_ref_id;
                                const auto alpha    = well->well_pressure_factory.alpha;
                                const auto beta     = well->well_pressure_factory.beta;
                                const auto p_wf     = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(row);
                                const auto p_z      = collector_pressure(row, 0ll);
                                const auto K        = gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{p_z});
                                RealType dp_wf_d_pref, dp_wf_d_Qs;
                                if (row < z_ref_id)
                                {
                                    const auto dz    = grid_rocks_z.coordinate(row) - history->z_ref;
                                    const auto A_z   = std::exp(2.0 * alpha * dz);
                                    const auto theta_z = (beta / alpha) * (A_z - 1.0);
                                    dp_wf_d_pref = A_z * p_ref / p_wf;
                                    dp_wf_d_Qs   = Q_s_solved * theta_z / p_wf;
                                }
                                else
                                {
                                    dp_wf_d_pref = 1.0;
                                    dp_wf_d_Qs   = 0.0;
                                }
                                const auto expected_pref = -well->PI(row) * K * dp_wf_d_pref;
                                const auto expected_Qs   = -well->PI(row) * K * dp_wf_d_Qs;
                                INFO("LAST-TWO-COLUMNS row=" << row);
                                REQUIRE_THAT(A.coeff(l, field_size),       WithinRel(expected_pref, exact_tol));
                                REQUIRE_THAT(A.coeff(l, field_size + 1ll), WithinRel(expected_Qs,   exact_tol));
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
                                for (auto idx{l + 1ll}; idx <= field_size + 1ll; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
                        }
#pragma endregion
                    }
#pragma region LAST-TWO-ROWS
                    // Row field_size (Eq 0 — pressure closure at z_top):
                    //   A(field_size, field_size)     = -(A_top^{1/2} * p_ref / P_top)
                    //   A(field_size, field_size+1)   = -(Q_s * theta_top / P_top)
                    //   A(field_size, collector_cell) = 0
                    // Row field_size+1 (Eq 1 — flow balance):
                    //   A(field_size+1, field_size)   = -sum(mob_i*PI_i*K_i*dp_wf_d_pref_i)
                    //   A(field_size+1, field_size+1) = rho_s - sum(mob_i*PI_i*K_i*dp_wf_d_Qs_i)
                    //   A(field_size+1, l_sandface_i) = +mob_i*PI_i*K_i
                    {
                        const auto p_ref    = well->p_bot();
                        const auto alpha    = well->well_pressure_factory.alpha;
                        const auto beta     = well->well_pressure_factory.beta;
                        const auto rho_s    = well->well_pressure_factory.rho_s;
                        const auto z_top_id = 0ll;
                        const auto z_top    = grid2D_rocks->first_coord().mesh_nodes(z_top_id);
                        const auto dz_top   = z_top - history->z_ref;
                        const auto A_top    = std::exp(2.0 * alpha * dz_top);
                        const auto theta_top = (beta / alpha) * (A_top - 1.0);
                        const auto P_top    = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(z_top_id);

                        // Row field_size
                        INFO("LAST-TWO-ROWS eq0 diagonal");
                        REQUIRE_THAT(A.coeff(field_size, field_size),
                            WithinRel(A_top * p_ref / P_top, exact_tol));
                        REQUIRE_THAT(A.coeff(field_size, field_size + 1ll),
                            WithinRel(Q_s_solved * theta_top / P_top, exact_tol));
                        for (auto col_idx{0ll}; col_idx < field_size; ++col_idx)
                            REQUIRE(A.coeff(field_size, col_idx) == 0.0);

                        // Row field_size+1
                        RealType sum_d_pref{0.0}, sum_d_Qs{0.0};
                        for (auto row2{0ll}; row2 < nz; ++row2)
                        {
                            if (is_permeable(row2) != 1.0) continue;
                            const auto l{grid2D_rocks->to_linear(row2, 0ll)};
                            const auto p_z  = collector_pressure(row2, 0ll);
                            const auto T_v  = PointTD::T{collector_temperature(row2, 0ll)};
                            const auto P_v  = PointTD::P{p_z};
                            const auto K    = gas.K(T_v, P_v); // K = rho/mu
                            const auto p_wf = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(row2);
                            const auto z_ref_id = well->well_pressure_factory.z_ref_id;
                            RealType dp_wf_d_pref, dp_wf_d_Qs;
                            if (row2 < z_ref_id)
                            {
                                const auto dz  = grid_rocks_z.coordinate(row2) - history->z_ref;
                                const auto A_z = std::exp(2.0 * alpha * dz);
                                const auto theta_z = (beta / alpha) * (A_z - 1.0);
                                dp_wf_d_pref = A_z * p_ref / p_wf;
                                dp_wf_d_Qs   = Q_s_solved * theta_z / p_wf;
                            }
                            else { dp_wf_d_pref = 1.0; dp_wf_d_Qs = 0.0; }
                            REQUIRE_THAT(A.coeff(field_size + 1ll, l),
                                WithinRel(well->PI(row2) * K * dp_wf_d_pref, exact_tol));
                            sum_d_pref += well->PI(row2) * K * dp_wf_d_pref;
                            sum_d_Qs   += well->PI(row2) * K * dp_wf_d_Qs;
                        }
                        INFO("LAST-TWO-ROWS eq1 p_ref col");
                        REQUIRE_THAT(A.coeff(field_size + 1ll, field_size),
                            WithinRel(-sum_d_pref, exact_tol));
                        INFO("LAST-TWO-ROWS eq1 Q_s col");
                        REQUIRE_THAT(A.coeff(field_size + 1ll, field_size + 1ll),
                            WithinRel(rho_s - sum_d_Qs, exact_tol));
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-PRESSURE-MATRIX: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_pm).count() << " ms\n";
auto t0_tp = Clock::now();
#pragma region TEST-PRESSURE
                {
                    const auto &P{pressure_field.current_pressure()};
                    for (auto col{0ll}; col < P.cols(); ++col)
                        for (auto row{0ll}; row < P.rows(); ++row)
                            REQUIRE(P(row, col) == overall_pressure(row, col));
                    REQUIRE(well->RFP().rows() == grid_z.mesh_size());
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto p_ex{ctx.core_logs.ext_pressure(row)};
                        for (auto col{0ll}; col < 2ll; ++col)
                            REQUIRE(P(row, col) == P(row, 2ll));
                        if (is_permeable(row) == 1.0)
                        {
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
                    const auto &P{pressure_field.current_pressure()};
                    const auto mass_rfp{well->RFP()};
                    const RealType mass_Q{well->RFP().sum()};
                    const auto &heat_flux1{rates_factory.get_heat_flow_in_axes1()};
                    const auto mass_flux1{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                    const auto heat_flux2{
                        (rates_factory.get_heat_flow_in_axes2_neg() +
                         rates_factory.get_heat_flow_in_axes2_pos()).eval()};
                    const auto mass_flux2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};
                    const auto mass_wfp{well->WFP()};
                    REQUIRE(mass_wfp.rows() == grid_z.mesh_size());
                    REQUIRE_THAT(mass_wfp.sum(), WithinRel(mass_Q, exact_tol));
                    REQUIRE_THAT(mass_rfp.sum(), WithinRel(mass_wfp.sum(), exact_tol));
                    const auto cement_flow{well->verticle_cement_flow()};
                    const auto well_flow{well->verticle_well_flow()};
                    REQUIRE(cement_flow.rows() == grid_z.dual_size());
                    REQUIRE(well_flow.rows() == grid_z.dual_size());

#pragma region SURFACE-PRESSURE-CLOSURE
                    {
                        const auto p_ref              = well->p_bot();
                        const auto P_top              = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(0ll);
                        const auto p_surface_expected = history->pressure();
                        INFO("SURFACE-PRESSURE-CLOSURE: expected=" << p_surface_expected
                             << " actual=" << P_top);
                        REQUIRE_THAT(P_top, WithinRel(p_surface_expected, 1e-3));
                    }
#pragma endregion

#pragma region HORIZONTAL-RATES
                    const auto r_sandface{grid_r.dual_nodes(3ll)};
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto k{permeability(row)};
                        const auto h{cell_thickness(row)};

                        if (ctx.core_logs.is_permeable(row) == 1.0)
                        {
                            { // leftmost face: zero
                                const auto col{0ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                            }
                            {
                                // sandface face (col=left_margin): Darcy flux
                                const auto col{left_margin};
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(PointTD::T{temp}, PointTD::P{pres})};
                                const auto r_node{grid_r.mesh_nodes(col)};
                                const auto ref_mass_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_node / r_sandface)};
                                REQUIRE_THAT(mass_flux2(row, col), WithinRel(ref_mass_rate, tol));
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
                            for (auto col{1ll}; col < left_margin; ++col)
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                            for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
                                REQUIRE(mass_flux2(row, col) == 0.0);
                        }
                    }
#pragma endregion

#pragma region VERTICAL-RATES
                    RealType well_loss_cum_sum{0.0};
                    for (auto row{0ll}; row < grid_z.dual_size(); ++row)
                    {
                        {
                            const auto col{0ll};
                            REQUIRE_THAT(mass_Q - well_loss_cum_sum, WithinRel(well_flow(row), tol));
                            if (row < grid_z.mesh_size())
                                well_loss_cum_sum += mass_wfp(row);
                        }
                        { REQUIRE(mass_flux1(row, 1ll) == 0.0); }
                        {
                            const auto col{2ll};
                            REQUIRE(mass_flux1(row, col) == cement_flow(row));
                        }
                        for (auto col{3ll}; col < grid_r.mesh_size(); ++col)
                            REQUIRE(mass_flux1(row, col) == 0.0);
                    }
#pragma endregion
#pragma region PHYSICAL-CONSISTENCY
                    {
                        const auto p_ref{well->p_bot()};
                        const auto p_wf_log{well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals};
                        const auto last_col{collector_pressure.cols() - 1ll};
                        for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                        {
                            if (ctx.core_logs.is_permeable(row) != 1.0) continue;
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

                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
#pragma region EXTERNAL-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                REQUIRE_THAT(collector_pressure(row, col),
                                             WithinRel(ctx.core_logs.ext_pressure(row), exact_tol));
                            }
#pragma endregion
                        }
                    }
#pragma region THP-CLOSURE-RHS
                    {
                        const auto field_size{grid2D_rocks->mesh_size()};
                        const auto p_ref     = well->p_bot();
                        const auto P_top     = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(0ll);
                        const auto p_surface = history->pressure();
                        INFO("THP-CLOSURE-RHS eq0");
                        REQUIRE_THAT(rhs(field_size), WithinAbs(p_surface - P_top, 1e-3 * p_surface));

                        // Eq 1: rho_s*Q_s = sum(PI*K*(p_wf-p_z)) at convergence.
                        // Verify with the final (post-advance) pressures.
                        RealType sum_flux_final{0.0};
                        for (auto row2{0ll}; row2 < grid_rocks_z.mesh_size(); ++row2)
                        {
                            if (is_permeable(row2) != 1.0) continue;
                            const auto p_z2  = collector_pressure(row2, 0ll);
                            const auto T_v2  = PointTD::T{collector_temperature(row2, 0ll)};
                            const auto K2    = gas.K(T_v2, PointTD::P{p_z2});
                            const auto p_wf2 = well->well_pressure_factory.create(p_ref, Q_mass_solved).log_vals(row2);
                            sum_flux_final += well->PI(row2) * K2 * (p_wf2 - p_z2);
                        }
                        const auto rho_s   = well->well_pressure_factory.rho_s;
                        const auto F1_final = rho_s * Q_s_solved - sum_flux_final;
                        const auto scale1   = std::abs(sum_flux_final) + 1e-10;
                        INFO("THP-CLOSURE-RHS eq1: F1_final=" << F1_final
                             << " sum_flux=" << sum_flux_final
                             << " rho_s*Q_s=" << rho_s * Q_s_solved);
                        REQUIRE_THAT(F1_final, WithinAbs(0.0, 1e-2 * scale1));
                    }
#pragma endregion
                }
#pragma endregion
                std::cout << "[TIMING] TEST-RHS: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_rhs).count() << " ms\n";

                const GridNodeValues2D T_prev_col{temperature_field.previous_temperature()};
                temperature_field.set_temperature_field(step, record);

#pragma region VERIFY-FIELD-GAS-COMPRESSIBILITY
                {
                    const auto col_T{grid2D_rocks->map(overall_temperature)};
                    const auto col_P{grid2D_rocks->map(overall_pressure)};
                    const auto medium_c{ctx.collector_data_factory.medium_compressibility_field()};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;
                        for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                        {
                            const RealType fluid_compress{
                                gas.density.D_DP(PointTD::T{col_T(row, col)}, PointTD::P{col_P(row, col)})};
                            INFO("COMPRESSIBILITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(medium_c(row, col), WithinRel(fluid_compress, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-HEAT-FLUX-AXES2
                {
                    const auto heat_flux2{
                        (rates_factory.get_heat_flow_in_axes2_neg() +
                         rates_factory.get_heat_flow_in_axes2_pos()).eval()};
                    const auto mass_flux2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};
                    const ptrdiff_t nr_fg{grid_r.mesh_size()};
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0) continue;
                        for (auto face_col{left_margin}; face_col < nr_fg; ++face_col)
                        {
                            if (mass_flux2(row, face_col) == 0.0) continue;
                            const RealType T_face{
                                (face_col == 0ll) ? overall_temperature(row, 0ll) :
                                (face_col >= nr_fg) ? overall_temperature(row, nr_fg - 1ll) :
                                (overall_temperature(row, face_col - 1ll) + overall_temperature(row, face_col)) / 2.0};
                            const RealType P_face{
                                (face_col == 0ll) ? overall_pressure(row, 0ll) :
                                (face_col >= nr_fg) ? overall_pressure(row, nr_fg - 1ll) :
                                (overall_pressure(row, face_col - 1ll) + overall_pressure(row, face_col)) / 2.0};
                            const RealType C{gas.specific_heat_capacity(PointTD::T{T_face}, PointTD::P{P_face})};
                            INFO("HEAT-FLUX-AXES2 row: " << row << ", face_col: " << face_col);
                            REQUIRE_THAT(heat_flux2(row, face_col),
                                         WithinRel(mass_flux2(row, face_col) * C, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-TEMPERATURE-RHS
                {
                    const auto &T_solver{temperature_field.get_solver()};
                    const auto &rhs_T{T_solver->rhs};
                    const GridNodeValues2D capacity{
                        ctx.collector_heat_data_factory.heatcapacity_field(
                            T_prev_col, overall_pressure)};
                    const auto &heat_flux1{rates_factory.get_heat_flow_in_axes1()};
                    const GridNodeValues2D jt_spatial{rates_factory.get_spatial_JT_contribution()};
                    const GridNodeValues2D jt_temporal{rates_factory.get_temporal_JT_contribution()};
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};

                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const auto l{ctx.grid2D->to_linear(row, col)};
                            INFO("TEMP-RHS row: " << row << ", col: " << col);
                            const auto base{capacity(row, col) / step * T_prev_col(row, col) + jt_spatial(row, col) + jt_temporal(row, col) / step};
#pragma region FG-EAST-BOUNDARY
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
#pragma region FG-SOUTH-BOUNDARY
                            if (row == 0ll)
                            {
                                const auto flux_in{std::max(0.0, heat_flux1(0ll, col))};
                                REQUIRE_THAT(rhs_T(l), WithinRel(base + flux_in * history->temperature(), exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-NORTH-BOUNDARY
                            if (row == nz - 1ll)
                            {
                                const auto T_bottom{ctx.geotherma->log_vals.tail(1ll)(0ll)};
                                const auto flux_in{std::min(0.0, heat_flux1(ctx.grid2D->first_coord().dual_size() - 1ll, col))};
                                REQUIRE_THAT(rhs_T(l), WithinRel(base + flux_in * T_bottom, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-INTERIOR-CELLS
                            REQUIRE_THAT(rhs_T(l), WithinRel(base, exact_tol));
#pragma endregion
                        }
                    }
                }
#pragma endregion

                std::cout << "[TIMING] iteration total: "
                          << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0_iter).count() << " ms\n";
            }
        }
    }
#pragma endregion
}
