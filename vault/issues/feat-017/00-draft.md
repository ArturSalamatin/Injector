---
tags: [черновик, план, FEAT, теплоперенос, скважина, TemperatureField, проверки-конструкции]
date: 2026-12-22
status: черновик
source: сессия 2026-12-21..2026-12-22
branch: feat/feat-017/wellbore-heat-pipeline-and-checks
base: project-setup
priority: P1
labels: [feature, code, tests]
related: [FEAT-005, FEAT-006, FEAT-013, FEAT-016, FEAT-018, FEAT-019, FEAT-020, FEAT-021, FEAT-022, FEAT-023, BUG-004, DEBT-009, DEBT-013, VAL-004, VAL-005]
---

# Черновик FEAT-017: Обобщение `TemperatureField`, тепловой конвейер скважины (`WellboreHeatDataFactory`, `WellboreHeatFlowFactory`) и проверки конструкции

## Метаданные задачи
- **Канонический заголовок:** `FEAT-017: Обобщение TemperatureField, тепловой конвейер скважины (WellboreHeatDataFactory, WellboreHeatFlowFactory) и проверки конструкции`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `feat/feat-017/wellbore-heat-pipeline-and-checks`
- **Метки GitHub:** `[feature, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** Проектирование теплового конвейера нового симулятора двухфазной скважины без расчёта пород (3-столбцовая радиальная сетка `[0, r_w]`, `FEAT-005`). Требуется сохранить архитектуру и единообразие `Injector/` (`TemperatureField`, `Heat::FullImplicit::FullImplicitSolver`, `BaseCollectorHeatDataFactory`, `HeatFlowField`), устранив жёсткую привязку к однофазному пластовому конвейеру `GasProducer`, обеспечив консервативный телескопический баланс притока в `T`-форме и введя жёсткие проверки конструкции скважины (без ЗКЦ, пакер выше верхнего пласта).
- **Входит в задачу (In-scope):**
  1. **Обобщение `TemperatureField`** (`Injector/Model/Heat/TemperatureField.hpp`): параметризовать `TempSolverFactory_t`, `BC_t` и `JT_t` (с текущими значениями по умолчанию / специализациями, чтобы `GasProducer` собирался и работал без изменения поведения). Убрать жёсткую завязку на `std::is_same_v<Fluid_t, PhasePointProperties::PointGas>`.
  2. **`WellboreHeatDataFactory`** (переиспользует `BaseCollectorHeatDataFactory` для обсадки и цемента `col(1..2)`):
     - ячейки `col(0)` заполняются из `TwoPhaseWellboreFluid` (`FEAT-016`) по истинной объёмной доле $H_o(z)$ (`volumetric_heat_capacity`);
     - **обновляемый `Laplace`**: `directed_laplace_factor<Direction_t>(T, P)` пересчитывает осевую проводимость `col(0)` по текущим $H_o(z), \lambda_o(T, P), \lambda_g(T, P)$ и текущему составу нефти (включая нефть в зумпфе при $H_o = 1$), с опцией $\lambda_z = 0$ для аналитических тестов `T2a`, `T5`, `T6`;
     - радиальная проводимость в `col(0)` остаётся $\infty$ (однородная $T_{i,0}$ по сечению трубы), сопротивление стенки задаётся через `completion.zeta_0` и `completion.zeta_02` (без плёночного коэффициента теплоотдачи потока на этом этапе);
     - давление постоянно по горизонтали: в `col(0..2)` и на гранях `col(1..3)` слоя $i$ используется единое $P_{\mathrm{well}}(z_i)$ (архитектурное решение всей библиотеки), тогда как температуры ячеек $T_{i,0}, T_{i,1}, T_{i,2}$ различны и совместно определяются `HeatSolver` с учётом теплообмена с материалом обсадки и цемента.
  3. **`WellboreHeatFlowFactory`** (аналог `SomeRatesFactory` + `HeatFlowField`):
     - осевые грани `axes1.col(0)`: теплоёмкостный расход напрямую из фазовых потоков $\dot m_o c_{p,o} + \dot m_g c_{p,g}$ (без деления на $\dot m_o + \dot m_g$);
     - радиальные грани перфорации `axes2.col(1..3)`: **единый** теплоёмкостный расход бокового притока
       $$Q_{\mathrm{conv},i} = \dot m_{o,\mathrm{in},i}\,c_{p,o,k(i)}\bigl(T_{\mathrm{inflow},i}, P_{\mathrm{well},i}\bigr) + \dot m_{g,\mathrm{in},i}\,c_{p,g}\bigl(T_{\mathrm{inflow},i}, P_{\mathrm{well},i}\bigr)$$
       на всех трёх гранях `col(1)`, `col(2)`, `col(3)` (сохраняет тождественное телескопическое сокращение промежуточных температур $T_{i,2}, T_{i,1}$ при суммировании строк в `HeatSolver`).
  4. **Жёсткие входные проверки (через `throw`, работающие в `Release`):**
     - отсутствие ЗКЦ (`vert_cem_flow == 0` везде в `col(2)`, `WFP(i) == RFP(i)` на каждой строке);
     - все притоки строго горизонтальные через перфорации на уровне вскрытых пластов (на неперфорированных/непроницаемых строках `col(1..3) = 0`, отсутствует приток через торец забоя `North`);
     - **НКТ с пакером заканчиваются строго выше самого верхнего проницаемого пласта** ($z_{\mathrm{packer}} < z_{\mathrm{top,perf}}$); обеспечить корректную смену конструкции `col(1)` и диаметра канала ($D_{\mathrm{col,in}}$ ниже пакера vs $D_{\mathrm{tube,in}}$ выше пакера).
  5. **Поддержка итерационной связки на временном шаге (`set_temperature_field_iter(tau, T_n, record)`):** *пересмотр решения 2026-12-22* – вместо однопроходного Варианта 5Б реализуется **сразу полная единая итерационная схема** по $(P, T, H_o)$ в `FEAT-021` (Вариант 5А). В рамках `FEAT-017` `TemperatureField` получает безопасный к повторным итерациям метод `set_temperature_field_iter(tau, T_n, record)` с жёстко фиксированным `T_n` в правой части $(C/\tau)T_n$ (при сохранении прежнего `set_temperature_field` для `GasProducer`).
  6. Матрица Catch2-тестов (совместимость `GasProducer`, телескопический баланс `col(0..2)` при разных $T_{i,0}, T_{i,1}, T_{i,2}$, динамическое обновление `Laplace`, режим $\lambda_z = 0$, сработка `throw`-проверок в `Release`).
- **Не входит (Out-of-scope):**
  - Физическая проработка и реализация осевых источников энергии `WellboreEnergySources` (отложено в `FEAT-018`).
  - Реализация фазовых типов и `SlipModel_t` (`FEAT-016`).
  - Сам внешний итерационный оркестратор шага по $(P, T, H_o)$ (реализуется **сразу как основная схема** в `FEAT-021`, пересмотр решения 2026-12-22).
  - Плёночный коэффициент теплоотдачи потока к стенке трубы (Нуссельт / конвекция) – будущая задача.
  - Восточное ГУ III рода на $r_w$ и отвязка `HeatBC` от пластовых столбцов давления (`FEAT-005`) и конечный $\alpha_{\mathrm{rock}}(z, t)$ (`FEAT-006`).
  - Исправление `CollectorHeatDataFactory<PhasePropertiesJT>` (`BUG-004`) и `FieldGas::HeatConductivity` (`DEBT-013`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-018`, `FEAT-021`, `FEAT-022`, `VAL-004`, `VAL-005`
  - `Зависит от:` `FEAT-005`, `FEAT-016`, `FEAT-020`, `FEAT-023`
  - `Смежно:` `DEBT-009` (транзитивно через `FEAT-005`), `FEAT-013` (местные потери на пакере), `DEBT-013` (не ограничивает: $\lambda_g$ – постоянный скаляр)

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Сравнение существующих тепловых конвейеров `Injector/`:**
  - `LowCompressible/Wrapper.cpp:165-207`: статический путь `HeatMediumLogs` → `HeatProps` → `HeatFaceProps` + `apply_well(extr_completion)` → линейный `EqSolver::FullImplicit::Solver`.
  - `GasProducer/GasWrapper.cpp:144-184`: актуальный шаблонный путь через `CollectorHeatDataFactory` + `Heat::TemperatureField` + `CompressibleGasTempSolverFactory` + `Heat::FullImplicit::FullImplicitSolver`.
