#pragma once

#include <Injector/Model/Collector/SomeCollector.hpp>

#include "base_test_context.hpp"

template <typename Gas_t>
struct GasTestContext : BaseTestContext<GPN::Grids::CylinderGridRock>
{
    using Base = BaseTestContext<GPN::Grids::CylinderGridRock>;

    GasTestContext(const Gas_t &gas_, const json &data)
        : Base{data},
          gas{gas_},
          collector_data_factory{gas, Base::core_logs, Base::grid2D_rocks,
                                 Base::overall_temperature(), Base::overall_pressure()},
          collector_heat_data_factory{gas, Base::core_logs, Base::core_heat_logs,
                                      Base::extr_completion, Base::grid2D,
                                      Base::overall_temperature(), Base::overall_pressure()}
    {
    }

    GasTestContext(const GasTestContext &) = delete;
    GasTestContext(GasTestContext &&) = default;

    Gas_t gas;
    GPN::CollectorDataFactory<Gas_t, GPN::Grids::CylinderGridRock> collector_data_factory;
    GPN::CollectorHeatDataFactory<Gas_t, GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
        collector_heat_data_factory;
};

template <typename Gas_t>
auto make_gas_test_context(const Gas_t &gas, const json &data)
{
    return GasTestContext<Gas_t>{gas, data};
}
