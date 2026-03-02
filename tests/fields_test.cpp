#include <iostream>
#include <fstream>

#include <Injector/Grids/CoordinateTypes.h>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>

#include <Injector/Properties/Factory.hpp>
#include <Injector/Properties/LogsFactory.hpp>

#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/make_water.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace GPN;
using namespace std;

using VR = std::vector<RealType>;
using json = nlohmann::json;

/*input data*/
// z-grid data
const auto nLayers{5ull};
const auto grid_stencils{
    Grids::Factory::generate_dual_grid_stencils_uniform(0, 1, nLayers)};
// hydrodynamic logs
const auto is_permeable_stencils{
    Logs::RawDataFactory::generate_is_permeable(grid_stencils)};
auto is_perforated_stencils{
    Logs::RawDataFactory::generate_is_permeable(grid_stencils)};
const auto porosity_stencils{
    Logs::RawDataFactory::generate_porosity(grid_stencils, is_permeable_stencils)};
const auto permeability_stencils{
    Logs::RawDataFactory::generate_permeability(grid_stencils, is_permeable_stencils)};

const auto medium_compressibility_stencils{
    Logs::RawDataFactory::generate_medium_compressibility(grid_stencils, is_permeable_stencils)};
const auto ext_pressure_stencils{
    Logs::RawDataFactory::generate_ext_pressure(grid_stencils, is_permeable_stencils)};
const auto skin_stencils{
    Logs::RawDataFactory::generate_skin(grid_stencils, is_permeable_stencils)};
// heat logs
const auto solid_density_stencils{
    Logs::RawDataFactory::generate_solid_density(grid_stencils)};
const auto solid_specific_heatcapacity_stencils{
    Logs::RawDataFactory::generate_solid_specific_heatcapacity(grid_stencils)};
const auto solid_heatconductivity_stencils{
    Logs::RawDataFactory::generate_conductivity(grid_stencils)};

TEST_CASE("fields_tests")
{
    {
        auto it = std::ranges::find_if(
            is_perforated_stencils,
            [](RealType v)
            { return v == 1.0; });
        (*it) = 0.0;

        ifstream f("heatflow_test_data.json");
        REQUIRE(f.is_open());
        json data = json::parse(f);

#pragma region MAKE-FLUID
        const PhasePropertiesJT water{make_water(data)};
#pragma endregion

        const auto grid2D{
            Grids::CylinderGridFactory::create(grid_stencils, grid_stencils)};

        const auto &grid_z{grid2D->first_coord()};

        const Logs::Rocks::CoreSampleLogs core_data{
            is_permeable_stencils,
            is_perforated_stencils,
            porosity_stencils,
            permeability_stencils,
            grid_z};

        const LiquidLogs::Hydrodynamics::BaseHydrodynamics
            hydrodynamics{
                core_data,
                medium_compressibility_stencils,
                ext_pressure_stencils};

        const Logs::Rocks::HeatLogs heat_logs{
            solid_density_stencils,
            solid_specific_heatcapacity_stencils,
            solid_heatconductivity_stencils,
            porosity_stencils,
            Phases::FluidFactory::create_water(1.0, 1.0),
            grid_z};

        const LiquidProperties::Rocks::RocksProps<std::decay_t<decltype(*grid2D)>> 
        collector_field{
            hydrodynamics, water, grid2D};

        const Properties::Rocks::HeatProps heat_props{
            heat_logs, grid2D};
    }
    {
        Eigen::IOFormat CommaInitFmt(Eigen::StreamPrecision, Eigen::DontAlignCols, ", ", ", ", "", "", " << ", ";");
        Grids::RefinerVerticle refiner{0.1, is_permeable_stencils};

        auto temp = Grids::Factory::create_axes<CoordinateTypes::Z>(refiner, grid_stencils);

        cout << "is permeable:   " << is_permeable_stencils.transpose().format(CommaInitFmt) << endl;
        cout << "refined nodes:  " << temp.dual_nodes.transpose().format(CommaInitFmt) << endl;
        cout << "dual nodes:     " << temp.dual_stencils.dual_nodes.transpose().format(CommaInitFmt) << endl;

        const auto grid2D{
            Grids::CylinderGridFactory::create(refiner, grid_stencils, grid_stencils)};

        const auto &grid_z{grid2D->first_coord()};

        const Logs::Rocks::CoreSampleLogs core_data{
            is_permeable_stencils,
            is_perforated_stencils,
            porosity_stencils,
            permeability_stencils,
            grid_z};

        cout << "refined is_permeable: " << core_data.is_permeable.log_vals.transpose().format(CommaInitFmt) << endl;
        cout << "refined permeability: " << core_data.permeability.log_vals.transpose().format(CommaInitFmt) << endl;
        cout << "refined porosity:     " << core_data.porosity.log_vals.transpose().format(CommaInitFmt) << endl;

        const LiquidLogs::Hydrodynamics::BaseHydrodynamics
            hydrodynamics{
                core_data,
                medium_compressibility_stencils,
                ext_pressure_stencils};

        cout << "refined ext pressure:            " << hydrodynamics.ext_pressure.log_vals.transpose().format(CommaInitFmt) << endl;
        cout << "refined compressibility:         " << hydrodynamics.medium_compressibility.log_vals.transpose().format(CommaInitFmt) << endl;

        const Logs::Rocks::HeatLogs heat_logs{
            solid_density_stencils,
            solid_specific_heatcapacity_stencils,
            solid_heatconductivity_stencils,
            porosity_stencils,
            Phases::FluidFactory::create_water(1.0, 1.0),
            grid_z};

        cout << "refined density:             " << heat_logs.solid_density.log_vals.transpose().format(CommaInitFmt) << endl;
        cout << "refined spec heat cap:       " << heat_logs.solid_specific_heatcapacity.log_vals.transpose().format(CommaInitFmt) << endl;
        cout << "refined medium vol heat cap: " << heat_logs.medium_vol_heatcapacity.log_vals.transpose().format(CommaInitFmt) << endl;
    }
}
