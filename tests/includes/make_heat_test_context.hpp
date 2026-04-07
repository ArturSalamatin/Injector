/**
 * @file make_heat_test_context.hpp
 * @brief Aggregates all shared initialization objects for HeatFlow_test.
 *
 * @author Arthur Salamatin
 * @date 2026-04-01
 */

#pragma once

#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>

#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluid.hpp>
#include <Injector/Model/ExtrudedCasingFactory.hpp>

#include <Injector/Properties/FlowField.hpp>

#include "base_test_context.hpp"
#include "make_water.hpp"
#include "generate_stencils_and_steps.hpp"

template <typename RockGrid_t>
struct HeatTestContext : BaseTestContext<RockGrid_t>
{
    using Base = BaseTestContext<RockGrid_t>;
    using Grid1D_t = typename Base::Grid1D_t;

    HeatTestContext(const json &data)
        : Base{data},
          water{make_water(data)},
          base_hydrodynamics{Base::core_logs, read_compressibility_stensils(data)},
          rock_field_props{base_hydrodynamics, water, Base::grid2D_rocks},
          heat_logs{Base::core_heat_logs, Base::core_logs.porosity, water},
          heat_props{heat_logs, Base::grid2D},
          heat_face_props{heat_props, Base::grid2D},
          collector_data_factory{water, Base::core_logs, make_compressibility(data, Base::core_logs),
                                 Base::grid2D_rocks, Base::overall_temperature(), Base::overall_pressure()},
          collector_heat_data_factory{water, Base::core_logs, Base::core_heat_logs,
                                      Base::extr_completion, Base::grid2D,
                                      Base::overall_temperature(), Base::overall_pressure()}
    {
        heat_props.apply_well(Base::extr_completion);
        heat_face_props.apply_well(Base::extr_completion);
    }

    HeatTestContext(const HeatTestContext &) = delete;
    HeatTestContext(HeatTestContext &&) = default;

    GPN::PhasePropertiesJT water;
    GPN::LiquidLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t> base_hydrodynamics;
    GPN::LiquidProperties::Rocks::RocksProps<RockGrid_t> rock_field_props;
    GPN::Logs::Rocks::HeatLogs<Grid1D_t> heat_logs;
    GPN::Properties::Rocks::HeatProps<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> heat_props;
    GPN::FaceProperties::Rocks::HeatFaceProps<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> heat_face_props;
    GPN::CollectorDataFactory<GPN::PhasePropertiesJT, RockGrid_t> collector_data_factory;
    GPN::CollectorHeatDataFactory<GPN::PhasePropertiesJT, GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
        collector_heat_data_factory;
};

auto make_heat_test_context(const json &data)
{
    return HeatTestContext<GPN::Grids::CylinderGridRock>{data};
}
