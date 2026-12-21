---
tags: [черновик, план, DEBT, hydrostatic, refactoring]
date: 2026-12-17
status: черновик
source: сессия 2026-12-16..2026-12-17
branch: debt/debt-008/unify-hydrostatic-dz
base: project-setup
priority: P1
labels: [debt, code]
related: [DEBT-006, FEAT-001, FEAT-004]
---

# Черновик DEBT-008: Устранение дублирования вычисления гидростатического перепада давления по глубине вне `HydrostaticPressureFactory`

## Метаданные задачи
- **Канонический заголовок:** `DEBT-008: Унификация расчёта гидростатического перепада глубины вне HydrostaticPressureFactory`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-008/unify-hydrostatic-dz`
- **Метки GitHub:** `[debt, code]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при аудите мест использования вертикальной координаты $z$ для планирования поддержки наклонных скважин (`FEAT-001`) выявлено, что гидростатический перепад `rho * g * (z - z_ref)` вычисляется напрямую вручную в 4 разных местах помимо `HydrostaticPressureFactory`.
- **Входит в задачу (In-scope):**
  - инкапсуляция пересчёта гидростатического перепада $\Delta P_{\mathrm{hyd}}(i) = \rho g \cdot \Delta z_i$ (или профиля `hydrostatic_offset` / `dz_from_ref`) в едином контракте `HydrostaticPressureFactory` (и/или общем объекте геометрии глубины);
  - перевод `BotHoleRateFunctorBC`, `WellBottomHoleRateControl::P_bot`, `WellRateControlSolver::assemble_RHS_noconvection` и гидростатических участков в `GasWells::ResFlowProfileControl::WellReservoirFlowProfileControl::compute_well_pressure_profile` на этот единый источник;
  - проверка согласованности с существующими Catch2-тестами (`hydrostatic_pressure_test`, `compressible_fluid_field_rate_control_test`, `compressible_fluid_field_bottom_pressure_control_test`, газовые тесты RFP).
