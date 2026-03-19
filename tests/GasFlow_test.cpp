#include <iostream>
#include <fstream>
#include <vector>
#include <memory>

#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Well/WellHoles.hpp>
#include <Injector/Model/Well/WellFactory.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>
#include <Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp>
#include <Injector/Model/Completion.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>

#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasFluid.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp>

#include <Injector/Properties/Logs.hpp>

#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/make_r_stencils.hpp"
#include "includes/set_is_permeable_stencils.hpp"
#include "includes/make_history.hpp"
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
    const auto thickness{data["collector"]["thickness"].get<VR>()};
    // hydrodynamic logs
    const auto is_perforated_stencils{transfer_to_eigen(data["collector"]["is_perforated"].get<VR>())};
    const auto porosity_stencils{transfer_to_eigen(data["collector"]["porosity"].get<VR>())};
    const auto permeability_stencils{transfer_to_eigen(data["collector"]["permeability"].get<VR>())};
    const auto RFP_weights_stencils{transfer_to_eigen(data["collector"]["explicit"]["weights"].get<VR>())};
    const auto from_coords{std::vector<RealType>{}};
    const auto to_layers{std::vector<std::ptrdiff_t>{}};
    const auto is_permeable_stencils{set_is_permeable_stencils(is_perforated_stencils, to_layers)};
    const auto ext_pressure_stencils{transfer_to_eigen(data["collector"]["external_pressure"].get<VR>(), 1e5)};

    // no cross-flow so far
    CHECK(from_coords.empty());
    CHECK(to_layers.empty());
    for (auto row{0ll}; row < is_perforated_stencils.rows(); ++row)
    {
        CHECK(is_perforated_stencils(row) == is_permeable_stencils(row));
    }

    /*grid*/
    const auto
        z_minor_step{data["grid"]["z_minor_step"].get<RealType>()}; // m
    //  const ptrdiff_t rNodes{data["grid"]["rNodes"]};
    /*history*/
    const auto t_minor_step{read_minor_step(data)};
    const auto start_time{read_start_time(data)};
    /*temperatures*/
    /*completion*/
    // z-refiner
    const auto z_stencils{Grids::Factory::generate_dual_grid_stencils_from_steps(
        0.0, thickness)};
    RefinerVerticle z_refiner{z_minor_step, is_permeable_stencils};
    const auto temp_grid_z{
        Factory::create_axes<CoordinateTypes::Z>(
            z_refiner, z_stencils)};
    const Casing<VarRing> completion{get_completion(data, temp_grid_z)};

    // r_stencils
    const auto well_holes{WellHoles{WellHolesFactory::create(completion)}};
    const VR r_stencils{
        well_holes.get_stencils(
            data["grid"]["r_start"].get<RealType>(),
            data["grid"]["r_end"].get<RealType>())};
    // r-refiner
    const AbstractRefinerRadial *r_refiner{
        make_r_refiner(data)};
    /*END*/

    const auto r_nodes{r_refiner->refine(r_stencils)};
    // the grid itself
    const auto grid2D{
        Grids::CylinderGridFactory::create(
            z_refiner, z_stencils,
            r_nodes)};
    const auto &grid_z{grid2D->first_coord()};
    const auto &grid_r{grid2D->second_coord()};

    const cptr<Grids::CylinderGridRock> grid2D_rocks{
        make_shared<Grids::CylinderGridRock>(grid2D)};
    constexpr auto left_margin{3ll};
    const auto &grid_rocks_z{grid2D_rocks->first_coord()};
    const auto &grid_rocks_r{grid2D_rocks->second_coord()};

    const auto rMin{grid_r.dual_front()};
    const auto rMax{grid_r.dual_back()};

    const ExtrudedCasing extr_completion{
        VarExtrudedCasingFactory::create(completion)};

    const Logs::Rocks::CoreSampleLogs core_logs{
        is_permeable_stencils,
        is_perforated_stencils,
        porosity_stencils,
        permeability_stencils,
        grid_z};
    const auto &is_permeable{core_logs.is_permeable};
    const auto &permeability{core_logs.permeability};
    const auto &porosity{core_logs.porosity};
    const auto &cell_thickness{grid2D_rocks->first_coord().volumes()};
    // medium compressibility is not included in the logs set for the Gas
    const GasLogs::Hydrodynamics::BaseHydrodynamics base_hydrodynamics{
        core_logs,
        // medium_compressibility_stencils,
        ext_pressure_stencils};
    const auto &ext_pressure{base_hydrodynamics.ext_pressure};

    const RFP_weights RFP_w{
        RFPFactory::create_from_container<Logs::RFP_weights>(
            StepProperty{RFP_weights_stencils},
            core_logs.is_permeable)};

