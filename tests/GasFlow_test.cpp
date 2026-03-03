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

const double exact_tol{1e-12};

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
    const auto permeability_stencils{transfer_to_eigen(data["collector"]["permeability"].get<VR>(), 1e-12)};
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
    // medium compressibility is not included in the logs set for the Gas
    const GasLogs::Hydrodynamics::BaseHydrodynamics base_hydrodynamics{
        core_logs,
        // medium_compressibility_stencils,
        ext_pressure_stencils};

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

        const RFP_weights RFP_w{
            RFPFactory::create_from_container<Logs::RFP_weights>(
                StepProperty{RFP_weights_stencils},
                core_logs.is_permeable)};
        const CrossFlows cross_flows{
            from_coords, to_layers, RFP_w, core_logs.is_perforated};

        const shared_ptr<History> history{
            make_shared<History>(make_history(data))};

        using Well_t =
            decltype(WellReservoirFlowProfileControl{
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks});

        const ptr<Well_t> well{
            std::make_shared<Well_t>(
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks)};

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

        // rates field factory
        using GasRatesFactory_t =
            decltype(GasFaceProperties::CompressibleGasRatesFactory{
                ptr_pressure_field,
                grid2D_rocks, well, history, gas});
        auto ptr_rates_factory{make_shared<GasRatesFactory_t>(
            ptr_pressure_field,
            grid2D_rocks, well, history, gas)};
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

        const RFP_weights RFP_w{
            RFPFactory::create_from_container<Logs::RFP_weights>(
                StepProperty{RFP_weights_stencils},
                core_logs.is_permeable)};
        const CrossFlows cross_flows{
            from_coords, to_layers, RFP_w, core_logs.is_perforated};

        const shared_ptr<History> history{
            make_shared<History>(make_history(data))};

        using Well_t =
            decltype(WellReservoirFlowProfileControl{
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks});

        const ptr<Well_t> well{
            std::make_shared<Well_t>(
                rock_field_props,
                cross_flows,
                history,
                gas,
                grid2D_rocks)};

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

        // rates field factory
        using GasRatesFactory_t =
            decltype(GasFaceProperties::CompressibleGasRatesFactory{
                ptr_pressure_field,
                grid2D_rocks, well, history, gas});
        auto ptr_rates_factory{make_shared<GasRatesFactory_t>(
            ptr_pressure_field,
            grid2D_rocks, well, history, gas)};
    }
#pragma endregion
}
