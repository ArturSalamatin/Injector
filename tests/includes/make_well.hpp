/**
 * @file make_history.hpp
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
#include <Injector/Properties/Logs.hpp>
#include <Injector/Model/Collector/SomeCollector.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>
#include <Injector/History/History.hpp>

using VR = std::vector<GPN::RealType>;

// template <
//     template <typename History_t, typename Gas_t, typename Grid2D_t, typename CrossFlow_t> typename Well_t>
template <template <typename, typename, typename, typename> typename Well_t,
    typename Gas_t>
auto make_well(const GPN::Logs::Rocks::CoreSampleLogs<GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>> &core_logs,
               const GPN::CrossFlow::CrossFlows &cross_flows,
               const GPN::cptr<GPN::History> history,
               const Gas_t &gas,
               const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks_ptr,
               const GPN::cMapGridNodeValues2D overall_temperature)
{
    using namespace GPN;

    return std::make_shared<Well_t<GPN::History, Gas_t, GPN::Grids::CylinderGridRock, GPN::CrossFlow::CrossFlows>>(
        core_logs,
        cross_flows,
        history,
        gas,
        grid2D_rocks_ptr,
        overall_temperature);
}