- **Четыре адаптера `Heat::FullImplicit::FullImplicitSolver` в `GasProducer`:**

| Компонент | Источник | Обработка пласта и скважины | Ограничение для двухфазной скважины |
|---|---|---|---|
| `Capacity` | `CollectorHeatDataFactory::heatcapacity_field(T, P)` (`SomeCollector.hpp:1477-1483`) | $\phi = [1, 0, 0]$ в `col(0..2)`; `col(0)` – флюид (поправка `flow.area()/face_area_axes1(0)`), `col(1..2)` – `solid` из `completion` | Вызывает однофазный `volumetric_heat_capacity(T, P)`; нужно $H_o(z)$ в `col(0)` |
| `Laplace` | `CollectorHeatDataFactory::directed_laplace_factor<Dir>()` (`SomeCollector.hpp:1414-1475`) | Предвычисленное `heat_conductivity_area_face`; в `col(0)` $\lambda_r = \infty$; `col(0)\|col(1)` и `col(1)\|col(2)` через `zeta_0`, `zeta_02` | `SomeLaplace::operator()(T)` (`CompressibleGasTempSolverFactory.hpp:138-141`) не передаёт `(T, P)` – заморожен на $t = 0$! |
| `Convection` | `HeatFlowField` (`FlowField.hpp:379-440`, `CompressibleGasRatesFactory.hpp:163-216`) | Умножение расходов через `HeatCapacityMultiplier` (LC: константа $\rho c_p$; GP: $c_p(T, P)$ по средним $(T, P)$ на грани) + upwind `pos`/`neg` | Один `Fluid_t` и скалярный множитель; в стволе нужны фазовые потоки $\dot m_o, \dot m_g$, а на `col(1..3)` – состав и $T_{\mathrm{inflow},i}$ пласта |
| `JT_t` | `EmptyJT` или `JT<FlowFactory_t>` (`JT_FieldFactory.hpp:43-143`) | В `assemble_RHS()` (`HeatSolver.hpp:470-475`) как `jt_factor.values()` | `create_spatial` зануляет `leftCols(l_margin - 1)` (стр. 91), `create_temporal` зануляет `leftCols(l_margin)` (стр. 136) – отложено в `FEAT-018` |

