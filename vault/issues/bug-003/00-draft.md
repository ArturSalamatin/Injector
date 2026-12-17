---
tags: [черновик, план, BUG, geotherma, logs]
date: 2026-12-17
status: черновик
source: сессия 2026-12-16..2026-12-17
branch: bug/bug-003/geotherma-z-top-bounds
base: project-setup
priority: P1
labels: [bug, code, tests]
related: [FEAT-001]
---

# Черновик BUG-003: Ошибка проверки границ геотермы при ненулевой кровле `z_top` в `GeothermaFactory::interpolate`

## Метаданные задачи
- **Канонический заголовок:** `BUG-003: Некорректная проверка границ и риск выхода за массив при z_top != 0 в GeothermaFactory::interpolate`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `bug/bug-003/geotherma-z-top-bounds`
- **Метки GitHub:** `[bug, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при аудите зависимости расчёта геотермы от вертикальной координаты для расширения модели на наклонные скважины (`FEAT-001`) в `Injector/Properties/LogsFactory.hpp:441-458` обнаружено расхождение между проверкой допустимого диапазона узлов и точкой вычисления интерполяции.
- **Входит в задачу (In-scope):**
  - исправление проверки границ диапазона интерполяции в `GeothermaFactory::interpolate` с учётом смещения `z_top` (и замена/дополнение отладочного `assert` на явное исключение или проверяемую валидацию входа в `Release`, согласовано с `DEBT-007`);
  - добавление модульного Catch2-теста с ненулевым `z_top != 0` в `tests/geotherma_test.cpp` и проверка граничных случаев (выход за нижнюю/верхнюю границу).
- **Не входит (Out-of-scope):**
  - перевод геотермы на профиль $\mathrm{TVD}(\mathrm{MD})$ для наклонных скважин (вынесено в `FEAT-001` и `FEAT-002`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-001` (перевод `GeothermaFactory` на абсолютную отметку кровли / $\mathrm{TVD}$ при ненулевой кровле).
  - `Зависит от:` `–`
  - `Заметки Vault:` [[GeothermaFactory – проверка границ без учёта z_top]], [[2026-12-17 – проектирование наклонных скважин (MD и z)]]

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
1. В `Injector/Properties/LogsFactory.hpp:441-458` метод `GeothermaFactory::interpolate` принимает `nodes`, `vals`, `z_top`, `q_nodes`:
   - строки `446-447`:
     ```cpp
     assert(nodes.front() <= q_nodes.minCoeff());
     assert(nodes.back() >= q_nodes.maxCoeff());
     ```
   - строки `454-455`:
     ```cpp
     out(i) = interpolate_node(
         nodes, vals, z_top + q_nodes[i], left);
     ```
2. Логика `GeothermaFactory::interpolate_node` (`Injector/Properties/LogsFactory.hpp:421-432`) ищет `std::upper_bound(nodes.cbegin() + left, nodes.cend(), q_node)` для `q_node = z_top + q_nodes[i]`, затем берёт `left = dist - 1` и `right = dist` и обращается к `nodes[right]`, `vals[right]`, `nodes[left]`, `vals[left]`.
   - Если `z_top = 1000.0`, `q_nodes \in [0, 500]`, а таблица геотермы задана в абсолютных глубинах `nodes = [1000.0, 1500.0]`, то корректный вызов падает на `assert(nodes.front() <= q_nodes.minCoeff())` (`1000.0 <= 0.0` ложно).
   - Наоборот, если `nodes = [0.0, 500.0]`, `q_nodes \in [0, 500]` и `z_top = 1000.0`, то `assert` на строках `446-447` **проходит**, а в `interpolate_node` `std::upper_bound` возвращает `nodes.cend()`, `right = nodes.size()`, что даёт чтение за пределами массива `nodes[right]` и `vals[right]` (неопределённое поведение / UB) при каждом `z_top + q_nodes[i] >= nodes.back()`.
   - Даже при `z_top = 0.0` при точном совпадении `q_node == nodes.back()` `std::upper_bound` возвращает `nodes.cend()`, что тоже приводит к `right == nodes.size()` и выходу за границы массива (если `q_nodes` – центры ячеек строго внутри интервала, проблема маскируется).
