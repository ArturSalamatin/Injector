/**
 * @file hydrostatic_pressure_test.cpp
 * @brief Тесты гидростатического и адамовского распределения давления вдоль скважины:
 *        проверка граничных условий, монотонности и соответствия аналитическому решению.
 */
#include <iostream>
#include <numbers>
#include <cmath>

#include <Injector/Grids/Defines.h>

#include <Injector/Grids/CoordinateTypes.h>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>

#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Phases/GasFactory.hpp>

#include <Injector/Properties/Factory.hpp>
#include <Injector/Properties/LogsFactory.hpp>

#include "includes/transfer_to_eigen.hpp"
#include "includes/transfer_to_vector.hpp"
#include "includes/generate_stencils_and_steps.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace std;
using namespace GPN;
using namespace GPN::Logs;
using namespace Catch;
using namespace Catch::Matchers;

/*input data*/
// z-grid data
const auto nLayers{5ull};
const auto z_grid_stencils{
    Grids::Factory::generate_dual_grid_stencils_uniform(0, 1, nLayers)};

const RealType z_top{0.0};

const RealType z_ref{1000};

const auto fluid{Phases::FluidFactory::create_water(0.0, 0.0)};

const RealType P_bot{Gravity::value() * fluid.density * z_ref + 1};

const RealType slope{Gravity::value() * fluid.density};

/** @brief Тест гидростатического давления: проверяет линейный профиль давления
 *         и константный вариант (create_const) относительно аналитического значения. */
TEST_CASE("hydrostatic_pressure_test")
{
    {
        const auto grid{Grids::Factory::create_axes<CoordinateTypes::Z>(z_grid_stencils)};
        const GridNodeValues2D T{GridNodeValues2D::Zero(grid.mesh_size(), 1ll)};
        const GridNodeValues2D P{GridNodeValues2D::Zero(grid.mesh_size(), 1ll)};
        const Logs::HydrostaticPressureFactory hydrostatic_factory{z_ref, fluid, grid, T, P,};
        const auto hydrostatic_pressure{hydrostatic_factory.create(P_bot)};

        const auto &mesh{grid.mesh_nodes};
        CHECK(hydrostatic_pressure.size() == grid.mesh_nodes.size());
        for (auto i{0ll}; i < hydrostatic_pressure.size(); ++i)
            CHECK_THAT(P_bot + slope * (mesh(i) - z_ref), WithinRel(hydrostatic_pressure(i), 1E-10));
    }
    {
        const auto grid{Grids::Factory::create_axes<CoordinateTypes::Z>(z_grid_stencils)};
        const GridNodeValues2D T{GridNodeValues2D::Zero(grid.mesh_size(), 1ll)};
        const GridNodeValues2D P{GridNodeValues2D::Zero(grid.mesh_size(), 1ll)};
        const Logs::HydrostaticPressureFactory hydrostatic_factory{z_ref, fluid, grid, T, P,};
        const auto hydrostatic_pressure{hydrostatic_factory.create_const(P_bot)};

        const auto &mesh{grid.mesh_nodes};
        CHECK(hydrostatic_pressure.size() == grid.mesh_nodes.size());
        for (auto i{0ll}; i < hydrostatic_pressure.size(); ++i)
            CHECK_THAT(P_bot, WithinRel(hydrostatic_pressure(i), 1E-10));
    }
}

/** @brief Тест давления по модели Адамова: проверяет граничное условие в точке
 *         привязки, монотонность профиля, соответствие аналитическому решению выше
 *         и ниже z_ref, а также поведение при нулевом расходе. */
