/**
 * @file make_temperature_field_manager.hpp
 * @brief Фабричная функция для создания менеджера поля температуры (TemperatureField).
 *
 * @author Arthur Salamatin
 * @date 2026-01-21
 */

#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/History/History.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

#include <Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp>
#include <Injector/Model/Heat/TemperatureField.hpp>

/**
 * @brief Создаёт менеджер поля температуры (TemperatureField) и оборачивает его в shared_ptr.
 * @tparam FlowFactory_t       Тип фабрики расходов (поставляет тепловые потоки на гранях).
 * @tparam Gas_t               Тип флюидной фазы.
 * @tparam CollectorGrid2D_t   Тип двумерной сетки коллектора (по умолчанию — основная сетка).
 * @tparam SolverGrid2D_t      Тип двумерной сетки решателя (по умолчанию — основная сетка).
 * @param start_time                  Начальный момент времени [с].
 * @param collector_heat_data_factory Фабрика тепловых коллекторных данных.
 * @param mass_flux_factory           Указатель на фабрику расходов (тепловые потоки).
 * @param bc                          Граничные условия для уравнения теплопередачи.
 * @param history                     Указатель на историю работы скважины.
 * @param grid2D_ptr                  Указатель на двумерную сетку решателя.
 * @param overall_temperature         Поле температуры в узлах сетки (изменяемое).
 * @param overall_pressure            Поле давления в узлах сетки (константное).
 * @return shared_ptr на объект TemperatureField.
 */
template <
    typename FlowFactory_t,
    typename Gas_t,
    typename CollectorGrid2D_t = GPN::Grids::StructuredCylinderGrid2DAxisymmetric,
    typename SolverGrid2D_t = GPN::Grids::StructuredCylinderGrid2DAxisymmetric>
auto make_temperature_field_manager(
    const GPN::RealType start_time,
    const GPN::CollectorHeatDataFactory<Gas_t, CollectorGrid2D_t> &
        collector_heat_data_factory,
    const GPN::cptr<FlowFactory_t> mass_flux_factory,
    const GPN::Heat::HeatBC<FlowFactory_t> &bc,
    const GPN::cptr<GPN::History> history,
    const GPN::cptr<SolverGrid2D_t> grid2D_ptr,
    GPN::GridNodeValues2D &overall_temperature,
    const GPN::GridNodeValues2D &overall_pressure)
{
    using namespace GPN;

    return std::make_shared<Heat::TemperatureField<
        CollectorHeatDataFactory<Gas_t, CollectorGrid2D_t>,
        FlowFactory_t,
        SolverGrid2D_t, Gas_t,
        GPN::History>>(
        start_time,
        collector_heat_data_factory,
        mass_flux_factory,
        bc,
        history,
        grid2D_ptr,
        overall_temperature,
        overall_pressure);
}
