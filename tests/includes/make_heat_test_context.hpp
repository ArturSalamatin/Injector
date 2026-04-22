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

/**
 * @brief Контекст теста для тепловых задач с жидким флюидом.
 * @details Расширяет BaseTestContext добавлением воды, гидродинамики, тепловых свойств пород,
 *          значений тепловых свойств на гранях и фабрик коллекторных данных.
 *          После конструирования применяет обсадную колонну к тепловым свойствам.
 *          Не копируется.
 * @tparam RockGrid_t Тип сетки пород.
 */
template <typename RockGrid_t>
struct HeatTestContext : BaseTestContext<RockGrid_t>
{
    /** @brief Базовый тип контекста. */
    using Base = BaseTestContext<RockGrid_t>;
    /** @brief Тип одномерной вертикальной сетки. */
    using Grid1D_t = typename Base::Grid1D_t;

    /**
     * @brief Конструктор из JSON-конфигурации.
     * @param data JSON-объект с параметрами расчёта.
     */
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

    /** @brief Свойства воды с поправкой Джоуля–Томсона. */
    GPN::PhasePropertiesJT water;
    /** @brief Базовая гидродинамика жидкости (сжимаемость, давление). */
    GPN::LiquidLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t> base_hydrodynamics;
    /** @brief Свойства пород на двумерной сетке (проницаемость и пористость). */
    GPN::LiquidProperties::Rocks::RocksProps<RockGrid_t> rock_field_props;
    /** @brief Тепловые каротажные свойства пород (теплопроводность насыщенной среды). */
    GPN::Logs::Rocks::HeatLogs<Grid1D_t> heat_logs;
    /** @brief Тепловые свойства пород, распределённые по двумерной сетке (в контрольных объёмах). */
    GPN::Properties::Rocks::HeatProps<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> heat_props;
    /** @brief Тепловые свойства пород на гранях сопряжённых контрольных объёмов. */
    GPN::FaceProperties::Rocks::HeatFaceProps<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> heat_face_props;
    /** @brief Фабрика коллекторных данных для гидродинамического решателя (давление). */
    GPN::CollectorDataFactory<GPN::PhasePropertiesJT, RockGrid_t> collector_data_factory;
    /** @brief Фабрика коллекторных данных для теплового решателя (температура). */
    GPN::CollectorHeatDataFactory<GPN::PhasePropertiesJT, GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
        collector_heat_data_factory;
};

/**
 * @brief Фабричная функция для создания HeatTestContext с сеткой пород CylinderGridRock.
 * @param data JSON-объект с параметрами расчёта.
 * @return Объект HeatTestContext<CylinderGridRock>.
 */
auto make_heat_test_context(const json &data)
{
    return HeatTestContext<GPN::Grids::CylinderGridRock>{data};
}