- **Жёсткие привязки в `Injector/Model/Heat/TemperatureField.hpp:77-90`:** `JT_t` выбран через `std::is_same_v<Fluid_t, PhasePointProperties::PointGas>`; `Solver_t` жёстко зашивает `CompressibleGasTempSolverFactory` и `HeatBC<FlowFactory_t>`.
- **Линейность шага `Heat::FullImplicit::FullImplicitSolver::advance(tau)` (`Injector/Model/Heat/HeatSolver.hpp:284-300`):** выполняет ровно один вызов `iterate_once()` (стр. 296) с замороженными на $T_n$ коэффициентами.
- **Алгебраическое доказательство телескопического баланса на `col(0..2)` (`Injector/Model/Heat/HeatSolver.hpp:328-341`):**
  - Строки 328–329: `neg_axes2 = D2 - cur_guess_neg_axes2.middleCols(1, sz2); pos_axes2 = D2 + cur_guess_pos_axes2.middleCols(1, sz2);`.
  - При притоке внутрь (`cur_guess_neg_axes2 <= 0`) конвективный вклад в уравнения строк:
    - ячейка цемента `(i, 2)`: $+Q_3(T_{i,2} - T_{\mathrm{inflow},i})$,
    - ячейка обсадки `(i, 1)`: $+Q_2(T_{i,1} - T_{i,2})$,
    - ячейка потока `(i, 0)` (радиальный член): $+Q_1(T_{i,0} - T_{i,1})$.
  - Сумма трёх строк: $Q_3(T_{i,2} - T_{\mathrm{inflow},i}) + Q_2(T_{i,1} - T_{i,2}) + Q_1(T_{i,0} - T_{i,1})$.
  - **При $Q_1 = Q_2 = Q_3 = Q_{\mathrm{conv},i}$** промежуточные температуры $T_{i,2}$ и $T_{i,1}$ **сокращаются тождественно**, давая $Q_{\mathrm{conv},i}(T_{i,0} - T_{\mathrm{inflow},i})$.
  - **Если же вычислять $c_p$ по разным локальным $T_{i,2}, T_{i,1}$** ($Q_3 \neq Q_2 \neq Q_1$), в неконсервативной $T$-форме остаётся **паразитный дисбаланс** $(Q_3 - Q_2)T_{i,2} + (Q_2 - Q_1)T_{i,1}$ порядка $10^2\text{ К}\cdot\Delta c_p$.
  - *(Справочная заметка о ЗКЦ, исключённом в этой модели: при наличии ЗКЦ `WFP != RFP`, поэтому пришлось бы привязывать единый `c_p` отдельно к каждому непрерывному потоку – `RFP` на `col(3)`, `vert_cem_flow` в цементе и `WFP` на `col(1..2)`. Отказ от ЗКЦ сводит всё к одному `Q_conv,i` на `col(1..3)`!)*
