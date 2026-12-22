---
tags: [черновик, план, DEBT, FieldGas, теплопроводность, свойства-флюида]
date: 2026-12-22
status: черновик
source: сессия 2026-12-21..2026-12-22
branch: debt/debt-013/field-gas-constant-heat-conductivity
base: project-setup
priority: P2
labels: [debt, code, tests]
related: [FEAT-016, FEAT-017, DEBT-001]
---

# Черновик DEBT-013: Использование постоянной `PhasePointProperties::HeatConductivity` вместо табличной в `PhaseFieldProperties::FieldGas`

## Метаданные задачи
- **Канонический заголовок:** `DEBT-013: Использование постоянной PhasePointProperties::HeatConductivity вместо табличной в PhaseFieldProperties::FieldGas`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-013/field-gas-constant-heat-conductivity`
- **Метки GitHub:** `[debt, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** При аудите `Injector/Model/Phases/GasPhaseProperties.hpp` в рамках планирования тепловой модели двухфазной скважины обнаружено, что в пространстве имён `PhaseFieldProperties` объявлена табличная структура `HeatConductivity : public SomePhaseTableProperty` (строки `832–844`), однако псевдоним `FieldGas` (строки `888–894`) использует **постоянную** `PhasePointProperties::HeatConductivity`. То же самое закреплено в сигнатурах `GasFactory.hpp:44, 80, 107` и тестах `tests/thermodynamic_parameters_test.cpp`.
- **Связанное ограничение (критично для реализации!):** даже после замены типа в `FieldGas` теплопроводность в `GasProducer` останется замороженной на инициализации, пока `SomeLaplace::operator()(T)` (`Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp:138-141`) не начнёт передавать `(T, P)` в `directed_laplace_factor(...)`, а `CollectorHeatDataFactory<FieldGas, Grid2D_t>` не перейдёт от предвычисленного `heat_conductivity_area_face` к пересчёту по $(T, P)$.
- **Входит в задачу (In-scope):**
  - Проверить все места создания `FieldGas` (`GasFactory.hpp`, `GasProducer/GasWrapper.cpp`, `tests/`) и формат входных JSON/CSV (`heat_conductivity.csv` vs скалярное поле).
  - Привести `FieldGas` (или ввести обратную совместимость со скалярным входом JSON) к поддержке табличной `PhaseFieldProperties::HeatConductivity(T, P)` и связанному обновлению `CollectorHeatDataFactory` / `SomeLaplace`.
  - Покрыть Catch2-тестом расчёт теплопроводности `FieldGas` по таблице $(T, P)$ и регрессию `GasProducer`.
- **Не входит (Out-of-scope):**
  - Реализация двухфазного симулятора скважины (`FEAT-016`, `FEAT-017`).
  - Исправление `CollectorHeatDataFactory<PhasePropertiesJT>` (`BUG-004`).
  - Полное документирование всех входных CSV-таблиц (`DEBT-001`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `–`
  - `Зависит от:` `–`

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- `Injector/Model/Phases/GasPhaseProperties.hpp:832-844`: объявлен `PhaseFieldProperties::HeatConductivity : public SomePhaseTableProperty` (табличная функция $(T, P)$).
- `Injector/Model/Phases/GasPhaseProperties.hpp:888-894`: `using FieldGas = Phases::Gas<Viscosity, Density, K, VolumetricHeatcapacity, SpecificHeatCapacity, JouleThomson, AdiabaticFactor, PhasePointProperties::HeatConductivity>;` – подставлена **постоянная** `PhasePointProperties::HeatConductivity`.
- `Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp:138-141`: `SomeLaplace::operator()([[maybe_unused]] const auto &T)` игнорирует `(T, P)` и вызывает `directed_laplace_factor<Base>()`.
- **Все проверенные места использования `PhasePointProperties::HeatConductivity` (`Select-String`):**
  - `Injector/Model/Phases/GasFactory.hpp:44, 80, 107` (3 перегрузки фабрики);
  - `tests/thermodynamic_parameters_test.cpp:88, 124, 232, 254, 339, 411`;
  - `tests/hydrostatic_pressure_test.cpp:107`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Имеются ли в `tests/test_data/` и производственных конфигурациях `GasProducer` CSV-таблицы теплопроводности газа (`heat_conductivity.csv`), либо везде задаётся скалярное значение.
- Нужно ли заменять тип в `FieldGas` напрямую или сохранить обратную совместимость для JSON со скаляром через отдельный псевдоним / фабрику.
- Объединять ли обновление `SomeLaplace` в `GasProducer` в этой задаче или ограничиться только переходом `FieldGas` на таблицу с проверкой на $t = 0$.

### 1.3. Точные фрагменты кода
```cpp
// Injector/Model/Phases/GasPhaseProperties.hpp:888-894
        using FieldGas = Phases::Gas<
            Viscosity, Density, K,
            VolumetricHeatcapacity,
            SpecificHeatCapacity,
            JouleThomson,
            AdiabaticFactor,
            PhasePointProperties::HeatConductivity>;
```
```cpp
// Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp:138-141
const FaceValuesContainer operator()([[maybe_unused]] const auto &T) const
{
    return collector_heat_data_factory.directed_laplace_factor<Base>();
}
```

### 1.4. Минимальная команда воспроизведения
Не применимо (архитектурный/функциональный техдолг; подтверждено чтением `GasPhaseProperties.hpp:832-894`).

### 1.5. Почему не поймали существующие проверки
Текущие тесты и JSON-конфиги `GasProducer` задают скалярную теплопроводность газа через `PhasePointProperties::HeatConductivity`.

### 1.6. Краевые условия / режимы
- Постоянная таблица `heat_conductivity(T, P) = const` должна точно воспроизводить текущие результаты `GasProducer`.
- **Важно для `FEAT-016` и `FEAT-017` (решение автора 2026-12-22):** для нового симулятора двухфазной скважины **теплопроводность газа остаётся постоянным скаляром на всю расчётную область**, поэтому `DEBT-013` не влияет на `FEAT-016`/`FEAT-017` и относится исключительно к потенциальному будущему расширению `GasProducer`.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Отдельная задача `DEBT-013` вне ветки нового симулятора** | Выделить аудит и переход `FieldGas` на табличную теплопроводность в отдельную задачу | Не блокирует `FEAT-016`/`FEAT-017` и не смешивает изменения с `GasProducer` | **Выбран** (решение автора 2026-12-22, Вопрос 4 Вариант А) |
| **2. Поменять `FieldGas` прямо в задаче нового симулятора** | Меняет все вызовы `GasFactory` и `thermodynamic_parameters_test.cpp` без необходимости | Лишний риск регрессии | Отклонён |
| **3. Способы миграции внутри `DEBT-013` (для `/plan-task`)** | (а) прямая замена типа в `FieldGas` + обновление всех JSON/тестов; (б) обёртка/псевдоним с обратной совместимостью под скаляр и таблицу | (б) безопаснее для старых конфигов; окончательный выбор на `/plan-task` | Открыто для `/plan-task` |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Сохранить воспроизводимость `GasProducer` при постоянной теплопроводности.

## 3. Архитектура выбранного решения
Уточнить формат входа на `/plan-task`, обновить `FieldGas` (или ввести табличную специализацию), перевести `CollectorHeatDataFactory<FieldGas, Grid2D_t>` и `SomeLaplace` на расчёт `heat_conductivity(T, P)` (если выбрано динамическое обновление в `GasProducer`) и добавить Catch2-тест в `tests/thermodynamic_parameters_test.cpp`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- Проверить все 3 перегрузки в `GasFactory.hpp:44, 80, 107`, все 6 мест в `tests/thermodynamic_parameters_test.cpp` и `tests/hydrostatic_pressure_test.cpp:107`.
- Согласовать с `DEBT-001` (описать единицы `Вт/(м·К)` и формат таблицы теплопроводности, если она добавляется).
- Не забыть, что без обновления `SomeLaplace::operator()(T)` (`CompressibleGasTempSolverFactory.hpp:138-141`) табличная теплопроводность не будет динамически реагировать на эволюцию поля $(T, P)$ в `GasProducer`.
