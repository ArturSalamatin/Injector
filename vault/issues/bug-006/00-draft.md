---
tags: [черновик, план, BUG, GasProducer, FieldGas, теплоперенос, консервативность]
date: 2026-12-24
status: черновик
source: сессия 2026-12-24
branch: bug/bug-006/field-gas-radial-cp-imbalance
base: project-setup
priority: P1
labels: [bug, code, tests]
related: [FEAT-017, FEAT-021, BUG-001]
---

# Черновик BUG-006: Небаланс энергии и зависимость от нуля температурной шкалы при переменном $c_p(P,T)$ на радиальных гранях в `GasProducer` (`FieldGas`)

## Метаданные задачи
- **Канонический заголовок:** `BUG-006: Небаланс энергии и зависимость от нуля температурной шкалы при переменном c_p(P,T) на радиальных гранях в GasProducer (FieldGas)`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `bug/bug-006/field-gas-radial-cp-imbalance`
- **Метки GitHub:** `[bug, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** При вычитке раздела двумерной тепловой постановки в `reports/BeggsBrill/BeggsBrill_statement.tex` (`eq:thermal_unified_inflow_Q`, строки 2608–2654) пользователь спросил, выполняется ли условие равенства параметров конвективного переноса $K_1 = K_2 = K_3$ (гарантирующее взаимное сокращение внутренних потоков в суммарном балансе трёх ячеек скважины `col = 0, 1, 2`) в других симуляторах проекта. Проверка кода показала, что в `LowCompressible` и для `PointGas` оно выполняется точно, а в `GasProducer` с реальным газом `FieldGas` нарушается.
- **Входит в задачу (In-scope):**
  1. Численно оценить масштаб небаланса $(K_3 - K_2)T_2 + (K_2 - K_1)T_1$ и чувствительность к сдвигу температурной шкалы ($T \to T + \mathrm{const}$) в `GasProducer` (`FieldGas`) на существующих данных из `tests/test_data/`.
  2. Спроектировать и реализовать консервативный способ расчёта радиальных конвективных тепловых потоков для `FieldGas` в `Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp` (либо согласованный переход на консервативную энтальпийную форму / единый коэффициент $K_{\mathrm{conv},i}$ по слою при отсутствии ЗКЦ – выбор варианта уточняется на этапе `/plan-task`).
  3. Добавить Catch2-регрессионный тест, проверяющий суммарный баланс по ячейкам `col = 0, 1, 2` и инвариантность теплового оператора относительно сдвига температуры $T \to T + \mathrm{const}$ для `FieldGas`.
  4. Проверить влияние исправления на существующие тесты `GasFlow_test.cpp` и `GasProducer`.
- **Не входит (Out-of-scope):**
  - Изменения в `LowCompressible` (там `volumetric_heat_capacity` – скалярная константа, дефект отсутствует).
  - Изменения в `PointGas` (там `specific_heat_capacity(nullptr, nullptr)` – скалярная константа, дефект отсутствует).
  - Переработка `JT_FieldFactory.hpp` (если на `/plan-task` не подтвердится отдельная несогласованность после выбора схемы для `c_p`).
  - Разработка нового двухфазного теплового конвейера скважины (`FEAT-017`–`FEAT-021`) и правки `reports/BeggsBrill/BeggsBrill_statement.tex`.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` –
  - `Зависит от:` –

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- Оба симулятора используют полностью неявный решатель `GPN::EqSolver::FullImplicit`:
  - `LowCompressible/Wrapper.cpp:77` (`using namespace GPN::EqSolver::FullImplicit;`), `:159` (`make_rates_field_manager<FaceProperties::CompressibleRatesFactory>`).
  - `GasProducer/GasWrapper.cpp:84` (`using namespace GPN::EqSolver::FullImplicit;`), `:97` (`PhaseFieldProperties::FieldGas gas{make_field_gas(data)};`), `:168` (`CompressibleGasRatesFactory`).
