---
tags: [черновик, DEBT, refactoring, architecture, templates]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: debt/debt-006/decompose-monoliths-and-solvers
labels: [debt]
---

# Черновик DEBT-006: Декомпозиция монолитных заголовков и устранение дублирования решателей

## Имя ветки Git
`debt/debt-006/decompose-monoliths-and-solvers`

## Метки GitHub (Labels)
`[debt]`

## Канонический заголовок задачи
`DEBT-006: Декомпозиция крупных заголовков (>900 строк) и дедупликация Solver/WellRateControlSolver`

## 1. Проверенные факты и числа из сессии
- Монолитные заголовки ядра:
  - `Injector/Model/Collector/SomeCollector.hpp` – 1959 строк;
  - `Injector/Model/Completion.hpp` – 1931 строка;
  - `Injector/Properties/LogsFactory.hpp` – 1342 строки;
  - `Injector/Properties/Logs.hpp` – 900 строк;
  - `Injector/Model/Phases/GasPhaseProperties.hpp` – 897 строк (также опечатка `VolumeticHeatCapacity_t` на `L83`).
- Дублирование решателей:
  - `Injector/Solver/FullImplicit/WellRateControlSolver.hpp` (615 строк) в `@details` (`L6-L7`) прямо указано, что это копия `Injector/Solver/FullImplicit/Solver.hpp` (693 строки) с добавлением блока уравнения для $P_{\mathrm{bot}}$.

## 2. Суть задачи
- Поэтапно разбить монолитные заголовки на модульные файлы по ~200–400 строк с сохранением совместимых umbrella-заголовков на период миграции (чтобы не ломать существующие `#include`).
- Вынести общую сборку матрицы СЛАУ, `applyBC` и `solve_linear_problem` из `Solver.hpp` и `WellRateControlSolver.hpp` в общую композицию/базовый компонент, а также ввести C++20-концепты для свойств газа вместо 8-параметрического шаблона `Gas`.

## 3. Подводные камни и критерии готовности (DoD)
- Работу целесообразно дробить на подфазы плана: сначала дедупликация `Solver`/`WellRateControlSolver`, затем поочерёдное разделение заголовков.
- [ ] Исключён копипаст сборки СЛАУ между `Solver.hpp` и `WellRateControlSolver.hpp`.
- [ ] Крупные заголовки декомпозированы, время сборки и отсутствие `/bigobj`-ошибок проверены в `Release`/`Debug`, полный `ctest` зелёный.
- [ ] Обновлён `CHANGELOG.md`.