- **Последствие размещения пакера выше самого верхнего проницаемого пласта ($z_{\mathrm{packer}} < z_{\mathrm{top,perf}}$):**

| Зона ствола | Диаметр канала (`col(0)`) | Состав `col(1)` | Особенность |
|---|---|---|---|
| Выше пакера ($z < z_{\mathrm{packer}}$) | $D_{\mathrm{tube,in}}$ (НКТ) | стенка НКТ + затруб + стенка обсадной колонны | Внутренний поток идёт внутри НКТ |
| На глубине пакера ($z = z_{\mathrm{packer}}$) | резкое сужение $D_{\mathrm{col,in}} \to D_{\mathrm{tube,in}}$ | переходная граница | Местное сопротивление (стыковка с разделом 3.7 Беггса–Брилла, `FEAT-013`) |
| Ниже пакера ($z > z_{\mathrm{packer}}$, включая все перфорированные пласты) | $D_{\mathrm{col,in}}$ (обсадная колонна) | **только** стенка обсадной колонны (нет НКТ и нет затруба!) | Проверить `Completion` и `BaseCollectorHeatDataFactory::make_solid_*` |

- **Однопроходная оркестрация `SolverManagerGas` (`Injector/Solver/SolverManager.hpp:140-165`):** в цикле по `internal_step_count` выполняется `rates_solver->set_flow_field(cur_time, step);` затем `temperature_solver->set_temperature_field(step, record);`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Как именно `Completion` / `ExtrudedCasingFactory` / `VarExtrudedCasingFactory` (`Injector/Model/Completion.hpp`, `ExtrudedCasingFactory.hpp`) сейчас представляют отсутствие НКТ и затруба ниже пакера и смену диаметра `col(0)` (`D_col_in` vs `D_tube_in`).
- Все `assert`-ы и циклы в `SomeRatesFactory`, `SomeCollector` и `FaceInterpolator` для 3-столбцовой сетки `second_size == 3` (нет столбцов за $r_w$, см. также `FEAT-005`).
- Единая JSON-схема задания `T_inflow,k` (синхронизируется с `FEAT-005` и `VAL-004`).
- Место размещения `throw`-проверок (валидатор JSON + конструктор модели скважины + защитный инвариант при сборке тепловых потоков).

### 1.3. Точные фрагменты кода
```cpp
// Injector/Model/Heat/TemperatureField.hpp:77-90
using JT_t = std::conditional_t<
    std::is_same_v<Fluid_t, PhasePointProperties::PointGas>,
    GPN::EqSolver::EmptyJT,
    CompressibleGasTempSolverFactory::JT<FlowFactory_t>>;

using Solver_t = GPN::EqSolver::Heat::FullImplicit::FullImplicitSolver<
    Grid2D_t,
    CompressibleGasTempSolverFactory::Capacity<CollectorHeatDataFactory_t>,
    CompressibleGasTempSolverFactory::Laplace<CollectorHeatDataFactory_t>,
    CompressibleGasTempSolverFactory::Convection<FlowFactory_t>,
    HeatBC<FlowFactory_t>,
    JT_t>;
```
```cpp
// Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp:138-141
const FaceValuesContainer operator()([[maybe_unused]] const auto &T) const
{
    return collector_heat_data_factory.directed_laplace_factor<Base>();
}
```