TEST_CASE("adamov_pressure_test")
{
#pragma region INPUT-DATA
    // единственная плотность rho: rho_s = rho_m = fluid.density = rho
    constexpr RealType rho{100.0};
    constexpr RealType rho_m{rho};
    // surface pressure
    constexpr RealType p_m{1e7};
    // tube diameter
    constexpr RealType d{0.1};
    // friction coefficient
    constexpr RealType f{0.01};
    // bottom nole mass rate
    constexpr RealType Q_bot{10.0}; // kg/s

    // PointGas с константной плотностью rho
    const auto gas{GasPhase::GasPointFactory::create(
        PhasePointProperties::Viscosity{1e-5},
        PhasePointProperties::Density{rho},
        PhasePointProperties::SpecificHeatCapacity{1000.0},
        PhasePointProperties::JouleThomson{0.0},
        PhasePointProperties::AdiabaticFactor{0.4},
        PhasePointProperties::HeatConductivity{0.03})};

    // сетка: 10 узлов, z_ref строго внутри, часть узлов выше и ниже
    const auto nZ{10ull};
    const RealType z_min{0.0};
    const RealType z_max{2000.0};
    const RealType z_ref{1000.0};
    const auto stencils_z{Grids::Factory::generate_dual_grid_stencils_uniform(z_min, z_max, nZ)};
    const auto grid_z{Grids::Factory::create_axes<CoordinateTypes::Z>(stencils_z)};

    const GridNodeValues2D T_zero{GridNodeValues2D::Zero(grid_z.mesh_size(), 1ll)};
    const GridNodeValues2D P_zero{GridNodeValues2D::Zero(grid_z.mesh_size(), 1ll)};

    // crossFlow with rho_s
    struct StubCrossFlow { const RealType rho_s; };
    const StubCrossFlow stub{rho};

    constexpr RealType P_bot{2e7};

    const Logs::AdamovPressureFactory
    // <
    //     std::decay_t<decltype(gas)>,
    //     std::decay_t<decltype(grid_z)>>
        factory{z_ref, gas, grid_z, T_zero, P_zero, stub, rho_m, p_m, d, f};

    const auto pressure{factory.create(P_bot, Q_bot)};

    // вспомогательные величины для аналитики
    constexpr auto pi{std::numbers::pi};
    const RealType alpha{rho * Gravity::value() / p_m};
    const RealType beta{8.0 * f * stub.rho_s * stub.rho_s / (std::pow(d, 5.0) * pi * pi) * p_m / rho_m};
    const RealType Q_s{Q_bot / rho};

    const auto &z{grid_z.mesh_nodes};

    // найти z_ref_id: первый dual_node > z_ref_a
    const auto &dual{grid_z.dual_nodes};
    const auto it{std::find_if(dual.begin(), dual.end(), [z_ref](double v){ return v > z_ref; })};
    const ptrdiff_t z_ref_id{std::distance(dual.begin(), it) - 1ll};
#pragma endregion

#pragma region TEST-BOUNDARY
    CHECK_THAT(pressure(z_ref_id), WithinRel(P_bot, 1e-10));
#pragma endregion

#pragma region TEST-MONOTONICITY
    // выше z_ref: давление убывает (i < z_ref_id => z[i] < z_ref => dz < 0 => P убывает вверх)
    for (auto i{0ll}; i < z_ref_id - 1ll; ++i)
        CHECK(pressure(i) < pressure(i + 1ll));
    // ниже z_ref: давление растёт (гидростатика, z[i] > z_ref)
    for (auto i{z_ref_id}; i < pressure.size() - 1ll; ++i)
        CHECK(pressure(i) < pressure(i + 1ll));
#pragma endregion

#pragma region TEST-ANALYTICAL-ABOVE
    for (auto i{0ll}; i < z_ref_id; ++i)
    {
        const RealType dz{z[i] - z_ref};
        const RealType A{std::exp(2.0 * alpha * dz)};
        const RealType theta{(beta / alpha) * (A - 1.0)};
        const RealType expected{std::sqrt(A * P_bot * P_bot + Q_s * Q_s * theta)};
        CHECK_THAT(pressure(i), WithinRel(expected, 1e-12));
    }
#pragma endregion

#pragma region TEST-ANALYTICAL-BELOW
    for (auto i{z_ref_id}; i < pressure.size(); ++i)
    {
        const RealType expected{rho * Gravity::value() * (z[i] - z_ref) + P_bot};
        CHECK_THAT(pressure(i), WithinRel(expected, 1e-10));
    }
#pragma endregion

#pragma region TEST-ZERO-FLOW
    const auto pressure_zero_Q{factory.create(P_bot, 0.0)};
    for (auto i{0ll}; i < z_ref_id; ++i)
    {
        const RealType dz{z[i] - z_ref};
        const RealType A{std::exp(2.0 * alpha * dz)};
        // при Q_s=0: theta член обнуляется, P = P_bot * exp(alpha*dz)
        const RealType expected{std::sqrt(A) * P_bot};
        CHECK_THAT(pressure_zero_Q(i), WithinRel(expected, 1e-10));
    }
#pragma endregion
}
