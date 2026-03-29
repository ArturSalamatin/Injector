#include <iostream>
#include <fstream>
#include <vector>
#include <memory>

#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>

#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasFluid.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp>

#include <Injector/Properties/Logs.hpp>

#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/set_is_permeable_stencils.hpp"
#include "includes/make_history.hpp"
#include "includes/make_pressure_field_manager.hpp"
#include "includes/make_temperature_field_manager.hpp"
#include "includes/make_well.hpp"
#include "includes/make_core_logs.hpp"
#include "includes/make_grid2D.hpp"
#include "includes/make_cross_flow.hpp"
#include "includes/make_geotherma.hpp"
#include "includes/make_gas.hpp"
#include "includes/get_completion.hpp"
#include "includes/IC_BC.hpp"

using namespace Catch;
using namespace Catch::Matchers;
using json = nlohmann::json;

using namespace std;
using namespace GPN;
using namespace GPN::Grids;
using namespace GPN::Completion;
using namespace GPN::GasHydrodynamic;
using namespace GPN::Logs;
using namespace GPN::CrossFlow;
using namespace GPN::GasWells::ResFlowProfileControl;
using namespace GPN::EqSolver;
using namespace GPN::EqSolver::State;

const RealType exact_tol{1e-12};
const RealType tol{1e-8};
const RealType pi{std::numbers::pi};

