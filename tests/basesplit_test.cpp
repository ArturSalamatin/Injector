/**
 * @file basesplit_test.cpp
 * @brief Тест построения объекта BaseSplit метода расщепления на цилиндрической
 *        сетке: проверка инициализации по полям теплопроводности вдоль обеих осей.
 */
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>

#include <Injector/Solver/SplittingMethod/BaseSplit.hpp>

#include <catch2/catch_test_macros.hpp>

using namespace GPN;
using namespace GPN::Grids;
using namespace GPN::EqSolver::SplittingMethod;

// input data
const auto z_stencils{
    Grids::Factory::generate_dual_grid_stencils_uniform(0, 1, 5)};
const auto r_stencils{
    Grids::Factory::generate_dual_grid_stencils_uniform(0, 1, 11)};
const auto solid_heatconductivity_stencils{
    Logs::RawDataFactory::generate_conductivity(z_stencils)};

/** @brief Проверка конструирования BaseSplit на цилиндрической сетке (r; z)
 *         по полям теплопроводности на гранях контрольных объёмов. */
TEST_CASE("basesplit_test", "[splitting_method]")
{
    const auto grid2D{Grids::CylinderGridFactory::create(z_stencils, r_stencils)};
    const auto &grid{grid2D->first_coord()};

    const auto conductivity{
        Logs::HeatConductivityFactory::create(
            solid_heatconductivity_stencils, grid)};

    Properties::HeatConductivity conductivity_field{
        Properties::FieldFactory::create(
            conductivity,
            grid2D)};

    FaceProperties::HeatConductivity conductivity_field_face{
        FaceProperties::FaceInterpolatedFieldFactory::create(
            conductivity_field,
            grid2D)};

    BaseSplit base_split1{
        conductivity_field_face.face_vals_axes2,
        grid2D->first_coord().mesh_size(),
        grid2D->second_coord().mesh_size()};

    BaseSplit base_split2{
        conductivity_field_face.face_vals_axes1,
        grid2D->second_coord().mesh_size(),
        grid2D->first_coord().mesh_size()};
}
