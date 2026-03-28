#include <iostream>
#include <fstream>

#include <Eigen/Dense>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Phases/ThermodynamicParameters.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Phases/GasFactory.hpp>
#include <Injector/Model/Collector/SomeCollector.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/make_grid2D.hpp"
#include "includes/make_core_logs.hpp"
#include "includes/get_completion.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace std;
using namespace GPN;
using namespace Catch;
using namespace Catch::Matchers;
using json = nlohmann::json;

const double exact_tol{1e-12};

TEST_CASE("thermodynamic_parameters_test")
{
    {
        using namespace GPN::FieldTD;
        ptrdiff_t rows{5ll}, cols{14ll};
        RealType val{1.0};
        const auto a_prop{TDProperty::set_const(val, rows, cols)};
        CHECK(rows == a_prop.rows());
        CHECK(cols == a_prop.cols());
        for (auto col{0ll}; col < a_prop.cols(); ++col)
        {
            for (auto row{0ll}; row < a_prop.rows(); ++row)
            {
                CHECK(a_prop(row, col) == val);
            }
        }

        const T a_temp{T{a_prop}};
        const auto a_pres{P{a_prop}};

        CHECK(rows == a_temp.rows());
        CHECK(cols == a_temp.cols());
        CHECK(rows == a_pres.rows());
        CHECK(cols == a_pres.cols());
        for (auto col{0ll}; col < a_temp.cols(); ++col)
        {
            for (auto row{0ll}; row < a_temp.rows(); ++row)
            {
                CHECK(a_temp(row, col) == val);
                CHECK(a_pres(row, col) == val);
            }
        }

        {
            const RealType viscosity{2.0};
            const RealType density{1.0};
            const RealType specific_heat_capacity{1.0};
            const RealType heat_conductivity{1.0};
            const auto gas_point{
                GasPhase::GasPointFactory::create(
                    PhasePointProperties::Viscosity{viscosity},
                    PhasePointProperties::Density{density},
                    PhasePointProperties::SpecificHeatCapacity{specific_heat_capacity},
                    PhasePointProperties::HeatConductivity{heat_conductivity})};

            CHECK(gas_point.viscosity(nullptr, nullptr) == viscosity);
            CHECK(gas_point.density(nullptr, nullptr) == density);
            CHECK(gas_point.K(nullptr, nullptr) == density / viscosity);

            CHECK(gas_point.viscosity.D_DT(nullptr, nullptr) == 0.0);
            CHECK(gas_point.density.D_DT(nullptr, nullptr) == 0.0);
            CHECK(gas_point.K.D_DT(nullptr, nullptr) == 0.0);

            CHECK(gas_point.viscosity.D_DP(nullptr, nullptr) == 0.0);
            CHECK(gas_point.density.D_DP(nullptr, nullptr) == 0.0);
            CHECK(gas_point.K.D_DP(nullptr, nullptr) == 0.0);
        }
        {
            GasPhase::TableLinearPropertyFactory factory{
                -2.15, 1.0, -7.123351235, 4.4564561346, 1.0, 2.0, 3.0};
            const auto viscosity{PhaseFieldProperties::Viscosity{
                factory.create_linear(15ll, 31ll)}};
            const auto density{PhaseFieldProperties::Density{
                factory.create_linear(35ll, 71ll)}};
            const auto specific_heat_capacity{PhaseFieldProperties::Density{
                factory.create_linear(35ll, 71ll)}};
            const RealType heat_conductivity{1.0};

            const auto gas_field{
                GasPhase::GasFieldFactory::create(
                    PhaseFieldProperties::Viscosity{viscosity},
                    PhaseFieldProperties::Density{density},
                    PhaseFieldProperties::SpecificHeatCapacity{specific_heat_capacity},
                    PhasePointProperties::HeatConductivity{heat_conductivity})};

            {
                ptrdiff_t rows{5ll}, cols{14ll};
                RealType val{0.3};
                const auto a_prop{TDProperty::set_const(val, rows, cols)};

                const auto a_temp{FieldTD::T{a_prop}};
                const auto a_pres{FieldTD::P{a_prop}};

                const auto calc_visc{gas_field.viscosity(a_temp, a_pres)};
                std::cout << "viscosity:\n"
                          << calc_visc.transpose() << std::endl;
                const auto calc_dens{gas_field.density(a_temp, a_pres)};
                std::cout << "density:\n"
                          << calc_dens.transpose() << std::endl;
                const auto calc_K{gas_field.K(a_temp, a_pres)};
                std::cout << "K:\n"
                          << calc_K.transpose() << std::endl;

                CHECK(calc_visc(0ll, 0ll) == viscosity(a_temp, a_pres)(0ll, 0ll));
                CHECK(calc_dens(0ll, 0ll) == density(a_temp, a_pres)(0ll, 0ll));
                CHECK(calc_K(0ll, 0ll) ==
                      density(a_temp, a_pres)(0ll, 0ll) /
                          viscosity(a_temp, a_pres)(0ll, 0ll));
            }
        }
    }
    {
        //    using namespace PhaseFieldProperties;
        GasPhase::TableLinearPropertyFactory factory{
            -2.15, 1.0, -7.123351235, 4.4564561346, 1.0, 2.0, 3.0};
        const auto viscosity{PhaseFieldProperties::Viscosity{
            factory.create_linear(15ll, 31ll)}};
        const auto density{PhaseFieldProperties::Density{
            factory.create_linear(35ll, 71ll)}};
        const auto thermal_conductivity{PhaseFieldProperties::ThermalConductivity{
            factory.create_linear(15ll, 31ll)}};
        const auto heat_capacity{PhaseFieldProperties::SpecificHeatCapacity{
            factory.create_linear(35ll, 71ll)}};

        const auto t{0.0}, p{0.0};
        {
            // std::cout
            //     << "exact: " << factory(t, p)
            //     << ", interp: " << viscosity(PointTD::T{t}, PointTD::P{p})
            //     << std::endl;
            CHECK_THAT(factory(t, p),
                       WithinRel(
                           viscosity(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
        {
            // std::cout
            //     << "exact: " << factory.D_DP(t, p)
            //     << ", interp: " << viscosity.D_DP(PointTD::T{t}, PointTD::P{p})
            //     << std::endl;
            CHECK_THAT(factory.D_DP(t, p),
                       WithinRel(
                           viscosity.D_DP(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
        {
            // std::cout
            //     << "exact: " << factory.D_DT(t, p)
            //     << ", interp: " << viscosity.D_DT(PointTD::T{t}, PointTD::P{p})
            //     << std::endl;
            CHECK_THAT(factory.D_DT(t, p),
                       WithinRel(
                           viscosity.D_DT(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
    }
}

TEST_CASE("heatcapacity_field_PointGas_vs_FieldGas")
{
    using namespace GPN;

    std::ifstream f("gasflow_test_data.json");
    REQUIRE(f.is_open());
    json data = json::parse(f);

    const auto grid2D{make_cylinder_grid2D(data)};
    const auto &grid_z{grid2D->first_coord()};
    const auto core_logs{make_core_logs(data, grid_z)};
    const auto core_heat_logs{make_core_heat_logs(data, core_logs)};
    const auto extr_completion{get_extr_completion(data)};

    const ptrdiff_t nrows{grid2D->first_coord().mesh_size()};
    const ptrdiff_t ncols{grid2D->second_coord().mesh_size()};

    const RealType T_val{300.0};
    const RealType P_val{2e5};
    const GridNodeValues2D T_field{GridNodeValues2D::Constant(nrows, ncols, T_val)};
    const GridNodeValues2D P_field{GridNodeValues2D::Constant(nrows, ncols, P_val)};

    const RealType density_val{3.0};
    const RealType specific_heat_capacity_val{4.0};
    const RealType heat_conductivity_val{0.65};
    const RealType viscosity_val{2.0};

    // PointGas with constant properties
    const auto point_gas{GasPhase::GasPointFactory::create(
        PhasePointProperties::Viscosity{viscosity_val},
        PhasePointProperties::Density{density_val},
        PhasePointProperties::SpecificHeatCapacity{specific_heat_capacity_val},
        PhasePointProperties::HeatConductivity{heat_conductivity_val})};

    // FieldGas with constant tables yielding the same values for any (T, P)
    const MeshNodesContainer T_axis{MeshNodesContainer::LinSpaced(5, 250.0, 450.0)};
    const MeshNodesContainer P_axis{MeshNodesContainer::LinSpaced(5, 1e5, 5e5)};
    const GridNodeValues2D visc_table{GridNodeValues2D::Constant(5, 5, viscosity_val)};
    const GridNodeValues2D dens_table{GridNodeValues2D::Constant(5, 5, density_val)};
    const GridNodeValues2D cp_table{GridNodeValues2D::Constant(5, 5, specific_heat_capacity_val)};

    const auto field_gas{GasPhase::GasFieldFactory::create(
        PhaseFieldProperties::Viscosity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, visc_table}},
        PhaseFieldProperties::Density{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, dens_table}},
        PhaseFieldProperties::SpecificHeatCapacity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, cp_table}},
        PhasePointProperties::HeatConductivity{heat_conductivity_val})};

    const CollectorHeatDataFactory<PhasePointProperties::PointGas, Grids::StructuredCylinderGrid2DAxisymmetric>
        point_chdf{point_gas, core_logs, core_heat_logs, extr_completion, grid2D, T_field, P_field};
    const CollectorHeatDataFactory<PhaseFieldProperties::FieldGas, Grids::StructuredCylinderGrid2DAxisymmetric>
        field_chdf{field_gas, core_logs, core_heat_logs, extr_completion, grid2D, T_field, P_field};

    const auto point_hc{point_chdf.heatcapacity_field(T_field, P_field)};
    const auto field_hc{field_chdf.heatcapacity_field(T_field, P_field)};

    CHECK(point_hc.rows() == nrows);
    CHECK(point_hc.cols() == ncols);
    CHECK(field_hc.rows() == nrows);
    CHECK(field_hc.cols() == ncols);

    // Col 0 is the wellbore column: PointGas applies an area correction to
    // fluid_vol_heatcapacity there, while FieldGas heatcapacity_field(T,P)
    // does not. Compare columns 1+ only.
    for (ptrdiff_t col{1ll}; col < ncols; ++col)
    {
        for (ptrdiff_t row{0ll}; row < nrows; ++row)
        {
            CHECK_THAT(point_hc(row, col),
                       WithinRel(field_hc(row, col), exact_tol));
        }
    }
}