#pragma region POINT-GAS
    {
        // make fluid
        const PhasePointProperties::PointGas gas{make_point_gas(data)};

        const GasProperties::Rocks::RocksProps<std::decay_t<decltype(*grid2D_rocks)>>
            rock_field_props{
                base_hydrodynamics,
                gas,
                grid2D_rocks};

        // const GasLogs::Rocks::HeatLogs heat_logs{
        //     solid_density_stencils,
        //     solid_specific_heatcapacity_stencils,
        //     solid_heatconductivity_stencils,
        //     porosity_stencils,
        //     gas,
        //     grid_z};

        // GasProperties::Rocks::HeatProps heat_props{
        //     heat_logs, grid2D};
        // heat_props.apply_well(extr_completion);

        // GasFaceProperties::Rocks::HeatFaceProps heat_face_props{
        //     heat_props, grid2D};
        // heat_face_props.apply_well(extr_completion);

        std::unique_ptr<const Logs::Geotherma> geotherma{
            make_unique<Logs::Geotherma>(
                make_geotherma(data, grid_z))};

        // reservoir flow profile is not set in advance
        const CrossFlows cross_flows{
            from_coords, to_layers, core_logs.is_perforated};

        const shared_ptr<History> history{
            make_shared<History>(make_history(data))};

        // initial condition
        const auto initial_temperature_ptr{
            std::make_shared<EqSolver::State::State2D>(
                GPN::ICFactory(start_time, grid2D, *geotherma))};
        const auto initial_state{*initial_temperature_ptr};

        using Well_t =
            decltype(WellReservoirFlowProfileControl{
                RFP_w,
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks,
                initial_state.cur_state});

        const ptr<Well_t> well{
            std::make_shared<Well_t>(
                RFP_w,
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks,
                initial_state.cur_state)};

        using CompressibleGasField_t =
            decltype(GasHydrodynamic::CompressibleGasField{
                start_time,
                gas,
                rock_field_props,
                *well,
                history,
                grid2D_rocks});

        auto ptr_pressure_field{
            make_shared<CompressibleGasField_t>(
                start_time,
                gas,
                rock_field_props,
                *well,
                history,
                grid2D_rocks)};
        auto &pressure_field{*ptr_pressure_field};

        // rates field factory
        using GasRatesFactory_t =
            decltype(GasFaceProperties::CompressibleGasRatesFactory{
                ptr_pressure_field,
                grid2D_rocks, well, history, gas});
        auto ptr_rates_factory{make_shared<GasRatesFactory_t>(
            ptr_pressure_field,
            grid2D_rocks, well, history, gas)};
        GasRatesFactory_t &rates_factory{*ptr_rates_factory};
        // boundary conditions
        const GPN::Heat::HeatBC bc{
            grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasField_t,
                GasRatesFactory_t>>(
                history, ptr_rates_factory, *geotherma, grid2D),
            ptr_rates_factory};

        const auto mu{gas.viscosity};
        const auto rho{gas.density};
        const auto r_sandface{well_holes.sandface_radius};
        CHECK(r_sandface == grid_r.dual_nodes(3ll));
        CHECK(r_sandface == grid_rocks_r.dual_front());
        const auto &time_intervals{history->time_steps};
        const auto numerical_step{read_minor_step(data)};
        RealType cur_time{start_time};
        ptrdiff_t counter{0ll};

        for (auto t_step{0ll}; t_step < history->time_steps.size(); ++t_step)
        {
            history->advance();
            const RealType Q{history->rate()};

            const auto internal_step_count{
                static_cast<size_t>(
                    std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
            const RealType step{time_intervals[t_step] / internal_step_count};
            const auto record{history->get_current_record()};

            for (auto id{0ull}; id < internal_step_count; ++id, cur_time += step)
            {
                while (true)
                {
                    const auto t{cur_time + step};
                    const auto collector_pressure_prev{ptr_pressure_field->get_rock_pressure()};
                    CHECK(collector_pressure_prev.rows() == grid_rocks_z.mesh_size());
                    CHECK(collector_pressure_prev.cols() == grid_rocks_r.mesh_size());
                    // const auto &P_prev{pressure_field.current_pressure().values()};
                    const auto collector_pressure{ptr_pressure_field->get_rock_pressure()};
                    const auto &overall_pressure{ptr_pressure_field->current_pressure()};
                    const auto &overall_temperature{initial_state.cur_state};
                    pressure_field.set_temperature_field(cur_time, overall_temperature);
                    rates_factory.set_flow_field(cur_time, step,
                                                 overall_temperature,
                                                 overall_pressure);
                    CHECK(collector_pressure.rows() == grid_rocks_z.mesh_size());
                    CHECK(collector_pressure.cols() == grid_rocks_r.mesh_size());
#pragma region VERIFY-PRESSURE-PROBLEM-MATRIX
//                 {
//                     const auto &A{pressure_field.get_solver()->get_problem_matrix()};

//                     const auto nz{grid_rocks_z.mesh_size()};
//                     for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
//                     {
//                         bool flag{(is_permeable(row) == 1.0) || (is_permeable(row) == 0.0)};
//                         REQUIRE(flag);
#pragma region VERIFY-PERMEABLE-LAYERS
//                         if (is_permeable(row) == 1.0)
//                         {
#pragma region SANDFACE-BOUNDARY
//                             {
//                                 const auto col{0ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l};
//                                     const auto val{
//                                         grid2D_rocks->volume(row, col) *
//                                             medium_compressibility_field.value(row, col) / step +
//                                         2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                             (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }

//                                 for (auto idx{l + 1ll}; idx < l + nz; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l + nz};
//                                     const auto val{
//                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }

//                                 for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma endregion
//                             for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l - nz; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l - nz};
//                                     const auto val{
//                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }
//                                 for (auto idx{l - nz + 1ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);

//                                 const auto val{
//                                     grid2D_rocks->volume(row, col) *
//                                         medium_compressibility_field.value(row, col) / step +
//                                     2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)) +
//                                          1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

//                                 CHECK_THAT(A.coeff(l, l),
//                                            WithinRel(val, exact_tol));

//                                 for (auto idx{l + 1ll}; idx < l + nz; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l + nz};
//                                     const auto val{
//                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }
//                                 for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma region EXTERNAL-DOMAIN-BOUNDARY
//                             {
//                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 CHECK(A.coeff(l, l) == 1.0);
//                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma endregion
//                         }
#pragma endregion
// #pragma region VERIFY-NON_PERMEABLE-LAYERS
//                         else
//                         {
//                             for (auto col{0ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 CHECK_THAT(A.coeff(l, l),
//                                            WithinRel(grid2D_rocks->volume(row, col) / step, exact_tol));
//                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma region EXTERNAL-DOMAIN-BOUNDARY
//                             {
//                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 CHECK(A.coeff(l, l) == 1.0);
//                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma endregion
//                         }
#pragma endregion
                    //                     }
                    //                 }

#pragma region VERIFY-PRESSURE-PROBLEM-RHS
//                 {
//                     const auto &rhs{pressure_field.get_solver()->get_problem_rhs()};
//                     const auto rfp{well->RFP()};

//                     for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
//                     {
//                         if (is_permeable(row) == 1.0)
//                         {
//                             {
//                                 const auto col{0ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 const auto val{collector_pressure_prev(row, col) * grid2D_rocks->volume(row, col) *
//                                                    medium_compressibility_field.value(row, col) / step +
//                                                rfp(row)};
//                                 CHECK_THAT(rhs(l),
//                                            WithinRel(val, exact_tol));
//                             }
//                             for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 const auto val{collector_pressure_prev(row, col) * grid2D_rocks->volume(row, col) *
//                                                medium_compressibility_field.value(row, col) / step};
//                                 INFO("row: " << row << ", col: " << col << ", l: " << l);
//                                 CHECK_THAT(rhs(l),
//                                            WithinRel(val, exact_tol));
//                             }
//                             {
//                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 CHECK(rhs(l) == ext_pressure(row));
//                             }
//                         }
//                         else
//                         {
//                             for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 CHECK(rhs(l) == 0.0);
//                                 CHECK(rhs(l) == ext_pressure(row));
//                             }
//                         }
//                     }
//                 }
#pragma endregion

                    const auto volume_rfp{well->RFP()};
#pragma region CHECK-PRESSURE
                    const auto &P{pressure_field.current_pressure().values()};
                    CHECK(volume_rfp.rows() == grid_z.mesh_size());
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto volume_rate{volume_rfp(row)};
                        const auto p_ex{ext_pressure(row)};
                        const auto h{grid_z.control_volumes(row)};
                        const auto k{permeability(row)};
                        // pressure is const inside completion
                        for (auto col{0ll}; col < 2ll; ++col)
                            CHECK(P(row, col) == P(row, 2ll));
                        if (is_permeable(row) == 1.0)
                        {     // in permeable layers
                            { // in the cement
                                // K = rho/mu
                                auto col{2ll};
                                CHECK(grid_r.dual_nodes(col + 1ll) == completion.sandface_radius(row));
                                const RealType temp{(initial_state(row, col) + initial_state(row, col + 1ll)) / 2};
                                const RealType pres{collector_pressure(row, 0ll)};
                                const auto viscosity{gas.viscosity(temp, pres)};
                                INFO("col: " << col);
                                CHECK_THAT(P(row, col),
                                           WithinRel(
                                               P(row, col + 1ll) + volume_rfp(row) * viscosity /
                                                                       (2.0 * pi * k * h) *
                                                                       std::log(grid_r.mesh_nodes(3ll) / completion.sandface_radius(row)),
                                               tol));
                            }
                            { // in layers for incompressible fluid
                                // K = rho/mu
                                for (auto col{3ll}; col < grid_r.mesh_size() - 1ll; ++col)
                                {
                                    const auto r_ext{grid_r.mesh_back()};
                                    const auto r{grid_r.mesh_nodes(col)};
                                    const RealType temp{(initial_state(row, col) + initial_state(row, col + 1ll)) / 2};
                                    const RealType pres{collector_pressure(row, 0ll)};
                                    const auto viscosity{gas.viscosity(temp, pres)};
                                    INFO("col: " << col);
                                    if (std::abs(P(row, col)) < 1e-10)
                                        CHECK_THAT(P(row, col),
                                                   WithinAbs(
                                                       ext_pressure(row) - volume_rfp(row) * viscosity /
                                                                               (2.0 * pi * k * h) *
                                                                               std::log(r / r_ext),
                                                       tol));
                                    else
                                        CHECK_THAT(P(row, col),
                                                   WithinRel(
                                                       ext_pressure(row) - volume_rfp(row) * viscosity /
                                                                               (2.0 * pi * k * h) *
                                                                               std::log(r / r_ext),
                                                       tol));
                                }
                            }
                            {
                                auto col{grid_r.mesh_size() - 1ll};
                                CHECK(P(row, col) == ext_pressure(row));
                            }
                            // outside the cement
                            // multiply A by collector_pressure to obtain rhs vector
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
                                CHECK(
                                    P(row, col) == ext_pressure(row));
                        }
                    }
#pragma endregion
#pragma region CHECK-RATES
                    const auto heat_flux1{
                        (rates_factory.get_heat_flow_in_axes1_neg() +
                         rates_factory.get_heat_flow_in_axes1_pos())
                            .eval()};
                    const auto mass_flux1{
                        rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                    CHECK(heat_flux1.rows() == grid_z.dual_size());
                    CHECK(heat_flux1.cols() == grid_r.mesh_size());
                    const auto heat_flux2{
                        (rates_factory.get_heat_flow_in_axes2_neg() +
                         rates_factory.get_heat_flow_in_axes2_pos())
                            .eval()};
                    const auto mass_flux2{
                        rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

                    CHECK(heat_flux2.rows() == grid_z.mesh_size());
                    CHECK(heat_flux2.cols() == grid_r.dual_size());
                    const auto &permeability2{pressure_field.face_permeability.face_vals_axes2};
                    const auto volume_wfp{well->WFP()};
                    CHECK(volume_wfp.rows() == grid_z.mesh_size());
                    CHECK_THAT(volume_wfp.sum(), WithinRel(Q * rho(nullptr, nullptr), exact_tol));
                    CHECK_THAT(volume_rfp.sum(), WithinRel(volume_wfp.sum(), exact_tol));
                    const auto cement_flow{well->verticle_cement_flow()};
                    CHECK(cement_flow.rows() == grid_z.dual_size());
                    const auto well_flow{well->verticle_well_flow()};
                    CHECK(well_flow.rows() == grid_z.dual_size());
                    RealType well_loss_cum_sum{0.0};
#pragma region HORIZONTAL-RATES
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto k{permeability(row)};
                        const auto h{grid_z.volume(row)};

                        if (core_logs.is_permeable(row) == 1.0)
                        { // check horizontal rates in permeable layer
                            {
                                const auto col{0ll};
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                            {
                                for (auto col{1ll}; col < left_margin; ++col)
                                {
                                    // temperature at the face boundary
                                    const auto temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                    // pressure at the face boundary
                                    const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                    const auto density{gas.density(temp, pres)};
                                    const auto C{gas.specific_heat_capacity(temp, pres)};
                                    CHECK(mass_flux2(row, col) == volume_wfp(row) * density);
                                    CHECK(heat_flux2(row, col) == density * C * volume_wfp(row));
                                }
                            }
                            {
                                const auto col{left_margin};
                                // temperature at the face boundary
                                const auto temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                // K = rho/mu
                                const auto K{gas.K(temp, pres)};
                                const auto density{gas.density(temp, pres)};
                                const auto r{grid_r.mesh_nodes(col)};
                                const auto ref_mass_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r / r_sandface)};
                                const auto volume_rate{volume_rfp(row)};
                                INFO("row: " << row << ", col: " << col << ", volume_rate: " << volume_rate << ", density: " << density << "\npressure: " << P.row(row).leftCols(5ll) - ext_pressure(row));
                                CHECK_THAT(ref_mass_rate,
                                           WithinRel(
                                               volume_rate * density,
                                               tol));
                                CHECK_THAT(mass_flux2(row, col),
                                           WithinRel(volume_rate * density, tol));
                                // specific heat capacity of gas
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                CHECK_THAT(heat_flux2(row, col),
                                           WithinRel(density * C * volume_rate, tol));
                            }
                            for (auto col{left_margin + 1ll}; col < grid_r.dual_size() - 1ll; ++col)
                            {
                                // temperature at the face boundary
                                const auto temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(temp, pres)};
                                const auto density{gas.density(temp, pres)};
                                CHECK(K == rho(temp, pres) / mu(temp, pres));
                                const auto r{grid_r.mesh_nodes(col - 1ll)};
                                const auto r_next{grid_r.mesh_nodes(col)};
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                const auto mass_ref_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_next / r)};

                                if (std::abs(mass_ref_rate) < tol)
                                {
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinAbs(mass_ref_rate, tol));
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinAbs(density * volume_rfp(row), tol));
                                    CHECK_THAT(heat_flux2(row, col),
                                               WithinAbs(density * C * mass_ref_rate, tol));
                                }
                                else
                                {
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinRel(mass_ref_rate, tol));
                                    INFO("row: " << row << ", col: " << col);
                                    INFO("row: " << row << ", col: " << col << "volume_rfp: " << volume_rfp(row) << ", density: " << density);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinRel(density * volume_rfp(row), tol));
                                    CHECK_THAT(heat_flux2(row, col),
                                               WithinRel(C * mass_ref_rate, tol));
                                }
                            }
                            {
                                const auto col{grid_r.dual_size() - 1ll};
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                        }
                        else
                        { // check horizontal rates in impermeable layers
                            {
                                const auto col{0ll};
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                // temperature at the face boundary
                                const auto temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const auto pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                // specific heat capacity of gas
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                // density of gas
                                const auto density{gas.density(temp, pres)};
                                // this comes from cross flow data
                                INFO("row: " << row << ", col: " << col);
                                CHECK(mass_flux2(row, col) == density * volume_wfp(row));
                                CHECK(heat_flux2(row, col) == density * C * volume_wfp(row));
                            }

                            for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
                            {
                                INFO("row: " << row << ", col: " << col);
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                        }
                    }