- В `Injector/Solver/FullImplicit/Solver.hpp:350-398` (`assemble_x`) для каждой строки `row` и столбца `col` собирается противопоточный (upwind) конвективный оператор:
  - верхняя диагональ `(col, col + 1)`: `A.coeff(col, col + 1ll) + flow_minus(col + 1ll)`;
  - главная диагональ `(col, col)`: `A.diagonal() + (flow_plus.head(second_coord_size) - flow_minus.tail(second_coord_size)).transpose()`;
  - нижняя диагональ `(col, col - 1)`: `A.coeff(col, col - 1ll) - flow_plus(col)`.
- При добыче (приток из пласта в ствол, `axes2_as_face_normal < 0`) в `Injector/Properties/FlowField.hpp:419-424` имеем `flow_plus = 0`, `flow_minus = axes2_as_face_normal = -K_face`. Строки `col = 0, 1, 2` дают:
  - `col = 0`: $K_1(T_0 - T_1)$;
  - `col = 1`: $K_2(T_1 - T_2)$;
  - `col = 2`: $K_3(T_2 - T_3)$.
  Суммирование по составному контрольному объёму из трёх ячеек скважины даёт:
  $$K_3(T_2 - T_3) + K_2(T_1 - T_2) + K_1(T_0 - T_1) = K_1 T_0 - K_3 T_3 + (K_3 - K_2)T_2 + (K_2 - K_1)T_1.$$
- Массовые/объёмные расходы на радиальных гранях задаются одинаково в `Injector/Model/Well/SomeWell.hpp:182-185`, `Injector/Model/Well/GasWell/SomeWell.hpp:210-213` и `Injector/Properties/FlowField.hpp:276-279`:
  - `col(0) = 0.0` (ось симметрии);
  - `col(1) = wfp`;
  - `col(2) = wfp`;
  - `col(3) = rfp`.
  При отсутствии ЗКЦ (`wfp == rfp`) расходы через грани `col = 1, 2, 3` совпадают; при наличии ЗКЦ (`wfp != rfp`) разность `rfp - wfp` компенсируется вертикальным потоком в цементе `col(2)`.
- В `Injector/Properties/FlowField.hpp:240-244` (`multiply`) поле расходов умножается на множитель теплоёмкости поэлементно на каждой грани:
  ```cpp
  flow.axes1_as_face_normal *= heat_capacity_calculator.factor_at_vert_flux();
  flow.axes2_as_face_normal *= heat_capacity_calculator.factor_at_hor_flux();
  ```
- Поведение множителя по моделям:
  - `LowCompressible` (`Injector/Model/Hydrodynamic/Compressible/CompressibleRatesFactory.hpp:127-131`): возвращает скалярную константу `fluid_.volumetric_heat_capacity` $\Rightarrow$ без ЗКЦ $K_1 = K_2 = K_3$ точно.
  - `PointGas` (`Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp:166-172`, `:193-198`): возвращает скалярную константу `gas.specific_heat_capacity(nullptr, nullptr)` $\Rightarrow$ без ЗКЦ $K_1 = K_2 = K_3$ точно.
  - `FieldGas` (`Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp:200-215`): вычисляет `gas.specific_heat_capacity(FieldTD::T{local_T}, FieldTD::P{local_P})` на каждой грани отдельно, где `local_T` и `local_P` на внутренних гранях `col = 1..second_size-1` равны полусумме соседних ячеек `(left + right) / 2`. При ненулевых градиентах $(P, T)$ получаем $K_1 \neq K_2 \neq K_3$ даже без ЗКЦ.
