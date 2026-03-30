/**
 * @file make_pressure_field_manager.hpp
 * @brief The file describes the well object creation from a json data
 *
 * 1. By default, an RFP pressure control is assumed. So, it is expected that the
 * nodes "collector->explicit->weights" and "history->rate" exist in the json file.
 *
 * 2. Bottomhole pressure control is introduced. So, instead of these two nodes one may expect
 * "history->control_type = bottomhole_pressure" and "history->dynamic->bottomhole_pressure".
 *
 * @author Arthur Salamatin
 * @date 2026-01-21
 */

#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Collector/SomeCollector.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>
#include <Injector/History/History.hpp>

template <
    template <template <typename, typename> typename, typename, typename, typename, typename> typename PressureField_t,
    template <typename, typename> typename CollectorDataFactory_t,
    typename Well_t,
    typename Gas_t>
auto make_pressure_field_manager(
    const GPN::RealType start_time,
    const CollectorDataFactory_t<Gas_t, GPN::Grids::CylinderGridRock> &collector_data_factory,
    const GPN::cptr<Well_t> &well,
    const GPN::cptr<GPN::History> history,
    const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks_ptr,
    const GPN::GridNodeValues2D &overall_temperature,
    GPN::GridNodeValues2D &overall_pressure)
{
    using namespace GPN;

    return std::make_shared<PressureField_t<
        CollectorDataFactory_t,
        GPN::Grids::CylinderGridRock, Gas_t,
        Well_t, GPN::History>>(
        start_time,
        collector_data_factory,
        *well,
        history,
        grid2D_rocks_ptr,
        overall_temperature,
        overall_pressure);
}

// template <template <typename, typename, typename, typename, typename> typename RatesFactory_t,
//           typename Well_t,
//           typename Gas_t,
//           typename PressureField_t>
// auto make_rates_field_manager(
//     const GPN::cptr<PressureField_t> ptr_pressure_field,
//     const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks_ptr,
//     const GPN::cptr<Well_t> &well,
//     const GPN::cptr<GPN::History> history,
//     const Gas_t &gas)
// {
//     using namespace GPN;

//     return std::make_shared<RatesFactory_t<
//         GPN::Grids::CylinderGridRock, Well_t,
//         GPN::History, Gas_t, PressureField_t>>(
//         ptr_pressure_field,
//         grid2D_rocks_ptr, well,
//         history, gas);
// }

template <template <typename, typename, typename, typename, typename> typename RatesFactory_t,
          typename Well_t,
          typename Gas_t,
          typename PressureField_t>
auto make_rates_field_manager(
    const GPN::cptr<PressureField_t> ptr_pressure_field,
    const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks_ptr,
    const GPN::cptr<Well_t> &well,
    const GPN::cptr<GPN::History> history,
    const Gas_t &gas,
    const GPN::GridNodeValues2D &overall_temperature)
{
    using namespace GPN;

    return std::make_shared<RatesFactory_t<
        GPN::Grids::CylinderGridRock, Well_t,
        GPN::History, Gas_t, PressureField_t>>(
        ptr_pressure_field,
        grid2D_rocks_ptr, well,
        history, gas, overall_temperature);
}