#pragma endregion
#pragma region VERTICAL-RATES
                    for (auto row{0ll}; row < grid_z.dual_size(); ++row)
                    {
                        { // flow in the tube
                            const auto col{0ll};
                            CHECK_THAT(Q - well_loss_cum_sum,
                                       WithinRel(well_flow(row), tol));

                            RealType temp, pres;
                            if (row == 0ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row, col);
                                // pressure at the face boundary
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row - 1ll, col);
                                // pressure at the face boundary
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                // temperature at the face boundary
                                temp = (initial_state(row - 1ll, col) + initial_state(row, col)) / 2;
                                // pressure at the face boundary
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto C{gas.specific_heat_capacity(temp, pres)};
                            const auto density{gas.density(temp, pres)};

                            CHECK_THAT((Q - well_loss_cum_sum),
                                       WithinRel(heat_flux1(row, col) / C / density, tol));
                            if (row < grid_z.mesh_size())
                                well_loss_cum_sum += volume_wfp(row);
                        }
                        { // flow in the sandwich
                            const auto col{1ll};
                            CHECK(heat_flux1(row, col) == 0.0);
                            CHECK(mass_flux1(row, col) == 0.0);
                        }
                        { // flow in the cement
                            const auto col{2ll};
                            RealType temp, pres;
                            if (row == 0ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row, col);
                                // pressure at the face boundary
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row - 1ll, col);
                                // pressure at the face boundary
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                // temperature at the face boundary
                                temp = (initial_state(row - 1ll, col) + initial_state(row, col)) / 2;
                                // pressure at the face boundary
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto C{gas.specific_heat_capacity(temp, pres)};
                            const auto density{gas.density(temp, pres)};
                            CHECK(heat_flux1(row, col) / C / density == cement_flow(row));
                            CHECK(mass_flux1(row, col) == density * cement_flow(row));
                        }
                        for (auto col{3ll}; col < grid_r.mesh_size(); ++col)
                        {
                            CHECK(heat_flux1(row, col) == 0.0);
                            CHECK(mass_flux1(row, col) == 0.0);
                        }
                    }