### 1.4. Минимальная команда воспроизведения
*(целевой запуск после реализации; регрессия существующих тестов строго без `-j`)*
```powershell
cmake -B build_tests -S tests -G "Visual Studio 17 2022"
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure
```

### 1.5. Почему не поймали существующие проверки
Не применимо (новая функциональность).

### 1.6. Краевые условия / режимы и матрица Catch2-проверок
| Проверка | Режим / условие | Проверяемый инвариант |
|---|---|---|
| Регрессия `GasProducer` | Дефолтные шаблонные параметры `TemperatureField` | Побитовая / машинная идентичность результатов существующих тестов GP |
| Телескопический баланс | Перфорированный слой, $T_{\mathrm{inflow},i} \neq T_{\mathrm{ext}}(z_i)$, $T_{i,2} \neq T_{i,1} \neq T_{i,0}$, переменное $c_p(T)$ | Сумма конвективных вкладов строк `col(0..2)` точно равна $Q_{\mathrm{conv},i}(T_{i,0} - T_{\mathrm{inflow},i})$ |
| Обновление `Laplace` | Смена $H_o(z, t)$ между шагами (в т.ч. нефть в зумпфе $H_o = 1$) | Осевые коэффициенты `D1` пересчитались и соответствуют новому $H_o$, а не $t = 0$ |
| Опция $\lambda_z = 0$ | Аналитические режимы (`T2a`, `T5`, `T6`) | `D1.col(0) == 0` без `NaN`/`Inf` |
| Запрет ЗКЦ (`Release` `throw`) | Ненулевой `vert_cem_flow` или `WFP != RFP` | Брошено исключение |
| Запрет притока в `North` (`Release` `throw`) | Ненулевой поток на нижней границе `row = nz - 1` | Брошено исключение |
| Пакер выше пласта (`Release` `throw`) | $z_{\mathrm{packer}} \ge z_{\mathrm{top,perf}}$ или приток выше пакера | Брошено исключение |
| Непроницаемый слой (`Release` `throw`) | Ненулевой горизонтальный приток вне перфорированных пластов | Брошено исключение |

## 2. Варианты, отброшенные гипотезы и решения автора

### Вопрос 3 – Свойства и прохождение бокового притока через `col(3) → col(2) → col(1) → col(0)`
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **3A** | Единое давление $P_{\mathrm{well}}(z_i)$ по горизонтали; различные температуры ячеек $T_{i,0}, T_{i,1}, T_{i,2}$ (решает `HeatSolver`); единый множитель $Q_{\mathrm{conv},i}(T_{\mathrm{inflow},i}, P_{\mathrm{well},i})$ для состава пласта $k(i)$ на всех трёх гранях `col(1..3)` | Точный телескопический баланс без паразитной ошибки $(Q_3-Q_2)T_{i,2}+(Q_2-Q_1)T_{i,1}$; не требует невычисляемого $P_{\mathrm{res}}$; естественно стыкуется с `SingleOil`/`MixedOil` | **Выбран** (решение автора 2026-12-22) |
| **3Б** | Вычислять $c_{p,\mathrm{in},i}$ при отдельном пользовательском давлении $P_{\mathrm{inflow},i}$ из JSON | Чуть ближе к состоянию в глубине пласта, **но:** требует лишний параметр JSON и создаёт несогласованность, если не моделировать JT-дросселирование на перепаде $P_{\mathrm{inflow}} - P_{\mathrm{well}}$ | Отклонён |
| **3В** | Переиспользовать `CompressibleGasRatesFactory` (свойства смеси *в стволе* и средние $(T, P)$ на каждой грани `col(1..3)`) | Минимум кода, **но:** физически неверно при нескольких нефтях и $T_{\mathrm{inflow},i} \neq T_{\mathrm{well},i}$; разные $Q_1, Q_2, Q_3$ ломают телескопический баланс | Отклонён |

