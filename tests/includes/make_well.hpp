/**
 * @file make_well.hpp
 * @brief Фабричные функции для создания объекта скважины.
 * @author Arthur Salamatin
 * @date 2026-01-21
 */

#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Collector/SomeCollector.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>
#include <Injector/History/History.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>

/**
 * @brief Создаёт объект газовой скважины с начальными полями T и P.
 * @details Перегрузка для газовых задач: принимает каротаж пород (CoreSampleLogs),
 *          межпластовые перетоки, историю, газ, сетку пород и начальные поля.
 * @tparam Well_t  Шаблон класса скважины (4 параметра: History, Gas, Grid, CrossFlows).
 * @tparam Gas_t   Тип газовой фазы.
 * @param core_logs           Каротаж пород.
 * @param cross_flows         Параметры межпластовых перетоков.
 * @param history             Указатель на историю работы скважины.
 * @param gas                 Объект газовой фазы.
 * @param grid2D_rocks_ptr    Указатель на сетку пород.
 * @param overall_temperature Начальное поле температуры.
 * @param overall_pressure    Начальное поле давления.
 * @return shared_ptr на объект скважины Well_t.
 */
template <template <typename, typename, typename, typename> typename Well_t,
    typename Gas_t>
auto make_well(const GPN::Logs::Rocks::CoreSampleLogs<GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>> &core_logs,
               const GPN::CrossFlow::CrossFlows &cross_flows,
               const GPN::cptr<GPN::History> history,
               const Gas_t &gas,
               const GPN::cptr<GPN::Grids::CylinderGridRock> grid2D_rocks_ptr,
               const GPN::GridNodeValues2D &overall_temperature,
               const GPN::GridNodeValues2D &overall_pressure)
{
    using namespace GPN;

    return std::make_shared<Well_t<GPN::History, Gas_t, GPN::Grids::CylinderGridRock, GPN::CrossFlow::CrossFlows>>(
        core_logs,
        cross_flows,
        history,
        gas,
        grid2D_rocks_ptr,
        overall_temperature,
        overall_pressure);
}

/**
 * @brief Создаёт объект жидкостной скважины без начальных полей T и P.
 * @details Перегрузка для тепловых задач с жидким флюидом: принимает свойства пород
 *          на двумерной сетке (RocksProps), межпластовые перетоки, историю и флюид.
 * @tparam Well_t        Шаблон класса скважины (4 параметра: History, Fluid, Grid, CrossFlows).
 * @tparam Fluid_t       Тип флюидной фазы.
 * @tparam Grid2D_Rocks_t Тип двумерной сетки пород.
 * @param rock_field_props  Свойства пород на двумерной сетке.
 * @param cross_flows       Параметры межпластовых перетоков.
 * @param history           Указатель на историю работы скважины.
 * @param fluid             Объект флюидной фазы.
 * @param grid2D_rocks_ptr  Указатель на двумерную сетку пород.
 * @return shared_ptr на объект скважины Well_t.
 */
template <template <typename, typename, typename, typename> typename Well_t,
    typename Fluid_t,
    typename Grid2D_Rocks_t>
auto make_well(const GPN::LiquidProperties::Rocks::RocksProps<Grid2D_Rocks_t> &rock_field_props,
               const GPN::CrossFlow::CrossFlows &cross_flows,
               const GPN::cptr<GPN::History> history,
               const Fluid_t &fluid,
               const GPN::cptr<Grid2D_Rocks_t> grid2D_rocks_ptr)
{
    using namespace GPN;

    return std::make_shared<Well_t<GPN::History, Fluid_t, Grid2D_Rocks_t, GPN::CrossFlow::CrossFlows>>(
        rock_field_props,
        cross_flows,
        history,
        fluid,
        grid2D_rocks_ptr);
}