#pragma endregion
#pragma endregion
#pragma region CHECK-JT
                    //                 const auto &flux2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                    //                 const auto &flux2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                    //                 const auto &pressure{P};

                    //                 const auto JT_term{Properties::JT_FieldFactory::create_spatial(rates_factory)};

                    //                 const auto JT_temporal_term{Properties::JT_FieldFactory::create_temporal(rates_factory)};

                    //                 CHECK(JT_term.rows() == JT_temporal_term.rows());
                    //                 CHECK(JT_term.cols() == JT_temporal_term.cols());

                    //                 for (auto row{0ll}; row < JT_term.rows(); ++row)
                    //                 {
                    //                     {
                    //                         const auto col{0ll};
                    //                         CHECK_THAT(
                    //                             water.JT * (flux2_pos(row, col) * (pressure(row, col)) +
                    //                                         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
                    //                             WithinRel(JT_term.value(row, col), tol));
                    //                     }
                    //                     for (auto col{1ll}; col < JT_term.cols() - 1ll; ++col)
                    //                     {
                    //                         // INFO("row: " << row << "col: " << col);
                    //                         // CHECK_THAT(
                    //                         //     water.JT*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
                    //                         //         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
                    //                         //     WithinRel(JT_term.value(row, col), tol));

                    //                         INFO("row: " << row << "col: " << col);
                    //                         CHECK_THAT(
                    //                             water.JT * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) +
                    //                                         flux2_neg(row, col + 1ll) * pressure(row, col + 1ll) -
                    //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
                    //                             WithinRel(JT_term.value(row, col), tol));
                    //                     }
                    //                     {
                    //                         const auto col{JT_term.cols() - 1ll};
                    //                         // CHECK_THAT(
                    //                         //     water.JT*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
                    //                         //         flux2_neg(row, col + 1ll) * (-pressure(row, col))),
                    //                         //     WithinRel(JT_term.value(row, col), tol));

                    //                         CHECK_THAT(
                    //                             water.JT * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) -
                    //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
                    //                             WithinRel(JT_term.value(row, col), tol));
                    //                     }

                    //                     {
                    //                         for (auto col{0ll}; col < left_margin; ++col)
                    //                             CHECK(JT_temporal_term.value(row, col) == 0.0);
                    //                     }
                    //                     {
                    //                         for (auto col{left_margin}; col < JT_temporal_term.cols(); ++col)
                    //                         {
                    //                             const auto ref{porosity(row) * water.adiabatic_factor * grid2D->volume(row, col) *
                    //                                            (rates_factory.pressure_field->P->value(row, col) -
                    //                                             rates_factory.pressure_field->P_prev->value(row, col))};
                    //                             INFO("row: " << row << ", col: " << col);
                    //                             CHECK(ref == JT_temporal_term.value(row, col));
                    //                         }
                    //                     }
                    //                 }

