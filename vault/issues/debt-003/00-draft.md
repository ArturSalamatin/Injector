---
tags: [черновик, DEBT, architecture, tests, dll]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: debt/debt-003/decouple-from-tests-includes
labels: [debt]
---

# Черновик DEBT-003: Разрыв зависимости ядра Injector и DLL от tests/includes/

## Имя ветки Git
`debt/debt-003/decouple-from-tests-includes`

## Метки GitHub (Labels)
`[debt]`

## Канонический заголовок задачи
`DEBT-003: Удаление зависимостей ядра Injector/ и DLL-обёрток от tests/includes/`

## 1. Проверенные факты и числа из сессии
- `Injector/Model/Completion.hpp#L23-L24` включает `<tests/includes/print_vector.hpp>` и `<tests/includes/accumulate_steps.hpp>`.
- `LowCompressible/Wrapper.cpp#L43-L59` включает 16 заголовков из `<tests/includes/...>`.
- `GasProducer/GasWrapper.cpp#L48-L66` включает 18 строк из `<tests/includes/...>` (включая дубли: `set_is_permeable_stencils.hpp` на `L52` и `L56`, `get_completion.hpp` на `L48` и `L63`).

## 2. Суть задачи
- Перенести общие алгоритмические утилиты (вроде `accumulate_steps`) из `tests/includes/` в `Injector/`, а диагностические/тестовые (`print_vector`) исключить из `Injector/Model/Completion.hpp`.
- Перенести боевые JSON-фабрики инициализации моделей (`make_gas_test_context`, `make_water`, `make_history`, `make_grid2D` и др.) из `tests/includes/` в библиотечный слой (`Injector/` или `InjectorUser/`), чтобы тесты и DLL переиспользовали единый продакшн-код.

## 3. Подводные камни и критерии готовности (DoD)
- Не сломать пути заголовков для существующих Catch2-тестов (можно временно оставить редирект-инклуды в `tests/includes/` на переходный период или обновить тесты).
- [ ] Ноль `#include <tests/...>` в `Injector/`, `LowCompressible/` и `GasProducer/`.
- [ ] Сборка и полный `ctest` в `Release` и `Debug` проходят.
- [ ] Обновлён `CHANGELOG.md`.
