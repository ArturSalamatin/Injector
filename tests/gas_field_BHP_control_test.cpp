/**
 * @file gas_field_BHP_control_test.cpp
 * @brief Тесты гидродинамического и теплового полей газовой скважины при
 *        управлении по забойному давлению (BHP): матрица и правая часть
 *        системы давления, поля давления и расходов (горизонтальных и
 *        вертикальных) в каждом контрольном объёме, тепловые потоки.
 */
#include <fstream>
#include <numbers>
#include <cmath>

#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Model/Well/GasWell/WellBottomHolePressureControl.hpp>
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>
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

using namespace Catch;
using namespace Catch::Matchers;
using json = nlohmann::json;

using namespace std;
using namespace GPN;
using namespace GPN::Grids;
using namespace GPN::Completion;
using namespace GPN::GasHydrodynamic;
using namespace GPN::Logs;
using namespace GPN::GasWells::BHPControl;
using namespace GPN::EqSolver;

const RealType exact_tol{1e-12};
const RealType heat_flux_tol{1e-12}; // relaxed: Eigen vectorized vs scalar loop rounding
const RealType tol{1e-10};
const RealType pi{std::numbers::pi};

/** @brief Верификация полей давления, расходов и тепловых потоков газовой скважины
 *         при управлении по забойному давлению (BHP) для FieldGas и PointGas. */
TEST_CASE("GasFlow_test")
{
#pragma region FIELD-GAS
    {
        ifstream f_fg("gasflow_test_data.json");
        REQUIRE(f_fg.is_open());
        json data_fg = json::parse(f_fg);
        data_fg["history"]["control_type"] = "BHP";

        const PhaseFieldProperties::FieldGas field_gas{make_field_gas(data_fg)};
        auto ctx_fg{make_gas_test_context(field_gas, data_fg)};
#pragma region DEFINITIONS
        const auto &grid2D{ctx_fg.grid2D};
        const auto &grid2D_rocks{ctx_fg.grid2D_rocks};
        const auto &grid_z{ctx_fg.grid2D->first_coord()};
        const auto &grid_r{ctx_fg.grid2D->second_coord()};
        const auto &cell_thickness{ctx_fg.grid2D->first_coord().volumes()};
        const auto &grid_rocks_z{ctx_fg.grid2D_rocks->first_coord()};
        const auto &grid_rocks_r{ctx_fg.grid2D_rocks->second_coord()};
        constexpr auto left_margin{3ll};
        const auto &is_permeable{ctx_fg.core_logs.is_permeable};
        const auto &porosity{ctx_fg.core_logs.porosity};
        const auto &permeability{ctx_fg.core_logs.permeability};
        const auto &solid_vol_heatcapacity{ctx_fg.core_heat_logs.solid_vol_heatcapacity};

        /*completion*/
        const auto &extr_completion{ctx_fg.extr_completion};
        const auto &Flow{extr_completion[MaterialType::Flow]};
        const auto &Tube{extr_completion[MaterialType::Tube]};
        const auto &Annulus{extr_completion[MaterialType::Annulus]};
        const auto &Column{extr_completion[MaterialType::Column]};
        const auto &Sandface{extr_completion[MaterialType::Cement]};
#pragma endregion

        auto [well, ptr_pressure_field, ptr_rates_factory, history] =
            make_gas_well_pressure_and_rates<
                GasWells::BHPControl::WellBHPControl,
                GasHydrodynamic::CompressibleGasField>(ctx_fg, data_fg);

        using CompressibleGasFieldFG_t = std::decay_t<decltype(*ptr_pressure_field)>;
        using GasRatesFactoryFG_t = std::decay_t<decltype(*ptr_rates_factory)>;
        auto &pressure_field{*ptr_pressure_field};
        auto &rates_factory{*ptr_rates_factory};

        const auto start_time{read_start_time(data_fg)};
        const GPN::Heat::HeatBC bc{
            ctx_fg.grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasFieldFG_t,
                GasRatesFactoryFG_t>>(
                history, ptr_rates_factory, *ctx_fg.geotherma, ctx_fg.grid2D),
            ptr_rates_factory};
        auto ptr_temperature_field{
            make_temperature_field_manager(
                start_time, ctx_fg.collector_heat_data_factory,
                ptr_rates_factory, bc, history, ctx_fg.grid2D,
                ctx_fg.overall_temperature(), ctx_fg.overall_pressure())};
        auto &temperature_field{*ptr_temperature_field};

        const auto &time_intervals{history->time_steps};
        const auto numerical_step{read_minor_step(data_fg)};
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
                const auto &overall_temperature{ctx_fg.overall_temperature()};
                const auto &overall_pressure{ctx_fg.overall_pressure()};
                const auto collector_temperature{ctx_fg.grid2D_rocks->map(overall_temperature)};
                const auto collector_pressure{ctx_fg.grid2D_rocks->map(overall_pressure)};
                const auto &gas{ctx_fg.gas};

#pragma region VERIFY-FIELD-GAS-PRESSURE-MATRIX
                {
                    const auto &A{pressure_field.get_solver()->get_problem_matrix()};
                    const auto nz{grid_rocks_z.mesh_size()};
                    for (auto row{0ll}; row < nz; ++row)
                    {
                        const auto h{cell_thickness(row)};
                        const auto k{permeability(row)};
                        bool flag{(is_permeable(row) == 1.0) || (is_permeable(row) == 0.0)};
                        REQUIRE(flag);
#pragma region FG-VERIFY-PERMEABLE-LAYERS
                        if (is_permeable(row) == 1.0)
                        {
#pragma region FG-SANDFACE-BOUNDARY
                            {
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto T_val{PointTD::T{collector_temperature(row, col)}};
                                const auto P_val{PointTD::P{collector_pressure(row, col)}};
                                const auto K_val{gas.K(T_val, P_val)};
                                auto dK_dP{gas.K.D_DP(T_val, P_val)};
                                if(std::abs(dK_dP) < 1e-11)
                                    dK_dP = 0.0;
                                const auto T_face{PointTD::T{
                                    (collector_temperature(row, col) +
                                     collector_temperature(row, col + 1ll)) /
                                    2.0}};
                                const auto P_face{PointTD::P{
                                    (collector_pressure(row, col) +
                                     collector_pressure(row, col + 1ll)) /
                                    2.0}};
                                const auto K_face{gas.K(T_face, P_face)};
                                auto DKDP_face{gas.K.D_DP(T_face, P_face)};
                                if(std::abs(DKDP_face) < 1e-11)
                                    DKDP_face = 0.0;
                                const auto temp_face{(collector_pressure(row, col + 1ll) - collector_pressure(row, col)) * DKDP_face / 2.0};
                                const auto medium_c{ctx_fg.collector_data_factory.medium_compressibility_field()};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                const auto dp{p_wf - collector_pressure(row, col)};
                                const auto laplace{
                                    2.0 * pi * k * h * K_face *
                                    (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l};
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_c(row, col) / step +
                                        laplace - temp_face +
                                        well->PI(row) * (K_val - dp * dK_dP)};
                                    INFO("FG PRESSURE-MATRIX SANDFACE diag row: " << row);
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, tol));
                                }
                                for (auto idx{l + 1ll}; idx < l + nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l + nz};
                                    const auto val{
                                        -2.0 * pi * k * h * K_face *
                                            (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col))) +
                                        (collector_pressure(row, col) - collector_pressure(row, col + 1ll)) * DKDP_face / 2.0};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, tol));
                                }
                                for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto T_val{PointTD::T{collector_temperature(row, col)}};
                                const auto P_val{PointTD::P{collector_pressure(row, col)}};
                                const auto K_val{gas.K(T_val, P_val)};
                                const auto medium_c{ctx_fg.collector_data_factory.medium_compressibility_field()};
                                for (auto idx{0ll}; idx < l - nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l - nz};
                                    const auto T_left{PointTD::T{(collector_temperature(row, col - 1ll) + collector_temperature(row, col)) / 2.0}};
                                    const auto P_left{PointTD::P{(collector_pressure(row, col - 1ll) + collector_pressure(row, col)) / 2.0}};
                                    const auto K_left{gas.K(T_left, P_left)};
                                    const auto val{
                                        -2.0 * pi * k * h * K_left *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, tol));
                                }
                                for (auto idx{l - nz + 1ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto T_left{PointTD::T{(collector_temperature(row, col - 1ll) + collector_temperature(row, col)) / 2.0}};
                                    const auto P_left{PointTD::P{(collector_pressure(row, col - 1ll) + collector_pressure(row, col)) / 2.0}};
                                    const auto K_left{gas.K(T_left, P_left)};
                                    const auto T_right{PointTD::T{(collector_temperature(row, col) + collector_temperature(row, col + 1ll)) / 2.0}};
                                    const auto P_right{PointTD::P{(collector_pressure(row, col) + collector_pressure(row, col + 1ll)) / 2.0}};
                                    const auto K_right{gas.K(T_right, P_right)};
                                    const auto val{
                                        grid2D_rocks->volume(row, col) * medium_c(row, col) / step +
                                        2.0 * pi * k * h * K_right *
                                            (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col))) +
                                        2.0 * pi * k * h * K_left *
                                            (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};
                                    INFO("FG PRESSURE-MATRIX INTERIOR diag row: " << row << ", col: " << col);
                                    REQUIRE_THAT(A.coeff(l, l), WithinRel(val, tol));
                                }
                                for (auto idx{l + 1ll}; idx < l + nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l + nz};
                                    const auto T_right{PointTD::T{(collector_temperature(row, col) + collector_temperature(row, col + 1ll)) / 2.0}};
                                    const auto P_right{PointTD::P{(collector_pressure(row, col) + collector_pressure(row, col + 1ll)) / 2.0}};
                                    const auto K_right{gas.K(T_right, P_right)};
                                    const auto val{
                                        -2.0 * pi * k * h * K_right *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                    REQUIRE_THAT(A.coeff(l, idx), WithinRel(val, tol));
                                }
                                for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma region FG-EXTERNAL-DOMAIN-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE(A.coeff(l, l) == 1.0);
                                for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
                        }
#pragma endregion
#pragma region FG-VERIFY-NON_PERMEABLE-LAYERS
                        else
                        {
                            for (auto col{0ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE_THAT(A.coeff(l, l), WithinRel(1.0, exact_tol));
                                for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma region FG-EXTERNAL-DOMAIN-BOUNDARY-NP
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE(A.coeff(l, l) == 1.0);
                                for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
                        }
#pragma endregion
                    }
                }
#pragma endregion
#pragma region VERIFY-FIELD-GAS-PRESSURE-RHS
                {
                    const auto &rhs{pressure_field.get_solver()->get_problem_rhs()};
                    const auto &P{pressure_field.current_pressure()};
                    const auto mass_rfp{well->RFP()};
                    const auto &kh{rates_factory.kh_factor};

                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
#pragma region FG-RHS-SANDFACE-BOUNDARY
                            {
                                const auto col{0ll};
                                const auto T_val{PointTD::T{collector_temperature(row, col)}};
                                const auto P_val{PointTD::P{collector_pressure(row, col)}};
                                const auto K_val{gas.K(T_val, P_val)};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                const auto bhp_flux{well->PI(row) * K_val * (p_wf - collector_pressure(row, col))};
                                const auto temp_right{(overall_temperature(row, left_margin) + overall_temperature(row, left_margin + 1ll)) / 2};
                                const auto pres_right{(overall_pressure(row, left_margin) + overall_pressure(row, left_margin + 1ll)) / 2};
                                const auto K_right{gas.K(PointTD::T{temp_right}, PointTD::P{pres_right})};
                                const auto R{
                                    -bhp_flux +
                                    kh(row, 0ll) * K_right * (collector_pressure(row, 0ll) - collector_pressure(row, 1ll))};
                                INFO("FG RHS SANDFACE row: " << row);
                                REQUIRE_THAT(R, WithinAbs(0.0, tol));
                            }
#pragma endregion
#pragma region FG-RHS-INTERNAL-CELLS
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto full_col{col + left_margin};
                                const auto temp_left{(overall_temperature(row, full_col - 1ll) + overall_temperature(row, full_col)) / 2};
                                const auto pres_left{(overall_pressure(row, full_col - 1ll) + overall_pressure(row, full_col)) / 2};
                                const auto K_left{gas.K(PointTD::T{temp_left}, PointTD::P{pres_left})};
                                const auto temp_right{(overall_temperature(row, full_col) + overall_temperature(row, full_col + 1ll)) / 2};
                                const auto pres_right{(overall_pressure(row, full_col) + overall_pressure(row, full_col + 1ll)) / 2};
                                const auto K_right{gas.K(PointTD::T{temp_right}, PointTD::P{pres_right})};
                                const auto R{
                                    kh(row, col - 1ll) * K_left * (collector_pressure(row, col) - collector_pressure(row, col - 1ll)) -
                                    kh(row, col) * K_right * (collector_pressure(row, col + 1ll) - collector_pressure(row, col))};
                                INFO("FG RHS INTERNAL row: " << row << ", col: " << col);
                                REQUIRE_THAT(R, WithinAbs(0.0, tol));
                            }