- В `Injector/Properties/JT_FieldFactory.hpp:45-98` (`create_spatial`) компенсирующего члена для $(K_3 - K_2)T_2 + (K_2 - K_1)T_1$ нет: `flux2_pos`/`flux2_neg` умножаются только на `pressure.row(row)` и `JT(T, P)`, и `values.leftCols(l_margin - 1) = 0.0`.
- Попутный факт: тот же механизм работает и на **всех** внутренних радиальных гранях пласта `col >= 3` (и вдоль оси `axes1`), где `local_T`, `local_P` усредняются на каждой грани отдельно.
- Примечание: та же логика верна для `flow > 0` (закачка), если `c_p(T, P)` не постоянна: в сумме по ячейкам `col = 0..2` возникают члены $(K_0 - K_1)T_0 + (K_1 - K_2)T_1$. В `LowCompressible` это не проявляется из-за константы `volumetric_heat_capacity`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
1. **Численная величина небаланса не измерялась:** на данных `tests/test_data/` не оценивалось, сколько ватт / кельвин составляет небаланс $(K_3 - K_2)T_2 + (K_2 - K_1)T_1$ (и аналогичный вклад в ячейках пласта `col >= 3`) при типичных перепадах давления и температуры реального газа в `GasProducer`.
2. **Ось `axes1` (`vertical`) не разбиралась количественно:** в `CompressibleGasRatesFactory.hpp:177-189` `local_T` и `local_P` аналогично усредняются по соседним строкам на внутренних гранях `axes1`, поэтому при переменном `c_p(P, T)` вдоль ствола и в цементе при ЗКЦ возможен аналогичный небаланс. На `/plan-task` проверить, нужно ли охватывать и `axes1`, и радиальные грани пласта `col >= 3`, или сначала локализовать исправление на ячейках ствола `col = 0..2`.
3. **Выбор математически корректной замены:**
   - при переменном $c_p(P, T)$ **внутри пласта** физическая нелинейность $c_p(T, P)$ реальна, поэтому простое замораживание $c_p$ на одном входном значении искажает физику в пласте;
   - напротив, **для энтальпийной формулы** потоки $W_{\mathrm{in}} h(T_{\mathrm{face}}, P_{\mathrm{face}})$ сокращаются телескопически автоматически при любом $h(T, P)$ – это требует проверки на этапе `/plan-task` (доступна ли таблица/интеграл энтальпии в `FieldGas` и как он стыкуется с `JT_FieldFactory.hpp` и `FullImplicitSolver`).
4. **Проверка `Injector/Solver/SplittingMethod/Solver.hpp`:** в сессии не проверялось, используется ли `SplittingMethod` в каких-либо тестах/сценариях с `FieldGas`, и совпадает ли там сборка конвекции.
5. **Связь с `BUG-001`:** не проверялось, влияет ли данный небаланс на расхождения в сравнительных тестах GP vs LC (по давлению влияние должно быть только косвенным, через температуру).

### 1.3. Точные фрагменты кода
Сбойный расчёт множителя теплоёмкости (`Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp:191-216`):
```cpp
[&T, &P, &gas, first_size, second_size]() { // multiier for horizontal rates
    if constexpr (
        std::is_same_v<
            PhasePointProperties::PointGas, std::decay_t<decltype(gas)>>)
    { // if gas-type == PhasePointProperties::PointGas
        // then return a const value
        return gas.specific_heat_capacity(nullptr, nullptr);
    }
    else
    { // otherwise gas properties are T,P-dependent,
        // calculate the matrix of property value
        FaceValuesContainer local_T(first_size, second_size + 1ll),
            local_P(first_size, second_size + 1ll);

        local_T.col(0ll) = T.col(0ll);
        local_T.middleCols(1, second_size - 1ll) = (T.leftCols(second_size - 1ll) + T.rightCols(second_size - 1ll)) / 2;
        local_T.rightCols<1ll>() = T.rightCols<1ll>();

        local_P.col(0ll) = P.col(0ll);
        local_P.middleCols(1, second_size - 1ll) = (P.leftCols(second_size - 1ll) + P.rightCols(second_size - 1ll)) / 2;
        local_P.rightCols<1ll>() = P.rightCols<1ll>();

        return gas.specific_heat_capacity(FieldTD::T{local_T}, FieldTD::P{local_P});
    }
}
```

Сборка радиального upwind-оператора (`Injector/Solver/FullImplicit/Solver.hpp:367-397`):
```cpp
// upper diagonal
for (auto col{0ll}; col < second_coord_size - 1ll; ++col)
{
    const auto l{grid->to_linear(row, col)};
    tripletList.emplace_back(l, l + first_coord_size,
                             A.coeff(col, col + 1ll) + flow_minus(col + 1ll));
}

// main diagonal
const auto diag{(
                    A.diagonal() +
                    (flow_plus.matrix().head(second_coord_size) -
                     flow_minus.matrix().tail(second_coord_size))
                        .transpose())
                    .eval()};

// lower diagonal
for (auto col{1ll}; col < second_coord_size; ++col)
{
    const auto l{grid->to_linear(row, col)};
    assert(l >= first_coord_size);
    tripletList.emplace_back(
        l, l - first_coord_size,
        A.coeff(col, col - 1ll) - flow_plus(col));
}
```

