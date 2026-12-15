---
tags: [черновик, DEBT, error-handling, release-safety]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: debt/debt-007/assert-vs-throw-release-safety
labels: [debt]
---

# Черновик DEBT-007: Разграничение assert и исключений для безопасности в Release

## Имя ветки Git
`debt/debt-007/assert-vs-throw-release-safety`

## Метки GitHub (Labels)
`[debt]`

## Канонический заголовок задачи
`DEBT-007: Разграничение assert и исключений (проверки входов, шага и NaN/Inf в Release)`

## 1. Проверенные факты и числа из сессии
- В `Injector/` обнаружено несколько сотен вызовов `assert(...)`, часть из которых проверяет не внутренние инварианты, а входные данные и численную корректность в горячем контуре:
  - `Injector/Solver/FullImplicit/Solver.hpp#L152-L201`: проверка `NaN`/`Inf` в триплетах, `rhs` и `state.cur_state` выполнена только через `assert` (в `Release` исчезает);
  - `Injector/Solver/FullImplicit/SimpleIterationSolver.hpp#L69`: `assert(dt > 0.0);`;
  - `Injector/Properties/JT_FieldFactory.hpp#L94-L96`: проверка `NaN`/`Inf` только через `assert`;
  - `Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp#L108-L109`: `assert(false); throw std::runtime_error(...)` – роняет `Debug` по `abort` до выброса исключения.

## 2. Суть задачи
- Провести аудит критических проверок в решателях, фабриках моделей и `Wrapper`:
  - внешние размеры (JSON/CSV/API), `tau > 0`, сбои `SparseLU`, `NaN`/`Inf` в решении и невалидные ветки координат перевести на исключения (`throw std::invalid_argument` / `std::runtime_error`);
  - убрать антипаттерн `assert(false); throw ...;`;
  - `assert(...)` оставить только для внутренних инвариантов алгоритма, не замедляющих внутренние поэлементные циклы в `Release` (причём проверку `NaN`/`Inf` итогового поля можно делать векторизованно за один проход Eigen `.allFinite()` раз на шаг времени – пренебрежимая цена в `Release`).

## 3. Подводные камни и критерии готовности (DoD)
- Добавить Catch2-тесты, проверяющие выброс исключений при некорректных входах (`tau <= 0`, несогласованные размеры) и работающие одинаково в `Release` и `Debug`.
- [ ] Проверки входов, шага и конечности решения (`allFinite()`) активны в `Release`.
- [ ] Полный `ctest` в `Release` и `Debug` проходит без регрессий.
- [ ] Обновлён `CHANGELOG.md`.