### Вопрос 4 – Теплопроводность, обновление `Laplace` и дефекты старого кода
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **4A** | Обновляемый `Laplace` в `WellboreHeatDataFactory` по $(H_o, \lambda_o, \lambda_g)$ (с опцией $\lambda_z = 0$ для тестов); $\lambda_r = \infty$ в `col(0)` и `zeta_0`/`zeta_02`; старые дефекты вынесены в `BUG-004` и `DEBT-013` | Корректно отслеживает меняющийся $H_o(z, t)$ и нефть в зумпфе ($v_m = 0, \mathrm{Pe} = 0$); не смешивает новый симулятор с правкой старых продуктов | **Выбран** (решение автора 2026-12-22) |
| **4Б** | Заморозить $\lambda_z$ или положить $\lambda_z = 0$ по умолчанию (ссылаясь на большое $\mathrm{Pe} = \rho c_p v \Delta z / \lambda \gg 1$ в стволе) | Проще код, **но:** в неподвижном зумпфе ниже пласта ($v_m = 0, \mathrm{Pe} = 0$) осевая теплопроводность нефти физически работает; $\lambda_z = 0$ допустимо как тестовая опция, а не единственное поведение | Отклонён |
| **4В** | Исправить `FieldGas::HeatConductivity` и `CollectorHeatDataFactory<PhasePropertiesJT>` прямо в ветке новой модели | Чище база, **но:** смешивает задачи и может сдвинуть эталоны существующих тестов `LowCompressible`/`GasProducer` | Отклонён |

### Вопрос 5 – Нелинейная связка $(P, T, H_o)$ на шаге по времени *(пересмотрено 2026-12-22)*
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **5А** | Обобщённый внешний цикл Пикара на шаге в рамках одной единой задачи (`max_iters`, допуск по $\Delta T, \Delta P, \Delta H_o$, релаксация; при `max_iters = 1` равен `SolverManagerGas`) с жёсткой фиксацией `T_n` в правой части $(C/\tau)T_n$ (не промежуточного `T^{k-1}`!) | Даёт согласованное решение $(P_{n+1}, T_{n+1}, H_{o,n+1})$ на каждом шаге без риска несогласованности на нелинейных двухфазных режимах | **Выбран для основной реализации сразу** (пересмотр решения автора 2026-12-22; реализуется в `FEAT-021`) |
| **5Б** | Один проход `P(T_n), H_o` → `T(P_{n+1}, T_n)` на шаге, как в `SolverManagerGas` | Минимальное изменение кода, **но:** несогласованные $(P, T, H_o)$ на одном шаге | **Отменён для двухфазного симулятора** (пересмотр 2026-12-22; сохранён лишь как предел `max_iters = 1, omega = 1` для совместимости с `SolverManagerGas`) |

### Отброшенные гипотезы и тупиковые пути
- Учёт ЗКЦ и вертикального перетока в цементе в новом симуляторе (исключён решением автора 2026-12-22).
- Вычисление $c_p$ притока по разным локальным $T_{i,2}, T_{i,1}$ (ломает телескопический баланс в `T`-форме `HeatSolver`).
- Привязка `WellboreHeatDataFactory` к пластовым столбцам давления.

### Ограничения и критерии приёмки от автора
- Расширять параметризацию существующих классов; воспроизводимость `GasProducer` и `LowCompressible` сохраняется через специализации / параметры по умолчанию.
- Давление по горизонтали не меняется; температуры ячеек `col(0..2)` в общем случае различны (теплообмен с обсадкой и цементом).
- ЗКЦ не описывается; все притоки строго горизонтальные через перфорации вскрытых пластов; НКТ с пакером заканчиваются выше самого верхнего пласта – обязательно покрыть проверками в программе.
- Сразу реализуется полная единая итерационная схема по $(P, T, H_o)$ (Вариант 5А, `FEAT-021`; пересмотр решения автора 2026-12-22); `FEAT-017` предоставляет для неё `set_temperature_field_iter(tau, T_n, record)`.

