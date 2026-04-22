/**
 * @file make_gas_test_context.hpp
 * @brief Контекст теста для газовых задач: хранит газ, фабрики коллекторных данных.
 */

#pragma once

#include <Injector/Model/Collector/SomeCollector.hpp>

#include "base_test_context.hpp"

/**
 * @brief Контекст теста для газовых задач.
 * @details Расширяет BaseTestContext добавлением объекта газовой фазы и фабрик
 *          коллекторных данных для давления и температуры. Не копируется.
 * @tparam Gas_t Тип газовой фазы (PointGas или FieldGas).
 */
template <typename Gas_t>
struct GasTestContext : BaseTestContext<GPN::Grids::CylinderGridRock>
{
    /** @brief Базовый тип контекста. */
    using Base = BaseTestContext<GPN::Grids::CylinderGridRock>;

    /**
     * @brief Конструктор.
     * @param gas_  Объект газовой фазы.
     * @param data  JSON-объект с параметрами расчёта.
     */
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

    /** @brief Объект газовой фазы. */
    Gas_t gas;
    /** @brief Фабрика коллекторных данных для гидродинамического решателя (давление). */
    GPN::CollectorDataFactory<Gas_t, GPN::Grids::CylinderGridRock> collector_data_factory;
    /** @brief Фабрика коллекторных данных для теплового решателя (температура). */
    GPN::CollectorHeatDataFactory<Gas_t, GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
        collector_heat_data_factory;
};

/**
 * @brief Фабричная функция для создания GasTestContext.
 * @tparam Gas_t Тип газовой фазы.
 * @param gas  Объект газовой фазы.
 * @param data JSON-объект с параметрами расчёта.
 * @return Объект GasTestContext<Gas_t>.
 */
template <typename Gas_t>
auto make_gas_test_context(const Gas_t &gas, const json &data)
{
    return GasTestContext<Gas_t>{gas, data};
}
