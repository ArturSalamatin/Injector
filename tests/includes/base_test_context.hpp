/**
 * @file base_test_context.hpp
 * @brief Базовый контекст теста: сетки, каротажи, геотерма, начальные поля температуры и давления.
 */

#pragma once

#include <memory>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>
#include <Injector/Model/Completion.hpp>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Solver/State2D.hpp>

#include "make_grid2D.hpp"
#include "make_core_logs.hpp"
#include "make_geotherma.hpp"
#include "get_completion.hpp"
#include "IC_BC.hpp"

using json = nlohmann::json;

/**
 * @brief Базовый контекст теста: хранит сетки, каротажи, геотерму и начальные поля.
 * @details Инициализируется из JSON-конфигурации. Является базовым классом для
 *          GasTestContext и HeatTestContext. Не копируется.
 * @tparam RockGrid_t Тип сетки пород (отображения 2D сетки на коллектор).
 */
template <typename RockGrid_t>
struct BaseTestContext
{
    /** @brief Тип одномерной вертикальной сетки. */
    using Grid1D_t = GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>;

    /**
     * @brief Конструктор из JSON-конфигурации.
     * @details Строит двумерную сетку, сетку пород, обсадную колонну, каротажи,
     *          геотерму, а также начальные поля температуры и давления.
     * @param data JSON-объект с параметрами расчёта.
     */
    explicit BaseTestContext(const json &data)
        : grid2D{make_cylinder_grid2D(data)},
          grid2D_rocks{make_cylinder_grid2D_rocks(grid2D)},
          extr_completion{get_extr_completion(data)},
          core_logs{make_core_logs(data, grid2D->first_coord())},
          core_heat_logs{make_core_heat_logs(data, core_logs)},
          geotherma{make_geotherma_uptr(data, grid2D->first_coord())},
          initial_temperature_ptr{make_temperature_field_ptr(data, geotherma, grid2D)},
          initial_temperature{*initial_temperature_ptr},
          initial_pressure_ptr{make_pressure_field_ptr(data, core_logs.ext_pressure, grid2D)},
          initial_pressure{*initial_pressure_ptr}
    {
    }

    BaseTestContext(const BaseTestContext &) = delete;
    BaseTestContext(BaseTestContext &&) = default;

    /**
     * @brief Возвращает изменяемое поле температуры (текущее состояние).
     * @return Ссылка на двумерный массив значений температуры в узлах сетки.
     */
    GPN::GridNodeValues2D &overall_temperature() { return initial_temperature.cur_state; }

    /**
     * @brief Возвращает изменяемое поле давления (текущее состояние).
     * @return Ссылка на двумерный массив значений давления в узлах сетки.
     */
    GPN::GridNodeValues2D &overall_pressure()    { return initial_pressure.cur_state; }

    /**
     * @brief Возвращает неизменяемое поле температуры (текущее состояние).
     * @return Константная ссылка на двумерный массив значений температуры.
     */
    const GPN::GridNodeValues2D &overall_temperature() const { return initial_temperature.cur_state; }

    /**
     * @brief Возвращает неизменяемое поле давления (текущее состояние).
     * @return Константная ссылка на двумерный массив значений давления.
     */
    const GPN::GridNodeValues2D &overall_pressure()    const { return initial_pressure.cur_state; }

    /** @brief Указатель на двумерную цилиндрическую осесимметричную сетку. */
    GPN::cptr<GPN::Grids::StructuredCylinderGrid2DAxisymmetric> grid2D;
    /** @brief Указатель на сетку пород (отображение 2D сетки на коллектор). */
    GPN::cptr<RockGrid_t> grid2D_rocks;
    /** @brief Экструдированная обсадная колонна скважины. */
    GPN::Completion::ExtrudedCasing extr_completion;
    /** @brief Каротаж пород: пористость, проницаемость, внешнее давление и др. */
    GPN::Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
    /** @brief Каротаж тепловых свойств твёрдой матрицы пород. */
    GPN::Logs::Rocks::HeatSolidLogs<Grid1D_t> core_heat_logs;
    /** @brief Указатель на объект геотермы (пластовая температура). */
    std::unique_ptr<const GPN::Logs::Geotherma> geotherma;
    /** @brief Указатель на начальное состояние температурного поля. */
    GPN::cptr<GPN::EqSolver::State::State2D> initial_temperature_ptr;
    /** @brief Начальное состояние температурного поля (копия). */
    GPN::EqSolver::State::State2D initial_temperature;
    /** @brief Указатель на начальное состояние поля давления. */
    GPN::cptr<GPN::EqSolver::State::State2D> initial_pressure_ptr;
    /** @brief Начальное состояние поля давления (копия). */
    GPN::EqSolver::State::State2D initial_pressure;
};