Эталонное поведение без дефекта (скалярная константа `volumetric_heat_capacity` в `Injector/Model/Hydrodynamic/Compressible/CompressibleRatesFactory.hpp:127-131` и `gas.specific_heat_capacity(nullptr, nullptr)` для `PointGas` в `CompressibleGasRatesFactory.hpp:166-172`, `:193-198`).

### 1.4. Минимальная команда воспроизведения
Готовой команды в этой сессии не запускалось (анализ проведён статическим чтением исходников). На этапе `/plan-task` подготовить минимальную Catch2-пробу или Python-скрипт в `vault/issues/bug-006/probes/`:
- взять `FieldGas` из `tests/test_data/` с ненулевой зависимостью $c_p(P, T)$ и искусственным радиальным градиентом $T_0 < T_1 < T_2 < T_3$, $P_0 < P_1 < P_2 < P_3$ при `wfp == rfp < 0`;
- вычислить `q2_neg = rates_factory.get_heat_flow_in_axes2_neg()` и сумму строк матрицы `assemble_x` (без лапласиана) по `col = 0, 1, 2`;
- ожидаемый результат для консервативной температурной схемы: небаланс $(K_3 - K_2)T_2 + (K_2 - K_1)T_1 = 0$ (и нулевая зависимость от сдвига $T \to T + \Delta T$ при фиксированном $c_p$-профиле);
- фактический результат до фикса (по формулам из п. 1.1): ненулевой небаланс пропорциональный $\Delta c_p \cdot T$ (при $T \approx 300\text{–}400\text{ К}$).

### 1.5. Почему не поймали существующие проверки
В `tests/GasFlow_test.cpp`:
- строки `450-478`: проверяются только размерности `heat_flux1`, `heat_flux2` и баланс **массовых** потоков `mass_wfp.sum()` / `mass_rfp.sum()`, но не баланс тепловых потоков по `col = 0, 1, 2`.
- строки `1038-1065` (`#pragma region TEST-Q2`): проверка `q2 == mass_flux2 * C` написана для `PointGas` (`const auto C{gas.specific_heat_capacity(nullptr, nullptr)};`), где $c_p$ постоянна и дефект тождественно равен нулю.
- В остальных тестах (`compressible_fluid_field_*_test.cpp`) используется постоянная `volumetric_heat_capacity`.
- Проверка инвариантности суммарного теплового баланса относительно сдвига $T \to T + \mathrm{const}$ для `FieldGas` в наборе `tests/` отсутствует.

