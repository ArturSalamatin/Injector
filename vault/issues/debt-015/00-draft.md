---
tags: [черновик, план, DEBT, LowCompressible, TemperatureField, PhasePropertiesJT, унификация]
date: 2026-12-22
status: черновик
source: сессия 2026-12-21..2026-12-22
branch: debt/debt-015/integrate-lc-temperature-field
base: project-setup
priority: P2
labels: [debt, code, tests]
related: [BUG-004, DEBT-003, DEBT-006, FEAT-017]
---

# Черновик DEBT-015: Интеграция `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` и `TemperatureField` в `LowCompressible/Wrapper.cpp`

## Метаданные задачи
- **Канонический заголовок:** `DEBT-015: Интеграция CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t> и TemperatureField в LowCompressible/Wrapper.cpp`
- **Приоритет:** `P2` (низкий приоритет – явное указание автора 2026-12-22)
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-015/integrate-lc-temperature-field`
- **Метки GitHub:** `[debt, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** При сравнении тепловых конвейеров `LowCompressible` и `GasProducer` (в рамках планирования тепловой модели двухфазной скважины) обнаружено, что в `Injector/Model/Collector/SomeCollector.hpp:1793-1958` уже реализована специализация `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>`, повторяющая контракт `PointGas` и `FieldGas` для нового конвейера `Heat::TemperatureField` + `Heat::FullImplicit::FullImplicitSolver` + `SolverManagerGas`. Однако `LowCompressible/Wrapper.cpp` её не использует и продолжает работать через legacy-связку `HeatMediumLogs` → `HeatProps` → `HeatFaceProps` → `EqSolver::FullImplicit::Solver` + `SolverManager`. При этом в самой `LowCompressible/Wrapper.cpp:52` уже подключён неиспользуемый заголовок `<tests/includes/make_temperature_field_manager.hpp>`.
- **Входит в задачу (In-scope):**
  - Перевести `LowCompressible/Wrapper.cpp` с legacy-цепочки `HeatMediumLogs` / `HeatProps` / `HeatFaceProps` / `EqSolver::FullImplicit::Solver` / `SolverManager` на унифицированную цепочку `CollectorHeatDataFactory<PhasePropertiesJT, Grids::StructuredCylinderGrid2DAxisymmetric>` → `Heat::TemperatureField` → `SolverManagerGas` (по образцу `GasProducer/GasWrapper.cpp:144-203`).
  - Проверить совместимость `FaceProperties::CompressibleRatesFactory` с `SolverManagerGas` и `CompressibleGasTempSolverFactory` (вызов `set_flow_field`, методы `get_spatial_JT_contribution()` / `get_temporal_JT_contribution()`, `get_heat_flow_in_axes{1,2}_{pos,neg}()`).
  - Убедиться в совпадении численных результатов `LowCompressible` до и после перехода (температура, давление, расходы, профили в скважине) и зафиксировать допуск регрессии в Catch2.
  - После перевода проверить, остаются ли потребители у `HeatMediumLogs` / `HeatProps` / `HeatFaceProps` в `LowCompressible/` и `tests/` (при отсутствии – отметить возможность последующего удаления в рамках `DEBT-006`, без насильственного удаления в этой задаче).
- **Не входит (Out-of-scope):**
  - Исправление пустого тела конструктора и `const`-квалификатора `heat_conductivity_area_face` (отсутствие учёта `zeta_0` и `zeta_02` на гранях `col(0)|col(1)` и `col(1)|col(2)`) в `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` – вынесено в блокирующую задачу `BUG-004`.
  - Обобщение шаблона `TemperatureField` под двухфазный поток в стволе скважины (`FEAT-017`).
  - Разрыв зависимости `Wrapper.cpp` и `GasWrapper.cpp` от `tests/includes/make_temperature_field_manager.hpp` (`DEBT-003`).
  - Полная декомпозиция `SomeCollector.hpp` и дедупликация `Solver.hpp` / `WellRateControlSolver.hpp` (`DEBT-006`).
  - Устранение `const_cast` по `const`-полям в `HeatSolver.hpp` и `CapacityTerm.hpp` (`BUG-002`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `–`
  - `Зависит от:` `BUG-004` *(обязательно исправить `zeta_0`/`zeta_02` в `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` до переключения `LowCompressible/Wrapper.cpp`, иначе радиальные проводимости на гранях скважины станут неверными)*; неблокирующая связь: `DEBT-003`, `DEBT-006`, `FEAT-017`.

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Существующая специализация в `Injector/Model/Collector/SomeCollector.hpp:1793-1958`:**
  - `template <typename Grid2D_t> struct CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t> : public BaseCollectorHeatDataFactory<Grid2D_t>` (`SomeCollector.hpp:1793-1794`).
  - Предоставляет полный контракт для `CompressibleGasTempSolverFactory` и `Heat::TemperatureField`:
    - `fluid_vol_heatcapacity_field()`, `medium_vol_heatcapacity_field()` (`SomeCollector.hpp:1843-1850`);
    - `heatcapacity_field()` и перегрузку `heatcapacity_field(T, P)` (`SomeCollector.hpp:1851-1859`);
    - `laplace_factor()` и `directed_laplace_factor<Direction_t>()` (`SomeCollector.hpp:1862-1874`);
    - `fluid()` (`SomeCollector.hpp:1876`).
  - Как и в `PointGas`, `heat_conductivity_area_face` предварительно умножается на площади граней (`face_area_axes1`, `face_area_axes2`) в `make_medium_heat_conductivity_area_face` (`SomeCollector.hpp:1830-1841`).
  - **Известный дефект (`BUG-004`):** тело конструктора пустое (`SomeCollector.hpp:1827-1828`), поле `heat_conductivity_area_face` объявлено `const` (`SomeCollector.hpp:1895`), из-за чего грани `face_vals_axes2.col(0ll)` и `col(1ll)` не перезаписываются через `completion.zeta_0(...)` и `completion.zeta_02(...) - zeta_0`.
- **Текущий путь в `LowCompressible/Wrapper.cpp`:**
  - На стр. `52` уже есть `#include <tests/includes/make_temperature_field_manager.hpp>`, но менеджер `TemperatureField` не вызывается.
  - Стр. `165-179`: строит `Logs::Rocks::HeatMediumLogs` → `Properties::Rocks::HeatProps` (вызывает `heat_props.apply_well(extr_completion)`) → `FaceProperties::Rocks::HeatFaceProps` (вызывает `heat_face_props.apply_well(extr_completion)`).
  - Стр. `193-209`: создаёт `EqSolver::FullImplicit::Solver` (`Injector/Solver/FullImplicit/Solver.hpp`) и запускает `EqSolver::SolverManager{history, solver_ptr}`.
  - Стр. `219`: получает историю температуры через `const auto &[times, states] = solver.solution();`.
  - В `EqSolver::FullImplicit::Solver::advance(tau)` (`Injector/Solver/FullImplicit/Solver.hpp:115-185`):
    - сам вызывает `convection_factory->set_flow_field(cur_time, tau)` (стр. `120`);
    - вызывает `bc.set_bc_type(cur_time + tau)` (стр. `183`) и собственный `applyBC(A, rhs)` (стр. `184`, определение на стр. `553`);
    - в `assemble_RHS` (стр. `219-231`) добавляет `get_spatial_JT_contribution() + get_temporal_JT_contribution() / tau`.
  - В `LowCompressible` коэффициенты `capacity` (`Injector/Solver/CapacityTerm.hpp:38-71`) и проводимости `splitX`/`splitY` (`Injector/Solver/FullImplicit/Solver.hpp:79-80`) заморожены в конструкторе `Solver`.
- **Эталонный путь в `GasProducer/GasWrapper.cpp:144-203`:**
  - Стр. `144-148`: создаёт `CollectorHeatDataFactory<PhaseFieldProperties::FieldGas, Grids::StructuredCylinderGrid2DAxisymmetric>`.
  - Стр. `184-194`: вызывает `make_temperature_field_manager(...)` и запускает `SolverManagerGas{history, ptr_rates_factory, ptr_temperature_field}`.
  - Стр. `202`: получает историю температуры через `const auto &[times, states] = ptr_temperature_field->solution;`.
  - `SolverManagerGas` (`Injector/Solver/SolverManager.hpp:146-147`) последовательно вызывает `rates_solver->set_flow_field(cur_time, step);` и `temperature_solver->set_temperature_field(step, record);`, оборачивая шаг в `try / catch (const Logs::PhysicallyUnfeasibleRegime &e)`.
- **Текущее использование `CollectorHeatDataFactory<PhasePropertiesJT, ...>`:**
  - Используется только в `tests/includes/make_heat_test_context.hpp:81` (согласно `vault/issues/bug-004/00-draft.md`).
  - `LowCompressible/Wrapper.cpp` эту специализацию пока не вызывает.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Совпадают ли численно реализации `applyBC` в `EqSolver::FullImplicit::Solver::applyBC` (`Injector/Solver/FullImplicit/Solver.hpp:553`) и `BaseNonlinearSolver::applyBC` (используемой в `Heat::FullImplicit::FullImplicitSolver`) для всех режимов `LowCompressible` (RFP, BHP, BHR, закачка/добыча, восточное/западное/южное/северное ГУ)?
- Проверить момент вызова и порядок сохранения состояний: в `LowCompressible` `SolverManager` вызывает `save_state()` в `Solver` на шагах истории (`record`), а `SolverManagerGas` вызывает `temperature_solver->save_state()` после цикла внутренних шагов – сверить, совпадают ли векторы `times` и `states` и не теряется ли начальное состояние `t = start_time`.
- Проверить в `TemperatureField.hpp:171-172` поведение `T = ...; T_prev = T;` vs сохранение `state.cur_state` в `EqSolver::FullImplicit::Solver` (для замороженных свойств `PhasePropertiesJT` это не меняет коэффициенты матрицы, но влияет на `previous_temperature()`).
- Проверить, не сломает ли `CompressibleGasTempSolverFactory::JT` (`Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp:374-404`) тип возврата `CompressibleRatesFactory::get_spatial_JT_contribution()` и `get_temporal_JT_contribution()` при сложении `.array() + .array() / tau`.
- Проверить, какие именно тесты и эталонные файлы `LowCompressible` (в т.ч. `tests/*_test.cpp` и контрольный CLI-запуск) нужно прогнать для подтверждения отсутствия регрессии.
- Уточнить взаимодействие с `FEAT-017`: если `FEAT-017` изменит шаблонные параметры `TemperatureField` или `make_temperature_field_manager`, интеграцию `DEBT-015` следует согласовать с обновлённой сигнатурой.

### 1.3. Точные фрагменты кода
Текущий legacy-участок в `LowCompressible/Wrapper.cpp:165-219`:
```cpp
        const Logs::Rocks::HeatMediumLogs<
            GPN::Grids::AxesGrid<GPN::
                                     CoordinateTypes::Z>>
            heat_logs{
                core_heat_logs,
                porosity,
                water};

        Properties::Rocks::HeatProps heat_props{
            heat_logs, grid2D};
        heat_props.apply_well(extr_completion);

        FaceProperties::Rocks::HeatFaceProps heat_face_props{
            heat_props, grid2D};
        heat_face_props.apply_well(extr_completion);
...
        auto solver_ptr{std::make_shared<Solver_t>(
            heat_face_props.medium_heat_conductivity,
            grid2D,
            heat_props.medium_vol_heatcapacity,
            ptr_rates_factory, initial_state,
            bc, start_time)};
...
        SolverManager solver_manager{history, solver_ptr};
...
        const auto &[times, states] = solver.solution();
```
Целевой образец в `GasProducer/GasWrapper.cpp:144-202`:
```cpp
            const CollectorHeatDataFactory<
                PhaseFieldProperties::FieldGas, Grids::StructuredCylinderGrid2DAxisymmetric>
                collector_heat_data_factory{
                    gas, core_logs, core_heat_logs, extr_completion, grid2D,
                    overall_temperature, overall_pressure};
...
            auto ptr_temperature_field{
                make_temperature_field_manager(
                    start_time, collector_heat_data_factory,
                    ptr_rates_factory, bc, history, grid2D,
                    overall_temperature, overall_pressure)};
...
            SolverManagerGas solver_manager{
                history, ptr_rates_factory,
                ptr_temperature_field};
...
            const auto &[times, states] = ptr_temperature_field->solution;
```

### 1.4. Минимальная команда воспроизведения
*(целевая проверка регрессии на этапе `/plan-task` / `/implement`; в этой сессии сборка и тесты не запускались)*
```powershell
cmake --build --preset release
cmake -B build_tests -S tests -G "Visual Studio 17 2022"
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure
```
(строго без `-j` / `--parallel` по `AGENTS.md`). Ожидаемый результат: прохождение всех тестов и совпадение выходных полей `LowCompressible` (температура, давление, расходы) со снимком до перевода в пределах машинной точности / зафиксированного допуска.

### 1.5. Почему не поймали существующие проверки
Регрессии как таковой нет: оба тепловых пути работают, но сосуществование двух поколений теплового конвейера (`HeatProps`/`HeatFaceProps`/`EqSolver::FullImplicit::Solver` в `LowCompressible` и `CollectorHeatDataFactory`/`TemperatureField`/`Heat::FullImplicit::FullImplicitSolver` в `GasProducer`) создаёт дублирование кода и скрыло дефект `BUG-004` в неиспользуемой продакшеном специализации `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>`.

### 1.6. Краевые условия / режимы
- Режимы `LowCompressible`: `RFP`, `BHP`, `BHR`.
- Проверка учёта `zeta_0` и `zeta_02` на гранях скважины `col(0)|col(1)` и `col(1)|col(2)` (после `BUG-004`).
- Проверка знака и вклада `JT` (пространственного и временного) и совпадения с эталоном `LowCompressible` до рефакторинга.
- Проверка `overall_temperature` (`initial_temperature_ptr`): убедиться, что `TemperatureField` мутирует `overall_temperature` in-place так же, как ожидают остальные части `Wrapper.cpp` (включая `collector_data_factory` и `rates_factory`).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Перевести `LowCompressible/Wrapper.cpp` на `CollectorHeatDataFactory<PhasePropertiesJT>` + `TemperatureField` + `SolverManagerGas`** | После исправления `BUG-004` заменить legacy-сборку тепла в `Wrapper.cpp` на общий конвейер, используемый в `GasProducer` | Убирает расхождение архитектур двух симуляторов, переиспользует уже написанную специализацию, упрощает дальнейшую поддержку и унификацию `TemperatureField` | **Выбран с низким приоритетом (`P2`)** (решение автора 2026-12-22) |
| **2. Оставить `LowCompressible` на legacy-пути навсегда** | Не трогать `Wrapper.cpp`, оставить `CollectorHeatDataFactory<PhasePropertiesJT>` только для тестов | Нулевые трудозатраты сейчас, но два параллельных тепловых конвейера и риск повторных расхождений типа `BUG-004` | Отклонён как постоянное состояние (допускается временно ввиду `P2`) |

### Отброшенные гипотезы и тупиковые пути
- Включение этой интеграции в план работ по симулятору двухфазной скважины (`FEAT-016`–`FEAT-023`) – отклонено: `LowCompressible` не блокирует новый симулятор, задача оформлена как отдельный `DEBT` с низким приоритетом.
- Вывод о «принципиальной непригодности» `LowCompressible` по уравнению или дискретизации – уточнён в сессии: схема МКО, upwind-конвекция, `HeatFlowField` и `JT` у обоих путей общие; различие заключается в заморозке коэффициентов в `TemporalTerm`/`splitX`/`splitY`, жёсткой связке `Solver::advance()` с `set_flow_field()` и отдельном `applyBC` / отсутствии шаблонного параметра источника `JT_t`.

### Ограничения и критерии приёмки от автора
- Низкий приоритет (`P2`).
- Не смешивать с исправлением `BUG-004` и разработкой двухфазного симулятора.
- Подтвердить отсутствие регрессии `LowCompressible` на всех существующих контролях (`RFP`, `BHP`, `BHR`) и Catch2-тестах.

## 3. Архитектура выбранного решения
1. Дождаться/выполнить `BUG-004` (`CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` с `zeta_0`/`zeta_02` и не-`const` `heat_conductivity_area_face`).
2. Снять эталонный вывод `LowCompressible` (температура, давление, расходы) на тестовых конфигурациях до правки.
3. В `LowCompressible/Wrapper.cpp`:
   - заменить `HeatMediumLogs` / `HeatProps` / `HeatFaceProps` + `apply_well` на `CollectorHeatDataFactory<PhasePropertiesJT, Grids::StructuredCylinderGrid2DAxisymmetric>`;
   - заменить `EqSolver::FullImplicit::Solver` + `SolverManager` на `make_temperature_field_manager(...)` + `SolverManagerGas`;
   - перевести чтение результата с `solver.solution()` на `ptr_temperature_field->solution`.
   - *(Примечание: `initial_state` для `EqSolver::FullImplicit::Solver` больше не понадобится напрямую, т.к. `overall_temperature` передаётся в `TemperatureField` по ссылке).*
4. Проверить совместимость с `CompressibleRatesFactory`, `HeatBC` и актуальным `TemperatureField` (с учётом возможных изменений из `FEAT-017`).
5. Запустить `cmake --build --preset release`, `ctest --test-dir build_tests -C Release --output-on-failure` (последовательно) и сверить выходные поля с эталоном из п. 2.

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Порядок выполнения:** нельзя запускать реализацию `DEBT-015` раньше `BUG-004` – иначе `LowCompressible` получит некорректные проводимости на гранях `col(0)|col(1)` и `col(1)|col(2)` без `zeta_0`/`zeta_02`.
- **Зависимость от `tests/includes/`:** `LowCompressible/Wrapper.cpp:52` уже тянет `make_temperature_field_manager.hpp` из `tests/includes/`. Если `DEBT-003` выполнится раньше, использовать уже перенесённую библиотечную фабрику.
- **Проверка `Heat::TemperatureField` и `JT`:** в `TemperatureField.hpp:77-80` условие `std::is_same_v<Fluid_t, PointGas>` для `PhasePropertiesJT` выберет полный `CompressibleGasTempSolverFactory::JT<FlowFactory_t>` – это желаемое поведение, но нужно проверить, что `CompressibleRatesFactory` реализует нужные методы с совместимыми размерностями (`Eigen::ArrayXXd` vs `Matrix`).
- **Проверка `const_cast` / `initial_temperature`:** убедиться, что `T = get_solver()->get_state().cur_state;` сохраняет адрес `overall_temperature.data()`, на который ссылаются `collector_data_factory` и `rates_factory` (копирующее присваивание при совпадении размеров Eigen не переаллоцирует память, но стоит проверить `assert` или тест).
- **Проверка `HeatProps`/`HeatFaceProps`:** не удалять старые классы внутри `DEBT-015`, не убедившись поиском по всему репозиторию (`LowCompressible/`, `GasProducer/`, `InjectorUser/`, `tests/`), что у них не осталось потребителей.
