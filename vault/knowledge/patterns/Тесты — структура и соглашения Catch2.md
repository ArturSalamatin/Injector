---
tags: [pattern, testing, catch2]
date: 2026-04-22
---

# Тесты — структура и соглашения Catch2

## Организация файлов

```
tests/
├── includes/          ← вспомогательные .hpp (make_*, run_*)
│   ├── make_gas.hpp          — создать флюид (газ)
│   ├── make_water.hpp        — создать флюид (вода)
│   ├── make_grid2D.hpp       — создать 2D сетку
│   ├── make_well.hpp         — создать скважину
│   ├── make_history.hpp      — создать историю
│   ├── make_gas_test_context.hpp  — полный газовый контекст
│   ├── make_heat_test_context.hpp — контекст с теплом
│   ├── run_gas_test.hpp       — запустить газовый тест
│   ├── run_heat_test.hpp      — запустить тепловой тест
│   └── ... (20+ утилит)
└── test_data/
    ├── gas_launch.json        — полный конфиг газа
    ├── injector_launch.json   — полный конфиг жидкости
    └── input/*.csv            — таблицы свойств
```

## Соглашение: `#pragma region`

Тесты группируются по `#pragma region`:

```cpp
#pragma region GRID_TESTS
TEST_CASE("Grid generation works", "[grid]") { ... }
TEST_CASE("Grid refinement is correct", "[grid]") { ... }
#pragma endregion

#pragma region SOLVER_TESTS
TEST_CASE("FullImplicit solves Poisson equation", "[solver]") { ... }
#pragma endregion
```

Новые тесты должны копировать эту структуру.

## CMake-макрос

```cmake
# cmake/AddTest.cmake
add_catch2_test(grid_test)      # создаёт EXE + регистрирует в CTest
add_catch2_test(hydrodynamicsolver_test)
```

## Категории тестов (30+ файлов)

| Категория | Файлы |
|---|---|
| Сетки | `grid_test.cpp` |
| Граничные условия | `boundaryconditions_test.cpp`, `initialstate_test.cpp` |
| Метод расщепления | `basesplit_test.cpp`, `splitx/y_test.cpp`, `splitting_solver_*` |
| Гидродинамика | `hydrodynamicsolver_test.cpp`, `compressible_fluid_field_*_test.cpp`, `incompressible_*` |
| Газовые управления | `gas_field_*_control_test.cpp`, `GasFlow_test.cpp` |
| Теплоперенос | `HeatFlow_test.cpp`, `heat_compressible_fluid_field_*` |
| Фазы | `water_test.cpp`, `thermodynamic_parameters_test.cpp` |
| Скважина | `well_test.cpp`, `apply_well_test.cpp`, `cross_flow_test.cpp` |
| Поля | `flowfield_test.cpp`, `horizontalflow_test.cpp` |
| Конфигурация | `json_test.cpp`, `history_test.cpp`, `interpolator_test.cpp` |

## Связанные заметки

- [[Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[JSON-конфигурация — структура gas_launch.json]]