#pragma endregion
#pragma region FG-RHS-EXTERNAL-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                INFO("FG RHS EXT row: " << row);
                                REQUIRE_THAT(collector_pressure(row, col),
                                             WithinRel(ctx_fg.core_logs.ext_pressure(row), exact_tol));
                            }
#pragma endregion
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                            {
                                INFO("FG RHS IMPERM row: " << row << ", col: " << col);
                                REQUIRE(collector_pressure(row, col) == ctx_fg.core_logs.ext_pressure(row));
                            }
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-PRESSURE
                {
                    const auto r_sandface{grid_r.dual_nodes(3ll)};
                    const auto mass_rfp{well->RFP()};
                    const auto &P{pressure_field.current_pressure()};
                    for (auto col{0ll}; col < P.cols(); ++col)
                        for (auto row{0ll}; row < P.rows(); ++row)
                            REQUIRE(P(row, col) == overall_pressure(row, col));

                    REQUIRE(mass_rfp.rows() == grid_z.mesh_size());
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto mass_rate{mass_rfp(row)};
                        const auto p_ex{ctx_fg.core_logs.ext_pressure(row)};
                        const auto h{cell_thickness(row)};
                        const auto k{permeability(row)};
                        for (auto col{0ll}; col < 2ll; ++col)
                            REQUIRE(P(row, col) == P(row, 2ll));
                        if (is_permeable(row) == 1.0)
                        {
                            {
                                auto col{2ll};
                                REQUIRE(r_sandface == ctx_fg.extr_completion.sandface_radius(row));
                                const RealType temp{(overall_temperature(row, col) + overall_temperature(row, col + 1ll)) / 2};
                                const RealType pres{collector_pressure(row, 0ll)};
                                const RealType K{gas.K(PointTD::T{temp}, PointTD::P{pres})};
                                INFO("FG PRESSURE cement col: " << col);
                                REQUIRE_THAT(P(row, col),
                                             WithinRel(
                                                 P(row, col + 1ll) + mass_rate /
                                                                         (2.0 * pi * k * h * K) *
                                                                         std::log(grid_r.mesh_nodes(3ll) / r_sandface),
                                                 tol));
                            }
                            for (auto col{3ll}; col < grid_r.mesh_size() - 1ll; ++col)
                            {
                                const auto r_ext{grid_r.mesh_back()};
                                const auto r{grid_r.mesh_nodes(col)};
                                const RealType temp{(overall_temperature(row, col) + overall_temperature(row, col + 1ll)) / 2};
                                const RealType pres{collector_pressure(row, 0ll)};
                                const RealType K{gas.K(PointTD::T{temp}, PointTD::P{pres})};
                                INFO("FG PRESSURE layer row: " << row << ", col: " << col);
                                const auto expected{ctx_fg.core_logs.ext_pressure(row) - mass_rate /
                                                                                             (2.0 * pi * k * h * K) *
                                                                                             std::log(r / r_ext)};
                                if (std::abs(P(row, col)) < 1e-10)
                                    REQUIRE_THAT(P(row, col), WithinAbs(expected, tol));
                                else
                                    REQUIRE_THAT(P(row, col), WithinRel(expected, tol));
                            }
                            {
                                auto col{grid_r.mesh_size() - 1ll};
                                REQUIRE(P(row, col) == ctx_fg.core_logs.ext_pressure(row));
                            }
                            {
                                const auto T_val{PointTD::T{collector_temperature(row, 0ll)}};
                                const auto P_val{PointTD::P{collector_pressure(row, 0ll)}};
                                const auto K_val{gas.K(T_val, P_val)};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                const auto expected_rfp{well->PI(row) * K_val * (p_wf - collector_pressure(row, 0ll))};
                                INFO("FG PRESSURE BHP flux row: " << row);
                                REQUIRE_THAT(mass_rate, WithinRel(expected_rfp, tol));
                            }
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
                                REQUIRE(P(row, col) == ctx_fg.core_logs.ext_pressure(row));
                        }
                    }
                }
#pragma endregion
#pragma region VERIFY-FIELD-GAS-RATES
                {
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
                         rates_factory.get_heat_flow_in_axes2_pos())
                            .eval()};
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

#pragma region FG-HORIZONTAL-RATES
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto k{permeability(row)};
                        const auto h{cell_thickness(row)};
                        if (ctx_fg.core_logs.is_permeable(row) == 1.0)
                        {
                            for (auto col{0ll}; col < kh.cols(); ++col)
                                REQUIRE_THAT(kh(row, col),
                                             WithinRel(2 * pi * h * k / std::log(r(col + 4ll) / r(col + 3ll)), tol));
                            {
                                const auto col{0ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto C{gas.specific_heat_capacity(PointTD::T{temp}, PointTD::P{pres})};
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                                REQUIRE_THAT(heat_flux2(row, col), WithinRel(C * mass_wfp(row), tol));
                            }
                            {
                                const auto col{left_margin};
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(PointTD::T{temp}, PointTD::P{pres})};
                                const auto mass_rate{mass_rfp(row)};
                                const auto K_sf{gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{collector_pressure(row, 0ll)})};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                const auto ref_mass_rate{well->PI(row) * K_sf * (p_wf - collector_pressure(row, 0ll))};
                                REQUIRE_THAT(ref_mass_rate, WithinRel(mass_rate, tol));
                                REQUIRE_THAT(mass_flux2(row, col), WithinRel(mass_rate, tol));
                                const auto C{gas.specific_heat_capacity(PointTD::T{temp}, PointTD::P{pres})};
                                REQUIRE_THAT(heat_flux2(row, col), WithinRel(C * mass_rate, tol));
                            }
                            for (auto col{left_margin + 1ll}; col < grid_r.dual_size() - 1ll; ++col)
                            {
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(PointTD::T{temp}, PointTD::P{pres})};
                                const auto r_face{grid_r.mesh_nodes(col - 1ll)};
                                const auto r_next{grid_r.mesh_nodes(col)};
                                const auto C{gas.specific_heat_capacity(PointTD::T{temp}, PointTD::P{pres})};
                                const auto mass_ref_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_next / r_face)};
                                if (std::abs(mass_ref_rate) < tol)
                                {
                                    REQUIRE_THAT(mass_flux2(row, col), WithinAbs(mass_ref_rate, tol));
                                    REQUIRE_THAT(mass_flux2(row, col), WithinAbs(mass_rfp(row), tol));
                                    REQUIRE_THAT(heat_flux2(row, col) / C, WithinAbs(mass_ref_rate, tol));
                                }
                                else
                                {
                                    REQUIRE_THAT(mass_flux2(row, col), WithinRel(mass_ref_rate, tol));
                                    REQUIRE_THAT(mass_flux2(row, col), WithinRel(mass_rfp(row), tol));
                                    REQUIRE_THAT(heat_flux2(row, col) / C, WithinRel(mass_ref_rate, tol));
                                }
                            }
                            {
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
                                const auto C{gas.specific_heat_capacity(PointTD::T{temp}, PointTD::P{pres})};
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                                REQUIRE_THAT(heat_flux2(row, col), WithinRel(C * mass_wfp(row), tol));
                            }
                            for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
                            {
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                        }
                    }
