#include <iostream>

#include <Eigen/Dense>

#include <Injector/Model/Phases/ThermodynamicParameters.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace std;
using namespace GPN;
using namespace Catch;
using namespace Catch::Matchers;

struct TableLinearPropertyFactory
{
    TableLinearPropertyFactory(
        const auto t_min, const auto t_max,
        const auto p_min, const auto p_max,
        const auto a, const auto b, const auto c)
        : a{a}, b{b}, c{c},
          t_min{t_min}, t_max{t_max},
          p_min{p_min}, p_max{p_max}
    {
    }

    PhaseFieldProperties::SomePhaseTableProperty
    create_linear(const auto t_size, const auto p_size)
    {
        using namespace GPN;
        Eigen::ArrayX<RealType> T(t_size + 1ll), P(p_size + 1ll);
        const RealType t_step{(t_max - t_min) / t_size},
            p_step{(p_max - p_min) / p_size};
        for (auto row{0ll}; row < T.rows(); ++row)
            T(row) = t_min + t_step * row;
        for (auto row{0ll}; row < P.rows(); ++row)
            P(row) = p_min + p_step * row;

        Eigen::ArrayXX<RealType> table(T.rows(), P.rows());
        for (auto col{0ll}; col < P.rows(); ++col)
            for (auto row{0ll}; row < T.rows(); ++row)
            {
                table(row, col) = (*this)(T(row), P(col));
            }
        return {ColumnTD::T{T}, ColumnTD::P{P}, table};
    }

    const GPN::RealType operator()(const RealType T, const RealType P)
    {
        return c * (1 - T / a - P / b);
    }
    const GPN::RealType D_DT(const RealType T, const RealType P)
    {
        return -c/a;
    }
    const GPN::RealType D_DP(const RealType T, const RealType P)
    {
        return -c/b;
    }

    const GPN::RealType a, b, c, t_min, t_max, p_min, p_max;
};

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
        for (auto col{0ll}; col < a_temp.cols(); ++col)
        {
            for (auto row{0ll}; row < a_temp.rows(); ++row)
            {
                CHECK(a_temp(row, col) == val);
            }
        }
    }
    {
        using namespace PhaseFieldProperties;
        TableLinearPropertyFactory factory{
            -2.15, 1.0, -7.123351235, 4.4564561346, 1.0, 2.0, 3.0};
        const auto viscosity{Viscosity{factory.create_linear(15ll, 31ll)}};
        const auto density{Density{factory.create_linear(35ll, 71ll)}};
        const auto thermal_conductivity{ThermalConductivity{factory.create_linear(15ll, 31ll)}};
        const auto heat_capacity{HeatCapacity{factory.create_linear(35ll, 71ll)}};

        const auto t{0.0}, p{0.0};
        {
            std::cout
                << "exact: " << factory(t, p)
                << ", interp: " << viscosity(PointTD::T{t}, PointTD::P{p})
                << std::endl;
            CHECK_THAT(factory(t, p),
                       WithinRel(
                           viscosity(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
        {
            std::cout
                << "exact: " << factory.D_DP(t, p)
                << ", interp: " << viscosity.D_DP(PointTD::T{t}, PointTD::P{p})
                << std::endl;
            CHECK_THAT(factory.D_DP(t, p),
                       WithinRel(
                           viscosity.D_DP(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
        {
            std::cout
                << "exact: " << factory.D_DT(t, p)
                << ", interp: " << viscosity.D_DT(PointTD::T{t}, PointTD::P{p})
                << std::endl;
            CHECK_THAT(factory.D_DT(t, p),
                       WithinRel(
                           viscosity.D_DT(PointTD::T{t}, PointTD::P{p}),
                           exact_tol));
        }
    }
}
