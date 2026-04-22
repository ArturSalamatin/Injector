/**
 * @file hydrodynamicsolver_test.cpp
 * @brief Тест сборки гидродинамических свойств коллектора (подвижность,
 *        пористость, проницаемость) на цилиндрической сетке для несжимаемой жидкости.
 */
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>

#include "includes/make_water.hpp"

#include <catch2/catch_test_macros.hpp>
#include <fstream>

using namespace std;
using namespace GPN;
using namespace GPN::Phases;
using namespace GPN::Grids;
using namespace GPN::CoordinateTypes;

using json = nlohmann::json;

const auto z_stencils{Grids::Factory::generate_dual_grid_stencils_uniform(0, 1, 5)};
const auto r_stencils{Grids::Factory::generate_dual_grid_stencils_uniform(0, 1, 11)};
// hydrodynamic logs
const auto is_permeable_stencils{
    Logs::RawDataFactory::generate_is_permeable(z_stencils)};
auto is_perforated_stencils{
    Logs::RawDataFactory::generate_is_permeable(z_stencils)};
const auto porosity_stencils{
    Logs::RawDataFactory::generate_porosity(z_stencils, is_permeable_stencils)};
const auto permeability_stencils{
    Logs::RawDataFactory::generate_permeability(z_stencils, is_permeable_stencils)};
const auto medium_compressibility_stencils{
    Logs::RawDataFactory::generate_medium_compressibility(z_stencils, is_permeable_stencils)};
const auto ext_pressure_stencils{
    Logs::RawDataFactory::generate_ext_pressure(z_stencils, is_permeable_stencils)};
// heat logs
const auto solid_density_stencils{
    Logs::RawDataFactory::generate_solid_density(z_stencils)};
const auto solid_specific_heatcapacity_stencils{
    Logs::RawDataFactory::generate_solid_specific_heatcapacity(z_stencils)};
const auto solid_heatconductivity_stencils{
    Logs::RawDataFactory::generate_conductivity(z_stencils)};

/** @brief Тест построения полей гидродинамических свойств коллектора
 *         (RocksProps) на основе данных каротажа и свойств жидкости из JSON. */
TEST_CASE("hydrodynamicsolver_test")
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

    const auto grid2D{Grids::CylinderGridFactory::create(z_stencils, r_stencils)};
    const auto &grid_z{grid2D->first_coord()};

    const Logs::Rocks::CoreSampleLogs core_data{
        is_permeable_stencils,
        is_perforated_stencils,
        porosity_stencils,
        permeability_stencils,
        ext_pressure_stencils,
        grid_z};

    const LiquidLogs::Hydrodynamics::BaseHydrodynamics
        base_hydrodynamics{
            core_data,
            medium_compressibility_stencils,
        };

    const LiquidProperties::Rocks::RocksProps<std::decay_t<decltype(*grid2D)>>
        collector_field{
            base_hydrodynamics, water, grid2D};

    // const Logs::Rocks::HeatLogs
    //     heat_logs{
    //         solid_density_stencils,
    //         solid_specific_heatcapacity_stencils,
    //         solid_heatconductivity_stencils,
    //         porosity_stencils,
    //         Phases::FluidFactory::create_water(1.0, 1.0),
    //         grid_z};

    // const Properties::Rocks::HeatProps
    //     heat_props{
    //         heat_logs, grid2D};
}
