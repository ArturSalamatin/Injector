---
tags: [atlas, solver, numerical-methods]
date: 2026-04-22
updated: 2026-12-16
---

# Solvers – FullImplicit, SimpleIteration и SplittingMethod

Полные шаблонные контракты и зависимости решателей приведены в `.agents/project/architecture-map.md` (§2.7 и §4).

## Базовые компоненты (`Injector/Solver/`)

- **`EquationView.hpp`:**
  - `EmptyConvectionField` и `EmptyJT` – compile-time заглушки;
  - `EquationView<Coefs_t>` – модификация строк разреженной матрицы `A` и `rhs` при постановке ГУ (`set_type_I`, `add_rhs_type_II`, `set_type_III`);
  - `BaseSolverData` (`A`, `rhs`, `overall_guess` размера `A_size >= field_size`) и `BaseNonlinearSolver` (история состояний, `SparseLU`).
- **`CapacityTerm.hpp`:** `TemporalTerm` – произведение ёмкостного коэффициента на объёмы ячеек (`Divide(tau)`).
- **`SolverManager.hpp`:**
  - `SolverManager<History_t, Solver_t>` – запуск одного решателя (`advance(step)`, `save_state()`);
  - `SolverManagerGas<History_t, RatesSolver_t, TempSolver_t>` – связанный прогон (`rates_solver->set_flow_field` $\to$ `temperature_solver->set_temperature_field`) с перехватом `PhysicallyUnfeasibleRegime`.

## FullImplicit::Solver и WellRateControlSolver

**Файлы:** `Injector/Solver/FullImplicit/Solver.hpp`, `WellRateControlSolver.hpp`

Безусловно устойчивая полностью неявная схема для линейной задачи (`LowCompressible`).

```cpp
template <
    typename Grid2D_t,
    typename Capacity_t,
    typename ConvectionTermFactory_t,
    typename BC_t>
struct Solver;
```

**Алгоритм `advance(tau)`:**
1. При наличии конвективного поля (`!std::is_same_v<ConvectionTermFactory_t, EmptyConvectionField>`) обновить поле потоков `convection_factory->set_flow_field(cur_time, tau)`.
2. Собрать 5-диагональную разреженную матрицу `A` и правую часть `rhs`.
3. Применить ГУ через `GeneralBC` и `EquationView`.
4. Решить `A · u^{n+1} = rhs` через `Eigen::SparseLU` и сохранить состояние.

`WellRateControlSolver` добавляет к СЛАУ дополнительную неизвестную $P_{\mathrm{bh}}$ для режима BHR (`LowCompressible`); по структуре дублирует `Solver.hpp` (перевод на композицию запланирован в `DEBT-006`).

## Нелинейные решатели (`SimpleIterationSolver` и `HeatSolver`)

- **`IterativeSolvers::SimpleIterationSolver` (`Solver/FullImplicit/SimpleIterationSolver.hpp`):** используется всеми 4 контролями `GasProducer`. Принимает нелинейные `Capacity_t` и `Laplace_t` (`CompressibleGasSolverFactory::{Capacity, Laplace}` с методами `operator()(P)`, `D_DP(P)`, `init_capacity()`) и выделяет дополнительные неизвестные `BC_t::added_unknowns()` в `overall_guess`.
- **`Heat::FullImplicit::FullImplicitSolver` (`Model/Heat/HeatSolver.hpp`):** наследует `BaseNonlinearSolver` и решает уравнение теплопереноса через `NonlinearTemporalTerm`, `NonlinearLaplaceTerm`, `NonlinearConvectionTerm` и `JT_t` (`EmptyJT` или `JT`).

## SplittingMethod::Solver (ADI)

**Файл:** `Injector/Solver/SplittingMethod/Solver.hpp`

Метод переменных направлений (Alternating Direction Implicit, схема Янга–Писмена `Y → X → X → Y`):
1. `SplitX` (`BaseSplit`): расщепление по первой координате – 1D трёхдиагональные СЛАУ вдоль второй координаты (`R`, `face_vals_axes2`, `ConvectionX`).
2. `SplitY` (`BaseSplit`): расщепление по второй координате – 1D трёхдиагональные СЛАУ вдоль первой координаты (`Z`, `face_vals_axes1`).

| Файл | Роль |
|---|---|
| `Solver.hpp` | Оркестрация шага расщепления (`Y → X → X → Y`), `Map1D_Stride` |
| `BaseSplit.hpp` | Хранение вектора 1D разреженных матриц `VectSpMatrix` |
| `SplitX.hpp` | Матрицы вдоль второй координаты (`R`) по одной на строку `Z` |
| `SplitY.hpp` | Матрицы вдоль первой координаты (`Z`) по одной на столбец `R` |

→ [[Выбор FullImplicit против SplittingMethod]]

## Граничные условия (`BoundaryConditions.hpp`, `HeatBoundaryConditions.hpp`)

`GeneralBC` и `BCFunctorBase` (`BC_descriptor`: `BC_I`, `BC_II`, `BC_II_Newton`, `BC_III`) задают унифицированные ГУ по четырём сторонам (`East`, `West`, `North`, `South`).

Для температуры (согласно `.agents/project/models-and-notation.md` и `AGENTS.md`):
- **West ($r = 0$ / скважина):** ГУ I или II рода в зависимости от конфигурации скважины;
- **East ($r = r_e$ / внешний контур):** профиль геотермы (I род при притоке) или II род при закачке (`HeatBC::set_bc_type` по градиенту давления);
- **South (устье / wellhead):** входное условие (`flux * T_inlet`);
- **North (забой / bottomhole):** потоковое условие (`flux * T_inlet`).

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Выбор FullImplicit против SplittingMethod]]
- [[Model – коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Архитектура проекта – модульная FVM-библиотека на C++20]]
