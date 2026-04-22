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

/**
 * @brief Создаёт менеджер поля давления (PressureField) и оборачивает его в shared_ptr.
 * @tparam PressureField_t        Шаблон класса поля давления (5 параметров).
 * @tparam CollectorDataFactory_t Шаблон фабрики коллекторных данных (2 параметра).
 * @tparam Well_t                 Тип модели скважины.
 * @tparam Gas_t                  Тип газовой фазы.
 * @param start_time              Начальный момент времени [с].
 * @param collector_data_factory  Фабрика коллекторных данных для решателя давления.
 * @param well                    Указатель на объект скважины.
 * @param history                 Указатель на историю работы скважины.
 * @param grid2D_rocks_ptr        Указатель на сетку пород.
 * @param overall_temperature     Поле температуры в узлах сетки (константное).
 * @param overall_pressure        Поле давления в узлах сетки (изменяемое).
 * @return shared_ptr на объект PressureField.
 */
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

/**
 * @brief Создаёт менеджер фабрики расходов (RatesFactory) без поля температуры.
 * @tparam RatesFactory_t    Шаблон класса фабрики расходов (5 параметров).
 * @tparam Well_t            Тип модели скважины.
 * @tparam Gas_t             Тип газовой фазы.
 * @tparam PressureField_t   Тип поля давления.
 * @param ptr_pressure_field Указатель на поле давления.
 * @param grid2D_rocks_ptr   Указатель на сетку пород.
 * @param well               Указатель на объект скважины.
 * @param history            Указатель на историю работы скважины.
 * @param gas                Объект газовой фазы.
 * @return shared_ptr на объект RatesFactory.
 */
template <template <typename, typename, typename, typename, typename> typename RatesFactory_t,
          typename Well_t,
          typename Gas_t,
          typename PressureField_t>
auto make_rates_field_manager(
    const GPN::cptr<PressureField_t> ptr_pressure_field,
    const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks_ptr,
    const GPN::cptr<Well_t> &well,
    const GPN::cptr<GPN::History> history,
    const Gas_t &gas)
{
    using namespace GPN;

    return std::make_shared<RatesFactory_t<
        GPN::Grids::CylinderGridRock, Well_t,
        GPN::History, Gas_t, PressureField_t>>(
        ptr_pressure_field,
        grid2D_rocks_ptr, well,
        history, gas);
}

/**
 * @brief Создаёт менеджер фабрики расходов (RatesFactory) с учётом поля температуры.
 * @tparam RatesFactory_t    Шаблон класса фабрики расходов (5 параметров).
 * @tparam Well_t            Тип модели скважины.
 * @tparam Gas_t             Тип газовой фазы.
 * @tparam PressureField_t   Тип поля давления.
 * @param ptr_pressure_field  Указатель на поле давления.
 * @param grid2D_rocks_ptr    Указатель на сетку пород.
 * @param well                Указатель на объект скважины.
 * @param history             Указатель на историю работы скважины.
 * @param gas                 Объект газовой фазы.
 * @param overall_temperature Поле температуры (для учёта зависимости свойств от T).
 * @return shared_ptr на объект RatesFactory.
 */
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
