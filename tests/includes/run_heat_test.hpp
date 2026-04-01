#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/History/History.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleRatesFactory.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluid.hpp>
#include <Injector/Solver/SolverManager.hpp>

#include "IC_BC.hpp"
#include "make_pressure_field_manager.hpp"
#include "make_temperature_field_manager.hpp"

template <
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    template <typename, typename> typename CollectorDataFactory_t,
    typename Well_t,
    typename Gas_t,
    typename CollectorHeatDataFactory_t>
auto run_heat_test(
    const GPN::cptr<Well_t> well,
    const GPN::cptr<GPN::History> history,
    const GPN::RealType start_time,
    const GPN::RealType t_minor_step,
    const Gas_t &water,
    const CollectorDataFactory_t<Gas_t, GPN::Grids::CylinderGridRock> &collector_data_factory,
    const CollectorHeatDataFactory_t &collector_heat_data_factory,
    const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks,
    const GPN::cptr<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> grid2D,
    const GPN::Logs::Geotherma &geotherma,
    GPN::GridNodeValues2D &overall_temperature,
    GPN::GridNodeValues2D &overall_pressure)
{
    auto ptr_pressure_field{
        make_pressure_field_manager<PressureField_t>(
            start_time, collector_data_factory,
            well, history, grid2D_rocks,
            overall_temperature, overall_pressure)};
    using CompressibleFluidField_t = std::decay_t<decltype(*ptr_pressure_field)>;

    auto ptr_rates_factory{
        make_rates_field_manager<GPN::FaceProperties::CompressibleRatesFactory>(
            ptr_pressure_field,
            grid2D_rocks, well, history, water)};
    using RatesFactory_t = std::decay_t<decltype(*ptr_rates_factory)>;

    const GPN::Heat::HeatBC bc{
        grid2D,
        std::make_shared<GPN::FunctorBC<
            GPN::History,
            CompressibleFluidField_t,
            RatesFactory_t>>(
            history, ptr_rates_factory, geotherma, grid2D),
        ptr_rates_factory};

    auto ptr_temperature_field{
        make_temperature_field_manager(
            start_time, collector_heat_data_factory,
            ptr_rates_factory, bc, history, grid2D,
            overall_temperature, overall_pressure)};

    GPN::EqSolver::SolverManagerGas solver_manager{history, ptr_rates_factory, ptr_temperature_field};
    solver_manager.run(t_minor_step);

    return std::make_pair(ptr_rates_factory, ptr_temperature_field);
}
