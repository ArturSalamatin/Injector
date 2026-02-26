#include <iostream>
#include <fstream>
#include <vector>


#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>


#include <Injector/Model/Completion.hpp>


#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/set_is_permeable_stencils.hpp"
#include "includes/make_history.hpp"
#include "includes/get_completion.hpp"


using namespace Catch;
using namespace Catch::Matchers;
using json = nlohmann::json;

using namespace std;
using namespace GPN;
using namespace GPN::Grids;
using namespace GPN::Completion;

const double exact_tol{1e-12};

TEST_CASE("GasFlow_test")
{
    ifstream f("gasflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);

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
    for(auto row{0ll}; row < is_perforated_stencils.rows(); ++row)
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
    /*END*/

}