## 3. Архитектура выбранного решения
1. `Injector/Model/Heat/TemperatureField.hpp`: вынести `TempSolverFactory_t`, `BC_t`, `JT_t` в параметры шаблона с дефолтами для `GasProducer`.
2. `Injector/Model/Heat/WellboreTempSolverFactory.hpp` (новый): `Capacity`, обновляемый `Laplace` (передаёт `(T, P)` в `directed_laplace_factor<Base>(T, P)`), `Convection` и подключаемый `SourceTerm_t` (по умолчанию `EmptyJT`, в будущем `WellboreEnergySources` из `FEAT-018`).
3. `Injector/Model/Collector/WellboreHeatDataFactory.hpp` (новый): переиспользует `BaseCollectorHeatDataFactory` для `col(1..2)`, заполняет `col(0)` из `TwoPhaseWellboreFluid`, поддерживает опцию $\lambda_z = 0$ и корректную смену геометрии выше/ниже пакера.
4. `Injector/Model/Hydrodynamic/WellboreHeatFlowFactory.hpp` (новый): строит `HeatFlowField` напрямую из фазовых потоков ($\dot m_o c_{p,o} + \dot m_g c_{p,g}$ в `axes1.col(0)`, единый $Q_{\mathrm{conv},i}(T_{\mathrm{inflow},i}, P_{\mathrm{well},i})$ в `axes2.col(1..3)`).
5. Валидатор конструкции и притоков (`Release`-безопасные `throw`): запрет ЗКЦ, запрет притока через `North`, проверка совпадения перфораций со вскрытыми пластами, $z_{\mathrm{packer}} < z_{\mathrm{top,perf}}$.
6. Тесты Catch2 в `tests/`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- При смене диаметра канала на пакера ($D_{\mathrm{col,in}} \to D_{\mathrm{tube,in}}$) проверить не только площадь `col(0)`, но и `zeta_0` / `zeta_02` и формулы `make_solid_vol_heatcapacity` / `make_solid_heat_conductivity_axes1` в `BaseCollectorHeatDataFactory` (`SomeCollector.hpp:1236-1295`): ниже пакера нет НКТ и затруба!
- На глубине пакера в гидравлике возникает резкое сужение `casing -> tubing` (стыковка с `FEAT-013`).
- Проверить совместимость всех параметров по умолчанию в `TemperatureField` с `GasProducer/GasWrapper.cpp:184` и `tests/includes/make_temperature_field_manager.hpp`.
- **Опция отключения осевой теплопроводности (`T2a`, `T5`, `T6`, `TP-1`):** необходимо явно развести `fluid_axial_conductivity` (только `col(0)`) и `solid_axial_conductivity` (`col(1..2)`): стальная обсадная колонна имеет $\lambda_{\mathrm{steel}} \approx 45\text{ Вт/(м}\cdot\text{К)}$, поэтому в эталонных тестах `T5` (Шухов) и `T6` (резкий скачок смешения) обнуления только `col(0)` недостаточно – осевая теплопроводность стали в `col(1)` размажет аналитический профиль!
- **1D-профиль `flow.area(z)` и отсутствие разгазирования (решения автора 2026-12-22):** `WellboreHeatDataFactory` обязан принимать 1D-массив `flow.area(z)` (не скаляр, как в `SomeCollector.hpp:1528, 1548`); никакого разгазирования в `col[0]`, `col[1]`, `col[2]` не происходит (`Pb` не используется, `Rs` только для доли газа в нефти); объёмная доля перфораций не учитывается (мгновенный горизонтальный проход через бесконечно тонкие каналы в цементе и обсадной колонне, `porosity = [1, 0, 0]` неизменна); теплопроводность газа – постоянный скаляр на всю область.
- **Проверка compatibility с `FEAT-005`:** ниже пакера меняются $r_{\mathrm{in}}$ и состав `col(1)`, но внешний радиус цемента $r_w$ и радиус узла цемента `r_2 = mesh_nodes(2)` сохраняют конечность `F_cond = 2πh λ_cem / ln(r_w / r_2)`.