#pragma endregion
                    break;
                }
            }
        }
    }
#pragma endregion

#pragma region FIELD-GAS
    {
        // make fluid
        const PhaseFieldProperties::FieldGas gas{make_field_gas(data)};

        const GasProperties::Rocks::RocksProps<std::decay_t<decltype(*grid2D_rocks)>>
            rock_field_props{
                base_hydrodynamics,
                gas,
                grid2D_rocks};

        // const GasLogs::Rocks::HeatLogs heat_logs{
        //     solid_density_stencils,
        //     solid_specific_heatcapacity_stencils,
        //     solid_heatconductivity_stencils,
        //     porosity_stencils,
        //     gas,
        //     grid_z};

        // GasProperties::Rocks::HeatProps heat_props{
        //     heat_logs, grid2D};
        // heat_props.apply_well(extr_completion);

        // GasFaceProperties::Rocks::HeatFaceProps heat_face_props{
        //     heat_props, grid2D};
        // heat_face_props.apply_well(extr_completion);

        std::unique_ptr<const Logs::Geotherma> geotherma{
            make_unique<Logs::Geotherma>(
                make_geotherma(data, grid_z))};

        const CrossFlows cross_flows{
            from_coords, to_layers, core_logs.is_perforated};

        const shared_ptr<History> history{
            make_shared<History>(make_history(data))};

        // initial condition
        const auto initial_temperature_ptr{
            std::make_shared<EqSolver::State::State2D>(
                GPN::ICFactory(start_time, grid2D, *geotherma))};
        const auto initial_state{*initial_temperature_ptr};

        using Well_t =
            decltype(WellReservoirFlowProfileControl{
                RFP_w,
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks,
                initial_state.cur_state});

        const ptr<Well_t> well{
            std::make_shared<Well_t>(
                RFP_w,
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks,
                initial_state.cur_state)};

        using CompressibleGasField_t =
            decltype(GasHydrodynamic::CompressibleGasField{
                start_time,
                gas,
                rock_field_props,
                *well,
                history,
                grid2D_rocks});

        auto ptr_pressure_field{
            make_shared<CompressibleGasField_t>(
                start_time,
                gas,
                rock_field_props,
                *well,
                history,
                grid2D_rocks)};
        auto &pressure_field{*ptr_pressure_field};

        // rates field factory
        using GasRatesFactory_t =
            decltype(GasFaceProperties::CompressibleGasRatesFactory{
                ptr_pressure_field,
                grid2D_rocks, well, history, gas});
        auto ptr_rates_factory{make_shared<GasRatesFactory_t>(
            ptr_pressure_field,
            grid2D_rocks, well, history, gas)};
        GasRatesFactory_t &rates_factory{*ptr_rates_factory};
        // boundary conditions
        const GPN::Heat::HeatBC bc{
            grid2D,
            std::make_shared<GPN::FunctorBC<
                History,
                CompressibleGasField_t,
                GasRatesFactory_t>>(
                history, ptr_rates_factory, *geotherma, grid2D),
            ptr_rates_factory};

        const auto mu{gas.viscosity};
        const auto rho{gas.density};
        const auto r_sandface{well_holes.sandface_radius};
        CHECK(r_sandface == grid_r.dual_nodes(3ll));
        CHECK(r_sandface == grid_rocks_r.dual_front());
        const auto &time_intervals{history->time_steps};
        const auto numerical_step{read_minor_step(data)};
        RealType cur_time{start_time};
        ptrdiff_t counter{0ll};

        for (auto t_step{0ll}; t_step < history->time_steps.size(); ++t_step)
        {
            history->advance();
            const RealType Q{history->rate()};

            const auto internal_step_count{
                static_cast<size_t>(
                    std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
            const RealType step{time_intervals[t_step] / internal_step_count};
            const auto record{history->get_current_record()};

            for (auto id{0ull}; id < internal_step_count; ++id, cur_time += step)
            {
                while (true)
                {
                    const auto t{cur_time + step};
                    const auto collector_pressure_prev{ptr_pressure_field->get_rock_pressure()};
                    CHECK(collector_pressure_prev.rows() == grid_rocks_z.mesh_size());
                    CHECK(collector_pressure_prev.cols() == grid_rocks_r.mesh_size());
                    // const auto &P_prev{pressure_field.current_pressure().values()};
                    const auto collector_pressure{ptr_pressure_field->get_rock_pressure()};
                    const auto &overall_pressure{ptr_pressure_field->current_pressure().values()};
                    const auto &overall_temperature{initial_state.cur_state};
                    pressure_field.set_temperature_field(cur_time, overall_temperature);
                    rates_factory.set_flow_field(cur_time, step,
                                                 overall_temperature,
                                                 overall_pressure);
                    CHECK(collector_pressure.rows() == grid_rocks_z.mesh_size());
                    CHECK(collector_pressure.cols() == grid_rocks_r.mesh_size());
#pragma region VERIFY-PRESSURE-PROBLEM-MATRIX
//                 {
//                     const auto &A{pressure_field.get_solver()->get_problem_matrix()};

//                     const auto nz{grid_rocks_z.mesh_size()};
//                     for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
//                     {
//                         bool flag{(is_permeable(row) == 1.0) || (is_permeable(row) == 0.0)};
//                         REQUIRE(flag);
#pragma region VERIFY-PERMEABLE-LAYERS
//                         if (is_permeable(row) == 1.0)
//                         {
#pragma region SANDFACE-BOUNDARY
//                             {
//                                 const auto col{0ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l};
//                                     const auto val{
//                                         grid2D_rocks->volume(row, col) *
//                                             medium_compressibility_field.value(row, col) / step +
//                                         2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                             (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }

//                                 for (auto idx{l + 1ll}; idx < l + nz; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l + nz};
//                                     const auto val{
//                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};

//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }

//                                 for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma endregion
//                             for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l - nz; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l - nz};
//                                     const auto val{
//                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }
//                                 for (auto idx{l - nz + 1ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);

//                                 const auto val{
//                                     grid2D_rocks->volume(row, col) *
//                                         medium_compressibility_field.value(row, col) / step +
//                                     2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)) +
//                                          1.0 / std::log(grid_rocks_r.mesh_nodes(col) / grid_rocks_r.mesh_nodes(col - 1ll)))};

//                                 CHECK_THAT(A.coeff(l, l),
//                                            WithinRel(val, exact_tol));

//                                 for (auto idx{l + 1ll}; idx < l + nz; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 {
//                                     const auto idx{l + nz};
//                                     const auto val{
//                                         -2.0 * pi * permeability(row) * cell_thickness(row) / water.viscosity *
//                                         (1.0 / std::log(grid_rocks_r.mesh_nodes(col + 1ll) / grid_rocks_r.mesh_nodes(col)))};
//                                     CHECK_THAT(A.coeff(l, idx),
//                                                WithinRel(val, exact_tol));
//                                 }
//                                 for (auto idx{l + nz + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma region EXTERNAL-DOMAIN-BOUNDARY
//                             {
//                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 CHECK(A.coeff(l, l) == 1.0);
//                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma endregion
//                         }
#pragma endregion
// #pragma region VERIFY-NON_PERMEABLE-LAYERS
//                         else
//                         {
//                             for (auto col{0ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 CHECK_THAT(A.coeff(l, l),
//                                            WithinRel(grid2D_rocks->volume(row, col) / step, exact_tol));
//                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma region EXTERNAL-DOMAIN-BOUNDARY
//                             {
//                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 for (auto idx{0ll}; idx < l; ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                                 CHECK(A.coeff(l, l) == 1.0);
//                                 for (auto idx{l + 1ll}; idx < A.cols(); ++idx)
//                                     CHECK(A.coeff(l, idx) == 0.0);
//                             }
#pragma endregion
//                         }
#pragma endregion
                    //                     }
                    //                 }

#pragma region VERIFY-PRESSURE-PROBLEM-RHS
//                 {
//                     const auto &rhs{pressure_field.get_solver()->get_problem_rhs()};
//                     const auto rfp{well->RFP()};

//                     for (auto row{0ll}; row < grid_rocks_z.mesh_size(); ++row)
//                     {
//                         if (is_permeable(row) == 1.0)
//                         {
//                             {
//                                 const auto col{0ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 const auto val{collector_pressure_prev(row, col) * grid2D_rocks->volume(row, col) *
//                                                    medium_compressibility_field.value(row, col) / step +
//                                                rfp(row)};
//                                 CHECK_THAT(rhs(l),
//                                            WithinRel(val, exact_tol));
//                             }
//                             for (auto col{1ll}; col < grid_rocks_r.mesh_size() - 1ll; ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 const auto val{collector_pressure_prev(row, col) * grid2D_rocks->volume(row, col) *
//                                                medium_compressibility_field.value(row, col) / step};
//                                 INFO("row: " << row << ", col: " << col << ", l: " << l);
//                                 CHECK_THAT(rhs(l),
//                                            WithinRel(val, exact_tol));
//                             }
//                             {
//                                 const auto col{grid_rocks_r.mesh_size() - 1ll};
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 CHECK(rhs(l) == ext_pressure(row));
//                             }
//                         }
//                         else
//                         {
//                             for (auto col{0ll}; col < grid_rocks_r.mesh_size(); ++col)
//                             {
//                                 const auto l{grid2D_rocks->to_linear(row, col)};
//                                 CHECK(rhs(l) == 0.0);
//                                 CHECK(rhs(l) == ext_pressure(row));
//                             }
//                         }
//                     }
//                 }
#pragma endregion

                    const auto volume_rfp{well->RFP()};
#pragma region CHECK-PRESSURE
                    const auto &P{pressure_field.current_pressure().values()};
                    CHECK(volume_rfp.rows() == grid_z.mesh_size());
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto volume_rate{volume_rfp(row)};
                        const auto p_ex{ext_pressure(row)};
                        const auto h{grid_z.control_volumes(row)};
                        const auto k{permeability(row)};
                        // pressure is const inside completion
                        for (auto col{0ll}; col < 2ll; ++col)
                            CHECK(P(row, col) == P(row, 2ll));
                        if (is_permeable(row) == 1.0)
                        {     // in permeable layers
                            { // in the cement
                                // K = rho/mu
                                auto col{2ll};
                                CHECK(grid_r.dual_nodes(col + 1ll) == completion.sandface_radius(row));
                                const PointTD::T temp{(initial_state(row, col) + initial_state(row, col + 1ll)) / 2};
                                const PointTD::P pres{collector_pressure(row, 0ll)};
                                const RealType K{gas.K(temp, pres)};
                                const RealType density{gas.density(temp, pres)};
                                CHECK(K == density / mu(temp, pres));
                                INFO("col: " << col);
                                CHECK_THAT(P(row, col),
                                           WithinRel(
                                               P(row, col + 1ll) + density * volume_rfp(row) /
                                                                       (2.0 * pi * k * h * K) *
                                                                       std::log(grid_r.mesh_nodes(3ll) / completion.sandface_radius(row)),
                                               tol));
                            }
                            { // in layers for incompressible fluid
                                // K = rho/mu
                                for (auto col{3ll}; col < grid_r.mesh_size() - 1ll; ++col)
                                {
                                    const auto r_ext{grid_r.mesh_back()};
                                    const auto r{grid_r.mesh_nodes(col)};
                                    const PointTD::T temp{(initial_state(row, col) + initial_state(row, col + 1ll)) / 2};
                                    const PointTD::P pres{collector_pressure(row, 0ll)};
                                    const auto K{gas.K(temp, pres)};
                                    const RealType density{gas.density(temp, pres)};
                                    INFO("col: " << col);
                                    if (std::abs(P(row, col)) < 1e-10)
                                        CHECK_THAT(P(row, col),
                                                   WithinAbs(
                                                       ext_pressure(row) - density * volume_rfp(row) /
                                                                               (2.0 * pi * k * h * K) *
                                                                               std::log(r / r_ext),
                                                       tol));
                                    else
                                        CHECK_THAT(P(row, col),
                                                   WithinRel(
                                                       ext_pressure(row) - density * volume_rfp(row) /
                                                                               (2.0 * pi * k * h * K) *
                                                                               std::log(r / r_ext),
                                                       tol));
                                }
                            }
                            {
                                auto col{grid_r.mesh_size() - 1ll};
                                CHECK(P(row, col) == ext_pressure(row));
                            }
                            // outside the cement
                            // multiply A by collector_pressure to obtain rhs vector
                        }
                        else
                        {
                            for (auto col{0ll}; col < grid_r.mesh_size(); ++col)
                                CHECK(
                                    P(row, col) == ext_pressure(row));
                        }
                    }
#pragma endregion
#pragma region CHECK-RATES
                    const auto heat_flux1{
                        (rates_factory.get_heat_flow_in_axes1_neg() +
                         rates_factory.get_heat_flow_in_axes1_pos())
                            .eval()};
                    const auto mass_flux1{
                        rates_factory.hydrodynamic_flow_field->axes1_as_face_normal};
                    CHECK(heat_flux1.rows() == grid_z.dual_size());
                    CHECK(heat_flux1.cols() == grid_r.mesh_size());
                    const auto heat_flux2{
                        (rates_factory.get_heat_flow_in_axes2_neg() +
                         rates_factory.get_heat_flow_in_axes2_pos())
                            .eval()};
                    const auto mass_flux2{
                        rates_factory.hydrodynamic_flow_field->axes2_as_face_normal};

                    CHECK(heat_flux2.rows() == grid_z.mesh_size());
                    CHECK(heat_flux2.cols() == grid_r.dual_size());
                    const auto &permeability2{pressure_field.face_permeability.face_vals_axes2};
                    const auto volume_wfp{well->WFP()};
                    CHECK(volume_wfp.rows() == grid_z.mesh_size());
                    CHECK_THAT(volume_wfp.sum(), WithinRel(Q, exact_tol));
                    CHECK_THAT(volume_rfp.sum(), WithinRel(volume_wfp.sum(), exact_tol));
                    const auto cement_flow{well->verticle_cement_flow()};
                    CHECK(cement_flow.rows() == grid_z.dual_size());
                    const auto well_flow{well->verticle_well_flow()};
                    CHECK(well_flow.rows() == grid_z.dual_size());
                    RealType well_loss_cum_sum{0.0};
#pragma region HORIZONTAL-RATES
                    for (auto row{0ll}; row < grid_z.mesh_size(); ++row)
                    {
                        const auto k{permeability(row)};
                        const auto h{grid_z.volume(row)};

                        if (core_logs.is_permeable(row) == 1.0)
                        { // check horizontal rates in permeable layer
                            {
                                const auto col{0ll};
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                            {
                                for (auto col{1ll}; col < left_margin; ++col)
                                {
                                    // temperature at the face boundary
                                    const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                    // pressure at the face boundary
                                    const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                    const auto density{gas.density(temp, pres)};
                                    const auto C{gas.specific_heat_capacity(temp, pres)};
                                    CHECK(mass_flux2(row, col) == volume_wfp(row) * density);
                                    CHECK(heat_flux2(row, col) == density * C * volume_wfp(row));
                                }
                            }
                            {
                                const auto col{left_margin};
                                // temperature at the face boundary
                                const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                // K = rho/mu
                                const auto density{gas.density(temp, pres)};
                                const auto K{gas.K(temp, pres)};
                                const auto r{grid_r.mesh_nodes(col)};
                                const auto ref_mass_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r / r_sandface)};
                                const auto rate{volume_rfp(row)};
                                CHECK_THAT(ref_mass_rate,
                                           WithinRel(
                                               density * rate,
                                               tol));
                                CHECK_THAT(mass_flux2(row, col),
                                           WithinRel(density * rate, tol));
                                // specific heat capacity of gas
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                CHECK_THAT(heat_flux2(row, col),
                                           WithinRel(density * C * rate, tol));
                            }
                            for (auto col{left_margin + 1ll}; col < grid_r.dual_size() - 1ll; ++col)
                            {
                                // temperature at the face boundary
                                const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                const auto K{gas.K(temp, pres)};
                                const auto density{gas.density(temp, pres)};
                                CHECK(K == rho(temp, pres) / mu(temp, pres));
                                const auto r{grid_r.mesh_nodes(col - 1ll)};
                                const auto r_next{grid_r.mesh_nodes(col)};
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                const auto mass_ref_rate{
                                    -2.0 * pi * k * h * K *
                                    (P(row, col) - P(row, col - 1ll)) / std::log(r_next / r)};

                                if (std::abs(mass_ref_rate) < tol)
                                {
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinAbs(mass_ref_rate, tol));
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinAbs(density * volume_rfp(row), tol));
                                    CHECK_THAT(heat_flux2(row, col),
                                               WithinAbs(density * C * mass_ref_rate, tol));
                                }
                                else
                                {
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinRel(mass_ref_rate, tol));
                                    INFO("row: " << row << ", col: " << col);
                                    CHECK_THAT(mass_flux2(row, col),
                                               WithinRel(density * volume_rfp(row), tol));
                                    CHECK_THAT(heat_flux2(row, col),
                                               WithinRel(density * C * mass_ref_rate, tol));
                                }
                            }
                            {
                                const auto col{grid_r.dual_size() - 1ll};
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                        }
                        else
                        { // check horizontal rates in impermeable layers
                            {
                                const auto col{0ll};
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                            for (auto col{1ll}; col < left_margin; ++col)
                            {
                                // temperature at the face boundary
                                const PointTD::T temp{(initial_state(row, col) + initial_state(row, col - 1ll)) / 2};
                                // pressure at the face boundary
                                const PointTD::P pres{(P(row, col) + P(row, col - 1ll)) / 2};
                                // density of gas
                                const auto density{gas.density(temp, pres)};
                                // specific heat capacity of gas
                                const auto C{gas.specific_heat_capacity(temp, pres)};
                                // this comes from cross flow data
                                INFO("row: " << row << ", col: " << col);
                                CHECK(mass_flux2(row, col) == density * volume_wfp(row));
                                CHECK(heat_flux2(row, col) == density * C * volume_wfp(row));
                            }

                            for (auto col{left_margin}; col < grid_r.dual_size(); ++col)
                            {
                                INFO("row: " << row << ", col: " << col);
                                CHECK(mass_flux2(row, col) == 0.0);
                                CHECK(heat_flux2(row, col) == 0.0);
                            }
                        }
                    }
#pragma endregion
#pragma region VERTICAL-RATES
                    for (auto row{0ll}; row < grid_z.dual_size(); ++row)
                    {
                        { // flow in the tube
                            const auto col{0ll};
                            CHECK_THAT(Q - well_loss_cum_sum,
                                       WithinRel(well_flow(row), tol));

                            PointTD::T temp{0.0};
                            PointTD::P pres{0.0};
                            if (row == 0ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row, col);
                                // pressure at the face boundary
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row - 1ll, col);
                                // pressure at the face boundary
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                // temperature at the face boundary
                                temp = (initial_state(row - 1ll, col) + initial_state(row, col)) / 2;
                                // pressure at the face boundary
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto density{gas.density(temp, pres)};
                            const auto C{gas.specific_heat_capacity(temp, pres)};

                            CHECK_THAT((Q - well_loss_cum_sum),
                                       WithinRel(heat_flux1(row, col) / C / density, tol));
                            if (row < grid_z.mesh_size())
                                well_loss_cum_sum += volume_wfp(row);
                        }
                        { // flow in the sandwich
                            const auto col{1ll};
                            CHECK(heat_flux1(row, col) == 0.0);
                            CHECK(mass_flux1(row, col) == 0.0);
                        }
                        { // flow in the cement
                            const auto col{2ll};
                            PointTD::T temp{0.0};
                            PointTD::P pres{0.0};
                            if (row == 0ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row, col);
                                // pressure at the face boundary
                                pres = P(row, col);
                            }
                            else if (row == grid_z.dual_size() - 1ll)
                            {
                                // temperature at the face boundary
                                temp = initial_state(row - 1ll, col);
                                // pressure at the face boundary
                                pres = P(row - 1ll, col);
                            }
                            else
                            {
                                // temperature at the face boundary
                                temp = (initial_state(row - 1ll, col) + initial_state(row, col)) / 2;
                                // pressure at the face boundary
                                pres = (P(row - 1ll, col) + P(row, col)) / 2;
                            }
                            const auto density{gas.density(temp, pres)};
                            const auto C{gas.specific_heat_capacity(temp, pres)};
                            CHECK(heat_flux1(row, col) / C / density == cement_flow(row));
                            CHECK(mass_flux1(row, col) == cement_flow(row) * density);
                        }
                        for (auto col{3ll}; col < grid_r.mesh_size(); ++col)
                        {
                            CHECK(heat_flux1(row, col) == 0.0);
                            CHECK(mass_flux1(row, col) == 0.0);
                        }
                    }
#pragma endregion
#pragma endregion
#pragma region CHECK-JT
                    //                 const auto &flux2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                    //                 const auto &flux2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                    //                 const auto &pressure{P};

                    //                 const auto JT_term{Properties::JT_FieldFactory::create_spatial(rates_factory)};

                    //                 const auto JT_temporal_term{Properties::JT_FieldFactory::create_temporal(rates_factory)};

                    //                 CHECK(JT_term.rows() == JT_temporal_term.rows());
                    //                 CHECK(JT_term.cols() == JT_temporal_term.cols());

                    //                 for (auto row{0ll}; row < JT_term.rows(); ++row)
                    //                 {
                    //                     {
                    //                         const auto col{0ll};
                    //                         CHECK_THAT(
                    //                             water.JT * (flux2_pos(row, col) * (pressure(row, col)) +
                    //                                         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
                    //                             WithinRel(JT_term.value(row, col), tol));
                    //                     }
                    //                     for (auto col{1ll}; col < JT_term.cols() - 1ll; ++col)
                    //                     {
                    //                         // INFO("row: " << row << "col: " << col);
                    //                         // CHECK_THAT(
                    //                         //     water.JT*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
                    //                         //         flux2_neg(row, col + 1ll) * (pressure(row, col + 1ll) - pressure(row, col))),
                    //                         //     WithinRel(JT_term.value(row, col), tol));

                    //                         INFO("row: " << row << "col: " << col);
                    //                         CHECK_THAT(
                    //                             water.JT * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) +
                    //                                         flux2_neg(row, col + 1ll) * pressure(row, col + 1ll) -
                    //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
                    //                             WithinRel(JT_term.value(row, col), tol));
                    //                     }
                    //                     {
                    //                         const auto col{JT_term.cols() - 1ll};
                    //                         // CHECK_THAT(
                    //                         //     water.JT*(flux2_pos(row, col) * (pressure(row, col) - pressure(row, col - 1ll)) +
                    //                         //         flux2_neg(row, col + 1ll) * (-pressure(row, col))),
                    //                         //     WithinRel(JT_term.value(row, col), tol));

                    //                         CHECK_THAT(
                    //                             water.JT * ((flux2_pos(row, col) - flux2_neg(row, col + 1ll)) * pressure(row, col) -
                    //                                         flux2_pos(row, col) * pressure(row, col - 1ll)),
                    //                             WithinRel(JT_term.value(row, col), tol));
                    //                     }

                    //                     {
                    //                         for (auto col{0ll}; col < left_margin; ++col)
                    //                             CHECK(JT_temporal_term.value(row, col) == 0.0);
                    //                     }
                    //                     {
                    //                         for (auto col{left_margin}; col < JT_temporal_term.cols(); ++col)
                    //                         {
                    //                             const auto ref{porosity(row) * water.adiabatic_factor * grid2D->volume(row, col) *
                    //                                            (rates_factory.pressure_field->P->value(row, col) -
                    //                                             rates_factory.pressure_field->P_prev->value(row, col))};
                    //                             INFO("row: " << row << ", col: " << col);
                    //                             CHECK(ref == JT_temporal_term.value(row, col));
                    //                         }
                    //                     }
                    //                 }

#pragma endregion
                    break;
                }
            }
        }
    }
#pragma endregion
}