#pragma endregion
#pragma region FG-VERTICAL-RATES
                    for (auto row{0ll}; row < grid_z.dual_size(); ++row)
                    {
                        {
                            const auto col{0ll};
                            REQUIRE_THAT(mass_Q - well_loss_cum_sum, WithinRel(well_flow(row), tol));
                            RealType temp, pres;
                            if (row == 0ll)
                            {
                                temp = overall_temperature(row, col);
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                temp = overall_temperature(row - 1ll, col);
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                temp = (overall_temperature(row - 1ll, col) + overall_temperature(row, col)) / 2;
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto C{gas.specific_heat_capacity(PointTD::T{temp}, PointTD::P{pres})};
                            REQUIRE_THAT((mass_Q - well_loss_cum_sum), WithinRel(heat_flux1(row, col) / C, tol));
                            if (row < grid_z.mesh_size())
                                well_loss_cum_sum += mass_wfp(row);
                        }
                        {
                            const auto col{1ll};
                            REQUIRE(heat_flux1(row, col) == 0.0);
                            REQUIRE(mass_flux1(row, col) == 0.0);
                        }
                        {
                            const auto col{2ll};
                            RealType temp, pres;
                            if (row == 0ll)
                            {
                                temp = overall_temperature(row, col);
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                temp = overall_temperature(row - 1ll, col);
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                temp = (overall_temperature(row - 1ll, col) + overall_temperature(row, col)) / 2;
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto C{gas.specific_heat_capacity(PointTD::T{temp}, PointTD::P{pres})};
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
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-COMPRESSIBILITY
                {
                    const auto col_T{grid2D_rocks->map(overall_temperature)};
                    const auto col_P{grid2D_rocks->map(overall_pressure)};
                    // After Newton solve P is updated to P^{n+1}.
                    const RealType slope_rho{3.0e-7};
                    const auto medium_c{ctx_fg.collector_data_factory.medium_compressibility_field()};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0)
                            continue;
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
#pragma region VERIFY-FIELD-GAS-K
                {
                    // Verify K = density / viscosity at collector nodes
                    const auto col_T{grid2D_rocks->map(overall_temperature)};
                    const auto col_P{grid2D_rocks->map(overall_pressure)};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) == 0.0)
                            continue;
                        for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                        {
                            const RealType P_val{col_P(row, col)};
                            const RealType T_val{col_T(row, col)};
                            const RealType K_expected{
                                gas.density(PointTD::T{T_val}, PointTD::P{P_val}) /
                                gas.viscosity(PointTD::T{T_val}, PointTD::P{P_val})};
                            const RealType K_actual{
                                gas.K(PointTD::T{T_val}, PointTD::P{P_val})};
                            INFO("K row: " << row << ", col: " << col);
                            REQUIRE_THAT(K_actual, WithinRel(K_expected, exact_tol));
                        }
                    }
                }
#pragma endregion
                const GridNodeValues2D T_prev_col{temperature_field.previous_temperature()};
                temperature_field.set_temperature_field(step, record);

#pragma region VERIFY-FIELD-GAS-HEATCAPACITY
                {
                    // heatcapacity_field uses T^n (overall_temperature) and P^{n+1} (overall_pressure).
                    const auto hc{ctx_fg.collector_heat_data_factory.heatcapacity_field(
                        overall_temperature, overall_pressure)};
                    const auto &volumes{grid2D->volumes()};
                    const Eigen::ArrayX<RealType> flow_face_ratio{extr_completion.flow().area() /
                                                                  grid2D->face_area_axes1(0ll)};
                    const Eigen::ArrayX<RealType> casing_face_ratio{extr_completion.casing_area() /
                                                                    grid2D->face_area_axes1(1ll)};
                    const Eigen::ArrayX<RealType> cement_face_ratio{extr_completion.cement_area() /
                                                                    grid2D->face_area_axes1(2ll)};

                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto h{cell_thickness(row)};
                        {
                            const auto col{0ll};
                            const RealType T_val{overall_temperature(row, col)};
                            const RealType P_val{overall_pressure(row, col)};
                            const RealType expected{
                                gas.volumetric_heat_capacity(PointTD::T{T_val}, PointTD::P{P_val}) *
                                volumes(row, col) * flow_face_ratio(row)};
                            INFO("HEATCAPACITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(hc(row, col), WithinRel(expected, exact_tol));
                        }
                        {
                            const auto col{1ll};
                            const RealType T_val{overall_temperature(row, col)};
                            const RealType P_val{overall_pressure(row, col)};
                            const RealType expected{
                                h *
                                (Tube.linear_heat_capacity(row) +
                                 Annulus.linear_heat_capacity(row) +
                                 Column.linear_heat_capacity(row))};
                            INFO("HEATCAPACITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(hc(row, col), WithinRel(expected, exact_tol));
                        }
                        {
                            const auto col{2ll};
                            const RealType T_val{overall_temperature(row, col)};
                            const RealType P_val{overall_pressure(row, col)};
                            const RealType expected{
                                h * Sandface.linear_heat_capacity(row)};
                            INFO("HEATCAPACITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(hc(row, col), WithinRel(expected, exact_tol));
                        }
                        for (auto col{left_margin}; col < grid_r.mesh_size(); ++col)
                        {
                            const RealType T_val{overall_temperature(row, col)};
                            const RealType P_val{overall_pressure(row, col)};
                            const RealType expected{
                                (porosity(row) * gas.volumetric_heat_capacity(PointTD::T{T_val}, PointTD::P{P_val}) +
                                 (1.0 - porosity(row)) * solid_vol_heatcapacity(row)) *
                                volumes(row, col)};
                            INFO("HEATCAPACITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(hc(row, col), WithinRel(expected, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-HEAT-FLUX-AXES2
                {
                    const ptrdiff_t nz{grid_z.mesh_size()};
                    const ptrdiff_t nr{grid_r.mesh_size()};
                    // For horizontal (axes2) faces, heat_flux = mass_flux * cp(T_face, P_face)
                    // where T_face and P_face are averages of neighbouring cells (internal faces)
                    // or boundary values (boundary faces).
                    const auto &heat_flux2{
                        rates_factory.get_heat_flow_in_axes2()};
                    const auto &mass_flux2{
                        rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

                    REQUIRE(heat_flux2.rows() == mass_flux2.rows());
                    REQUIRE(heat_flux2.cols() == mass_flux2.cols());
                    REQUIRE(heat_flux2.rows() == nz);
                    REQUIRE(heat_flux2.cols() == nr + 1ll);

                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto face_col{0ll}; face_col < nr + 1ll; ++face_col)
                        {
                            RealType P_face, T_face;
                            if (face_col == 0ll)
                            {
                                T_face = overall_temperature(row, 0ll);
                                P_face = overall_pressure(row, 0ll);
                            }
                            else if (face_col == nr)
                            {
                                T_face = overall_temperature(row, nr - 1ll);
                                P_face = overall_pressure(row, nr - 1ll);
                            }
                            else
                            {
                                T_face = (overall_temperature(row, face_col - 1ll) +
                                          overall_temperature(row, face_col)) /
                                         2.0;
                                P_face = (overall_pressure(row, face_col - 1ll) +
                                          overall_pressure(row, face_col)) /
                                         2.0;
                            }
                            const RealType cp_face{gas.specific_heat_capacity(PointTD::T{T_face}, PointTD::P{P_face})};
                            const RealType expected{mass_flux2(row, face_col)};
                            INFO("HEAT-FLUX-AXES2 row: " << row << ", face_col: " << face_col << ", cp: " << cp_face);
                            REQUIRE_THAT(heat_flux2(row, face_col) / cp_face, WithinRel(expected, heat_flux_tol));
                        }
                    }
                }
#pragma endregion
#pragma region VERIFY-FIELD-GAS-HEAT-FLUX-AXES1
                {
                    const ptrdiff_t nz{grid_z.mesh_size()};
                    const ptrdiff_t nr{grid_r.mesh_size()};
                    // For vertical (axes1) faces, heat_flux = mass_flux * cp(T_face, P_face)
                    // where T_face and P_face are averages of neighbouring cells (internal faces)
                    // or boundary values (boundary faces).
                    const auto &heat_flux1{
                        rates_factory.get_heat_flow_in_axes1()};
                    const auto &mass_flux1{
                        rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};

                    REQUIRE(heat_flux1.rows() == mass_flux1.rows());
                    REQUIRE(heat_flux1.cols() == mass_flux1.cols());
                    REQUIRE(heat_flux1.rows() == nz + 1ll);
                    REQUIRE(heat_flux1.cols() == nr);

                    for (auto face_row{0ll}; face_row < nz + 1ll; ++face_row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            RealType P_face, T_face;
                            if (face_row == 0ll)
                            {
                                T_face = overall_temperature(face_row, col);
                                P_face = overall_pressure(face_row, col);
                            }
                            else if (face_row == nz)
                            {
                                T_face = overall_temperature(nz - 1ll, col);
                                P_face = overall_pressure(nz - 1ll, col);
                            }
                            else
                            {
                                T_face = (overall_temperature(face_row - 1ll, col) +
                                          overall_temperature(face_row, col)) /
                                         2.0;
                                P_face = (overall_pressure(face_row - 1ll, col) +
                                          overall_pressure(face_row, col)) /
                                         2.0;
                            }
                            const RealType cp_face{gas.specific_heat_capacity(PointTD::T{T_face}, PointTD::P{P_face})};
                            const RealType expected{mass_flux1(face_row, col)};
                            INFO("HEAT-FLUX-AXES1 face_row: " << face_row << ", col: " << col << ", cp: " << cp_face);
                            REQUIRE_THAT(heat_flux1(face_row, col) / cp_face, WithinRel(expected, heat_flux_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-TEMPERATURE-INTERMEDIATE-COEFFICIENTS
                {
                    REQUIRE(true); // sentinel
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};

#pragma region FG-POROSITY
                    {
                        const auto &por{ctx_fg.collector_heat_data_factory.porosity_field().values()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("FG POROSITY row: " << row << ", col: " << col);
                                if (col == 0ll)
                                    REQUIRE_THAT(por(row, col), WithinRel(1.0, exact_tol));
                                else if (col == 1ll || col == 2ll)
                                    REQUIRE(por(row, col) == 0.0);
                                else
                                    REQUIRE_THAT(por(row, col), WithinRel(ctx_fg.core_logs.porosity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-SOLID-VOL-HEATCAPACITY
                    {
                        const auto &solid_C{ctx_fg.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto casing_C{ctx_fg.extr_completion.casing_volumetric_heat_capacity()};
                        const auto casing_area{ctx_fg.extr_completion.casing_area()};
                        const auto cement_C{ctx_fg.extr_completion.cement_volumetric_heat_capacity()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("FG SOLID-C row: " << row << ", col: " << col);
                                if (col == 1ll)
                                    REQUIRE_THAT(solid_C(row, col), WithinRel(casing_C(row) * casing_area(row) / face_area_1, exact_tol));
                                else if (col == 2ll)
                                    REQUIRE_THAT(solid_C(row, col), WithinRel(cement_C(row), exact_tol));
                                else
                                    REQUIRE_THAT(solid_C(row, col), WithinRel(ctx_fg.core_heat_logs.solid_vol_heatcapacity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-CAPACITY
                    {
                        // For FieldGas, heatcapacity_field requires (T, P) arguments
                        const auto capacity{ctx_fg.collector_heat_data_factory.heatcapacity_field(
                            overall_temperature, overall_pressure)};
                        const auto por{ctx_fg.collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{ctx_fg.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto &volumes{grid2D->volumes()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx_fg.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const RealType T_val{overall_temperature(row, col)};
                                const RealType P_val{overall_pressure(row, col)};
                                const auto fluid_C_base{gas.volumetric_heat_capacity(PointTD::T{T_val}, PointTD::P{P_val})};
                                const auto fluid_C{col == 0ll ? fluid_C_base * flow_area_correction(row) : fluid_C_base};
                                const auto m{por(row, col)};
                                const auto expected{(m * fluid_C + (1.0 - m) * solid_C(row, col)) * volumes(row, col)};
                                INFO("FG CAPACITY row: " << row << ", col: " << col);
                                REQUIRE_THAT(capacity(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-MEDIUM-VOL-HEATCAPACITY
                    {
                        // Verify: capacity / volume == porosity * fluid_C + (1-porosity) * solid_C
                        const auto capacity{ctx_fg.collector_heat_data_factory.heatcapacity_field(
                            overall_temperature, overall_pressure)};
                        const auto por{ctx_fg.collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{ctx_fg.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto &volumes{grid2D->volumes()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx_fg.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const RealType T_val{overall_temperature(row, col)};
                                const RealType P_val{overall_pressure(row, col)};
                                const auto fluid_C_base{gas.volumetric_heat_capacity(PointTD::T{T_val}, PointTD::P{P_val})};
                                const auto fluid_C{col == 0ll ? fluid_C_base * flow_area_correction(row) : fluid_C_base};
                                const auto m{por(row, col)};
                                const auto medium_C{m * fluid_C + (1.0 - m) * solid_C(row, col)};
                                INFO("FG MEDIUM-C row: " << row << ", col: " << col);
                                REQUIRE_THAT(capacity(row, col) / volumes(row, col), WithinRel(medium_C, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-SOLID-LAM1
                    {
                        const auto &solid_lam1{ctx_fg.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto face_area_2{grid2D->face_area_axes1(2ll)};
                        const auto casing_lam{ctx_fg.extr_completion.integral_vertical_casing_heat_conductivity()};
                        const auto casing_area{ctx_fg.extr_completion.casing_area()};
                        const auto cement_lam{ctx_fg.extr_completion.integral_vertical_cement_heat_conductivity()};
                        const auto cement_area{ctx_fg.extr_completion.cement_area()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("FG SOLID-LAM1 row: " << row << ", col: " << col);
                                if (col == 1ll)
                                    REQUIRE_THAT(solid_lam1(row, col), WithinRel(casing_lam(row) * casing_area(row) / face_area_1, exact_tol));
                                else if (col == 2ll)
                                    REQUIRE_THAT(solid_lam1(row, col), WithinRel(cement_lam(row) * cement_area(row) / face_area_2, exact_tol));
                                else
                                    REQUIRE_THAT(solid_lam1(row, col), WithinRel(ctx_fg.core_heat_logs.solid_heat_conductivity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-SOLID-LAM2
                    {
                        const auto &solid_lam2{ctx_fg.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto &sandface{ctx_fg.extr_completion.back()};
                        const auto sandface_lam{sandface.heat_conductivity()};
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("FG SOLID-LAM2 row: " << row << ", col: " << col);
                                if (col == 2ll)
                                    REQUIRE_THAT(solid_lam2(row, col), WithinRel(sandface_lam(row), exact_tol));
                                else
                                    REQUIRE_THAT(solid_lam2(row, col), WithinRel(ctx_fg.core_heat_logs.solid_heat_conductivity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-D1
                    {
                        const auto &D1{ctx_fg.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &por{ctx_fg.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{ctx_fg.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx_fg.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const RealType T_val{overall_temperature(row, col)};
                                const RealType P_val{overall_pressure(row, col)};
                                const auto lam_fluid_base{gas.heat_conductivity(PointTD::T{T_val}, PointTD::P{P_val})};
                                const auto lam_fluid_col{col == 0ll ? lam_fluid_base * flow_area_correction(row) : lam_fluid_base};
                                lam_medium(row, col) = por(row, col) * lam_fluid_col + (1.0 - por(row, col)) * solid_lam1(row, col);
                            }
                        }

                        for (auto row{0ll}; row < sz1; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto xL{grid_z_ax.mesh_nodes(row)};
                                const auto xR{grid_z_ax.mesh_nodes(row + 1ll)};
                                const auto xMid{grid_z_ax.dual_nodes(row + 1ll)};
                                const auto valL{lam_medium(row, col)};
                                const auto valR{lam_medium(row + 1ll, col)};
                                RealType face_lam{0.0};
                                if (valL != 0.0 && valR != 0.0)
                                    face_lam = 1.0 / ((xMid - xL) / valL + (xR - xMid) / valR);
                                const auto face_area{grid_r_ax.volumes()(col) * 2.0 * pi};
                                const auto expected{face_lam * face_area};
                                INFO("FG D1 row: " << row << ", col: " << col);
                                REQUIRE_THAT(D1(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-D2
                    {
                        const auto &D2{ctx_fg.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &por{ctx_fg.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{ctx_fg.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            lam_medium(row, 0ll) = std::numeric_limits<RealType>::infinity();
                            for (auto col{1ll}; col < nr; ++col)
                            {
                                const RealType T_val{overall_temperature(row, col)};
                                const RealType P_val{overall_pressure(row, col)};
                                const auto lam_fluid{gas.heat_conductivity(PointTD::T{T_val}, PointTD::P{P_val})};
                                lam_medium(row, col) = por(row, col) * lam_fluid + (1.0 - por(row, col)) * solid_lam2(row, col);
                            }
                        }

                        const Eigen::ArrayX<RealType> zeta_0_fg{
                            extr_completion.zeta_0(extr_completion.radial_node_position())};
                        const Eigen::ArrayX<RealType> zeta_02_fg{
                            extr_completion.zeta_02(grid_r_ax.mesh_nodes(2ll))};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            const auto dz_2pi{grid_z_ax.volumes()(row) * 2.0 * pi};
                            { INFO("FG D2 row: " << row << ", col: 0");
                              REQUIRE_THAT(D2(row, 0ll), WithinRel(dz_2pi / zeta_0_fg(row), exact_tol)); }
                            { INFO("FG D2 row: " << row << ", col: 1");
                              REQUIRE_THAT(D2(row, 1ll), WithinRel(dz_2pi / (zeta_02_fg(row) - zeta_0_fg(row)), exact_tol)); }
                            for (auto col{2ll}; col < sz2; ++col)
                            {
                                const auto face_area{grid_z_ax.volumes()(row) * 2.0 * pi};
                                RealType expected{0.0};
                                if (col == 0ll)
                                    expected = face_area / zeta_0_fg(row);
                                else if (col == 1ll)
                                    expected = face_area / (zeta_02_fg(row) - zeta_0_fg(row));
                                else
                                {
                                    const auto xL{grid_r_ax.mesh_nodes(col)};
                                    const auto xR{grid_r_ax.mesh_nodes(col + 1ll)};
                                    const auto xMid{grid_r_ax.dual_nodes(col + 1ll)};
                                    const auto valL{lam_medium(row, col)};
                                    const auto valR{lam_medium(row, col + 1ll)};
                                    RealType face_lam{0.0};
                                    if (valL == 0.0 || valR == 0.0)
                                        face_lam = 0.0;
                                    else if (std::isinf(valL))
                                        face_lam = 1.0 / (std::log(xR / xMid) / valR);
                                    else if (std::isinf(valR))
                                        face_lam = 1.0 / (std::log(xMid / xL) / valL);
                                    else
                                        face_lam = 1.0 / (std::log(xMid / xL) / valL + std::log(xR / xMid) / valR);
                                    expected = face_lam * face_area;
                                }
                                INFO("FG D2 row: " << row << ", col: " << col);
                                if (std::abs(expected) < tol)
                                    REQUIRE_THAT(D2(row, col), WithinAbs(expected, tol));
                                else
                                    REQUIRE_THAT(D2(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-Q1
                    {
                        const auto &q1{rates_factory.get_heat_flow_in_axes1()};
                        const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                        const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                        const auto &mass_flux1{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};

                        REQUIRE(q1.rows() == nz + 1ll);
                        REQUIRE(q1.cols() == nr);

                        for (auto face_row{0ll}; face_row < nz + 1ll; ++face_row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                RealType T_face, P_face;
                                if (face_row == 0ll)
                                {
                                    T_face = overall_temperature(0ll, col);
                                    P_face = overall_pressure(0ll, col);
                                }
                                else if (face_row == nz)
                                {
                                    T_face = overall_temperature(nz - 1ll, col);
                                    P_face = overall_pressure(nz - 1ll, col);
                                }
                                else
                                {
                                    T_face = (overall_temperature(face_row - 1ll, col) + overall_temperature(face_row, col)) / 2;
                                    P_face = (overall_pressure(face_row - 1ll, col) + overall_pressure(face_row, col)) / 2;
                                }
                                const auto C{gas.specific_heat_capacity(PointTD::T{T_face}, PointTD::P{P_face})};
                                const auto expected_q1{mass_flux1(face_row, col) * C};
                                INFO("FG Q1 face_row: " << face_row << ", col: " << col);
                                REQUIRE_THAT(q1(face_row, col), WithinRel(expected_q1, exact_tol));
                                const auto expected_pos{(expected_q1 + std::abs(expected_q1)) / 2.0};
                                const auto expected_neg{(expected_q1 - std::abs(expected_q1)) / 2.0};
                                if (std::abs(expected_pos) < tol)
                                    REQUIRE_THAT(q1_pos(face_row, col), WithinAbs(expected_pos, tol));
                                else
                                    REQUIRE_THAT(q1_pos(face_row, col), WithinRel(expected_pos, exact_tol));
                                if (std::abs(expected_neg) < tol)
                                    REQUIRE_THAT(q1_neg(face_row, col), WithinAbs(expected_neg, tol));
                                else
                                    REQUIRE_THAT(q1_neg(face_row, col), WithinRel(expected_neg, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region FG-Q2
                    {
                        const auto &q2{rates_factory.get_heat_flow_in_axes2()};
                        const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                        const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                        const auto &mass_flux2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

                        REQUIRE(q2.rows() == nz);
                        REQUIRE(q2.cols() == nr + 1ll);

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto face_col{0ll}; face_col < nr + 1ll; ++face_col)
                            {
                                RealType T_face, P_face;
                                if (face_col == 0ll)
                                {
                                    T_face = overall_temperature(row, 0ll);
                                    P_face = overall_pressure(row, 0ll);
                                }
                                else if (face_col == nr)
                                {
                                    T_face = overall_temperature(row, nr - 1ll);
                                    P_face = overall_pressure(row, nr - 1ll);
                                }
                                else
                                {
                                    T_face = (overall_temperature(row, face_col - 1ll) + overall_temperature(row, face_col)) / 2;
                                    P_face = (overall_pressure(row, face_col - 1ll) + overall_pressure(row, face_col)) / 2;
                                }
                                const auto C{gas.specific_heat_capacity(PointTD::T{T_face}, PointTD::P{P_face})};
                                const auto expected_q2{mass_flux2(row, face_col) * C};
                                INFO("FG Q2 row: " << row << ", face_col: " << face_col);
                                REQUIRE_THAT(q2(row, face_col), WithinRel(expected_q2, exact_tol));
                                const auto expected_pos{(expected_q2 + std::abs(expected_q2)) / 2.0};
                                const auto expected_neg{(expected_q2 - std::abs(expected_q2)) / 2.0};
                                if (std::abs(expected_pos) < tol)
                                    REQUIRE_THAT(q2_pos(row, face_col), WithinAbs(expected_pos, tol));
                                else
                                    REQUIRE_THAT(q2_pos(row, face_col), WithinRel(expected_pos, exact_tol));
                                if (std::abs(expected_neg) < tol)
                                    REQUIRE_THAT(q2_neg(row, face_col), WithinAbs(expected_neg, tol));
                                else
                                    REQUIRE_THAT(q2_neg(row, face_col), WithinRel(expected_neg, exact_tol));
                            }
                        }
                    }
#pragma endregion
                }
#pragma endregion
#pragma region VERIFY-FIELD-GAS-TEMPERATURE-COEFFICIENTS
                {
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};
                    const auto capacity{ctx_fg.collector_heat_data_factory.heatcapacity_field(
                        T_prev_col, overall_pressure)};
                    const auto &D1{ctx_fg.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                    const auto &D2{ctx_fg.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                    const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                    const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                    const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                    const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                    const auto &volumes{grid2D->volumes()};
                    const auto por{ctx_fg.collector_heat_data_factory.porosity_field().values()};
                    const auto solid_C{ctx_fg.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                    const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                        (ctx_fg.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

#pragma region FG-COEFF-CAPACITY
                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const RealType T_val{T_prev_col(row, col)};
                            const RealType P_val{overall_pressure(row, col)};
                            const auto fluid_C_base{gas.volumetric_heat_capacity(PointTD::T{T_val}, PointTD::P{P_val})};
                            const auto fluid_C{col == 0ll ? fluid_C_base * flow_area_correction(row) : fluid_C_base};
                            const auto m{por(row, col)};
                            const auto expected{(m * fluid_C + (1.0 - m) * solid_C(row, col)) * volumes(row, col)};
                            INFO("FG COEFF-CAPACITY row: " << row << ", col: " << col);
                            if (std::abs(expected) < tol)
                                REQUIRE_THAT(capacity(row, col), WithinAbs(expected, tol));
                            else
                                REQUIRE_THAT(capacity(row, col), WithinRel(expected, exact_tol));
                        }
                    }
#pragma endregion
                }
#pragma endregion
#pragma region VERIFY-FIELD-GAS-TEMPERATURE-MATRIX
                {
                    const auto &A_T{temperature_field.get_solver()->A};
                    const auto capacity{ctx_fg.collector_heat_data_factory.heatcapacity_field(
                        T_prev_col, overall_pressure)};
                    const auto &D1{ctx_fg.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                    const auto &D2{ctx_fg.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                    const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                    const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                    const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                    const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};

                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const auto l{grid2D->to_linear(row, col)};
                            if (col == nr - 1ll)
                            {
                                const auto p_ext{overall_pressure(row, nr - 1ll)};
                                const auto p_prev{overall_pressure(row, nr - 2ll)};
                                const bool is_type_I{p_ext >= p_prev};
                                for (auto ri{0ll}; ri < nz; ++ri)
                                    for (auto ci{0ll}; ci < nr; ++ci)
                                    {
                                        const auto idx{grid2D->to_linear(ri, ci)};
                                        const auto actual{A_T.coeff(l, idx)};
                                        INFO("FG T-MATRIX EAST row: " << row << " ri: " << ri << " ci: " << ci);
                                        if (is_type_I)
                                        {
                                            if (ri == row && ci == col)
                                                REQUIRE_THAT(actual, WithinRel(1.0, exact_tol));
                                            else
                                                REQUIRE(actual == 0.0);
                                        }
                                    }
                                continue;
                            }
                            for (auto ri{0ll}; ri < nz; ++ri)
                            {
                                for (auto ci{0ll}; ci < nr; ++ci)
                                {
                                    const auto idx{grid2D->to_linear(ri, ci)};
                                    const auto actual{A_T.coeff(l, idx)};
                                    INFO("FG T-MATRIX row: " << row << " col: " << col << " ri: " << ri << " ci: " << ci);
                                    if (ri == row && ci == col)
                                    {
#pragma region FG-MAIN-DIAGONAL
                                        RealType diag{capacity(row, col) / step};
                                        if (row < sz1)
                                            diag += D1(row, col) - q1_neg(row + 1ll, col);
                                        if (row > 0ll)
                                            diag += D1(row - 1ll, col) + q1_pos(row, col);
                                        if (col < sz2)
                                            diag += D2(row, col) - q2_neg(row, col + 1ll);
                                        if (col > 0ll)
                                            diag += D2(row, col - 1ll) + q2_pos(row, col);
                                        if (row == 0ll)  diag += q1_pos(0ll, col);
                                        if (row == sz1)  diag -= q1_neg(sz1 + 1ll, col);
                                        if (col == 0ll)  diag += q2_pos(row, 0ll);
                                        if (std::abs(diag) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(diag, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(diag, exact_tol));
#pragma endregion
                                    }
                                    else if (ri == row - 1ll && ci == col)
                                    {
#pragma region FG-UPPER-AXES1-NEIGHBOUR
                                        const RealType val{-(D1(row - 1ll, col) + q1_pos(row, col))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else if (ri == row + 1ll && ci == col)
                                    {
#pragma region FG-LOWER-AXES1-NEIGHBOUR
                                        const RealType val{-(D1(row, col) - q1_neg(row + 1ll, col))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else if (ri == row && ci == col - 1ll)
                                    {
#pragma region FG-LEFT-AXES2-NEIGHBOUR
                                        const RealType val{-(D2(row, col - 1ll) + q2_pos(row, col))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else if (ri == row && ci == col + 1ll)
                                    {
#pragma region FG-RIGHT-AXES2-NEIGHBOUR
                                        const RealType val{-(D2(row, col) - q2_neg(row, col + 1ll))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else
                                    {
#pragma region FG-ZERO-ELEMENTS
                                        REQUIRE(actual == 0.0);
#pragma endregion
                                    }
                                }
                            }
                        }
                    }
                }
#pragma endregion
#pragma region VERIFY-FIELD-GAS-TEMPERATURE-RHS
                {
                    const auto &T_solver{temperature_field.get_solver()};
                    const auto &rhs_T{T_solver->rhs};
                    const GridNodeValues2D capacity{
                        ctx_fg.collector_heat_data_factory.heatcapacity_field(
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
                            const auto l{grid2D->to_linear(row, col)};
                            INFO("TEMP-RHS-FG row: " << row << ", col: " << col);

                            const auto base{
                                capacity(row, col) / step * T_prev_col(row, col) + jt_spatial(row, col) + jt_temporal(row, col) / step};
#pragma region FG-EAST-BOUNDARY
                            if (col == nr - 1ll)
                            {
                                const auto ext_col_pressure{overall_pressure(row, nr - 1ll)};
                                const auto ext_col_pressure_prev{overall_pressure(row, nr - 2ll)};
                                if (ext_col_pressure < ext_col_pressure_prev)
                                {
                                    REQUIRE_THAT(rhs_T(l),
                                                 WithinRel(base, exact_tol));
                                }
                                else
                                {
                                    REQUIRE_THAT(rhs_T(l),
                                                 WithinRel(ctx_fg.geotherma->operator()(row), exact_tol));
                                }
                                continue;
                            }
#pragma endregion
#pragma region FG-SOUTH-BOUNDARY
                            if (row == 0ll)
                            {
                                const auto flux_in{std::max(0.0, heat_flux1(0ll, col))};
                                const auto T_inlet{history->temperature()};
                                REQUIRE_THAT(rhs_T(l),
                                             WithinRel(base + flux_in * T_inlet, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-NORTH-BOUNDARY
                            if (row == nz - 1ll)
                            {
                                const auto T_bottom{ctx_fg.geotherma->log_vals.tail(1ll)(0ll)};
                                const auto flux_in{std::min(0.0, heat_flux1(grid_z.dual_size() - 1ll, col))};
                                REQUIRE_THAT(rhs_T(l),
                                             WithinRel(base + flux_in * T_bottom, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region FG-INTERIOR-CELLS
                            REQUIRE_THAT(rhs_T(l),
                                         WithinRel(base, exact_tol));
#pragma endregion
                        }
                    }
                }
#pragma endregion
            }
        }
    }
#pragma endregion

#pragma region POINT-GAS
    {
        ifstream f("gasflow_test_data.json");
        REQUIRE(f.is_open());
        json data = json::parse(f);
        data["history"]["control_type"] = "BHP";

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

        auto [well, ptr_pressure_field, ptr_rates_factory, history] =
            make_gas_well_pressure_and_rates<
                GasWells::BHPControl::WellBHPControl,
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
        // {
        //     SolverManagerGas solver_manager{
        //         history, ptr_rates_factory,
        //         ptr_temperature_field};

        //     solver_manager.run();
        //     history->reset();
        //     *ctx.overall_pressure = ctx.initial_pressure.cur_state;
        //     *ctx.overall_temperature = ctx.initial_temperature.cur_state;
        // }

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
                const auto t{cur_time + step};
                const GridNodeValues2D P_prev_col{pressure_field.previous_collector_pressure()};
                const GridNodeValues2D T_prev_col{temperature_field.previous_temperature()};
                rates_factory.set_flow_field(cur_time, step);
                const auto &overall_temperature{ctx.overall_temperature()};
                const auto &overall_pressure{ctx.overall_pressure()};
                const auto collector_pressure{ctx.grid2D_rocks->map(ctx.overall_pressure())};
                const auto collector_temperature{ctx.grid2D_rocks->map(ctx.overall_temperature())};
                const auto &gas{ctx.gas};

#pragma region TEST-PRESSURE-MATRIX
                {
                    const auto &A{pressure_field.get_solver()->get_problem_matrix()};
                    const auto medium_compressibility{ctx.collector_data_factory.medium_compressibility_field()};
                    // Point gas is an incompressible fluid, and its compressibility is a zero-value scalar
                    REQUIRE(medium_compressibility == 0.0);

                    const auto nz{grid_rocks_z.mesh_size()};
                    for (auto row{0ll}; row < nz; ++row)
                    {
                        const auto h{cell_thickness(row)};
                        const auto k{permeability(row)};
                        bool flag{(is_permeable(row) == 1.0) || (is_permeable(row) == 0.0)};
                        REQUIRE(flag);
#pragma region VERIFY-PERMEABLE-LAYERS
                        if (is_permeable(row) == 1.0)
                        {
#pragma region SANDFACE-BOUNDARY
                            {
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l};
                                    const auto T_val{PointTD::T{collector_temperature(row, col)}};
                                    const auto P_val{PointTD::P{collector_pressure(row, col)}};
                                    const auto K_val{gas.K(T_val, P_val)};
                                    const auto dK_dP{gas.K.D_DP(T_val, P_val)};
                                    const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                    const auto dp{p_wf - collector_pressure(row, col)};
                                    const auto laplace{
                                        2.0 * pi * k * h * K_val *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                    // A(l,l) = capacity/dt + laplace(→right) + PI*(K + dp*dK/dP)
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_compressibility / step +
                                        laplace +
                                        well->PI(row) * (K_val + dp * dK_dP)};

                                    INFO("row: " << row << ", col: " << col << ", ratio: " << A.coeff(l, idx) / val);
                                    REQUIRE_THAT(A.coeff(l, idx),
                                                 WithinRel(val, exact_tol));
                                }

                                for (auto idx{l + 1ll}; idx < l + nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l + nz};
                                    const auto T_val{PointTD::T{collector_temperature(row, col)}};
                                    const auto P_val{PointTD::P{collector_pressure(row, col)}};
                                    const auto K_val{gas.K(T_val, P_val)};
                                    const auto val{
                                        -2.0 * pi * permeability(row) * cell_thickness(row) * K_val *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

                                    REQUIRE_THAT(A.coeff(l, idx),
                                                 WithinRel(val, exact_tol));
                                }

                                for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l - nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l - nz};
                                    const auto val{
                                        -2.0 * pi * permeability(row) * cell_thickness(row) * gas.K(nullptr, nullptr) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

                                    REQUIRE_THAT(A.coeff(l, idx),
                                                 WithinRel(val, exact_tol));
                                }
                                for (auto idx{l - nz + 1ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);

                                const auto val{
                                    grid2D_rocks->volume(row, col) *
                                        medium_compressibility / step +
                                    2.0 * pi * permeability(row) * cell_thickness(row) * gas.K(nullptr, nullptr) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)) +
                                         1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

                                REQUIRE_THAT(A.coeff(l, l),
                                             WithinRel(val, exact_tol));

                                for (auto idx{l + 1ll}; idx < l + nz; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                {
                                    const auto idx{l + nz};
                                    const auto val{
                                        -2.0 * pi * permeability(row) * cell_thickness(row) * gas.K(nullptr, nullptr) *
                                        (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
                                    REQUIRE_THAT(A.coeff(l, idx),
                                                 WithinRel(val, exact_tol));
                                }
                                for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma region EXTERNAL-DOMAIN-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE(A.coeff(l, l) == 1.0);
                                for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
                        }
#pragma endregion
#pragma region VERIFY-NON_PERMEABLE-LAYERS
                        else
                        {
                            for (auto col{0ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE_THAT(A.coeff(l, l),
                                             WithinRel(1.0 /*grid2D_rocks->volume(row, col) / step*/, exact_tol));
                                for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma region EXTERNAL-DOMAIN-BOUNDARY
                            {
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                for (auto idx{0ll}; idx < l; ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                                REQUIRE(A.coeff(l, l) == 1.0);
                                for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
                                    REQUIRE(A.coeff(l, idx) == 0.0);
                            }
#pragma endregion
                        }
#pragma endregion
                    }
                }
#pragma endregion
#pragma region TEST-RHS
                {
                    const auto &rhs{pressure_field.get_solver()->get_problem_rhs()};
                    const auto &P{pressure_field.current_pressure()};
                    const auto mass_rfp{well->RFP()};
                    const auto &kh{rates_factory.kh_factor}; // 2*pi*k*h / log(r_{i+1}/r_i), cols: mesh_size-l_margin-1

                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
#pragma region SANDFACE-BOUNDARY
                            {
                                // col == 0 in collector
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto T_val{PointTD::T{collector_temperature(row, col)}};
                                const auto P_val{PointTD::P{collector_pressure(row, col)}};
                                const auto K_val{gas.K(T_val, P_val)};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                // BHP sandface flux: PI * K * (p_wf - p_collector)
                                const auto bhp_flux{well->PI(row) * K_val * (p_wf - collector_pressure(row, col))};
                                const auto temp_right{(overall_temperature(row, left_margin) + overall_temperature(row, left_margin + 1ll)) / 2};
                                const auto pres_right{(P(row, left_margin) + P(row, left_margin + 1ll)) / 2};
                                const auto K_right{gas.K(PointTD::T{temp_right}, PointTD::P{pres_right})};
                                // R_0 = -bhp_flux        <- sandface BHP flux
                                //       + kh(row,0)*K*(P_0 - P_1)  <- flux to right neighbour
                                const auto R{
                                    -bhp_flux +
                                    kh(row, 0ll) * K_right * (collector_pressure(row, 0ll) - collector_pressure(row, 1ll))};
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE_THAT(R, WithinAbs(0.0, tol));
                            }
#pragma endregion
#pragma region INTERNAL-CELLS
                            for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
                            {
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto full_col{col + left_margin};
                                // left face
                                const auto temp_left{(overall_temperature(row, full_col - 1ll) + overall_temperature(row, full_col)) / 2};
                                const auto pres_left{(P(row, full_col - 1ll) + P(row, full_col)) / 2};
                                const auto K_left{gas.K(temp_left, pres_left)};
                                // right face
                                const auto temp_right{(overall_temperature(row, full_col) + overall_temperature(row, full_col + 1ll)) / 2};
                                const auto pres_right{(P(row, full_col) + P(row, full_col + 1ll)) / 2};
                                const auto K_right{gas.K(temp_right, pres_right)};
                                // R_i = kh(row,col-1)*K_left*(P_{col} - P_{col-1})
                                //       - kh(row,col)*K_right*(P_{col+1} - P_{col})
                                const auto R{
                                    kh(row, col - 1ll) * K_left * (collector_pressure(row, col) - collector_pressure(row, col - 1ll)) -
                                    kh(row, col) * K_right * (collector_pressure(row, col + 1ll) - collector_pressure(row, col))};
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE_THAT(R, WithinAbs(0.0, tol));
                            }
#pragma endregion
#pragma region EXTERNAL-BOUNDARY
                            {
                                // Dirichlet: P == ctx.core_logs.ext_pressure, already REQUIREed in TEST-PRESSURE
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE_THAT(collector_pressure(row, col),
                                             WithinRel(ctx.core_logs.ext_pressure(row), exact_tol));
                            }
#pragma endregion
                        }
                        else
                        {
                            // impermeable: no flow, pressure == ctx.core_logs.ext_pressure everywhere
                            for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                            {
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE(collector_pressure(row, col) == ctx.core_logs.ext_pressure(row));
                            }
                        }
                    }
                }
#pragma endregion

#pragma region TEST-PRESSURE
                {
                    const auto r_sandface{grid_r.dual_nodes(3ll)};
                    const auto mass_rfp{well->RFP()};
                    const auto &P{pressure_field.current_pressure()};
                    for (auto col{0ll}; col < P.cols(); ++col)
                    {
                        for (auto row{0ll}; row < P.rows(); ++row)
                        {
                            REQUIRE(P(row, col) == overall_pressure(row, col));
                        }
                    }
                    REQUIRE(mass_rfp.rows() == grid_z.mesh_size());
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto mass_rate{mass_rfp(row)};
                        const auto p_ex{ctx.core_logs.ext_pressure(row)};
                        const auto h{cell_thickness(row)};
                        const auto k{permeability(row)};
                        // pressure is const inside completion
                        for (auto col{0ll}; col < 2ll; ++col)
                            REQUIRE(P(row, col) == P(row, 2ll));
                        if (is_permeable(row) == 1.0)
                        {     // in permeable layers
                            { // in the cement
                                // K = rho/mu
                                auto col{2ll};
                                REQUIRE(r_sandface == ctx.extr_completion.sandface_radius(row));
                                const RealType temp{(overall_temperature(row, col) + overall_temperature(row, col + 1ll)) / 2};
                                const RealType pres{collector_pressure(row, 0ll)};
                                const RealType K{gas.K(temp, pres)};
                                INFO("col: " << col);
                                REQUIRE_THAT(P(row, col),
                                             WithinRel(
                                                 P(row, col + 1ll) + mass_rate /
                                                                         (2.0 * pi * k * h * K) *
                                                                         std::log(grid_r.mesh_nodes(3ll) / r_sandface),
                                                 tol));
                            }
                            { // in layers for incompressible fluid
                                // K = rho/mu
                                for (auto col{3ll}; col < grid_r.mesh_size() - 1ll; ++col)
                                {
                                    const auto r_ext{grid_r.mesh_back()};
                                    const auto r{grid_r.mesh_nodes(col)};
                                    const RealType temp{(overall_temperature(row, col) + overall_temperature(row, col + 1ll)) / 2};
                                    const RealType pres{collector_pressure(row, 0ll)};
                                    const RealType K{gas.K(temp, pres)};
                                    INFO("row: " << row << ", col: " << col);
                                    if (std::abs(P(row, col)) < 1e-10)
                                        REQUIRE_THAT(P(row, col),
                                                     WithinAbs(
                                                         ctx.core_logs.ext_pressure(row) - mass_rate /
                                                                                               (2.0 * pi * k * h * K) *
                                                                                               std::log(r / r_ext),
                                                         tol));
                                    else
                                        REQUIRE_THAT(P(row, col),
                                                     WithinRel(
                                                         ctx.core_logs.ext_pressure(row) - mass_rate /
                                                                                               (2.0 * pi * k * h * K) *
                                                                                               std::log(r / r_ext),
                                                         tol));
                                }
                            }
                            {
                                auto col{grid_r.mesh_size() - 1ll};
                                REQUIRE(P(row, col) == ctx.core_logs.ext_pressure(row));
                            }
                            { // verify BHP sandface flux: mass_rfp = PI * K * (p_wf - p_collector)
                                const auto T_val{PointTD::T{collector_temperature(row, 0ll)}};
                                const auto P_val{PointTD::P{collector_pressure(row, 0ll)}};
                                const auto K_val{gas.K(T_val, P_val)};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                const auto expected_rfp{well->PI(row) * K_val * (p_wf - collector_pressure(row, 0ll))};
                                INFO("row: " << row << ", mass_rate: " << mass_rate << ", expected_rfp: " << expected_rfp);
                                REQUIRE_THAT(mass_rate, WithinRel(expected_rfp, tol));
                            }
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
                                REQUIRE(
                                    P(row, col) == ctx.core_logs.ext_pressure(row));
                        }
                    }
                }
#pragma endregion
#pragma region TEST-RATES
                {
                    const auto mu{gas.viscosity};
                    const auto rho{gas.density};
                    const auto r_sandface{grid_r.dual_nodes(3ll)};
                    const auto &P{pressure_field.current_pressure()};
                    const auto mass_rfp{well->RFP()};
                    const RealType mass_Q{well->RFP().sum()};
                    const auto &heat_flux1{
                        (rates_factory.get_heat_flow_in_axes1())};
                    const auto mass_flux1{
                        rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                    REQUIRE(heat_flux1.rows() == grid_z.dual_size());
                    REQUIRE(heat_flux1.cols() == grid_r.mesh_size());
                    const auto heat_flux2{
                        (rates_factory.get_heat_flow_in_axes2_neg() +
                         rates_factory.get_heat_flow_in_axes2_pos())
                            .eval()};
                    const auto mass_flux2{
                        rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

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

#pragma region HORIZONTAL-RATES
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto k{permeability(row)};
                        const auto h{cell_thickness(row)};

                        if (ctx.core_logs.is_permeable(row) == 1.0)
                        { // REQUIRE horizontal rates in permeable layer

                            for (auto col{0ll}; col < kh.cols(); ++col)
                            {
                                REQUIRE_THAT(kh(row, col),
                                             WithinRel(
                                                 2 * pi * h * k /
                                                     std::log(r(col + 4ll) / r(col + 3ll)),
                                                 tol));
                            }

                            {
                                const auto col{0ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                            {
                                for (auto col{1ll}; col < left_margin; ++col)
                                {
                                    // temperature at the face boundary
                                    const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                    // pressure at the face boundary
                                    const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                    const auto C{gas.specific_heat_capacity(temp, pres)};
                                    REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                                    REQUIRE(heat_flux2(row, col) == C * mass_wfp(row));
                                }
                            }
                            {
                                const auto col{left_margin};
                                // temperature at the face boundary
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                // K = rho/mu
                                const auto K{gas.K(PointTD::T{temp}, PointTD::P{pres})};
                                const auto mass_rate{mass_rfp(row)};
                                // BHP sandface flux: PI * K_sandface * (p_wf - p_collector)
                                const auto K_sf{gas.K(PointTD::T{collector_temperature(row, 0ll)}, PointTD::P{collector_pressure(row, 0ll)})};
                                const auto p_wf{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals(row)};
                                const auto ref_mass_rate{well->PI(row) * K_sf * (p_wf - collector_pressure(row, 0ll))};
                                {
                                    INFO("row: " << row << ", col: " << col << ", mass_rate: " << mass_rate << "\npressure: " << P.row(row).leftCols(5ll) - ctx.core_logs.ext_pressure(row));
                                    REQUIRE_THAT(ref_mass_rate,
                                                 WithinRel(mass_rate, tol));
                                }
                                {
                                    REQUIRE_THAT(mass_flux2(row, col),
                                                 WithinRel(mass_rate, tol));
                                }
                                // specific heat capacity of gas
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                REQUIRE_THAT(heat_flux2(row, col),
                                             WithinRel(C * mass_rate, tol));
                            }
                            for (auto col{left_margin + 1ll}; col < grid_r.dual_size() - 1ll; ++col)
                            {
                                // temperature at the face boundary
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(temp, pres)};
                                REQUIRE(K == rho(temp, pres) / mu(temp, pres));
                                const auto r{grid_r.mesh_nodes(col - 1ll)};
                                const auto r_next{grid_r.mesh_nodes(col)};
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                const auto mass_ref_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_next / r)};

                                if (std::abs(mass_ref_rate) < tol)
                                {
                                    INFO("row: " << row << ", col: " << col);
                                    REQUIRE_THAT(mass_flux2(row, col),
                                                 WithinAbs(mass_ref_rate, tol));
                                    INFO("row: " << row << ", col: " << col);
                                    REQUIRE_THAT(mass_flux2(row, col),
                                                 WithinAbs(mass_rfp(row), tol));
                                    REQUIRE_THAT(heat_flux2(row, col) / C,
                                                 WithinAbs(mass_ref_rate, tol));
                                }
                                else
                                {
                                    INFO("row: " << row << ", col: " << col);
                                    REQUIRE_THAT(mass_flux2(row, col),
                                                 WithinRel(mass_ref_rate, tol));
                                    INFO("row: " << row << ", col: " << col << ", mass_rfp: " << mass_rfp(row));
                                    REQUIRE_THAT(mass_flux2(row, col),
                                                 WithinRel(mass_rfp(row), tol));
                                    REQUIRE_THAT(heat_flux2(row, col) / C,
                                                 WithinRel(mass_ref_rate, tol));
                                }
                            }
                            {
                                const auto col{grid_r.dual_size() - 1ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                        }
                        else
                        { // REQUIRE horizontal rates in impermeable layers
                            {
                                const auto col{0ll};
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                // temperature at the face boundary
                                const auto temp{(overall_temperature(row, col) + overall_temperature(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                // specific heat capacity of gas
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                // this comes from cross flow data
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE(mass_flux2(row, col) == mass_wfp(row));
                                REQUIRE(heat_flux2(row, col) == C * mass_wfp(row));
                            }

                            for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
                            {
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE(mass_flux2(row, col) == 0.0);
                                REQUIRE(heat_flux2(row, col) == 0.0);
                            }
                        }
                    }
#pragma endregion
#pragma region VERTICAL-RATES
                    for (auto row{0ll}; row < grid_z.dual_size(); ++row)
                    {
                        { // flow in the tube
                            const auto col{0ll};
                            REQUIRE_THAT(mass_Q - well_loss_cum_sum,
                                         WithinRel(well_flow(row), tol));

                            RealType temp, pres;
                            if (row == 0ll)
                            {
                                // temperature at the face boundary
                                temp = overall_temperature(row, col);
                                // pressure at the face boundary
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                // temperature at the face boundary
                                temp = overall_temperature(row - 1ll, col);
                                // pressure at the face boundary
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                // temperature at the face boundary
                                temp = (overall_temperature(row - 1ll, col) + overall_temperature(row, col)) / 2;
                                // pressure at the face boundary
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto C{gas.specific_heat_capacity(temp, pres)};

                            REQUIRE_THAT((mass_Q - well_loss_cum_sum),
                                         WithinRel(heat_flux1(row, col) / C, tol));
                            if (row < grid_z.mesh_size())
                                well_loss_cum_sum += mass_wfp(row);
                        }
                        { // flow in the sandwich
                            const auto col{1ll};
                            REQUIRE(heat_flux1(row, col) == 0.0);
                            REQUIRE(mass_flux1(row, col) == 0.0);
                        }
                        { // flow in the cement
                            const auto col{2ll};
                            RealType temp, pres;
                            if (row == 0ll)
                            {
                                // temperature at the face boundary
                                temp = overall_temperature(row, col);
                                // pressure at the face boundary
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                // temperature at the face boundary
                                temp = overall_temperature(row - 1ll, col);
                                // pressure at the face boundary
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                // temperature at the face boundary
                                temp = (overall_temperature(row - 1ll, col) + overall_temperature(row, col)) / 2;
                                // pressure at the face boundary
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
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
                        const auto p_wf_log{well->well_pressure_factory.create(history->pressure(), well->Q_mass()).log_vals};
                        const auto last_col{collector_pressure.cols() - 1ll};
                        for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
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

                temperature_field.set_temperature_field(step, record);
#pragma region TEST-TEMPERATURE-INTERMEDIATE-COEFFICIENTS
                {
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};

#pragma region TEST-POROSITY
                    {
                        const auto &porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        // col=0: всегда 1.0 (только флюид внутри трубы)
                        // col=1: всегда 0.0 (кожух+кольцевое пространство+колонна)
                        // col=2: всегда 0.0 (цемент)
                        // col>=3: значение из лога ctx.core_logs.porosity
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("POROSITY row: " << row << ", col: " << col);
                                if (col == 0ll)
                                    REQUIRE_THAT(porosity(row, col), WithinRel(1.0, exact_tol));
                                else if (col == 1ll || col == 2ll)
                                    REQUIRE(porosity(row, col) == 0.0);
                                else
                                    REQUIRE_THAT(porosity(row, col),
                                                 WithinRel(ctx.core_logs.porosity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-SOLID-VOL-HEATCAPACITY
                    {
                        const auto &solid_C{ctx.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        // col=0: не используется (porosity=1), но задано как solid_vol_heatcapacity из лога
                        // col=1: casing_volumetric_heat_capacity * casing_area / face_area_axes1(1)
                        // col=2: cement_volumetric_heat_capacity()
                        // col>=3: solid_vol_heatcapacity из лога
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
                                                 WithinRel(casing_C(row) * casing_area(row) / face_area_1,
                                                           exact_tol));
                                else if (col == 2ll)
                                    REQUIRE_THAT(solid_C(row, col),
                                                 WithinRel(cement_C(row), exact_tol));
                                else
                                    REQUIRE_THAT(solid_C(row, col),
                                                 WithinRel(ctx.core_heat_logs.solid_vol_heatcapacity(row),
                                                           exact_tol));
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
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("CAPACITY row: " << row << ", col: " << col);
                                const auto expected{medium_C(row, col) * volumes(row, col)};
                                REQUIRE_THAT(capacity(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-MEDIUM-VOL-HEATCAPACITY
                    {
                        const auto medium_C{ctx.collector_heat_data_factory.medium_vol_heatcapacity_field()};
                        const auto porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{ctx.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto fluid_C_field{ctx.collector_heat_data_factory.fluid_vol_heatcapacity_field()};

                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto fluid_C_col{
                                    col == 0ll
                                        ? gas.volumetric_heat_capacity(nullptr, nullptr) * flow_area_correction(row)
                                        : gas.volumetric_heat_capacity(nullptr, nullptr)};
                                const auto m{porosity(row, col)};
                                const auto expected{
                                    m * fluid_C_col +
                                    (1.0 - m) * solid_C(row, col)};

                                INFO("row: " << row << ", col: " << col);
                                REQUIRE_THAT(medium_C(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-SOLID-LAM1
                    {
                        const auto &solid_lam1{ctx.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        // col=0: solid_heat_conductivity из лога (не используется, porosity=1)
                        // col=1: integral_vertical_casing_heat_conductivity * casing_area / face_area_axes1(1)
                        // col=2: integral_vertical_cement_heat_conductivity * cement_area / face_area_axes1(2)
                        // col>=3: solid_heat_conductivity из лога
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto face_area_2{grid2D->face_area_axes1(2ll)};
                        const auto casing_lam{ctx.extr_completion.integral_vertical_casing_heat_conductivity()};
                        const auto casing_area{ctx.extr_completion.casing_area()};
                        const auto cement_lam{ctx.extr_completion.integral_vertical_cement_heat_conductivity()};
                        const auto cement_area{ctx.extr_completion.cement_area()};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("SOLID-LAM1 row: " << row << ", col: " << col);
                                if (col == 1ll)
                                    REQUIRE_THAT(solid_lam1(row, col),
                                                 WithinRel(casing_lam(row) * casing_area(row) / face_area_1,
                                                           exact_tol));
                                else if (col == 2ll)
                                    REQUIRE_THAT(solid_lam1(row, col),
                                                 WithinRel(cement_lam(row) * cement_area(row) / face_area_2,
                                                           exact_tol));
                                else
                                    REQUIRE_THAT(solid_lam1(row, col),
                                                 WithinRel(ctx.core_heat_logs.solid_heat_conductivity(row),
                                                           exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-SOLID-LAM2
                    {
                        const auto &solid_lam2{ctx.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        // col=0: значение из лога (задаётся как 1.0 после исправления бага)
                        // col=1: значение из лога (нет специальной обработки)
                        // col=2: sandface.heat_conductivity() (внешняя граница цемента)
                        // col>=3: solid_heat_conductivity из лога
                        const auto &sandface{ctx.extr_completion.back()};
                        const auto sandface_lam{sandface.heat_conductivity()};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("SOLID-LAM2 row: " << row << ", col: " << col);
                                if (col == 2ll)
                                    REQUIRE_THAT(solid_lam2(row, col),
                                                 WithinRel(sandface_lam(row), exact_tol));
                                else
                                    REQUIRE_THAT(solid_lam2(row, col),
                                                 WithinRel(ctx.core_heat_logs.solid_heat_conductivity(row),
                                                           exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-D1
                    {
                        const auto &D1{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{ctx.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        // medium lambda в каждой ячейке для axes1
                        GridNodeValues2D lam_medium(nz, nr);
                        // коэффициент для col=0: flow area / face_area_axes1(0)
                        const auto flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto lam_fluid_col{
                                    col == 0ll
                                        ? lam_fluid(row, col) * flow_area_correction(row)
                                        : lam_fluid(row, col)};
                                lam_medium(row, col) =
                                    porosity(row, col) * lam_fluid_col +
                                    (1.0 - porosity(row, col)) * solid_lam1(row, col);
                            }
                        }

                        // D1: размер (nz-1, nr) -- внутренние грани по z
                        // CartesianCoordinate::face_interpolator:
                        // 1 / ((xMid-xL)/valL + (xR-xMid)/valR)
                        // умножить на face_area_axes1(col) = r_volumes(col) * 2*pi
                        for (auto row{0ll}; row < sz1; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("D1 row: " << row << ", col: " << col);
                                const auto xL{grid_z_ax.mesh_nodes(row)};
                                const auto xR{grid_z_ax.mesh_nodes(row + 1ll)};
                                const auto xMid{grid_z_ax.dual_nodes(row + 1ll)};
                                const auto valL{lam_medium(row, col)};
                                const auto valR{lam_medium(row + 1ll, col)};
                                RealType face_lam{0.0};
                                if (valL != 0.0 && valR != 0.0)
                                    face_lam = 1.0 / ((xMid - xL) / valL + (xR - xMid) / valR);
                                const auto face_area{grid_r_ax.volumes()(col) * 2.0 * pi};
                                const auto expected{face_lam * face_area};
                                REQUIRE_THAT(D1(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-D2
                    {
                        const auto &D2{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{ctx.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        // medium lambda в каждой ячейке для axes2
                        // col=0: infinity (ось симметрии)
                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            lam_medium(row, 0ll) = std::numeric_limits<RealType>::infinity();
                            for (auto col{1ll}; col < nr; ++col)
                                lam_medium(row, col) =
                                    porosity(row, col) * lam_fluid +
                                    (1.0 - porosity(row, col)) * solid_lam2(row, col);
                        }

                        // D2: размер (nz, nr-1) -- внутренние грани по r
                        // col=0,1: специальные значения из ExtrudedCasing (zeta_0, zeta_02)
                        // col>=2: R_CylCoord::face_interpolator
                        const Eigen::ArrayX<RealType> zeta_0_t{
                            ctx.extr_completion.zeta_0(ctx.extr_completion.radial_node_position())};
                        const Eigen::ArrayX<RealType> zeta_02_t{
                            ctx.extr_completion.zeta_02(grid_r_ax.mesh_nodes(2ll))};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            const auto dz_2pi{grid_z_ax.volumes()(row) * 2.0 * pi};
                            { INFO("D2 row: " << row << ", col: 0");
                              REQUIRE_THAT(D2(row, 0ll), WithinRel(dz_2pi / zeta_0_t(row), exact_tol)); }
                            { INFO("D2 row: " << row << ", col: 1");
                              REQUIRE_THAT(D2(row, 1ll), WithinRel(dz_2pi / (zeta_02_t(row) - zeta_0_t(row)), exact_tol)); }
                            for (auto col{2ll}; col < sz2; ++col)
                            {
                                INFO("D2 row: " << row << ", col: " << col);
                                const auto face_area{grid_z_ax.volumes()(row) * 2.0 * pi};
                                RealType expected{0.0};
                                if (col == 0ll)
                                    expected = face_area / zeta_0_t(row);
                                else if (col == 1ll)
                                    expected = face_area / (zeta_02_t(row) - zeta_0_t(row));
                                else
                                {
                                    const auto xL{grid_r_ax.mesh_nodes(col)};
                                    const auto xR{grid_r_ax.mesh_nodes(col + 1ll)};
                                    const auto xMid{grid_r_ax.dual_nodes(col + 1ll)};
                                    const auto valL{lam_medium(row, col)};
                                    const auto valR{lam_medium(row, col + 1ll)};
                                    RealType face_lam{0.0};
                                    if (valL == 0.0 || valR == 0.0)
                                        face_lam = 0.0;
                                    else if (std::isinf(valL))
                                        face_lam = 1.0 / (std::log(xR / xMid) / valR);
                                    else if (std::isinf(valR))
                                        face_lam = 1.0 / (std::log(xMid / xL) / valL);
                                    else
                                        face_lam = 1.0 / (std::log(xMid / xL) / valL +
                                                          std::log(xR / xMid) / valR);
                                    expected = face_lam * face_area;
                                }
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
                        const auto &mass_flux1{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};

                        REQUIRE(q1.rows() == nz + 1ll);
                        REQUIRE(q1.cols() == nr);

                        for (auto row{0ll}; row < nz + 1ll; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("Q1 row: " << row << ", col: " << col);
                                const auto expected_q1{mass_flux1(row, col) * C};
                                REQUIRE_THAT(q1(row, col), WithinRel(expected_q1, exact_tol));

                                const auto expected_pos{(expected_q1 + std::abs(expected_q1)) / 2.0};
                                const auto expected_neg{(expected_q1 - std::abs(expected_q1)) / 2.0};

                                if (std::abs(expected_pos) < tol)
                                    REQUIRE_THAT(q1_pos(row, col), WithinAbs(expected_pos, tol));
                                else
                                    REQUIRE_THAT(q1_pos(row, col), WithinRel(expected_pos, exact_tol));

                                if (std::abs(expected_neg) < tol)
                                    REQUIRE_THAT(q1_neg(row, col), WithinAbs(expected_neg, tol));
                                else
                                    REQUIRE_THAT(q1_neg(row, col), WithinRel(expected_neg, exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-Q2
                    {
                        const auto &q2{rates_factory.get_heat_flow_in_axes2()};
                        const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                        const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};
                        const auto &mass_flux2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

                        REQUIRE(q2.rows() == nz);
                        REQUIRE(q2.cols() == nr + 1ll);

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr + 1ll; ++col)
                            {
                                INFO("Q2 row: " << row << ", col: " << col);
                                const auto expected_q2{mass_flux2(row, col) * C};
                                REQUIRE_THAT(q2(row, col), WithinRel(expected_q2, exact_tol));

                                const auto expected_pos{(expected_q2 + std::abs(expected_q2)) / 2.0};
                                const auto expected_neg{(expected_q2 - std::abs(expected_q2)) / 2.0};

                                if (std::abs(expected_pos) < tol)
                                    REQUIRE_THAT(q2_pos(row, col), WithinAbs(expected_pos, tol));
                                else
                                    REQUIRE_THAT(q2_pos(row, col), WithinRel(expected_pos, exact_tol));

                                if (std::abs(expected_neg) < tol)
                                    REQUIRE_THAT(q2_neg(row, col), WithinAbs(expected_neg, tol));
                                else
                                    REQUIRE_THAT(q2_neg(row, col), WithinRel(expected_neg, exact_tol));
                            }
                        }
                    }
#pragma endregion
                } 
#pragma endregion
#pragma region TEST-TEMPERATURE-COEFFICIENTS
                {
                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};
#pragma region TEST-CAPACITY
                    {
                        const auto capacity{ctx.collector_heat_data_factory.heatcapacity_field()};
                        const auto porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{ctx.collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto fluid_C_base{gas.volumetric_heat_capacity(nullptr, nullptr)};
                        const auto volumes{grid2D->volumes()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("CAPACITY row: " << row << ", col: " << col);
                                const auto fluid_C{
                                    col == 0ll
                                        ? fluid_C_base * flow_area_correction(row)
                                        : fluid_C_base};
                                const auto m{porosity(row, col)};
                                const auto expected{
                                    (m * fluid_C + (1.0 - m) * solid_C(row, col)) *
                                    volumes(row, col)};
                                if (std::abs(expected) < tol)
                                    REQUIRE_THAT(capacity(row, col), WithinAbs(expected, tol));
                                else
                                    REQUIRE_THAT(capacity(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion
#pragma region TEST-D1
                    {
                        // D1 = heat_conductivity_area_face.face_vals_axes1
                        // размер: (nz-1, nr) -- внутренние грани по z
                        // D1(row, col) = face_interpolator_z(
                        //     lambda_medium(row,col), lambda_medium(row+1,col),
                        //     z_face(row+1)) * face_area_axes1(col)
                        // face_area_axes1(col) = r_volumes(col) * 2*pi
                        // для PointGas: lambda_medium = porosity * gas.heat_conductivity
                        //                             + (1-porosity) * solid_heat_conductivity_axes1
                        const auto &D1{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{ctx.collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        // medium lambda в каждой ячейке для axes1
                        const Eigen::ArrayX<GPN::RealType> lam_flow_area_correction{
                            (ctx.extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto lam_fluid_col{
                                    col == 0ll
                                        ? lam_fluid(row, col) * lam_flow_area_correction(row)
                                        : lam_fluid(row, col)};
                                lam_medium(row, col) =
                                    porosity(row, col) * lam_fluid_col +
                                    (1.0 - porosity(row, col)) * solid_lam1(row, col);
                            }
                        }

                        for (auto row{0ll}; row < sz1; ++row) // внутренние грани по z
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("D1 row: " << row << ", col: " << col);
                                // гармоническая интерполяция по Z (CartesianCoordinate)
                                const auto xL{grid_z_ax.mesh_nodes(row)};
                                const auto xR{grid_z_ax.mesh_nodes(row + 1ll)};
                                const auto xMid{grid_z_ax.dual_nodes(row + 1ll)};
                                const auto valL{lam_medium(row, col)};
                                const auto valR{lam_medium(row + 1ll, col)};
                                // CartesianCoordinate::face_interpolator:
                                // 1 / ((xMid-xL)/valL + (xR-xMid)/valR)
                                RealType face_lam{0.0};
                                if (valL != 0.0 && valR != 0.0)
                                    face_lam = 1.0 / ((xMid - xL) / valL + (xR - xMid) / valR);
                                // умножаем на площадь грани: r_volume(col) * 2*pi
                                const auto face_area{grid_r_ax.volumes()(col) * 2.0 * pi};
                                const auto expected{face_lam * face_area};
                                REQUIRE_THAT(D1(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

                    // --- TEST D2 (laplace axes2, грани по r) ---
#pragma region TEST-D2
                    {
                        // D2 = heat_conductivity_area_face.face_vals_axes2
                        // размер: (nz, nr-1) -- внутренние грани по r
                        // для PointGas: lambda_medium = porosity * gas.heat_conductivity
                        //                             + (1-porosity) * solid_heat_conductivity_axes2
                        const auto &D2{ctx.collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &porosity{ctx.collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{ctx.collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        // medium lambda в каждой ячейке для axes2
                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                            for (auto col{0ll}; col < nr; ++col)
                                lam_medium(row, col) =
                                    porosity(row, col) * lam_fluid +
                                    (1.0 - porosity(row, col)) * solid_lam2(row, col);

                        // col=0,1: специальные значения из ExtrudedCasing (zeta_0, zeta_02)
                        // col>=2: гармоническая интерполяция по R (R_CylCoord)
                        for (auto row{0ll}; row < nz; ++row)
                            lam_medium(row, 0ll) = std::numeric_limits<RealType>::infinity();

                        const Eigen::ArrayX<RealType> zeta_0_tc{
                            ctx.extr_completion.zeta_0(ctx.extr_completion.radial_node_position())};
                        const Eigen::ArrayX<RealType> zeta_02_tc{
                            ctx.extr_completion.zeta_02(grid_r_ax.mesh_nodes(2ll))};

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            const auto dz_2pi{grid_z_ax.volumes()(row) * 2.0 * pi};
                            { INFO("D2 row: " << row << ", col: 0");
                              REQUIRE_THAT(D2(row, 0ll), WithinRel(dz_2pi / zeta_0_tc(row), exact_tol)); }
                            { INFO("D2 row: " << row << ", col: 1");
                              REQUIRE_THAT(D2(row, 1ll), WithinRel(dz_2pi / (zeta_02_tc(row) - zeta_0_tc(row)), exact_tol)); }
                            for (auto col{2ll}; col < sz2; ++col)
                            {
                                INFO("D2 row: " << row << ", col: " << col);
                                const auto face_area{grid_z_ax.volumes()(row) * 2.0 * pi};
                                RealType expected{0.0};
                                if (col == 0ll)
                                    expected = face_area / zeta_0_tc(row);
                                else if (col == 1ll)
                                    expected = face_area / (zeta_02_tc(row) - zeta_0_tc(row));
                                else
                                {
                                    const auto xL{grid_r_ax.mesh_nodes(col)};
                                    const auto xR{grid_r_ax.mesh_nodes(col + 1ll)};
                                    const auto xMid{grid_r_ax.dual_nodes(col + 1ll)};
                                    const auto valL{lam_medium(row, col)};
                                    const auto valR{lam_medium(row, col + 1ll)};
                                    RealType face_lam{0.0};
                                    if (valL == 0.0 || valR == 0.0)
                                        face_lam = 0.0;
                                    else if (std::isinf(valL))
                                        face_lam = 1.0 / (std::log(xR / xMid) / valR);
                                    else if (std::isinf(valR))
                                        face_lam = 1.0 / (std::log(xMid / xL) / valL);
                                    else
                                        face_lam = 1.0 / (std::log(xMid / xL) / valL +
                                                          std::log(xR / xMid) / valR);
                                    expected = face_lam * face_area;
                                }
                                if (std::abs(expected) < tol)
                                    REQUIRE_THAT(D2(row, col), WithinAbs(expected, tol));
                                else
                                    REQUIRE_THAT(D2(row, col), WithinRel(expected, exact_tol));
                            }
                        }
                    }
#pragma endregion

                    // --- TEST q1_pos, q1_neg (конвективные потоки по z) ---
#pragma region TEST-Q1
                    {
                        // q1 = heat_flow_in_axes1 = mass_flux_axes1 * specific_heat_capacity
                        // для PointGas: specific_heat_capacity = const
                        // q1_pos = (q1 + |q1|) / 2
                        // q1_neg = (q1 - |q1|) / 2
                        const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                        const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                        const auto &q1{rates_factory.get_heat_flow_in_axes1()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};

                        // mass_flux_axes1 = hydrodynamic_flow_field->axes1_as_face_normal
                        const auto &mass_flux1{rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};

                        REQUIRE(q1.rows() == nz + 1ll);
                        REQUIRE(q1.cols() == nr);

                        for (auto row{0ll}; row < nz + 1ll; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                INFO("Q1 row: " << row << ", col: " << col);
                                const auto expected_q1{mass_flux1(row, col) * C};
                                REQUIRE_THAT(q1(row, col), WithinRel(expected_q1, exact_tol));

                                const auto expected_pos{(expected_q1 + std::abs(expected_q1)) / 2.0};
                                const auto expected_neg{(expected_q1 - std::abs(expected_q1)) / 2.0};

                                if (std::abs(expected_pos) < tol)
                                    REQUIRE_THAT(q1_pos(row, col), WithinAbs(expected_pos, tol));
                                else
                                    REQUIRE_THAT(q1_pos(row, col), WithinRel(expected_pos, exact_tol));

                                if (std::abs(expected_neg) < tol)
                                    REQUIRE_THAT(q1_neg(row, col), WithinAbs(expected_neg, tol));
                                else
                                    REQUIRE_THAT(q1_neg(row, col), WithinRel(expected_neg, exact_tol));
                            }
                        }
                    }
#pragma endregion

                    // --- TEST q2_pos, q2_neg (конвективные потоки по r) ---
#pragma region TEST-Q2
                    {
                        const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                        const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                        const auto &q2{rates_factory.get_heat_flow_in_axes2()};
                        const auto C{gas.specific_heat_capacity(nullptr, nullptr)};

                        const auto &mass_flux2{rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

                        REQUIRE(q2.rows() == nz);
                        REQUIRE(q2.cols() == nr + 1ll);

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr + 1ll; ++col)
                            {
                                INFO("Q2 row: " << row << ", col: " << col);
                                const auto expected_q2{mass_flux2(row, col) * C};
                                REQUIRE_THAT(q2(row, col), WithinRel(expected_q2, exact_tol));

                                const auto expected_pos{(expected_q2 + std::abs(expected_q2)) / 2.0};
                                const auto expected_neg{(expected_q2 - std::abs(expected_q2)) / 2.0};

                                if (std::abs(expected_pos) < tol)
                                    REQUIRE_THAT(q2_pos(row, col), WithinAbs(expected_pos, tol));
                                else
                                    REQUIRE_THAT(q2_pos(row, col), WithinRel(expected_pos, exact_tol));

                                if (std::abs(expected_neg) < tol)
                                    REQUIRE_THAT(q2_neg(row, col), WithinAbs(expected_neg, tol));
                                else
                                    REQUIRE_THAT(q2_neg(row, col), WithinRel(expected_neg, exact_tol));
                            }
                        }
                    }
#pragma endregion
                }
#pragma endregion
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
                    const auto &heat_flux1{rates_factory.get_heat_flow_in_axes1()};

                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};

                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const auto l{grid2D->to_linear(row, col)};
                            INFO("row: " << row << ", col: " << col);

                            // base RHS: temporal term
                            const auto base{capacity(row, col) / step * T_prev_col(row, col)};
#pragma region EAST-BOUNDARY
                            if (col == nr - 1ll)
                            {
                                // east boundary: depends on flow direction
                                const auto ext_col_pressure{overall_pressure(row, nr - 1ll)};
                                const auto ext_col_pressure_prev{overall_pressure(row, nr - 2ll)};
                                if (ext_col_pressure < ext_col_pressure_prev)
                                {
                                    // gas flows OUT: BC_II(0.0), rhs unchanged
                                    REQUIRE_THAT(rhs_T(l),
                                                 WithinRel(base, exact_tol));
                                }
                                else
                                {
                                    // gas flows IN: BC_I, rhs = geotherma(row)
                                    REQUIRE_THAT(rhs_T(l),
                                                 WithinRel(ctx.geotherma->operator()(row), exact_tol));
                                }
                                continue;
                            }
#pragma endregion
#pragma region SOUTH-BOUNDARY
                            if (row == 0ll)
                            {
                                // south boundary: BC_II adds inflow heat flux * T_inlet
                                // heat_flux1(0, col) -- flux at top face (row=0)
                                // positive flux means flow INTO the domain from top
                                const auto flux_in{std::max(0.0, heat_flux1(0ll, col))};
                                const auto T_inlet{history->temperature()};
                                REQUIRE_THAT(rhs_T(l),
                                             WithinRel(base + flux_in * T_inlet, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region NORTH-BOUNDARY
                            if (row == nz - 1ll)
                            {
                                // north boundary: BC_II adds outflow heat flux * geotherma(bottom)
                                const auto T_bottom{ctx.geotherma->log_vals.tail(1ll)(0ll)};
                                const auto flux_in{std::min(0.0, heat_flux1(grid_z.dual_size() - 1ll, col))};
                                REQUIRE_THAT(rhs_T(l),
                                             WithinRel(base + flux_in * T_bottom, exact_tol));
                                continue;
                            }
#pragma endregion
#pragma region INTERIOR-CELLS
                            // interior and west boundary (col=0, BC_II(0.0) — no change)
                            REQUIRE_THAT(rhs_T(l),
                                         WithinRel(base, exact_tol));
#pragma endregion
                        }
                    }
                }
#pragma endregion
            }
        }
    }
#pragma endregion

    // #pragma region REQUIRE-JT
    //                     //                 const auto &flux2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
    //                     //                 const auto &flux2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
    //                     //                 const auto &pressure{P};

    //                     //                 const auto JT_term{Properties::JT_FieldFactory::create_spatial(rates_factory)};

    //                     //                 const auto JT_temporal_term{Properties::JT_FieldFactory::create_temporal(rates_factory)};

    //                     //                 REQUIRE(JT_term.rows() == JT_temporal_term.rows());
    //                     //                 REQUIRE(JT_term.cols() == JT_temporal_term.cols());

    //                     //                 for (auto row{0ll}; row < JT_term.rows(); ++row)
    //                     //                 {
    //                     //                     {
    //                     //                         const auto col{0ll};
    //                     //                         REQUIRE_THAT(
    //                     //                             water.JT(nullptr, nullptr) * (flux2_pos(row, col) * (pressure(row, col)) +
    //                     //                                         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
    //                     //                             WithinRel(JT_term.value(row, col), tol));
    //                     //                     }
    //                     //                     for (auto col{1ll}; col < JT_term.cols() - 1ll; ++col)
    //                     //                     {
    //                     //                         // INFO("row: " << row << "col: " << col);
    //                     //                         // REQUIRE_THAT(
    //                     //                         //     water.JT(nullptr, nullptr)*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
    //                     //                         //         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
    //                     //                         //     WithinRel(JT_term.value(row, col), tol));

    //                     //                         INFO("row: " << row << "col: " << col);
    //                     //                         REQUIRE_THAT(
    //                     //                             water.JT(nullptr, nullptr) * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) +
    //                     //                                         flux2_neg(row, col + 1ll) * pressure(row, col + 1ll) -
    //                     //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
    //                     //                             WithinRel(JT_term.value(row, col), tol));
    //                     //                     }
    //                     //                     {
    //                     //                         const auto col{JT_term.cols() - 1ll};
    //                     //                         // REQUIRE_THAT(
    //                     //                         //     water.JT(nullptr, nullptr)*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
    //                     //                         //         flux2_neg(row, col + 1ll) * (-pressure(row, col))),
    //                     //                         //     WithinRel(JT_term.value(row, col), tol));

    //                     //                         REQUIRE_THAT(
    //                     //                             water.JT(nullptr, nullptr) * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) -
    //                     //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
    //                     //                             WithinRel(JT_term.value(row, col), tol));
    //                     //                     }

    //                     //                     {
    //                     //                         for (auto col{0ll}; col < left_margin; ++col)
    //                     //                             REQUIRE(JT_temporal_term.value(row, col) == 0.0);
    //                     //                     }
    //                     //                     {
    //                     //                         for (auto col{left_margin}; col < JT_temporal_term.cols(); ++col)
    //                     //                         {
    //                     //                             const auto ref{porosity(row) * water.adiabatic_factor(nullptr, nullptr) * grid2D->volume(row, col) *
    //                     //                                            (rates_factory.pressure_field->P->value(row, col) -
    //                     //                                             rates_factory.pressure_field->P_prev->value(row, col))};
    //                     //                             INFO("row: " << row << ", col: " << col);
    //                     //                             REQUIRE(ref == JT_temporal_term.value(row, col));
    //                     //                         }
    //                     //                     }
    //                     //                 }

    // #pragma endregion
    //                     break;
    //                 }
    //             }
    //         }
    //     }
    // #pragma endregion
}
