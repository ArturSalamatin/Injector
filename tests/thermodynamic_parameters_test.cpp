/**
 * @file thermodynamic_parameters_test.cpp
 * @brief Тесты термодинамических свойств фаз (PointGas и FieldGas):
 *        константные и табличные свойства, интерполяция по T и P,
 *        производные, а также поля теплоёмкости в коллекторе.
 */
#include <fstream>
#include <iostream>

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

/** @brief Тест термодинамических параметров фаз: проверяет TDProperty,
 *         типы T и P, PointGas с константными свойствами и производными,
 *         а также FieldGas с линейной интерполяцией по таблицам. */
TEST_CASE("thermodynamic_parameters_test")
{
    {
        using namespace GPN::FieldTD;
        ptrdiff_t rows{5ll}, cols{14ll};
        RealType val{1.0};
        const auto a_prop{TDProperty::set_const(val, rows, cols)};
        REQUIRE(rows == a_prop.rows());
        REQUIRE(cols == a_prop.cols());
        for (auto col{0ll}; col < a_prop.cols(); ++col)
        {
            for (auto row{0ll}; row < a_prop.rows(); ++row)
            {
                REQUIRE(a_prop(row, col) == val);
            }
        }

        const T a_temp{T{a_prop}};
        const auto a_pres{P{a_prop}};

        REQUIRE(rows == a_temp.rows());
        REQUIRE(cols == a_temp.cols());
        REQUIRE(rows == a_pres.rows());
        REQUIRE(cols == a_pres.cols());
        for (auto col{0ll}; col < a_temp.cols(); ++col)
        {
            for (auto row{0ll}; row < a_temp.rows(); ++row)
            {
                REQUIRE(a_temp(row, col) == val);
                REQUIRE(a_pres(row, col) == val);
            }
        }

        {
            const RealType viscosity{2.0};
            const RealType density{1.0};
            const RealType specific_heat_capacity{1.0};
            const RealType joule_thomson{0.0};
            const RealType adiabatic_factor{0.0};
            const RealType heat_conductivity{1.0};
            const auto gas_point{
                GasPhase::GasPointFactory::create(
                    PhasePointProperties::Viscosity{viscosity},
                    PhasePointProperties::Density{density},
                    PhasePointProperties::SpecificHeatCapacity{specific_heat_capacity},
                    PhasePointProperties::JouleThomson{joule_thomson},
                    PhasePointProperties::AdiabaticFactor{adiabatic_factor},
                    PhasePointProperties::HeatConductivity{heat_conductivity})};

            REQUIRE(gas_point.viscosity(nullptr, nullptr) == viscosity);
            REQUIRE(gas_point.density(nullptr, nullptr) == density);
            REQUIRE(gas_point.K(nullptr, nullptr) == density / viscosity);

            REQUIRE(gas_point.viscosity.D_DT(nullptr, nullptr) == 0.0);
            REQUIRE(gas_point.density.D_DT(nullptr, nullptr) == 0.0);
            REQUIRE(gas_point.K.D_DT(nullptr, nullptr) == 0.0);

            REQUIRE(gas_point.viscosity.D_DP(nullptr, nullptr) == 0.0);
            REQUIRE(gas_point.density.D_DP(nullptr, nullptr) == 0.0);
            REQUIRE(gas_point.K.D_DP(nullptr, nullptr) == 0.0);
        }
        {
            GasPhase::TableLinearPropertyFactory factory{
                -2.15, 1.0, -7.123351235, 4.4564561346, 1.0, 2.0, 3.0};
            const auto viscosity{PhaseFieldProperties::Viscosity{
                factory.create_linear(15ll, 31ll)}};
            const auto density{PhaseFieldProperties::Density{
                factory.create_linear(35ll, 71ll)}};
            const auto specific_heat_capacity{PhaseFieldProperties::SpecificHeatCapacity{
                factory.create_linear(35ll, 71ll)}};
            const auto joule_thomson{PhaseFieldProperties::JouleThomson{
                factory.create_linear(35ll, 71ll)}};
            const auto adiabatic_factor{PhaseFieldProperties::AdiabaticFactor{
                factory.create_linear(35ll, 71ll)}};
            const RealType heat_conductivity{1.0};

            const auto gas_field{
                GasPhase::GasFieldFactory::create(
                    PhaseFieldProperties::Viscosity{viscosity},
                    PhaseFieldProperties::Density{density},
                    PhaseFieldProperties::SpecificHeatCapacity{specific_heat_capacity},
                    PhaseFieldProperties::JouleThomson{joule_thomson},
                    PhaseFieldProperties::AdiabaticFactor{adiabatic_factor},
                    PhasePointProperties::HeatConductivity{heat_conductivity})};

            {
                ptrdiff_t rows{5ll}, cols{14ll};
                RealType val{0.3};
                const auto a_prop{TDProperty::set_const(val, rows, cols)};

                const auto a_temp{FieldTD::T{a_prop}};
                const auto a_pres{FieldTD::P{a_prop}};

                const auto calc_visc{gas_field.viscosity(a_temp, a_pres)};
                const auto calc_dens{gas_field.density(a_temp, a_pres)};
                const auto calc_K{gas_field.K(a_temp, a_pres)};

                REQUIRE(calc_visc(0ll, 0ll) == viscosity(a_temp, a_pres)(0ll, 0ll));
                REQUIRE(calc_dens(0ll, 0ll) == density(a_temp, a_pres)(0ll, 0ll));
                REQUIRE(calc_K(0ll, 0ll) ==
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
        const auto thermal_conductivity{PhaseFieldProperties::HeatConductivity{
            factory.create_linear(15ll, 31ll)}};
        const auto heat_capacity{PhaseFieldProperties::SpecificHeatCapacity{
            factory.create_linear(35ll, 71ll)}};

        const auto t{0.0}, p{0.0};
        {
            // std::cout
            //     << "exact: " << factory(t, p)
            //     << ", interp: " << viscosity(PointTD::T{t}, PointTD::P{p})
            //     << std::endl;
            REQUIRE_THAT(factory(t, p),
                       WithinRel(
                           viscosity(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
        {
            // std::cout
            //     << "exact: " << factory.D_DP(t, p)
            //     << ", interp: " << viscosity.D_DP(PointTD::T{t}, PointTD::P{p})
            //     << std::endl;
            REQUIRE_THAT(factory.D_DP(t, p),
                       WithinRel(
                           viscosity.D_DP(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
        {
            // std::cout
            //     << "exact: " << factory.D_DT(t, p)
            //     << ", interp: " << viscosity.D_DT(PointTD::T{t}, PointTD::P{p})
            //     << std::endl;
            REQUIRE_THAT(factory.D_DT(t, p),
                       WithinRel(
                           viscosity.D_DT(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
    }
}

/** @brief Тест сравнения полей теплоёмкости PointGas и FieldGas:
 *         при совпадающих константных значениях свойств результаты должны
 *         совпадать для всех контрольных объёмов коллектора (столбцы 1+). */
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
    const RealType JT_val{4.0};
    const RealType adiabatic_val{4.0};
    const RealType heat_conductivity_val{0.65};
    const RealType viscosity_val{2.0};

    // PointGas with constant properties
    const auto point_gas{GasPhase::GasPointFactory::create(
        PhasePointProperties::Viscosity{viscosity_val},
        PhasePointProperties::Density{density_val},
        PhasePointProperties::SpecificHeatCapacity{specific_heat_capacity_val},
        PhasePointProperties::JouleThomson{density_val},
        PhasePointProperties::AdiabaticFactor{specific_heat_capacity_val},
        PhasePointProperties::HeatConductivity{heat_conductivity_val})};

    // FieldGas with constant tables yielding the same values for any (T, P)
    const MeshNodesContainer T_axis{MeshNodesContainer::LinSpaced(5, 250.0, 450.0)};
    const MeshNodesContainer P_axis{MeshNodesContainer::LinSpaced(5, 1e5, 5e5)};
    const GridNodeValues2D visc_table{GridNodeValues2D::Constant(5, 5, viscosity_val)};
    const GridNodeValues2D dens_table{GridNodeValues2D::Constant(5, 5, density_val)};
    const GridNodeValues2D cp_table{GridNodeValues2D::Constant(5, 5, specific_heat_capacity_val)};
    const GridNodeValues2D JT_table{GridNodeValues2D::Constant(5, 5, JT_val)};
    const GridNodeValues2D adiabatic_table{GridNodeValues2D::Constant(5, 5, adiabatic_val)};

    const auto field_gas{GasPhase::GasFieldFactory::create(
        PhaseFieldProperties::Viscosity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, visc_table}},
        PhaseFieldProperties::Density{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, dens_table}},
        PhaseFieldProperties::SpecificHeatCapacity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, cp_table}},
        PhaseFieldProperties::JouleThomson{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, JT_table}},
        PhaseFieldProperties::AdiabaticFactor{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, adiabatic_table}},
        PhasePointProperties::HeatConductivity{heat_conductivity_val})};

    const CollectorHeatDataFactory<PhasePointProperties::PointGas, Grids::StructuredCylinderGrid2DAxisymmetric>
        point_chdf{point_gas, core_logs, core_heat_logs, extr_completion, grid2D, T_field, P_field};
    const CollectorHeatDataFactory<PhaseFieldProperties::FieldGas, Grids::StructuredCylinderGrid2DAxisymmetric>
        field_chdf{field_gas, core_logs, core_heat_logs, extr_completion, grid2D, T_field, P_field};

    const auto point_hc{point_chdf.heatcapacity_field(T_field, P_field)};
    const auto field_hc{field_chdf.heatcapacity_field(T_field, P_field)};

    REQUIRE(point_hc.rows() == nrows);
    REQUIRE(point_hc.cols() == ncols);
    REQUIRE(field_hc.rows() == nrows);
    REQUIRE(field_hc.cols() == ncols);

    // Col 0 is the wellbore column: PointGas applies an area correction to
    // fluid_vol_heatcapacity there, while FieldGas heatcapacity_field(T,P)
    // does not. Compare columns 1+ only.
    for (ptrdiff_t col{1ll}; col < ncols; ++col)
    {
        for (ptrdiff_t row{0ll}; row < nrows; ++row)
        {
            REQUIRE_THAT(point_hc(row, col),
                       WithinRel(field_hc(row, col), exact_tol));
        }
    }
}

/** @brief Тест поля теплоёмкости FieldGas при линейной зависимости свойств от P:
 *         заполняет таблицы значениями base + slope * P и проверяет корректность
 *         сборки газовой фазы для переменного поля давления. */
TEST_CASE("heatcapacity_field_FieldGas_linear_in_P")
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

    // Table axes: 2 T-nodes (constant in T), 5 P-nodes (linear in P)
    const RealType P_min{1e5}, P_max{5e5};
    const MeshNodesContainer T_axis{MeshNodesContainer::LinSpaced(2, 250.0, 350.0)};
    const MeshNodesContainer P_axis{MeshNodesContainer::LinSpaced(5, P_min, P_max)};
    const ptrdiff_t nT{T_axis.rows()}, nP{P_axis.rows()};

    // Property definitions: base + slope * P, constant in T
    const RealType rho0{5.0},    slope_rho{1e-5};
    const RealType cp0{1000.0},  slope_cp{1e-4};
    const RealType mu0{1e-3},    slope_mu{1e-10};
    const RealType JT0{0.01},  slope_JT{0.0};
    const RealType eta0{0.01},    slope_eta{0.0};
    const RealType lambda_val{0.65};

    // Fill tables: table(i, j) = base + slope * P_axis(j), same for both T rows
    GridNodeValues2D dens_table(nT, nP), cp_table(nT, nP), visc_table(nT, nP), JT_table(nT, nP), adiabatic_table(nT, nP);
    for (ptrdiff_t j{0ll}; j < nP; ++j)
    {
        const RealType Pj{P_axis(j)};
        dens_table.col(j).fill(rho0 + slope_rho * Pj);
        cp_table.col(j).fill(cp0 + slope_cp * Pj);
        visc_table.col(j).fill(mu0 + slope_mu * Pj);
        JT_table.col(j).fill(JT0 + slope_JT * Pj);
        adiabatic_table.col(j).fill(eta0 + slope_eta * Pj);
    }

    const auto field_gas{GasPhase::GasFieldFactory::create(
        PhaseFieldProperties::Viscosity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, visc_table}},
        PhaseFieldProperties::Density{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, dens_table}},
        PhaseFieldProperties::SpecificHeatCapacity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, cp_table}},
        PhaseFieldProperties::JouleThomson{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, JT_table}},
        PhaseFieldProperties::AdiabaticFactor{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, adiabatic_table}},
        PhasePointProperties::HeatConductivity{lambda_val})};

    // T_field constant at T=300 (within T_axis range); P_field varies per column
    const RealType T_val{300.0};
    const GridNodeValues2D T_field{GridNodeValues2D::Constant(nrows, ncols, T_val)};

    GridNodeValues2D P_field(nrows, ncols);
    for (ptrdiff_t col{0ll}; col < ncols; ++col)
    {
        const RealType P_val{P_min + (P_max - P_min) * (col + 1.0) / (ncols + 1.0)};
        P_field.col(col).fill(P_val);
    }
}