- **Не входит (Out-of-scope):**
  - введение ненулевого наклона и траектории `(MD, TVD)` (это выполняется в `FEAT-001` уже поверх единой точки вычисления перепада глубины);
  - дедупликация остальной сборки СЛАУ между `Solver.hpp` и `WellRateControlSolver.hpp` (вынесено в `DEBT-006`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-001`, `FEAT-004` (без унификации замена `mesh_nodes - z_ref` на $\mathrm{TVD}(\ell_i) - \mathrm{TVD}_{\mathrm{ref}}$ потребует ручных правок в 4+ несвязанных местах с высоким риском рассинхронизации).
  - `Зависит от:` `–` (следует координировать с `DEBT-006` при правках `WellRateControlSolver.hpp`).
  - `Заметки Vault:` [[Наклонные скважины – ось MD, слабонаклонный 2D-пласт и разделение z(MD)]], [[2026-12-17 – проектирование наклонных скважин (MD и z)]]

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
Прямым поиском `Gravity` и `z_ref` по `Injector/` подтверждены следующие дублирующие точки расчёта гидростатического слагаемого:
1. `Injector/Properties/LogsFactory.hpp:518` и `620` (`HydrostaticPressureFactory::create`):
   - `(rho_ref * Gravity::value()) * (grid_z.mesh_nodes - z_ref) + P_bot` (общая версия и специализация для `PhasePropertiesJT`).
2. `Injector/Model/Well/WellBottomHoleRateControl.hpp:76-78` (`BotHoleRateFunctorBC::operator()`):
   - `const auto dz{hydrostatic_factory.grid_z.mesh_nodes(z_id) - hydrostatic_factory.z_ref};`
   - `const auto out{fluid_weight * dz};`
3. `Injector/Model/Well/WellBottomHoleRateControl.hpp:265-269` (`WellBottomHoleRateControl::P_bot`):
   - `const auto weight{fluid.density * Gravity::value()};`
   - `const auto dz{Base::grid2D_rocks->first_coord().mesh_nodes - Base::z_ref()};`
   - `const RealType term1{(Base::PI * (weight * dz - collector_pressure.col(0ll))).sum()};`
4. `Injector/Solver/FullImplicit/WellRateControlSolver.hpp:261-264` (`assemble_RHS_noconvection`):
   - `const RealType weight{Gravity::value() * well.fluid.density};`
   - `const auto dz{(grid->first_coord().mesh_nodes - well.history->z_ref).eval()};`
   - `rhs.bottomRows(1ll)(0ll) = well.history->rate() - (weight * well.PI * dz).sum();`
5. `Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp:439, 463` (`compute_well_pressure_profile`):
   - строка `439` (ниже нижнего проницаемого пласта): `well_p(i) = P_bot + rho_bot * Gravity::value() * (z(i) - z(z_bot));`
   - строка `463` (от верхнего проницаемого пласта до `z_ref`): `well_p(i) = P_top + rho_top * Gravity::value() * (z(i) - z(z_top_perm));`

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Проверить остальные файлы в `Injector/Model/Well/` и `Injector/Model/Hydrodynamic/Incompressible/` на наличие дополнительных прямых обращений к `grid_z.mesh_nodes - z_ref` или `Gravity::value()`, если появятся новые контроллеры.
- Определить оптимальный интерфейс `HydrostaticPressureFactory` (например, метод `delta_P_from_ref(z_id)` / `delta_z()` / `hydrostatic_offset()`, который при `FEAT-001` вернёт $\mathrm{TVD}(\ell) - \mathrm{TVD}_{\mathrm{ref}}$ без изменения мест вызова).
- Проверить взаимодействие с `DEBT-006`: `WellRateControlSolver.hpp` планируется к дедупликации с `Solver.hpp`.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Единый метод перепада глубины/гидростатики в `HydrostaticPressureFactory` (и общий `dz` в газовом профиле)** | Вынести вычисление перепада относительно `z_ref` (или между двумя узлами $i, j$) в единый helper/метод фабрики и использовать его в `BotHoleRateFunctorBC`, `WellBottomHoleRateControl::P_bot`, `WellRateControlSolver` и `GasWell` | Исключает рассинхронизацию знаков/координат, напрямую подготавливает код к замене `z` на `TVD` в `FEAT-001` | **Предварительный** |
| **2. Оставить прямое вычитание `mesh_nodes - z_ref` в каждом модуле** | Дублировать логику интерполяции `TVD(MD)` в 4+ файлах при реализации `FEAT-001` | Высокий риск расхождения (вплоть до ошибок типа `BUG-001` в одном из контролей при сохранении тестов в других) | Отклонён |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Полная математическая и бинарная/машинная эквивалентность вертикальным расчётам во всех существующих тестах `ctest`.
- Соблюдение правил стиля `cpp-style` (без `const_cast`, без `using namespace` в заголовках).

## 3. Архитектура выбранного решения
1. Расширить `Logs::HydrostaticPressureFactory` (`Injector/Properties/LogsFactory.hpp`) методами доступа к вертикальному смещению / гидростатическому вкладу:
   - `vertical_offset()` / `vertical_offset(ptrdiff_t z_id)` (сейчас `grid_z.mesh_nodes - z_ref`, в `FEAT-001` – $\mathrm{TVD} - \mathrm{TVD}_{\mathrm{ref}}$);
   - `hydrostatic_head(RealType P_bot)` / `hydrostatic_offset(RealType rho)` (вспомогательный расчёт $\rho g \Delta z$ с единой константой `Gravity::value()`).
2. Заменить прямые вычисления `mesh_nodes - z_ref` в `WellBottomHoleRateControl.hpp`, `WellRateControlSolver.hpp`, `GasWell/WellReservoirFlowProfileControl.hpp` (где также переиспользовать общий расчёт гидростатики от произвольного опорного узла `z_anchor`) на вызовы фабрики/общего helper.
3. Проверить тесты `tests/compressible_fluid_field_rate_control_test.cpp`, `tests/compressible_fluid_field_bottom_pressure_control_test.cpp`, `tests/hydrostatic_pressure_test.cpp` и газовые тесты.

## 4. Подводные камни, пограничные случаи и проверки для плана
- В `WellRateControlSolver.hpp:262` используется `well.history->z_ref`, тогда как в `WellBottomHoleRateControl` уже есть `hydrostatic_factory`. При унификации нужно убедиться, что `WellRateControlSolver` получает вертикальный профиль из `well.hydrostatic_factory` (или из поля `well`), не нарушая шаблонный контракт с другими типами `Well_t`.
- В `GasWell/WellReservoirFlowProfileControl.hpp:439, 463` гидростатика считается не от `z_ref`, а от `z_bot` (нижний проницаемый пласт) и от `z_top_perm` (верхний проницаемый пласт) с локальными плотностями `rho_bot`, `rho_top`. Поэтому общий helper должен поддерживать относительный перепад `vertical_step(i, j)` между двумя узлами сетки, а не только относительно `z_ref`.
- Прогон всех тестов после правок: `cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure` (последовательно, без `-j`).
