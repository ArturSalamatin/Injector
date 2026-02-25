
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace std;
using namespace GPN;
using namespace Catch;
using namespace Catch::Matchers;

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
}