### 1.6. Краевые условия / режимы
- **`PointGas` и `LowCompressible`:** дефект не проявляется (`c_p = const`), требуется регрессионная проверка сохранения точного совпадения.
- **`FieldGas` без ЗКЦ (`wfp == rfp`):** чистый случай небаланса из-за разных $c_p$ на гранях `col = 1, 2, 3`.
- **`FieldGas` с ЗКЦ (`wfp != rfp`):** требуется отделить физический переток массы `rfp - wfp` по оси `axes1` в цементе `col = 2` от небаланса из-за разных $c_p$ на гранях.
- **Сильная нелинейность $c_p(P, T)$** (приближение к критической точке газа, большая депрессия и Джоуль–Томсоновское охлаждение) и **слабый градиент $(P, T)$** (предельный переход к `PointGas`, небаланс $\to 0$).
- **Инверсия знака потока (закачка `axes2 > 0` vs добыча `axes2 < 0`):** проверить обе ветви (`flow_plus` и `flow_minus`).
- **Нулевой режим (`Q == 0`):** все потоки нулевые, небаланс тождественно нулевой.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Единый $K_{\mathrm{conv},i}$ по слою (на гранях `col = 1, 2, 3`)** | По аналогии с `BeggsBrill_statement.tex` (`eq:thermal_unified_inflow_Q`) задавать одинаковую $c_p(T_{\mathrm{in},i}, P_{\mathrm{face}})$ на всех трёх гранях ствола без ЗКЦ | Минимальная правка; гарантирует точное сокращение $T_1, T_2$ и сдвиговую инвариантность; **минус:** не решает аналогичную проблему в пласте `col >= 3` и при ЗКЦ (`wfp != rfp`), если `c_p` меняется по `z` | Предварительный (обсудить на `/plan-task`) |
| **2. Поячеечная теплоёмкость в левой части ($W \cdot c_{p,m} \cdot \nabla T$) вместо погранчной разности $K_m(T_m - T_{m+1})$** | Записать уравнение в недивергентной форме $W_\alpha c_{p,\alpha}(T_m, P_m)\,\partial T/\partial x$, согласованной с `dh = c_p dT - c_p \varepsilon_I dP` | Прямо соответствует выводу `eq:thermal_full_T_equation` (исключает фиктивный вклад от $\Delta c_p \cdot T$); **минус:** требует осторожности с консервативностью на разрывах `c_p` и согласования с `JT_FieldFactory.hpp` | Предварительный (сравнить с вариантом 1 и 3 на `/plan-task`) |
| **3. Полностью консервативная энтальпийная формула (или поправка остатка)** | Перенос $W h(T, P)$ на гранях с автоматическим телескопическим сокращением $(F_2 - F_3) + (F_1 - F_2) + (F_0 - F_1) = F_0 - F_3$ | Строго консервативна при любом нелинейном $c_p(P, T)$ во всей 2D-области; **минус:** крупная переработка `GasProducer` и `FullImplicitSolver` | Предварительный (возможное долгосрочное решение) |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии (финальный вариант исправления ещё не выбирался; задача зарегистрирована по факту обнаружения дефекта).

### Ограничения и критерии приёмки от автора
Не обсуждалось в сессии (дополнительных ограничений кроме базовых стандартов `AGENTS.md` и `cpp-style` не озвучено).

## 3. Архитектура выбранного решения
Определяется на этапе `/plan-task` после численного замера масштаба небаланса на `tests/test_data/` и выбора одного из вариантов (1–3) из раздела 2. Ожидаемые затронутые файлы:
- `Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp` (расчёт `heat_capacity_multiplier` по `axes2` и проверка `axes1`);
- при выборе варианта 2 или 3 – дополнительно `Injector/Properties/FlowField.hpp`, `Injector/Solver/FullImplicit/Solver.hpp` и `Injector/Properties/JT_FieldFactory.hpp`;
- `tests/GasFlow_test.cpp` (новые проверки консервативности и сдвиговой инвариантности для `FieldGas`);
- `vault/issues/bug-006/probes/` (скрипт/проба замера величины небаланса до и после исправления).

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Учёт ЗКЦ (`wfp != rfp`):** нельзя вслепую форсировать `K_1 = K_2 = K_3`, если различаются сами массовые расходы `wfp` и `rfp`. Равенство должно обеспечиваться по множителю $c_p$ (в единой температурной схеме без ЗКЦ), а физический баланс массы должен проверяться отдельно с учётом `verticle_cement_flow`.
- **Единицы измерения и точка отсчёта `T`:** при проверке сдвиговой инвариантности учитывать, что свойства реального газа `FieldGas` зависят от абсолютной температуры $T$ (К); сдвиг $T \to T + \Delta T$ применяется к оператору **при замороженном поле $c_p$** (проверка дискретной консервативности матрицы, а не физической зависимости $c_p(T)$).
- **Обратная совместимость с `LowCompressible` и `PointGas`:** все существующие тесты должны проходить без изменения допусков.
- **Сравнение масштаба с `JT`-членом:** на `/plan-task` обязательно сравнить мощность небаланса $(K_3 - K_2)T_2 + (K_2 - K_1)T_1$ с физической мощностью конвекции $K_3(T_0 - T_3)$ и пространственного эффекта Джоуля–Томсона на одном из реальных кейсов `GasProducer`.
- **Не забыть про `axes1` и ячейки пласта `col >= 3`:** проверить, не даёт ли усреднение `local_T`/`local_P` аналогичный или даже больший небаланс на других гранях сетки.