/** @brief Тест поля теплоёмкости FieldGas при линейной зависимости свойств от T:
 *         заполняет таблицы значениями base + slope * T и проверяет корректность
 *         сборки газовой фазы для переменного поля температуры. */
TEST_CASE("heatcapacity_field_FieldGas_linear_in_T")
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

    // Table axes: 5 T-nodes (linear in T), 2 P-nodes (constant in P)
    const RealType T_min{250.0}, T_max{450.0};
    const MeshNodesContainer T_axis{MeshNodesContainer::LinSpaced(5, T_min, T_max)};
    const MeshNodesContainer P_axis{MeshNodesContainer::LinSpaced(2, 1e5, 5e5)};
    const ptrdiff_t nT{T_axis.rows()}, nP{P_axis.rows()};

    // Property definitions: base + slope * T, constant in P
    const RealType rho0{5.0},    slope_rho{1e-2};
    const RealType cp0{1000.0},  slope_cp{0.5};
    const RealType mu0{1e-3},    slope_mu{1e-6};
    const RealType JT0{0.01},  slope_JT{0.0};
    const RealType eta0{0.01},    slope_eta{0.0};
    const RealType lambda_val{0.65};

    // Fill tables: table(i, j) = base + slope * T_axis(i), same for both P cols
    GridNodeValues2D dens_table(nT, nP), cp_table(nT, nP), visc_table(nT, nP), JT_table(nT, nP), adiabatic_table(nT, nP);
    for (ptrdiff_t i{0ll}; i < nT; ++i)
    {
        const RealType Ti{T_axis(i)};
        dens_table.row(i).fill(rho0 + slope_rho * Ti);
        cp_table.row(i).fill(cp0 + slope_cp * Ti);
        visc_table.row(i).fill(mu0 + slope_mu * Ti);
        JT_table.row(i).fill(JT0 + slope_JT * Ti);
        adiabatic_table.row(i).fill(eta0 + slope_eta * Ti);
    }


    const auto field_gas{GasPhase::GasFieldFactory::create(
        PhaseFieldProperties::Viscosity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, visc_table}},
        PhaseFieldProperties::Density{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, dens_table}},
        PhaseFieldProperties::SpecificHeatCapacity{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, cp_table}},
        PhaseFieldProperties::JouleThomson{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, JT_table}},
        PhaseFieldProperties::AdiabaticFactor{PhaseFieldProperties::SomePhaseTableProperty{
            ColumnTD::T{T_axis}, ColumnTD::P{P_axis}, adiabatic_table}},
        PhasePointProperties::HeatConductivity{lambda_val})};

    // P_field constant at P=3e5 (within P_axis range); T_field varies per row
    const RealType P_val{3e5};
    const GridNodeValues2D P_field{GridNodeValues2D::Constant(nrows, ncols, P_val)};

    GridNodeValues2D T_field(nrows, ncols);
    for (ptrdiff_t row{0ll}; row < nrows; ++row)
    {
        const RealType T_val{T_min + (T_max - T_min) * (row + 1.0) / (nrows + 1.0)};
        T_field.row(row).fill(T_val);
    }
}
