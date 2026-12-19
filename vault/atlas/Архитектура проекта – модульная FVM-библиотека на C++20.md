---
tags: [atlas, architecture, overview]
date: 2026-04-22
updated: 2026-12-16
---

# Архитектура проекта – модульная FVM-библиотека на C++20

`InjectorGPN` – заголовочная шаблонная библиотека на C++20 (`namespace GPN`) для связанного численного моделирования фильтрации флюидов и теплопереноса в многопластовом коллекторе и стволе скважины. Компоновка: `Injector/` – ядро, `GasProducer/` и `LowCompressible/` – DLL и CLI-исполняемые модули. Подробная контрактная матрица всех абстракций, реализаций и рецептов расширения ведётся в `.agents/project/architecture-map.md`.

## Верхний уровень

```text
Injector/        ← заголовочная библиотека (75 .hpp + 2 .h = 77 файлов, 0 .cpp)
GasProducer/     ← DLL GasProducerGPN + EXE GasProducer (GasWrapper.h / .cpp, gas_main.cpp)
LowCompressible/ ← DLL LowCompressibleGPN + EXE LowCompressible (Wrapper.h / .cpp, main.cpp)
tests/           ← Catch2 v3.6.0 (32 файла *_test.cpp, test_data/, includes/)
deps/eigen/      ← Eigen git submodule
cmake/           ← Catch2.cmake, JSON_lib.cmake, AddTest.cmake
.doxygen/        ← генерация HTML + PDF (awesome-css submodule)
```

*Примечание по связности (см. `DEBT-003`):* на текущем этапе `Completion.hpp`, `Wrapper.cpp` и `GasWrapper.cpp` временно включают вспомогательные фабрики из `tests/includes/`.

## Слои архитектуры

```text
┌───────────────────────────────────────────────────────────────────┐
│  GasWrapper / Wrapper  (точки входа DLL/EXE, разбор JSON)         │
├───────────────────────────────────────────────────────────────────┤
│  SolverManager / SolverManagerGas  (оркестрация по History)       │
│    ├── FullImplicit::{Solver, WellRateControlSolver} (LC)         │
│    ├── IterativeSolvers::SimpleIterationSolver       (GP, Ньютон) │
│    ├── Heat::FullImplicit::FullImplicitSolver        (T)          │
│    └── SplittingMethod::Solver (ADI: BaseSplit, SplitX, SplitY)   │
├───────────────────────────────────────────────────────────────────┤
│  Model: Collector, Completion, Phases, Well, Hydrodynamic, Heat   │
│    ├── CompressibleGasField / CompressibleFluidField / Incomp...  │
│    ├── SomeWell / GasWells::SomeWell (+ BCFunctorBase, CrossFlow) │
│    └── TemperatureField (std::conditional_t: EmptyJT vs JT)       │
├───────────────────────────────────────────────────────────────────┤
│  Grids: CoordinateSystem2D/3D, AxesGrid, StructuredGrid2D, Map    │
│  Properties & History: Field, Logs, FlowField, FaceProps, History │
└───────────────────────────────────────────────────────────────────┘
```

## Ключевые потоки данных

1. **JSON → Фабрики:** `nlohmann::json` → `HistoryFactory`, `CollectorDataFactory`, `CollectorHeatDataFactory`, `ExtrudedCasingFactory` → `cptr<T>` (см. `DEBT-002`).
2. **Давление:** `CompressibleFluidField::set_pressure_field` / `CompressibleGasField::set_pressure_field` → `CompressibleFluidSolverFactory` / `CompressibleGasSolverFactory` → `FullImplicit::Solver::advance(tau)` или `SimpleIterationSolver::advance(tau)` (через `Eigen::SparseLU`).
3. **Расходы и потоки на гранях:** `CompressibleRatesFactory::set_flow_field` / `CompressibleGasRatesFactory::set_flow_field` (на базе `SomeRatesFactory`) → `ReservoirFlowField` / `HeatFlowField` + `JT_FieldFactory`.
4. **Температура:** `SolverManagerGas` (или `SolverManager`) → `TemperatureField::set_temperature_field(step, record)` → `CompressibleGasTempSolverFactory` → `Heat::FullImplicit::FullImplicitSolver` (upwind-конвекция + Джоуль–Томсон + адиабатический вклад).
5. **Скважина:** реализации `Wells::SomeWell` / `GasWells::SomeWell` создают `GeneralBC` (`boundary_condition_factory` / `hydro_bc`) на основе `BCFunctorBase` и `CrossFlows`, а также вычисляют `RFP`, `WFP` и давление вдоль ствола (`HydrostaticPressureFactory` / `AdamovPressureFactory`).

## Контракты и связные заметки

- Машинно-ориентированная карта контрактов: `.agents/project/architecture-map.md`
- Физические модели и знаковые соглашения: `.agents/project/models-and-notation.md`
- [[Стек технологий – C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[Структура директорий и ключевые модули]]
- [[Solvers – FullImplicit и SplittingMethod]]
- [[Model – коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Grids – 1D и 2D структурированные сетки]]
- [[GasWrapper – интерфейс газового симулятора]]
- [[Wrapper – интерфейс жидкостного симулятора]]
