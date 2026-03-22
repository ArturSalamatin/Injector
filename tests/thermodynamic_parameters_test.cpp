#include <iostream>

#include <Eigen/Dense>

#include <Injector/Model/Phases/ThermodynamicParameters.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Phases/GasFactory.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace std;
using namespace GPN;
using namespace Catch;
using namespace Catch::Matchers;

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