3. Во всех текущих тестах и JSON-примерах ошибка была замаскирована значением `z_top = 0`:
   - `tests/geotherma_test.cpp:34`: `const RealType z_top{0.0};`
   - `tests/test_data/apply_well_test_data.json:37`: `"z_top": 0.0`
   - `tests/test_data/gas_launch.json:218`, `tests/test_data/gasflow_test_data.json:230`, `tests/test_data/heatflow_test_data.json:121`, `tests/test_data/injector_launch.json:225`: `"z_top": 0`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Проверить в `tests/geotherma_test.cpp`, проверяется ли сейчас точное попадание `q_node` на правую границу `nodes.back()` (и как `interpolate_node` должен обрабатывать `q_node == nodes.back()`, например, клампингом индекса `right` или `left = nodes.size() - 2`).
- Уточнить, должен ли выход `z_top + q_nodes` за пределы `[nodes.front(), nodes.back()]` бросать исключение `std::out_of_range` / `std::invalid_argument` в `Release` (по аналогии с `DEBT-007`), а не полагаться только на `assert`.
- Проверить также `nodes.size() == vals.size()` (сейчас проверяется только `nodes.size() >= 2ull`).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Исправление сдвига на `z_top` и защита правой границы в `interpolate_node`** | Проверять `nodes.front() <= z_top + q_nodes.minCoeff()` и `nodes.back() >= z_top + q_nodes.maxCoeff()`, плюс обработка `q_node == nodes.back()` без выхода за границу | Минимальная локальная правка, сохраняет API `GeothermaFactory::create` и обратную совместимость | **Предварительный** |
| **2. Игнорировать и переписывать сразу в `FEAT-001`** | Оставить баг до переделки геотермы на `TVD` | Риск маскирования ошибки в `Release` и невозможность изолированной регрессионной проверки | Отклонён |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Сохранить полную совместимость существующего API `GeothermaFactory::create` и текущих тестов с `z_top == 0`.
- Все существующие тесты `ctest` + новые тесты на `z_top != 0` должны проходить в `Release`.

## 3. Архитектура выбранного решения
1. В `Injector/Properties/LogsFactory.hpp`:
   - в `GeothermaFactory::interpolate`: проверять диапазон именно для сдвинутых координат `z_top + q_nodes.minCoeff()` и `z_top + q_nodes.maxCoeff()`, а также равенство размеров `nodes.size() == vals.size()` и строгую монотонность `nodes`;
   - в `GeothermaFactory::interpolate_node`: корректно обрабатывать границу `dist == nodes.size()` (когда `q_node == nodes.back()`), не допуская обращения к `nodes[nodes.size()]`.
2. В `tests/geotherma_test.cpp`: добавить тесты на `z_top > 0` (таблица `nodes` с ненулевой кровлей), на совпадение точки интерполяции с `nodes.back()` и на выброс исключения при выходе за границы таблицы (если вводится исключение).

## 4. Подводные камни, пограничные случаи и проверки для плана
- При `q_nodes` из `AxesGrid` центры ячеек лежат строго внутри `[0, L]`, но если передать узлы с точкой, совпадающей с `nodes.back() - z_top`, `std::upper_bound` вернёт `cend()`.
- В `tests/includes/make_geotherma.hpp:43-54` ключ `z_top` читается напрямую из `data["collector"]["geotherma"]["interpolate"]["z_top"]`; убедиться, что ненулевой `z_top` работает через JSON-обвязку без падения.
- Проверка сборки и прогона: `cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure` (строго последовательно, без `-j`).
