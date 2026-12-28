---
tags: [черновик, план, BUG, completion, heat-transfer]
date: 2026-12-24
status: черновик
source: сессия 2026-12-24
branch: bug/bug-005/casing-radial-conductivity-first-layer
base: project-setup
priority: P1
labels: [bug, code, tests]
related: [DEBT-016, FEAT-020]
---

# Черновик BUG-005: Ошибка вычисления сопротивления первого слоя в `Casing::integral_casing_radial_heat_conductivity`

## Метаданные задачи
- **Канонический заголовок:** `BUG-005: Ошибка вычисления сопротивления первого слоя в Casing::integral_casing_radial_heat_conductivity`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `bug/bug-005/casing-radial-conductivity-first-layer`
- **Метки GitHub:** `[bug, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при разборе определений составных термических сопротивлений $\zeta_0$ и $\zeta_{02}$ для отчёта `reports/BeggsBrill/BeggsBrill_statement.tex` (задача `DEBT-016`) выполнялся поиск `integral_casing_radial_heat_conductivity` в `Injector/Model/Completion.hpp`. При сравнении одноимённых методов структур `Casing<Ring_t>` и `ExtrudedCasing` обнаружено, что в `Casing::integral_casing_radial_heat_conductivity()` (`Injector/Model/Completion.hpp:1273-1288`) переменная накопления сопротивления `L` на строке `1279` инициализируется самой проводимостью `sandwich.at(start).radial_heat_conductivity` вместо обратного к ней сопротивления `1.0 / sandwich.at(start).radial_heat_conductivity`.
- **Входит в задачу (In-scope):**
  - исправление инициализации аккумулятора сопротивлений `L` в `Casing<Ring_t>::integral_casing_radial_heat_conductivity()` (`Injector/Model/Completion.hpp:1279`);
  - добавление регрессионных Catch2-тестов на `Casing<Ring>` и/или `Casing<VarRing>` (включая проверку последовательного соединения слоёв `Tube`, `Annulus`, `Column` и предельный случай слоя нулевой толщины `thickness == 0.0`).
- **Не входит (Out-of-scope):**
  - перенос определений $\zeta_0$, $\zeta_{02}$ и эффективного радиуса узла в Приложение A документа `reports/BeggsBrill/BeggsBrill_statement.tex` (`DEBT-016`);
  - рефакторинг `Casing` и `ExtrudedCasing` для устранения дублирования кода (`DEBT-006`);
  - поддержка конструкции скважины ниже пакера (`FEAT-020`);
  - проверка формулы `ExtrudedCasing::T_avg()` на `Injector/Model/Completion.hpp:1790-1802` (упомянутой в описании `DEBT-016` как `1799` и не разбираемой в рамках этой задачи);
  - проверка и исправление размерностей в Doxygen-комментариях `radial_heat_conductivity` (отмечено в `1.2` как отдельный вопрос для `/plan-task`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `–`
  - `Зависит от:` `–`
  - Косвенно связано с `DEBT-016` (выявлено при сверке формул $\zeta_0$, $\zeta_{02}$ с кодом) и `FEAT-020` (модификация `Completion` под конструкцию ниже пакера).

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- В `Injector/Model/Completion.hpp:414-428` статический метод `Ring::radial_heat_conductivity_calc` вычисляет проводимость цилиндрического слоя (без множителя $2\pi$):
  - при `thickness == 0.0`: возвращает `std::numeric_limits<RealType>::infinity()`;
  - иначе: возвращает $\lambda / \ln(1 + \delta / r_i) = \lambda / \ln(r_o / r_i)$.
  В Doxygen на строках `366` и `557` указана размерность `[Вт/К]` (в действительности без множителя $2\pi\Delta z$ величина $\lambda / \ln(r_o/r_i)$ имеет размерность $\text{Вт/(м}\cdot\text{К)}$; аналогичная неточность в строке `1270` и `1669`).
- В `Injector/Model/Completion.hpp:1273-1288` метод `Casing<Ring_t>::integral_casing_radial_heat_conductivity()` суммирует для `i = Tube + 1 .. Column` величины `1.0 / m.radial_heat_conductivity`, но для первого слоя `start = MaterialType::Tube` на строке `1279` инициализирует `L` выражением `sandwich.at(start).radial_heat_conductivity` без `1.0 /`.
- Таким образом, фактически вычисляется:
  $$L_{\mathrm{bug}} = \frac{\lambda_{\mathrm{tube}}}{\ln(r_{o,\mathrm{tube}}/r_{i,\mathrm{tube}})} + \frac{\ln(r_{o,\mathrm{ann}}/r_{i,\mathrm{ann}})}{\lambda_{\mathrm{ann}}} + \frac{\ln(r_{o,\mathrm{col}}/r_{i,\mathrm{col}})}{\lambda_{\mathrm{col}}},$$
  что складывает проводимость первого слоя с сопротивлениями остальных слоёв.
- Ожидаемое выражение (последовательное соединение цилиндрических слоёв `Tube`, `Annulus`, `Column`, без множителя $2\pi$):
  $$L_{\mathrm{exact}} = \sum_{i \in \{\mathrm{Tube},\,\mathrm{Annulus},\,\mathrm{Column}\}} \frac{\ln(r_{o,i}/r_{i,i})}{\lambda_i} = \sum_{i} \frac{1}{\Lambda_i}, \qquad \Lambda_{\mathrm{cas}} = \frac{1}{L_{\mathrm{exact}}}.$$
- В эталонной реализации `ExtrudedCasing::integral_casing_radial_heat_conductivity()` (`Injector/Model/Completion.hpp:1672-1686`) строка `1677` инициализирует аккумулятор правильно: `Eigen::ArrayX<RealType> L{1.0 / sandwich[MaterialType::Tube].radial_heat_conductivity};`.
- Поиск `integral_casing_radial_heat_conductivity` по `Injector\**\*.hpp`, `LowCompressible\*`, `GasProducer\*`, `tests\**\*.cpp`, `tests\*.cpp` вернул только 4 вхождения:
  1. `Injector/Model/Completion.hpp:1273` – определение в `Casing<Ring_t>` (с ошибкой на строке `1279`);
  2. `Injector/Model/Completion.hpp:1672` – определение в `ExtrudedCasing` (корректное);
  3. `Injector/Model/Completion.hpp:1887` – вызов внутри `ExtrudedCasing::zeta_02`;
  4. `tests/apply_well_test.cpp:501` – проверка `extr_completion.integral_casing_radial_heat_conductivity()` (`ExtrudedCasing`).
- В `Injector/Model/Completion.hpp:1195` `struct Casing` параметризован `template <typename Ring_t>` (в Doxygen на строке `1193` указаны `Ring` и `VarRing`).
- Проверка отсутствия коллизий ID и ветки выполнена в сессии:
  - `python .agents/skills/issue/scripts/issue_helper.py next-id BUG` → `BUG-005`;
  - `Test-Path "vault\issues\bug-005"` → `False`;
  - `python .agents/skills/issue/scripts/issue_helper.py check-branch "bug/bug-005/casing-radial-conductivity-first-layer"` → `{"branch": "bug/bug-005/casing-radial-conductivity-first-layer", "exists": false, "local": false, "remote": false}`;
  - текущая ветка `git branch --show-current` → `project-setup`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Вызывается ли `Casing<Ring_t>::integral_casing_radial_heat_conductivity()` косвенно через шаблоны или обёртки, не попавшие в поиск по `Injector\**\*.hpp` (например, в подкаталогах глубже или в `InjectorUser/`).
- Поведение выражения `1.0 / sandwich.at(start).radial_heat_conductivity` при `Ring_t = VarRing` (`value_type = Eigen::ArrayX<RealType>`): поддерживает ли тип возврата деление `1.0 / expr` в Eigen без явного приведения, и корректно ли компилируются `assert(is_positive(L))` и `assert(!is_nan(L))` на строках `1285-1286` (проверить реализацию `is_positive` / `is_nan` для `ArrayX<RealType>`).
- Проверить реализацию `VarRing::radial_heat_conductivity_calc` (`Injector/Model/Completion.hpp:597`) на обработку нулевой толщины `thickness == 0.0` (в этой сессии читался только `Ring::radial_heat_conductivity_calc` на строках `414-428`).
- Нужно ли попутно уточнять Doxygen-комментарии про размерность `[Вт/К]` vs `[Вт/(м·К)]` на строках `366`, `557`, `1270`, `1669` или оставить их в рамках отдельной задачи по документации.

### 1.3. Точные фрагменты кода

Сбойный фрагмент (`Injector/Model/Completion.hpp:1273-1288`):
```cpp
            const value_type integral_casing_radial_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                const auto start{MaterialType::Tube};
                value_type L{sandwich.at(start).radial_heat_conductivity};
                for (ptrdiff_t i{start + 1}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich.at(i);
                    L += 1.0 / m.radial_heat_conductivity;
                }
                assert(is_positive(L));
                assert(!is_nan(L));
                return 1.0 / L;
            }