TEST_CASE("GasFlow_test")
{
    ifstream f("gasflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);
    data["history"]["control_type"] = "RFP";

    /*collector*/
    // hydrodynamic logs
    const auto porosity_stencils{transfer_to_eigen(data["collector"]["porosity"].get<VR>())};
    /*grid overall*/
    const auto grid2D{make_cylinder_grid2D(data)};
    const auto &grid_z{grid2D->first_coord()};
    const auto &grid_r{grid2D->second_coord()};
    const auto &cell_thickness{grid2D->first_coord().volumes()};
    /*grid collector*/
    const auto grid2D_rocks{make_cylinder_grid2D_rocks(grid2D)};
    constexpr auto left_margin{3ll};
    const auto &grid_rocks_z{grid2D_rocks->first_coord()};
    const auto &grid_rocks_r{grid2D_rocks->second_coord()};
    /*history*/
    const auto start_time{read_start_time(data)};
    const auto history{make_history_ptr(data)};
    /*collector*/
    /*hydro*/
    const auto core_logs{make_core_logs(data, grid_z)};
    const auto &is_permeable{core_logs.is_permeable};
    const auto &porosity{core_logs.porosity};
    const auto &permeability{core_logs.permeability};
    const auto &ext_pressure{core_logs.ext_pressure};
    /*completion*/
    const auto extr_completion{get_extr_completion(data)};
    /*heat*/
    const auto core_heat_logs{make_core_heat_logs(data, core_logs)};
    const auto &solid_density{core_heat_logs.solid_density};
    const auto &solid_specific_heatcapacity{core_heat_logs.solid_specific_heatcapacity};
    const auto &solid_heat_conductivity{core_heat_logs.solid_heat_conductivity};
    const auto &solid_vol_heatcapacity{core_heat_logs.solid_vol_heatcapacity};
    /*temperature container*/
    const auto geotherma{make_geotherma_uptr(data, grid_z)};
    auto initial_temperature_ptr{make_temperature_field_ptr(data, geotherma, grid2D)};
    auto initial_temperature{*initial_temperature_ptr};
    auto &overall_temperature{initial_temperature.cur_state};
    auto collector_temperature{grid2D_rocks->map(overall_temperature)};
    /*pressure container*/
    auto initial_pressure_ptr{make_pressure_field_ptr(data, ext_pressure, grid2D)};
    auto initial_pressure{*initial_pressure_ptr};
    auto &overall_pressure{initial_pressure.cur_state};
    auto collector_pressure{grid2D_rocks->map(overall_pressure)};
    /*cross flows*/
    const auto cross_flows{make_cross_flow(data, core_logs)};

#pragma region POINT-GAS
    {
        /*fluid*/
        const PhasePointProperties::PointGas gas{make_point_gas(data)};
        /*collector data factory*/
        const CollectorDataFactory<
            PhasePointProperties::PointGas, GPN::Grids::CylinderGridRock>
            collector_data_factory{
                gas, core_logs, grid2D_rocks,
                overall_temperature, overall_pressure};
        const auto &collector_porosity_field{collector_data_factory.porosity_field()};
        const auto &collector_permeability_field{collector_data_factory.permeability_field()};
        const auto &collector_permeability_face_area_axes2{collector_data_factory.permeability_face_area_axes2()};
        /*collector heat data factory*/
        const CollectorHeatDataFactory<
            PhasePointProperties::PointGas, StructuredCylinderGrid2DAxisymmetric>
            collector_heat_data_factory{
                gas, core_logs, core_heat_logs, extr_completion, grid2D,
                overall_temperature, overall_pressure};
        /*well*/
        const auto well{
            make_well<GasWells::ResFlowProfileControl::
                          WellReservoirFlowProfileControl>(
                core_logs, cross_flows,
                history, gas, grid2D_rocks,
                overall_temperature, overall_pressure)};
        /*pressure field*/
        auto ptr_pressure_field{
            make_pressure_field_manager<GasHydrodynamic::
                                            CompressibleGasField>(
                start_time, collector_data_factory,
                well, history, grid2D_rocks,
                overall_temperature, overall_pressure)};
        using CompressibleGasField_t = std::decay_t<decltype(*ptr_pressure_field)>;
        auto &pressure_field{*ptr_pressure_field};
        /*rates field factory*/
        auto ptr_rates_factory{
            make_rates_field_manager<GasFaceProperties::
                                         CompressibleGasRatesFactory>(
                ptr_pressure_field,
                grid2D_rocks, well, history, gas)};
        using GasRatesFactory_t = std::decay_t<decltype(*ptr_rates_factory)>;
        auto &rates_factory{*ptr_rates_factory};
        /*temperature boundary conditions*/
        const GPN::Heat::HeatBC bc{
            grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasField_t,
                GasRatesFactory_t>>(
                history, ptr_rates_factory, *geotherma, grid2D),
            ptr_rates_factory};
        /*temperature field manager*/
        auto ptr_temperature_field{
            make_temperature_field_manager(
                start_time, collector_heat_data_factory,
                ptr_rates_factory, bc, history, grid2D,
                overall_temperature, overall_pressure)};
        auto &temperature_field{*ptr_temperature_field};

        const auto &time_intervals{history->time_steps};
        const auto numerical_step{read_minor_step(data)};
        RealType cur_time{start_time};
        for (auto t_step{0ll}; t_step < static_cast<ptrdiff_t>(history->time_steps.size()); ++t_step)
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
                rates_factory.set_flow_field(cur_time, step,
                                             overall_temperature,
                                             overall_pressure);

#pragma region TEST-PRESSURE-MATRIX
                {
                    const auto &A{pressure_field.get_solver()->get_problem_matrix()};
                    const auto medium_compressibility{collector_data_factory.medium_compressibility_field()};
                    REQUIRE(medium_compressibility == 0.0);

                    const auto nz{grid_rocks_z.mesh_size()};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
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
                                    const auto val{
                                        grid2D_rocks->volume(row, col) *
                                            medium_compressibility / step +
                                        2.0 * pi * k * h * gas.K(nullptr, nullptr) *
                                            (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

                                    INFO("row: " << row << ", col: " << ", ratio: " << A.coeff(l, idx) / val / pi / 2.0);
                                    REQUIRE_THAT(A.coeff(l, idx),
                                               WithinRel(val, exact_tol));
                                }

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
                                // col == 0 in collector == col == left_margin in overall grid
                                const auto col{0ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                const auto temp{(overall_temperature(row, left_margin) + overall_temperature(row, left_margin + 1ll)) / 2};
                                const auto pres{(P(row, left_margin) + P(row, left_margin + 1ll)) / 2};
                                const auto K{gas.K(temp, pres)};
                                // R_0 = -mass_rfp(row)        <- sandface flux (boundary condition)
                                //       + kh(row,0)*K*(P_0 - P_1)  <- flux to right neighbour
                                const auto R{
                                    -mass_rfp(row) +
                                    kh(row, 0ll) * K * (collector_pressure(row, 0ll) - collector_pressure(row, 1ll))};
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
                                // Dirichlet: P == ext_pressure, already REQUIREed in TEST-PRESSURE
                                const auto col{grid_rocks_r.mesh_size() - 1ll};
                                const auto l{grid2D_rocks->to_linear(row, col)};
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE_THAT(collector_pressure(row, col),
                                           WithinRel(ext_pressure(row), exact_tol));
                            }
#pragma endregion
                        }
                        else
                        {
                            // impermeable: no flow, pressure == ext_pressure everywhere
                            for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                            {
                                INFO("row: " << row << ", col: " << col);
                                REQUIRE(collector_pressure(row, col) == ext_pressure(row));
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
                        const auto p_ex{ext_pressure(row)};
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
                                REQUIRE(r_sandface == extr_completion.sandface_radius(row));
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
                                                       ext_pressure(row) - mass_rate /
                                                                               (2.0 * pi * k * h * K) *
                                                                               std::log(r / r_ext),
                                                       tol));
                                    else
                                        REQUIRE_THAT(P(row, col),
                                                   WithinRel(
                                                       ext_pressure(row) - mass_rate /
                                                                               (2.0 * pi * k * h * K) *
                                                                               std::log(r / r_ext),
                                                       tol));
                                }
                            }
                            {
                                auto col{grid_r.mesh_size() - 1ll};
                                REQUIRE(P(row, col) == ext_pressure(row));
                            }
                            // outside the cement
                            // multiply A by collector_pressure to obtain rhs vector
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
                                REQUIRE(
                                    P(row, col) == ext_pressure(row));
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

                        if (core_logs.is_permeable(row) == 1.0)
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
                                const auto K{gas.K(temp, pres)};
                                const auto r{grid_r.mesh_nodes(col)};
                                const auto ref_mass_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r / r_sandface)};
                                const auto mass_rate{mass_rfp(row)};
                                {
                                    INFO("row: " << row << ", col: " << col << ", volume_rate: " << mass_rate << "\npressure: " << P.row(row).leftCols(5ll) - ext_pressure(row));
                                    REQUIRE_THAT(ref_mass_rate,
                                               WithinRel(
                                                   mass_rate,
                                                   tol));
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
                        const auto &porosity{collector_heat_data_factory.porosity_field().values()};
                        // col=0: всегда 1.0 (только флюид внутри трубы)
                        // col=1: всегда 0.0 (кожух+кольцевое пространство+колонна)
                        // col=2: всегда 0.0 (цемент)
                        // col>=3: значение из лога core_logs.porosity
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
                                               WithinRel(core_logs.porosity(row), exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-SOLID-VOL-HEATCAPACITY
                    {
                        const auto &solid_C{collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        // col=0: не используется (porosity=1), но задано как solid_vol_heatcapacity из лога
                        // col=1: casing_volumetric_heat_capacity * casing_area / face_area_axes1(1)
                        // col=2: cement_volumetric_heat_capacity()
                        // col>=3: solid_vol_heatcapacity из лога
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto casing_C{extr_completion.casing_volumetric_heat_capacity()};
                        const auto casing_area{extr_completion.casing_area()};
                        const auto cement_C{extr_completion.cement_volumetric_heat_capacity()};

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
                                               WithinRel(core_heat_logs.solid_vol_heatcapacity(row),
                                                         exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-CAPACITY
                    {
                        const auto &capacity{collector_heat_data_factory.heatcapacity_field()};
                        const auto &medium_C{collector_heat_data_factory.medium_vol_heatcapacity_field()};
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
                        const auto medium_C{collector_heat_data_factory.medium_vol_heatcapacity_field()};
                        const auto porosity{collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto fluid_C_field{collector_heat_data_factory.fluid_vol_heatcapacity_field()};

                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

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
                        const auto &solid_lam1{collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        // col=0: solid_heat_conductivity из лога (не используется, porosity=1)
                        // col=1: integral_vertical_casing_heat_conductivity * casing_area / face_area_axes1(1)
                        // col=2: integral_vertical_cement_heat_conductivity * cement_area / face_area_axes1(2)
                        // col>=3: solid_heat_conductivity из лога
                        const auto face_area_1{grid2D->face_area_axes1(1ll)};
                        const auto face_area_2{grid2D->face_area_axes1(2ll)};
                        const auto casing_lam{extr_completion.integral_vertical_casing_heat_conductivity()};
                        const auto casing_area{extr_completion.casing_area()};
                        const auto cement_lam{extr_completion.integral_vertical_cement_heat_conductivity()};
                        const auto cement_area{extr_completion.cement_area()};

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
                                               WithinRel(core_heat_logs.solid_heat_conductivity(row),
                                                         exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-SOLID-LAM2
                    {
                        const auto &solid_lam2{collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
                        // col=0: значение из лога (задаётся как 1.0 после исправления бага)
                        // col=1: значение из лога (нет специальной обработки)
                        // col=2: sandface.heat_conductivity() (внешняя граница цемента)
                        // col>=3: solid_heat_conductivity из лога
                        const auto &sandface{extr_completion.back()};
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
                                               WithinRel(core_heat_logs.solid_heat_conductivity(row),
                                                         exact_tol));
                            }
                        }
                    }
#pragma endregion

#pragma region TEST-D1
                    {
                        const auto &D1{collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &porosity{collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        // medium lambda в каждой ячейке для axes1
                        GridNodeValues2D lam_medium(nz, nr);
                        // коэффициент для col=0: flow area / face_area_axes1(0)
                        const auto flow_area_correction{
                            (extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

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
                        const auto &D2{collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &porosity{collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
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
                        // R_CylCoord::face_interpolator:
                        // 1 / (log(xMid/xL)/valL + log(xR/xMid)/valR)
                        // умножить на face_area_axes2(row) = z_volumes(row) * 2*pi
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < sz2; ++col)
                            {
                                INFO("D2 row: " << row << ", col: " << col);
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
                                const auto face_area{grid_z_ax.volumes()(row) * 2.0 * pi};
                                const auto expected{face_lam * face_area};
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
                        const auto capacity{collector_heat_data_factory.heatcapacity_field()};
                        const auto porosity{collector_heat_data_factory.porosity_field().values()};
                        const auto solid_C{collector_heat_data_factory.solid_vol_heatcapacity_field().values()};
                        const auto fluid_C_base{gas.volumetric_heat_capacity(nullptr, nullptr)};
                        const auto volumes{grid2D->volumes()};
                        const Eigen::ArrayX<GPN::RealType> flow_area_correction{
                            (extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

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
                        const auto &D1{collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                        const auto &porosity{collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam1{collector_heat_data_factory.solid_heat_conductivity_axes1.values()};
                        const auto lam_fluid{gas.heat_conductivity};
                        const auto &grid_z_ax{grid2D->first_coord()};
                        const auto &grid_r_ax{grid2D->second_coord()};

                        // medium lambda в каждой ячейке для axes1
                        const Eigen::ArrayX<GPN::RealType> lam_flow_area_correction{
                            (extr_completion.flow().area() / grid2D->face_area_axes1(0ll)).eval()};

                        GridNodeValues2D lam_medium(nz, nr);
                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < nr; ++col)
                            {
                                const auto lam_fluid_col{
                                    col == 0ll
                                        ? lam_fluid(row,col) * lam_flow_area_correction(row)
                                        : lam_fluid(row,col)};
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
                        const auto &D2{collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};
                        const auto &porosity{collector_heat_data_factory.porosity_field().values()};
                        const auto &solid_lam2{collector_heat_data_factory.solid_heat_conductivity_axes2.values()};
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

                        // col=0: infinity -> после интерполяции грань col=0->1 даст конечное
                        // для col=0 (ось симметрии): infinity в lam_medium
                        for (auto row{0ll}; row < nz; ++row)
                            lam_medium(row, 0ll) = std::numeric_limits<RealType>::infinity();

                        for (auto row{0ll}; row < nz; ++row)
                        {
                            for (auto col{0ll}; col < sz2; ++col) // внутренние грани по r
                            {
                                INFO("D2 row: " << row << ", col: " << col);
                                // гармоническая интерполяция по R (R_CylCoord)
                                const auto xL{grid_r_ax.mesh_nodes(col)};
                                const auto xR{grid_r_ax.mesh_nodes(col + 1ll)};
                                const auto xMid{grid_r_ax.dual_nodes(col + 1ll)};
                                const auto valL{lam_medium(row, col)};
                                const auto valR{lam_medium(row, col + 1ll)};
                                // R_CylCoord::face_interpolator:
                                // 1 / (log(xMid/xL)/valL + log(xR/xMid)/valR)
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
                                // умножаем на площадь грани: z_volume(row) * 2*pi
                                const auto face_area{grid_z_ax.volumes()(row) * 2.0 * pi};
                                const auto expected{face_lam * face_area};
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
                    const auto &capacity{collector_heat_data_factory.heatcapacity_field()};

                    const auto &D1{collector_heat_data_factory.directed_laplace_factor<FaceValueAxes1>()};
                    const auto &D2{collector_heat_data_factory.directed_laplace_factor<FaceValueAxes2>()};

                    const auto &q1_pos{rates_factory.get_heat_flow_in_axes1_pos()};
                    const auto &q1_neg{rates_factory.get_heat_flow_in_axes1_neg()};
                    const auto &q2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                    const auto &q2_neg{rates_factory.get_heat_flow_in_axes2_neg()};

                    const auto nz{grid_z.mesh_size()};
                    const auto nr{grid_r.mesh_size()};
                    const auto sz1{nz - 1ll};
                    const auto sz2{nr - 1ll};

                    // внешний двойной цикл: перебираем все ячейки сетки
                    // каждая ячейка (row, col) соответствует строке l матрицы
                    for (auto row{0ll}; row < nz; ++row)
                    {
                        for (auto col{0ll}; col < nr; ++col)
                        {
                            const auto l{grid2D->to_linear(row, col)};

                            if (col == nr - 1ll)
                            {
                                // определяем тип BC на east boundary
                                const auto p_ext{overall_pressure(row, nr - 1ll)};
                                const auto p_prev{overall_pressure(row, nr - 2ll)};
                                const bool is_type_I{p_ext >= p_prev}; // газ втекает

                                for (auto row_idx{0ll}; row_idx < nz; ++row_idx)
                                {
                                    for (auto col_idx{0ll}; col_idx < nr; ++col_idx)
                                    {
                                        const auto idx{grid2D->to_linear(row_idx, col_idx)};
                                        const auto actual{A_T.coeff(l, idx)};
                                        INFO("EAST BC row: " << row << ", col: " << col
                                                             << ", row_idx: " << row_idx << ", col_idx: " << col_idx);

                                        if (is_type_I)
                                        {
                                            // set_type_I: диагональ = 1.0, все остальные = 0.0
                                            if (row_idx == row && col_idx == col)
                                                REQUIRE_THAT(actual, WithinRel(1.0, exact_tol));
                                            else
                                                REQUIRE(actual == 0.0);
                                        }
                                        else
                                        {
                                            // BC_II: строка не перезаписывается,
                                            // проверяем как обычную внутреннюю ячейку
                                            // (только без правого соседа col+1)
                                            // ... обычные проверки без ветки RIGHT-AXES2-NEIGHBOUR
                                        }
                                    }
                                }
                                continue;
                            }

                            // внутренний двойной цикл: перебираем все столбцы строки l
                            // каждый столбец idx соответствует ячейке (row_idx, col_idx)
                            for (auto row_idx{0ll}; row_idx < nz; ++row_idx)
                            {
                                for (auto col_idx{0ll}; col_idx < nr; ++col_idx)
                                {
                                    const auto idx{grid2D->to_linear(row_idx, col_idx)};
                                    const auto actual{A_T.coeff(l, idx)};
                                    INFO("row: " << row << ", col: " << col
                                                 << ", row_idx: " << row_idx << ", col_idx: " << col_idx);

                                    if (row_idx == row && col_idx == col)
                                    {
#pragma region MAIN-DIAGONAL
                                        // главная диагональ: temporal + все четыре грани
                                        RealType diag{capacity(row, col) / step};

                                        // нижняя грань по z (row+1)
                                        if (row < sz1)
                                            diag += D1(row, col) - q1_neg(row + 1ll, col);
                                        // верхняя грань по z (row)
                                        if (row > 0ll)
                                            diag += D1(row - 1ll, col) + q1_pos(row, col);
                                        // правая грань по r (col+1)
                                        if (col < sz2)
                                            diag += D2(row, col) - q2_neg(row, col + 1ll);
                                        // левая грань по r (col)
                                        if (col > 0ll)
                                            diag += D2(row, col - 1ll) + q2_pos(row, col);

                                        if (std::abs(diag) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(diag, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(diag, exact_tol));
#pragma endregion
                                    }
                                    else if (row_idx == row - 1ll && col_idx == col)
                                    {
#pragma region UPPER-AXES1-NEIGHBOUR
                                        // верхний сосед по z: (row-1, col)
                                        // коэффициент = -pos_axes1(row-1, col)
                                        const RealType val{-(D1(row - 1ll, col) + q1_pos(row, col))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else if (row_idx == row + 1ll && col_idx == col)
                                    {
#pragma region LOWER-AXES1-NEIGHBOUR
                                        // нижний сосед по z: (row+1, col)
                                        // коэффициент = -neg_axes1(row, col)
                                        const RealType val{-(D1(row, col) - q1_neg(row + 1ll, col))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else if (row_idx == row && col_idx == col - 1ll)
                                    {
#pragma region LEFT-AXES2-NEIGHBOUR
                                        // левый сосед по r: (row, col-1)
                                        // коэффициент = -pos_axes2(row, col-1)
                                        const RealType val{-(D2(row, col - 1ll) + q2_pos(row, col))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else if (row_idx == row && col_idx == col + 1ll)
                                    {
#pragma region RIGHT-AXES2-NEIGHBOUR
                                        // правый сосед по r: (row, col+1)
                                        // коэффициент = -neg_axes2(row, col)
                                        const RealType val{-(D2(row, col) - q2_neg(row, col + 1ll))};
                                        if (std::abs(val) < tol)
                                            REQUIRE_THAT(actual, WithinAbs(val, tol));
                                        else
                                            REQUIRE_THAT(actual, WithinRel(val, exact_tol));
#pragma endregion
                                    }
                                    else
                                    {
#pragma region ZERO-ELEMENTS
                                        // все остальные элементы строки должны быть нулём
                                        REQUIRE(actual == 0.0);
#pragma endregion
                                    }
                                }
                            }
                        }
                    }
                }
#pragma endregion
#pragma region TEST-TEMPERATURE-RHS
                {
                    const auto &T_solver{temperature_field.get_solver()};
                    const auto &rhs_T{T_solver->rhs};
                    const GridNodeValues2D capacity{collector_heat_data_factory.heatcapacity_field()};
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
                                               WithinRel(geotherma->operator()(row), exact_tol));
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
                                const auto T_bottom{geotherma->log_vals.tail(1ll)(0ll)};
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

    // #pragma region FIELD-GAS
    //     {
    //         // make fluid
    //         const PhaseFieldProperties::FieldGas gas{make_field_gas(data)};

    //         const GasProperties::Rocks::RocksProps<std::decay_t<decltype(*grid2D_rocks)>>
    //             rock_field_props{
    //                 core_logs,
    //                 gas,
    //                 grid2D_rocks};

    //         // const GasLogs::Rocks::HeatLogs heat_logs{
    //         //     solid_density_stencils,
    //         //     solid_specific_heatcapacity_stencils,
    //         //     solid_heatconductivity_stencils,
    //         //     porosity_stencils,
    //         //     gas,
    //         //     grid_z};

    //         // GasProperties::Rocks::HeatProps heat_props{
    //         //     heat_logs, grid2D};
    //         // heat_props.apply_well(extr_completion);

    //         // GasFaceProperties::Rocks::HeatFaceProps heat_face_props{
    //         //     heat_props, grid2D};
    //         // heat_face_props.apply_well(extr_completion);

    //         std::unique_ptr<const Logs::Geotherma> geotherma{
    //             make_unique<Logs::Geotherma>(
    //                 make_geotherma(data, grid_z))};

    //         const shared_ptr<History> history{
    //             make_shared<History>(make_history(data))};

    //         // initial condition
    //         const auto initial_temperature_ptr{
    //             std::make_shared<EqSolver::State::State2D>(
    //                 GPN::ICFactory(start_time, grid2D, *geotherma))};
    //         const auto initial_state{*initial_temperature_ptr};

    //         const auto well{
    //             make_well<GasWells::ResFlowProfileControl::
    //                           WellReservoirFlowProfileControl>(
    //                 core_logs, cross_flows,
    //                 history, gas, grid2D_rocks,
    //                 overall_temperature, overall_pressure)};

    //         auto ptr_pressure_field{
    //             make_pressure_field_manager<GasHydrodynamic::
    //                                             CompressibleGasField>(
    //                 start_time, gas, rock_field_props,
    //                 well, history, grid2D_rocks,
    //                 overall_temperature, overall_pressure)};
    //         using CompressibleGasField_t = decltype(*ptr_pressure_field);
    //         auto &pressure_field{*ptr_pressure_field};

    //         // rates field factory
    //         auto ptr_rates_factory{
    //             make_rates_field_manager<GasFaceProperties::
    //                                          CompressibleGasRatesFactory>(
    //                 ptr_pressure_field,
    //                 grid2D_rocks, well, history, gas,
    //                 overall_temperature, overall_pressure)};
    //         using GasRatesFactory_t = std::decay_t<decltype(*ptr_rates_factory)>;
    //         auto &rates_factory{*ptr_rates_factory};
    //         // boundary conditions
    //         const GPN::Heat::HeatBC bc{
    //             grid2D,
    //             std::make_shared<GPN::FunctorBC<
    //                 History,
    //                 CompressibleGasField_t,
    //                 GasRatesFactory_t>>(
    //                 history, ptr_rates_factory, *geotherma, grid2D),
    //             ptr_rates_factory};

    //         const auto mu{gas.viscosity};
    //         const auto rho{gas.density};
    //         const auto r_sandface{grid_rocks_r.dual_front()};
    //         REQUIRE(r_sandface == grid_r.dual_nodes(3ll));
    //         const auto &time_intervals{history->time_steps};
    //         const auto numerical_step{read_minor_step(data)};
    //         RealType cur_time{start_time};
    //         ptrdiff_t counter{0ll};

    //         for (auto t_step{0ll}; t_step < history->time_steps.size(); ++t_step)
    //         {
    //             history->advance();

    //             const auto internal_step_count{
    //                 static_cast<size_t>(
    //                     std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
    //             const RealType step{time_intervals[t_step] / internal_step_count};
    //             const auto record{history->get_current_record()};

    //             for (auto id{0ull}; id < internal_step_count; ++id, cur_time += step)
    //             {
    //                 while (true)
    //                 {
    //                     const auto t{cur_time + step};
    //                     const auto collector_pressure_prev{ptr_pressure_field->get_rock_pressure()};
    //                     REQUIRE(collector_pressure_prev.rows() == grid_rocks_z.mesh_size());
    //                     REQUIRE(collector_pressure_prev.cols() == grid_rocks_r.mesh_size());
    //                     // const auto &P_prev{pressure_field.current_pressure().values()};
    //                     const auto collector_pressure{ptr_pressure_field->get_rock_pressure()};
    //                     const auto &overall_pressure{ptr_pressure_field->current_pressure().values()};
    //                     const auto &overall_temperature{initial_state.cur_state};
    //                     pressure_field.set_temperature_field(cur_time, overall_temperature);
    //                     rates_factory.set_flow_field(cur_time, step,
    //                                                  overall_temperature,
    //                                                  overall_pressure);

    //                     const RealType mass_Q{well->RFP().sum()};
    //                     REQUIRE(collector_pressure.rows() == grid_rocks_z.mesh_size());
    //                     REQUIRE(collector_pressure.cols() == grid_rocks_r.mesh_size());
    // #pragma region VERIFY-PRESSURE-PROBLEM-MATRIX
    // //                 {
    // //                     const auto &A{pressure_field.get_solver()->get_problem_matrix()};

    // //                     const auto nz{grid_rocks_z.mesh_size()};
    // //                     for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
    // //                     {
    // //                         bool flag{(is_permeable(row) == 1.0) || (is_permeable(row) == 0.0)};
    // //                         REQUIRE(flag);
    // #pragma region VERIFY-PERMEABLE-LAYERS
    // //                         if (is_permeable(row) == 1.0)
    // //                         {
    // #pragma region SANDFACE-BOUNDARY
    // //                             {
    // //                                 const auto col{0ll};
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 for (auto idx{0ll}; idx < l; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 {
    // //                                     const auto idx{l};
    // //                                     const auto val{
    // //                                         grid2D_rocks->volume(row, col) *
    // //                                             medium_compressibility_field.value(row, col) / step +
    // //                                         2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
    // //                                             (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

    // //                                     REQUIRE_THAT(A.coeff(l, idx),
    // //                                                WithinRel(val, exact_tol));
    // //                                 }

    // //                                 for (auto idx{l + 1ll}; idx < l + nz; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 {
    // //                                     const auto idx{l + nz};
    // //                                     const auto val{
    // //                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
    // //                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

    // //                                     REQUIRE_THAT(A.coeff(l, idx),
    // //                                                WithinRel(val, exact_tol));
    // //                                 }

    // //                                 for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                             }
    // #pragma endregion
    // //                             for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
    // //                             {
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 for (auto idx{0ll}; idx < l - nz; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 {
    // //                                     const auto idx{l - nz};
    // //                                     const auto val{
    // //                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
    // //                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

    // //                                     REQUIRE_THAT(A.coeff(l, idx),
    // //                                                WithinRel(val, exact_tol));
    // //                                 }
    // //                                 for (auto idx{l - nz + 1ll}; idx < l; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);

    // //                                 const auto val{
    // //                                     grid2D_rocks->volume(row, col) *
    // //                                         medium_compressibility_field.value(row, col) / step +
    // //                                     2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
    // //                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)) +
    // //                                          1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

    // //                                 REQUIRE_THAT(A.coeff(l, l),
    // //                                            WithinRel(val, exact_tol));

    // //                                 for (auto idx{l + 1ll}; idx < l + nz; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 {
    // //                                     const auto idx{l + nz};
    // //                                     const auto val{
    // //                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
    // //                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
    // //                                     REQUIRE_THAT(A.coeff(l, idx),
    // //                                                WithinRel(val, exact_tol));
    // //                                 }
    // //                                 for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                             }
    // #pragma region EXTERNAL-DOMAIN-BOUNDARY
    // //                             {
    // //                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 for (auto idx{0ll}; idx < l; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 REQUIRE(A.coeff(l, l) == 1.0);
    // //                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                             }
    // #pragma endregion
    // //                         }
    // #pragma endregion
    // // #pragma region VERIFY-NON_PERMEABLE-LAYERS
    // //                         else
    // //                         {
    // //                             for (auto col{0ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
    // //                             {
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 for (auto idx{0ll}; idx < l; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 REQUIRE_THAT(A.coeff(l, l),
    // //                                            WithinRel(grid2D_rocks->volume(row, col) / step, exact_tol));
    // //                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                             }
    // #pragma region EXTERNAL-DOMAIN-BOUNDARY
    // //                             {
    // //                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 for (auto idx{0ll}; idx < l; ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                                 REQUIRE(A.coeff(l, l) == 1.0);
    // //                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
    // //                                     REQUIRE(A.coeff(l, idx) == 0.0);
    // //                             }
    // #pragma endregion
    // //                         }
    // #pragma endregion
    //                     //                     }
    //                     //                 }

    // #pragma region VERIFY-PRESSURE-PROBLEM-RHS
    // //                 {
    // //                     const auto &rhs{pressure_field.get_solver()->get_problem_rhs()};
    // //                     const auto rfp{well->RFP()};

    // //                     for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
    // //                     {
    // //                         if (is_permeable(row) == 1.0)
    // //                         {
    // //                             {
    // //                                 const auto col{0ll};
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 const auto val{collector_pressure_prev(row, col) * grid2D_rocks->volume(row, col) *
    // //                                                    medium_compressibility_field.value(row, col) / step +
    // //                                                rfp(row)};
    // //                                 REQUIRE_THAT(rhs(l),
    // //                                            WithinRel(val, exact_tol));
    // //                             }
    // //                             for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
    // //                             {
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 const auto val{collector_pressure_prev(row, col) * grid2D_rocks->volume(row, col) *
    // //                                                medium_compressibility_field.value(row, col) / step};
    // //                                 INFO("row: " << row << ", col: " << col << ", l: " << l);
    // //                                 REQUIRE_THAT(rhs(l),
    // //                                            WithinRel(val, exact_tol));
    // //                             }
    // //                             {
    // //                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 REQUIRE(rhs(l) == ext_pressure(row));
    // //                             }
    // //                         }
    // //                         else
    // //                         {
    // //                             for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
    // //                             {
    // //                                 const auto l{grid2D_rocks->to_linear(row, col)};
    // //                                 REQUIRE(rhs(l) == 0.0);
    // //                                 REQUIRE(rhs(l) == ext_pressure(row));
    // //                             }
    // //                         }
    // //                     }
    // //                 }
    // #pragma endregion

    //                     const auto mass_rfp{well->RFP()};
    // #pragma region REQUIRE-PRESSURE
    //                     const auto &P{pressure_field.current_pressure().values()};
    //                     REQUIRE(mass_rfp.rows() == grid_z.mesh_size());
    //                     for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
    //                     {
    //                         const auto volume_rate{mass_rfp(row)};
    //                         const auto p_ex{ext_pressure(row)};
    //                         const auto h{grid_z.control_volumes(row)};
    //                         const auto k{permeability(row)};
    //                         // pressure is const inside completion
    //                         for (auto col{0ll}; col < 2ll; ++col)
    //                             REQUIRE(P(row, col) == P(row, 2ll));
    //                         if (is_permeable(row) == 1.0)
    //                         {     // in permeable layers
    //                             { // in the cement
    //                                 // K = rho/mu
    //                                 auto col{2ll};
    //                                 REQUIRE(grid_r.dual_nodes(col + 1ll) == r_sandface);
    //                                 const PointTD::T temp{(initial_state(row, col) + initial_state(row, col + 1ll)) / 2};
    //                                 const PointTD::P pres{collector_pressure(row, 0ll)};
    //                                 const RealType K{gas.K(temp, pres)};
    //                                 const RealType density{gas.density(temp, pres)};
    //                                 REQUIRE(K == density / mu(temp, pres));
    //                                 INFO("col: " << col);
    //                                 REQUIRE_THAT(P(row, col),
    //                                            WithinRel(
    //                                                P(row, col + 1ll) + mass_rfp(row) /
    //                                                                        (2.0 * pi * k * h * K) *
    //                                                                        std::log(grid_r.mesh_nodes(3ll) / r_sandface),
    //                                                tol));
    //                             }
    //                             { // in layers for incompressible fluid
    //                                 // K = rho/mu
    //                                 for (auto col{3ll}; col < grid_r.mesh_size() - 1ll; ++col)
    //                                 {
    //                                     const auto r_ext{grid_r.mesh_back()};
    //                                     const auto r{grid_r.mesh_nodes(col)};
    //                                     const PointTD::T temp{(initial_state(row, col) + initial_state(row, col + 1ll)) / 2};
    //                                     const PointTD::P pres{collector_pressure(row, 0ll)};
    //                                     const auto K{gas.K(temp, pres)};
    //                                     INFO("col: " << col);
    //                                     if (std::abs(P(row, col)) < 1e-10)
    //                                         REQUIRE_THAT(P(row, col),
    //                                                    WithinAbs(
    //                                                        ext_pressure(row) - mass_rfp(row) /
    //                                                                                (2.0 * pi * k * h * K) *
    //                                                                                std::log(r / r_ext),
    //                                                        tol));
    //                                     else
    //                                         REQUIRE_THAT(P(row, col),
    //                                                    WithinRel(
    //                                                        ext_pressure(row) - mass_rfp(row) /
    //                                                                                (2.0 * pi * k * h * K) *
    //                                                                                std::log(r / r_ext),
    //                                                        tol));
    //                                 }
    //                             }
    //                             {
    //                                 auto col{grid_r.mesh_size() - 1ll};
    //                                 REQUIRE(P(row, col) == ext_pressure(row));
    //                             }
    //                             // outside the cement
    //                             // multiply A by collector_pressure to obtain rhs vector
    //                         }
    //                         else
    //                         {
    //                             for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
    //                                 REQUIRE(
    //                                     P(row, col) == ext_pressure(row));
    //                         }
    //                     }
    // #pragma endregion
    // #pragma region REQUIRE-RATES
    //                     const auto heat_flux1{
    //                         (rates_factory.get_heat_flow_in_axes1_neg() +
    //                          rates_factory.get_heat_flow_in_axes1_pos())
    //                             .eval()};
    //                     const auto mass_flux1{
    //                         rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
    //                     REQUIRE(heat_flux1.rows() == grid_z.dual_size());
    //                     REQUIRE(heat_flux1.cols() == grid_r.mesh_size());
    //                     const auto heat_flux2{
    //                         (rates_factory.get_heat_flow_in_axes2_neg() +
    //                          rates_factory.get_heat_flow_in_axes2_pos())
    //                             .eval()};
    //                     const auto mass_flux2{
    //                         rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

    //                     REQUIRE(heat_flux2.rows() == grid_z.mesh_size());
    //                     REQUIRE(heat_flux2.cols() == grid_r.dual_size());
    //                     const auto mass_wfp{well->WFP()};
    //                     REQUIRE(mass_wfp.rows() == grid_z.mesh_size());
    //                     REQUIRE_THAT(mass_wfp.sum(), WithinRel(mass_Q, exact_tol));
    //                     REQUIRE_THAT(mass_rfp.sum(), WithinRel(mass_wfp.sum(), exact_tol));
    //                     const auto cement_flow{well->verticle_cement_flow()};
    //                     REQUIRE(cement_flow.rows() == grid_z.dual_size());
    //                     const auto well_flow{well->verticle_well_flow()};
    //                     REQUIRE(well_flow.rows() == grid_z.dual_size());
    //                     RealType well_loss_cum_sum{0.0};
    // #pragma region HORIZONTAL-RATES
    //                     for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
    //                     {
    //                         const auto k{permeability(row)};
    //                         const auto h{grid_z.volume(row)};

    //                         if (core_logs.is_permeable(row) == 1.0)
    //                         { // REQUIRE horizontal rates in permeable layer
    //                             {
    //                                 const auto col{0ll};
    //                                 REQUIRE(mass_flux2(row, col) == 0.0);
    //                                 REQUIRE(heat_flux2(row, col) == 0.0);
    //                             }
    //                             {
    //                                 for (auto col{1ll}; col < left_margin; ++col)
    //                                 {
    //                                     // temperature at the face boundary
    //                                     const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
    //                                     // pressure at the face boundary
    //                                     const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
    //                                     const auto C{gas.specific_heat_capacity(temp, pres)};
    //                                     REQUIRE(mass_flux2(row, col) == mass_wfp(row));
    //                                     REQUIRE(heat_flux2(row, col) == C * mass_wfp(row));
    //                                 }
    //                             }
    //                             {
    //                                 const auto col{left_margin};
    //                                 // temperature at the face boundary
    //                                 const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
    //                                 // pressure at the face boundary
    //                                 const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
    //                                 // K = rho/mu
    //                                 const auto K{gas.K(temp, pres)};
    //                                 const auto r{grid_r.mesh_nodes(col)};
    //                                 const auto ref_mass_rate{
    //                                     -2.0 * pi * k * h * K *
    //                                     (P(row, col) - P(row, col - 1ll)) / std::log(r / r_sandface)};
    //                                 const auto mass_rate{mass_rfp(row)};
    //                                 {
    //                                     INFO("row: " << row << ", col: " << col);
    //                                     REQUIRE_THAT(ref_mass_rate,
    //                                                WithinRel(
    //                                                    mass_rate,
    //                                                    tol));
    //                                 }
    //                                 {
    //                                     INFO("row: " << row << ", col: " << col);
    //                                     REQUIRE_THAT(mass_flux2(row, col),
    //                                                WithinRel(mass_rate, tol));
    //                                 }
    //                                 // specific heat capacity of gas
    //                                 const auto C{gas.specific_heat_capacity(temp, pres)};
    //                                 REQUIRE_THAT(heat_flux2(row, col),
    //                                            WithinRel(C * mass_rate, tol));
    //                             }
    //                             for (auto col{left_margin + 1ll}; col < grid_r.dual_size() - 1ll; ++col)
    //                             {
    //                                 // temperature at the face boundary
    //                                 const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
    //                                 // pressure at the face boundary
    //                                 const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
    //                                 const auto K{gas.K(temp, pres)};
    //                                 REQUIRE(K == rho(temp, pres) / mu(temp, pres));
    //                                 const auto r{grid_r.mesh_nodes(col - 1ll)};
    //                                 const auto r_next{grid_r.mesh_nodes(col)};
    //                                 const auto C{gas.specific_heat_capacity(temp, pres)};
    //                                 const auto mass_ref_rate{
    //                                     -2.0 * pi * k * h * K *
    //                                     (P(row, col) - P(row, col - 1ll)) / std::log(r_next / r)};

    //                                 if (std::abs(mass_ref_rate) < tol)
    //                                 {
    //                                     INFO("row: " << row << ", col: " << col);
    //                                     REQUIRE_THAT(mass_flux2(row, col),
    //                                                WithinAbs(mass_ref_rate, tol));
    //                                     INFO("row: " << row << ", col: " << col);
    //                                     REQUIRE_THAT(mass_flux2(row, col),
    //                                                WithinAbs(mass_rfp(row), tol));
    //                                     REQUIRE_THAT(heat_flux2(row, col),
    //                                                WithinAbs(C * mass_ref_rate, tol));
    //                                 }
    //                                 else
    //                                 {
    //                                     {
    //                                         INFO("row: " << row << ", col: " << col);
    //                                         REQUIRE_THAT(mass_flux2(row, col),
    //                                                    WithinRel(mass_ref_rate, tol));
    //                                     }
    //                                     {
    //                                         INFO("row: " << row << ", col: " << col);
    //                                         REQUIRE_THAT(mass_flux2(row, col),
    //                                                    WithinRel(mass_rfp(row), tol));
    //                                     }
    //                                     {
    //                                         INFO("row: " << row << ", col: " << col);
    //                                         REQUIRE_THAT(heat_flux2(row, col),
    //                                                    WithinRel(C * mass_ref_rate, tol));
    //                                     }
    //                                 }
    //                             }
    //                             {
    //                                 const auto col{grid_r.dual_size() - 1ll};
    //                                 REQUIRE(mass_flux2(row, col) == 0.0);
    //                                 REQUIRE(heat_flux2(row, col) == 0.0);
    //                             }
    //                         }
    //                         else
    //                         { // REQUIRE horizontal rates in impermeable layers
    //                             {
    //                                 const auto col{0ll};
    //                                 REQUIRE(mass_flux2(row, col) == 0.0);
    //                                 REQUIRE(heat_flux2(row, col) == 0.0);
    //                             }
    //                             for (auto col{1ll}; col < left_margin; ++col)
    //                             {
    //                                 // temperature at the face boundary
    //                                 const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
    //                                 // pressure at the face boundary
    //                                 const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
    //                                 // specific heat capacity of gas
    //                                 const auto C{gas.specific_heat_capacity(temp, pres)};
    //                                 // this comes from cross flow data
    //                                 INFO("row: " << row << ", col: " << col);
    //                                 REQUIRE(mass_flux2(row, col) == mass_wfp(row));
    //                                 REQUIRE(heat_flux2(row, col) == C * mass_wfp(row));
    //                             }

    //                             for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
    //                             {
    //                                 INFO("row: " << row << ", col: " << col);
    //                                 REQUIRE(mass_flux2(row, col) == 0.0);
    //                                 REQUIRE(heat_flux2(row, col) == 0.0);
    //                             }
    //                         }
    //                     }
    // #pragma endregion
    // #pragma region VERTICAL-RATES
    //                     for (auto row{0ll}; row < grid_z.dual_size(); ++row)
    //                     {
    //                         { // flow in the tube
    //                             const auto col{0ll};
    //                             // REQUIRE_THAT(Q - well_loss_cum_sum,
    //                             //            WithinRel(well_flow(row), tol));

    //                             PointTD::T temp{0.0};
    //                             PointTD::P pres{0.0};
    //                             if (row == 0ll)
    //                             {
    //                                 // temperature at the face boundary
    //                                 temp = initial_state(row, col);
    //                                 // pressure at the face boundary
    //                                 pres = P(row, col);
    //                             }
    //                             else if (row == grid_z.dual_size() - 1ll)
    //                             {
    //                                 // temperature at the face boundary
    //                                 temp = initial_state(row - 1ll, col);
    //                                 // pressure at the face boundary
    //                                 pres = P(row - 1ll, col);
    //                             }
    //                             else
    //                             {
    //                                 // temperature at the face boundary
    //                                 temp = (initial_state(row - 1ll, col) + initial_state(row, col)) / 2;
    //                                 // pressure at the face boundary
    //                                 pres = (P(row - 1ll, col) + P(row, col)) / 2;
    //                             }
    //                             const auto C{gas.specific_heat_capacity(temp, pres)};

    //                             REQUIRE_THAT((mass_Q - well_loss_cum_sum),
    //                                        WithinRel(heat_flux1(row, col) / C, tol));
    //                             if (row < grid_z.mesh_size())
    //                                 well_loss_cum_sum += mass_wfp(row);
    //                         }
    //                         { // flow in the sandwich
    //                             const auto col{1ll};
    //                             REQUIRE(heat_flux1(row, col) == 0.0);
    //                             REQUIRE(mass_flux1(row, col) == 0.0);
    //                         }
    //                         { // flow in the cement
    //                             const auto col{2ll};
    //                             PointTD::T temp{0.0};
    //                             PointTD::P pres{0.0};
    //                             if (row == 0ll)
    //                             {
    //                                 // temperature at the face boundary
    //                                 temp = initial_state(row, col);
    //                                 // pressure at the face boundary
    //                                 pres = P(row, col);
    //                             }
    //                             else if (row == grid_z.dual_size() - 1ll)
    //                             {
    //                                 // temperature at the face boundary
    //                                 temp = initial_state(row - 1ll, col);
    //                                 // pressure at the face boundary
    //                                 pres = P(row - 1ll, col);
    //                             }
    //                             else
    //                             {
    //                                 // temperature at the face boundary
    //                                 temp = (initial_state(row - 1ll, col) + initial_state(row, col)) / 2;
    //                                 // pressure at the face boundary
    //                                 pres = (P(row - 1ll, col) + P(row, col)) / 2;
    //                             }
    //                             const auto C{gas.specific_heat_capacity(temp, pres)};
    //                             REQUIRE(heat_flux1(row, col) / C == cement_flow(row));
    //                             REQUIRE(mass_flux1(row, col) == cement_flow(row));
    //                         }
    //                         for (auto col{3ll}; col < grid_r.mesh_size(); ++col)
    //                         {
    //                             REQUIRE(heat_flux1(row, col) == 0.0);
    //                             REQUIRE(mass_flux1(row, col) == 0.0);
    //                         }
    //                     }
    // #pragma endregion
    // #pragma endregion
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
    //                     //                             water.JT * (flux2_pos(row, col) * (pressure(row, col)) +
    //                     //                                         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
    //                     //                             WithinRel(JT_term.value(row, col), tol));
    //                     //                     }
    //                     //                     for (auto col{1ll}; col < JT_term.cols() - 1ll; ++col)
    //                     //                     {
    //                     //                         // INFO("row: " << row << "col: " << col);
    //                     //                         // REQUIRE_THAT(
    //                     //                         //     water.JT*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
    //                     //                         //         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
    //                     //                         //     WithinRel(JT_term.value(row, col), tol));

    //                     //                         INFO("row: " << row << "col: " << col);
    //                     //                         REQUIRE_THAT(
    //                     //                             water.JT * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) +
    //                     //                                         flux2_neg(row, col + 1ll) * pressure(row, col + 1ll) -
    //                     //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
    //                     //                             WithinRel(JT_term.value(row, col), tol));
    //                     //                     }
    //                     //                     {
    //                     //                         const auto col{JT_term.cols() - 1ll};
    //                     //                         // REQUIRE_THAT(
    //                     //                         //     water.JT*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
    //                     //                         //         flux2_neg(row, col + 1ll) * (-pressure(row, col))),
    //                     //                         //     WithinRel(JT_term.value(row, col), tol));

    //                     //                         REQUIRE_THAT(
    //                     //                             water.JT * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) -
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
    //                     //                             const auto ref{porosity(row) * water.adiabatic_factor * grid2D->volume(row, col) *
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

#pragma region FIELD-GAS
    {
        ifstream f_fg("gasflow_field_gas_test_data.json");
        REQUIRE(f_fg.is_open());
        json data_fg = json::parse(f_fg);
        data_fg["history"]["control_type"] = "RFP";

        // re-use shared grid and logs from outer scope
        /*history — separate instance so it starts from step 0*/
        const auto history_fg{make_history_ptr(data_fg)};
        /*fresh initial T and P — PointGas loop already advanced overall_temperature/pressure*/
        auto initial_temperature_fg{*initial_temperature_ptr};
        auto &overall_temperature_fg{initial_temperature_fg.cur_state};
        auto initial_pressure_fg{*initial_pressure_ptr};
        auto &overall_pressure_fg{initial_pressure_fg.cur_state};
        /*fluid*/
        const PhaseFieldProperties::FieldGas gas_fg{make_field_gas(data_fg)};
        /*collector data factory*/
        const CollectorDataFactory<
            PhaseFieldProperties::FieldGas, GPN::Grids::CylinderGridRock>
            collector_data_factory_fg{
                gas_fg, core_logs, grid2D_rocks,
                overall_temperature_fg, overall_pressure_fg};
        /*collector heat data factory*/
        const CollectorHeatDataFactory<
            PhaseFieldProperties::FieldGas, StructuredCylinderGrid2DAxisymmetric>
            collector_heat_data_factory_fg{
                gas_fg, core_logs, core_heat_logs, extr_completion, grid2D,
                overall_temperature_fg, overall_pressure_fg};
        /*well*/
        const auto well_fg{
            make_well<GasWells::ResFlowProfileControl::
                          WellReservoirFlowProfileControl>(
                core_logs, cross_flows,
                history_fg, gas_fg, grid2D_rocks,
                overall_temperature_fg, overall_pressure_fg)};
        /*pressure field*/
        auto ptr_pressure_field_fg{
            make_pressure_field_manager<GasHydrodynamic::
                                            CompressibleGasField>(
                start_time, collector_data_factory_fg,
                well_fg, history_fg, grid2D_rocks,
                overall_temperature_fg, overall_pressure_fg)};
        using CompressibleGasFieldFG_t = std::decay_t<decltype(*ptr_pressure_field_fg)>;
        auto &pressure_field_fg{*ptr_pressure_field_fg};
        /*rates field factory*/
        auto ptr_rates_factory_fg{
            make_rates_field_manager<GasFaceProperties::
                                         CompressibleGasRatesFactory>(
                ptr_pressure_field_fg,
                grid2D_rocks, well_fg, history_fg, gas_fg)};
        using GasRatesFactoryFG_t = std::decay_t<decltype(*ptr_rates_factory_fg)>;
        auto &rates_factory_fg{*ptr_rates_factory_fg};
        /*temperature boundary conditions*/
        const GPN::Heat::HeatBC bc_fg{
            grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasFieldFG_t,
                GasRatesFactoryFG_t>>(
                history_fg, ptr_rates_factory_fg, *geotherma, grid2D),
            ptr_rates_factory_fg};
        /*temperature field manager*/
        auto ptr_temperature_field_fg{
            make_temperature_field_manager(
                start_time, collector_heat_data_factory_fg,
                ptr_rates_factory_fg, bc_fg, history_fg, grid2D,
                overall_temperature_fg, overall_pressure_fg)};
        auto &temperature_field_fg{*ptr_temperature_field_fg};

        const auto &time_intervals_fg{history_fg->time_steps};
        const auto numerical_step_fg{read_minor_step(data_fg)};
        RealType cur_time_fg{start_time};
        for (auto t_step{0ll}; t_step < static_cast<ptrdiff_t>(history_fg->time_steps.size()); ++t_step)
        {
            history_fg->advance();

            const auto internal_step_count_fg{
                static_cast<size_t>(
                    std::abs(std::ceil(time_intervals_fg[t_step] / numerical_step_fg)))};
            const RealType step_fg{time_intervals_fg[t_step] / internal_step_count_fg};
            const auto record_fg{history_fg->get_current_record()};

            for (auto id{0ull}; id < internal_step_count_fg; ++id, cur_time_fg += step_fg)
            {
                rates_factory_fg.set_flow_field(cur_time_fg, step_fg,
                                                overall_temperature_fg,
                                                overall_pressure_fg);

#pragma region VERIFY-FIELD-GAS-COMPRESSIBILITY
                {
                    // After Newton solve P is updated to P^{n+1}.
                    // For our linear table density(P) = 1.0 + slope_rho * P,
                    // D_DP is exactly slope_rho regardless of T or P.
                    const RealType slope_rho{3.0e-7};
                    const auto medium_c{collector_data_factory_fg.medium_compressibility_field()};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0)
                            continue;
                        for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                        {
                            INFO("COMPRESSIBILITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(medium_c(row, col), WithinRel(slope_rho, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-K
                {
                    // Verify K = density / viscosity at collector nodes.
                    // density(P) = 1.0 + 3e-7*P, viscosity(P) = 1.0 + 1e-7*P.
                    const RealType slope_rho{3.0e-7}, slope_mu{1.0e-7};
                    const auto col_P{grid2D_rocks->map(overall_pressure_fg)};
                    const auto col_T{grid2D_rocks->map(overall_temperature_fg)};
                    for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0)
                            continue;
                        for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
                        {
                            const RealType P_val{col_P(row, col)};
                            const RealType T_val{col_T(row, col)};
                            const RealType K_expected{
                                (1.0 + slope_rho * P_val) / (1.0 + slope_mu * P_val)};
                            const RealType K_actual{
                                gas_fg.K(PointTD::T{T_val}, PointTD::P{P_val})};
                            INFO("K row: " << row << ", col: " << col);
                            REQUIRE_THAT(K_actual, WithinRel(K_expected, exact_tol));
                        }
                    }
                }
#pragma endregion

                temperature_field_fg.set_temperature_field(step_fg, record_fg);

#pragma region VERIFY-FIELD-GAS-HEATCAPACITY
                {
                    // heatcapacity_field uses T^n (overall_temperature) and P^{n+1} (overall_pressure).
                    // For permeable cells col>=left_margin: porosity=1, so:
                    //   C = gas.density(T,P) * gas.specific_heat_capacity(T,P) * volume
                    //     = (1 + slope_rho*P) * (1 + slope_cp*P) * volume
                    const RealType slope_rho{3.0e-7}, slope_cp{2.0e-7};
                    const auto hc{collector_heat_data_factory_fg.heatcapacity_field(
                        overall_temperature_fg, overall_pressure_fg)};
                    const auto &volumes{grid2D->volumes()};

                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0)
                            continue;
                        for (auto col{left_margin}; col < grid_r.mesh_size(); ++col)
                        {
                            const RealType P_val{overall_pressure_fg(row, col)};
                            const RealType density_val{1.0 + slope_rho * P_val};
                            const RealType cp_val{1.0 + slope_cp * P_val};
                            const RealType expected{density_val * cp_val * volumes(row, col)};
                            INFO("HEATCAPACITY row: " << row << ", col: " << col);
                            REQUIRE_THAT(hc(row, col), WithinRel(expected, exact_tol));
                        }
                    }
                }
#pragma endregion

#pragma region VERIFY-FIELD-GAS-HEAT-FLUX-AXES2
                {
                    // For horizontal (axes2) faces, heat_flux = mass_flux * cp(T_face, P_face)
                    // where T_face and P_face are averages of neighbouring cells (internal faces)
                    // or boundary values (boundary faces).
                    // For our linear table: cp(T,P) = 1.0 + slope_cp * P (constant in T).
                    const RealType slope_cp{2.0e-7};
                    const auto heat_flux2{
                        (rates_factory_fg.get_heat_flow_in_axes2_neg() +
                         rates_factory_fg.get_heat_flow_in_axes2_pos())
                            .eval()};
                    const auto mass_flux2{
                        rates_factory_fg.hydrodynamic_flow_field->axes2_as_face_normal};

                    const ptrdiff_t nr{grid_r.mesh_size()};

                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        if (is_permeable(row) != 1.0)
                            continue;
                        // face_col in [left_margin, nr): face between cell (col-1) and cell (col)
                        for (auto face_col{left_margin}; face_col < nr; ++face_col)
                        {
                            if (mass_flux2(row, face_col) == 0.0)
                                continue;
                            RealType P_face;
                            if (face_col == 0ll)
                                P_face = overall_pressure_fg(row, 0ll);
                            else if (face_col == nr)
                                P_face = overall_pressure_fg(row, nr - 1ll);
                            else
                                P_face = (overall_pressure_fg(row, face_col - 1ll) +
                                          overall_pressure_fg(row, face_col)) /
                                         2.0;
                            const RealType cp_face{1.0 + slope_cp * P_face};
                            const RealType expected{mass_flux2(row, face_col) * cp_face};
                            INFO("HEAT-FLUX-AXES2 row: " << row << ", face_col: " << face_col);
                            REQUIRE_THAT(heat_flux2(row, face_col), WithinRel(expected, exact_tol));
                        }
                    }
                }
#pragma endregion
            }
        }
    }
#pragma endregion
}
