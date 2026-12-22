---
tags: [черновик, план, BUG, коллектор, теплопроводность, zeta, PhasePropertiesJT]
date: 2026-12-22
status: черновик
source: сессия 2026-12-21..2026-12-22
branch: bug/bug-004/phase-properties-jt-missing-zeta
base: project-setup
priority: P2
labels: [bug, code, tests]
related: [FEAT-017, DEBT-006]
---

# Черновик BUG-004: Отсутствие учёта `zeta_0` и `zeta_02` на гранях скважины в `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>`

## Метаданные задачи
- **Канонический заголовок:** `BUG-004: Отсутствие учёта zeta_0 и zeta_02 на гранях скважины в CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `bug/bug-004/phase-properties-jt-missing-zeta`
- **Метки GitHub:** `[bug, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** При аудите `Injector/Model/Collector/SomeCollector.hpp` в рамках планирования тепловой модели двухфазной скважины обнаружено, что специализация `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` имеет пустое тело конструктора и не перезаписывает радиальные проводимости на гранях скважины `face_vals_axes2.col(0ll)` и `face_vals_axes2.col(1ll)` через тепловые сопротивления `completion.zeta_0(...)` и `completion.zeta_02(...) - zeta_0` – в отличие от общего шаблона `CollectorHeatDataFactory<Gas_t, Grid2D_t>` и специализации `CollectorHeatDataFactory<PhasePointProperties::PointGas, Grid2D_t>`. Кроме того, поле `heat_conductivity_area_face` в этой специализации объявлено `const`.
- **Входит в задачу (In-scope):**
  - Исправить конструктор `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` в `Injector/Model/Collector/SomeCollector.hpp:1800-1828` и квалификатор `const` на стр. 1895 (по возможности вынести общий хелпер, переиспользуемый всеми тремя специализациями `CollectorHeatDataFactory`).
  - Добавить/проверить Catch2-тест на корректность `face_vals_axes2.col(0ll)` и `.col(1ll)` для `PhasePropertiesJT` и совпадение с `PointGas` при одинаковых параметрах жидкости.
  - Прогнать регрессию `ctest` (включая все тесты, подключающие `tests/includes/make_heat_test_context.hpp`).
- **Не входит (Out-of-scope):**
  - Реализация нового симулятора двухфазной скважины (`FEAT-016`, `FEAT-017`).
  - Исправление постоянной `HeatConductivity` в `FieldGas` (`DEBT-013`).
  - Полная декомпозиция `SomeCollector.hpp` (`DEBT-006`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `–`
  - `Зависит от:` `–`

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Сравнение всех трёх специализаций `CollectorHeatDataFactory` в `Injector/Model/Collector/SomeCollector.hpp`:**

| Специализация | Строки конструктора | Перезаписывает `col(0ll)` и `col(1ll)` через `zeta_0`/`zeta_02`? | Поле `heat_conductivity_area_face` |
|---|---|---|---|
| Общий шаблон `<Gas_t, Grid2D_t>` | `1387–1421` | **Да** (стр. `1415–1420`) | не-`const` |
| `<PhasePointProperties::PointGas, Grid2D_t>` | `1577–1619` | **Да** (стр. `1613–1618`) | не-`const` |
| `<PhasePropertiesJT, Grid2D_t>` | `1793–1828` | **Нет** (пустое тело `{}` на стр. `1827–1828`) | **`const`** (стр. `1895`) |

- **Физический смысл дефекта:** из-за отсутствия перезаписи через `zeta_0` и `zeta_02` на гранях `col(0)|col(1)` и `col(1)|col(2)` остаются значения из `FaceInterpolatedFieldFactory::create(...)`, полученные интерполяцией с `∞` в `col(0)` и без составного термического сопротивления многослойной конструкции скважины (`Tube` + `Annulus` + `Column` + `Cement`).
- **Полный перечень мест использования `PhasePropertiesJT` (проверено `Select-String`):**
  - `LowCompressible/Wrapper.cpp:114, 126` (использует legacy-путь `HeatProps` / `HeatFaceProps` + `apply_well(extr_completion)`, **НЕ** `CollectorHeatDataFactory<PhasePropertiesJT>`);
  - `tests/includes/make_heat_test_context.hpp:67, 79, 81` (инстанцирует `CollectorHeatDataFactory<PhasePropertiesJT, ...>` для тестов!);
  - `tests/heat_compressible_fluid_field_RFP_control_test.cpp:95, 156`;
  - `tests/hydrodynamicsolver_test.cpp:61`;
  - `tests/incompressible_fluid_field_test.cpp:98, 208`;
  - `tests/includes/make_water.hpp:23, 37`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Не проверено запуском `ctest`, ожидают ли какие-либо существующие тесты, подключающие `make_heat_test_context.hpp`, именно старые ошибочные значения `face_vals_axes2.col(0..1)` без `zeta_0`/`zeta_02`.
- Проверить, какие именно числовые значения получаются сейчас на `face_vals_axes2.col(0ll)` и `.col(1ll)` при `make_heat_test_context.hpp` (записать до/после в план при `/plan-task`).

### 1.3. Точные фрагменты кода
Эталон (`Injector/Model/Collector/SomeCollector.hpp:1414-1421` и `1612-1619`):
```cpp
        {
            const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(completion.radial_node_position())};
            heat_conductivity_area_face.face_vals_axes2.col(0ll) =
                grid2D->face_area_axes2.transpose() / zeta_0;
            const auto zeta_02{completion.zeta_02(grid2D->second_coord().mesh_nodes(2ll))};
            heat_conductivity_area_face.face_vals_axes2.col(1ll) =
                grid2D->face_area_axes2.transpose() / (zeta_02 - zeta_0);
        }
```
Дефект (`Injector/Model/Collector/SomeCollector.hpp:1826-1828`, поле на стр. `1895`):
```cpp
                      grid2D)}
        {
        }
...
        const FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
```

### 1.4. Минимальная команда воспроизведения
*(проверка после реализации фикса; на момент регистрации дефект подтверждён чтением кода)*
```powershell
cmake -B build_tests -S tests -G "Visual Studio 17 2022"
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure -R "heat"
```
Ожидаемый результат после фикса: `face_vals_axes2.col(0ll) == face_area_axes2 / zeta_0` и `face_vals_axes2.col(1ll) == face_area_axes2 / (zeta_02 - zeta_0)`, точное совпадение с `CollectorHeatDataFactory<PointGas, Grid2D_t>` при одинаковых параметрах жидкости и конструкции скважины.

### 1.5. Почему не поймали существующие проверки
`LowCompressible/Wrapper.cpp` использует другой путь сборки (`HeatProps`/`HeatFaceProps` + `apply_well`), а прямого теста, сравнивающего `CollectorHeatDataFactory<PhasePropertiesJT>` с `CollectorHeatDataFactory<PointGas>` или аналитическим `zeta_0`/`zeta_02`, в репозитории не было.

### 1.6. Краевые условия / режимы
- `LowCompressible` (путь `HeatProps`) не должен измениться.
- Проверка на многослойной конструкции скважины (`Flow`, `Tube`, `Annulus`, `Column`, `Cement`) и на однородном по $z$ профиле.
- Отсутствие `inf`/`NaN` на `face_vals_axes2.col(0ll)` и `col(1ll)`.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Отдельная задача `BUG-004` вне ветки нового симулятора** | Исправить `CollectorHeatDataFactory<PhasePropertiesJT>` отдельно с регрессией `ctest` | Чёткие границы задач; не смешивает разработку нового симулятора с правкой старого кода | **Выбран** (решение автора 2026-12-22, Вопрос 4 Вариант А) |
| **2. Починить сразу внутри задачи нового симулятора** | Правка `SomeCollector.hpp` в ветке `FEAT-017` | Может сдвинуть эталоны существующих тестов и размыть ревью | Отклонён |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Не менять поведение `LowCompressible` вне `CollectorHeatDataFactory<PhasePropertiesJT>`.
- По возможности переиспользовать общий хелпер без копирования блока `zeta_0`/`zeta_02` (в духе `DEBT-006`).

## 3. Архитектура выбранного решения
Вынести заполнение `face_vals_axes2.col(0ll)` и `.col(1ll)` через `completion.zeta_0`/`zeta_02` в защищённый/статический хелпер (либо снять `const` со стр. 1895 и добавить блок в конструктор `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>`), затем добавить Catch2-тест эквивалентности `PhasePropertiesJT` vs `PointGas`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- Проверить все тесты, подключающие `tests/includes/make_heat_test_context.hpp`, на изменение эталонных температур в скважине и цементе после добавления `zeta_0`/`zeta_02`.
- Убедиться, что `face_vals_axes2.col(0ll)` и `col(1ll)` не содержат `inf`/`NaN`.
- Попутно проверить порядок операций в `heat_conductivity_area_face`: при выносе хелпера не сломать `zeta_0` для `Gas_t` и `PointGas`.