```

Эталонный фрагмент (`Injector/Model/Completion.hpp:1672-1686`):
```cpp
            const Eigen::ArrayX<RealType> integral_casing_radial_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                Eigen::ArrayX<RealType> L{1.0 / sandwich[MaterialType::Tube].radial_heat_conductivity};
                for (ptrdiff_t i{MaterialType::Tube + 1ll}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich[i];
                    L += 1.0 / m.radial_heat_conductivity;
                }
                assert(std::all_of(L.cbegin(), L.cend(), [](const RealType v)
                                   { return (v > 0.0) && !std::isnan(v); }));
                return 1.0 / L;
            }
```

Предполагаемое исправление строки `1279`:
```cpp
                value_type L{1.0 / sandwich.at(start).radial_heat_conductivity};
```

### 1.4. Минимальная команда воспроизведения
Не запускалась в текущей сессии (в существующих тестах `Casing::integral_casing_radial_heat_conductivity` не покрыт). На этапе `/plan-task` добавить Catch2-тест для `Casing<Ring>` и `Casing<VarRing>` и воспроизвести падение до фикса:
```powershell
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure -R "<имя-нового-теста>"
```
Ожидаемый эталон для трёх слоёв с известными `(r_i, r_o, lambda)`:
$$\Lambda_{\mathrm{cas}} = \left(\frac{\ln(r_{o,\mathrm{tube}}/r_{i,\mathrm{tube}})}{\lambda_{\mathrm{tube}}} + \frac{\ln(r_{o,\mathrm{ann}}/r_{i,\mathrm{ann}})}{\lambda_{\mathrm{ann}}} + \frac{\ln(r_{o,\mathrm{col}}/r_{i,\mathrm{col}})}{\lambda_{\mathrm{col}}}\right)^{-1}.$$

### 1.5. Почему не поймали существующие проверки
Единственный вызов в тестах (`tests/apply_well_test.cpp:501`) проверяет метод структуры `ExtrudedCasing` (`extr_completion.integral_casing_radial_heat_conductivity()`), а не `Casing<Ring_t>`. Поскольку `Casing::integral_casing_radial_heat_conductivity()` напрямую не вызывается и в `Injector/Model/Collector/` (там работает `ExtrudedCasing`), дефект остался незамеченным.

### 1.6. Краевые условия / режимы
- **Слой нулевой толщины (`thickness == 0.0` у `Tube`):** `Ring::radial_heat_conductivity_calc` возвращает `+inf`. В текущей реализации `L` становится `+inf`, и метод возвращает `0.0` (полный теплоизолятор вместо прозрачного слоя). После фикса `1.0 / +inf == 0.0`, и вклад слоя корректно обнуляется.
- **Все три слоя нулевой толщины:** `L == 0.0`, сработает `assert(is_positive(L))` в `Debug` и деление `1.0 / 0.0 = +inf` в `Release` (сверить с поведением `ExtrudedCasing`).
- **Одинаковые теплопроводности и плотно примыкающие слои ($\lambda_1 = \lambda_2 = \lambda_3 = \lambda$):** последовательная сумма должна точно сводиться к $\lambda / \ln(r_{o,\mathrm{col}}/r_{i,\mathrm{tube}})$ (аналитический предел телескопического суммирования логарифмов).
- **`Casing<Ring>` (скаляр) vs `Casing<VarRing>` (массив `Eigen::ArrayX<RealType>`):** проверить оба инстанцирования при планировании и в тестах.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Локальный фикс строки 1279 + Catch2-тест** | Заменить инициализацию `L` на `1.0 / sandwich.at(start).radial_heat_conductivity` и покрыть `Casing<Ring>` / `Casing<VarRing>` тестами | Минимальное изменение без риска регрессий, прямо устраняет дефект | Предварительный |
| **2. Вынести общую функцию суммирования для `Casing` и `ExtrudedCasing`** | Объединить дублирующиеся реализации в общий шаблонный помощник | Убирает дублирование, но расширяет объём задачи (относится к `DEBT-006`) | Не обсуждалось в сессии |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
Поручение автора в сессии: завести черновик задачи (`/draft`) для попутной находки в `Completion.hpp`. Дополнительные ограничения (включая объём правки Doxygen и выбор тестов) уточняются на этапе `/plan-task`.

## 3. Архитектура выбранного решения
1. `Injector/Model/Completion.hpp:1279` – заменить инициализацию аккумулятора `L` на `1.0 / sandwich.at(start).radial_heat_conductivity`.
2. `tests/` – добавить Catch2-тест (в `tests/apply_well_test.cpp` или профильный тест `Completion`) на `Casing<Ring>` и `Casing<VarRing>`:
   - сверка с аналитической суммой сопротивлений трёх разнородных слоёв;
   - телескопический предел $\lambda_1 = \lambda_2 = \lambda_3 = \lambda \Rightarrow \Lambda_{\mathrm{cas}} = \lambda / \ln(r_{o,\mathrm{col}}/r_{i,\mathrm{tube}})$;
   - предел `Tube.thickness == 0.0` (вклад нулевой, результат определяется `Annulus` и `Column`).
3. При необходимости в `/plan-task` – проверить `is_positive(L)` / `is_nan(L)` для `Casing<VarRing>` и уточнить поведение при `L == 0.0`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- Проверить все места в репозитории (включая `InjectorUser/` и глубже в `tests/`), где инстанцируется `Casing<Ring>` или `Casing<VarRing>`.
- Убедиться, что `1.0 / sandwich.at(start).radial_heat_conductivity` компилируется с типом `value_type` и для `Ring` (`RealType`), и для `VarRing` (`Eigen::ArrayX<RealType>`).
- Проверить, не дублирует ли новый тест существующие хелперы в `tests/apply_well_test.cpp`.
- После реализации прогнать сборку и последовательный `ctest` (без `-j`):
  ```powershell
  cmake --build build_tests --config Release
  ctest --test-dir build_tests -C Release --output-on-failure
  ```
- Помнить про `DEBT-016`: после фикса `BUG-005` при переносе формул в Приложение A `BeggsBrill_statement.tex` расхождения между `Casing` и `ExtrudedCasing` не останется.
