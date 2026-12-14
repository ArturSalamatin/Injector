---
tags: [atlas, architecture, overview]
date: 2026-04-22
---

# Архитектура проекта — модульная FVM-библиотека на C++20

InjectorGPN — заголовочная шаблонная библиотека для численного моделирования фильтрации флюидов и теплопереноса в пласте. Компоновка: `Injector/` — ядро, `GasProducer/` и `LowCompressible/` — исполняемые модули.

## Верхний уровень

```
Injector/       ← заголовочная библиотека (~75 .hpp)
GasProducer/    ← DLL + EXE для газа (GasWrapper.h / .cpp)
LowCompressible/← DLL + EXE для жидкости (Wrapper.h / .cpp)
tests/          ← Catch2, 30+ тест-файлов
deps/eigen/     ← Eigen submodule
cmake/          ← Catch2.cmake, JSON_lib.cmake, AddTest.cmake
.doxygen/       ← генерация HTML + PDF
```

## Слои архитектуры

```
┌─────────────────────────────────────────────┐
│  GasWrapper / Wrapper  (точки входа, JSON)  │
├─────────────────────────────────────────────┤
│  SolverManager  (оркестрация)               │
│    ├── FullImplicitSolver (P, безусловно)   │
│    └── SplittingMethod ADI (T, P)           │
├─────────────────────────────────────────────┤
│  Model: Fluid, Collector, Well, Heat        │
│    ├── CompressibleGasField                 │
│    ├── IncompressibleFluidField             │
│    └── TemperatureField                     │
├─────────────────────────────────────────────┤
│  Grids: 1D + 2D (цилиндрические)           │
│  Properties: Logs, FlowField, FaceProps     │
└─────────────────────────────────────────────┘
```

## Ключевые потоки данных

1. **JSON → Фабрики**: `nlohmann::json` → `*Factory::create()` → `cptr<T>`
2. **Давление**: `FullImplicitSolver::advance(tau)` → СЛАУ → Eigen SparseLU
3. **Температура**: `TemperatureField::advance(tau)` → конвекция (upwind) + JT-эффект
4. **Скважина**: `WellControl::apply(P_field)` → распределение дебита по слоям

## Связанные заметки

- [[Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[Структура директорий и ключевые модули]]
- [[Solvers — FullImplicit и SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Grids — 1D и 2D структурированные сетки]]
- [[GasWrapper — интерфейс газового симулятора]]
- [[Wrapper — интерфейс жидкостного симулятора]]
