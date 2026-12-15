---
name: cpp-style
description: >-
  Правила написания, рефакторинга и рецензирования кода на C++20 и CMake
  в проекте InjectorGPN (Injector/, LowCompressible/, GasProducer/, tests/).
  Обязателен при правке или создании любых .hpp/.h/.cpp и CMakeLists.txt,
  а также на этапе реализации задач (/implement).
---

# Навык cpp-style: стандарт C++20 для InjectorGPN

Навык регламентирует архитектуру, семантику C++20, работу с Eigen, обработку ошибок и границы модулей проекта. Механическая типографика кода (скобки `Allman`, отступ 4 пробела, `NamespaceIndentation: All`, `ColumnLimit: 120`, выравнивание ссылок/указателей `Left` – `const T& x`) вынесена в [.clang-format](../../../.clang-format).

## 1. Главные императивы (всегда в силе)

1. **Правило нулевого раздувания diff:** в рамках `/implement` стандарт и `.clang-format` применяются **строго к новым и изменённым строкам/функциям**. Старый код в затрагиваемом файле не переформатируется целиком.
2. **Попутные находки – через `/draft`, не в текущий diff:** при обнаружении антипаттернов, дублирования или переусложнения в старом коде не исправлять их вслепую внутри посторонней задачи; оформить предложение по рефакторингу через навык `draft` (реестры `BUG`/`DEBT`).
3. **Header-only ядро и статический полиморфизм:** весь код `Injector/` остаётся в `.hpp` внутри `namespace GPN`. `dynamic_cast` запрещён – полиморфизм строится на шаблонах, `concept`, `std::conditional_t` и `if constexpr`.
4. **Неприкосновенные границы слоёв:** ядро `Injector/` и продакшн-обёртки (`LowCompressible/`, `GasProducer/`) не имеют права зависеть от `tests/includes/`.
5. **Чистые сборки без костылей:** ноль новых предупреждений MSVC в `Release` и `Debug`; запрещены новые `#pragma warning(disable: ...)`.

---

## 2. Маршрутизация: какие справочники читать

Не загружай все файлы сразу – открывай только профильные справочники под задачу:

| Тип задачи / затрагиваемые файлы | Обязательные файлы для чтения |
|---|---|
| Новый `.hpp`/`.cpp`, изменение публичных API, классов, заголовков | [references/layout-and-naming.md](./references/layout-and-naming.md) + [references/templates-and-ownership.md](./references/templates-and-ownership.md) |
| Сетки, поля Eigen, решатели, СЛАУ, `SparseLU`, численные схемы | [references/eigen-and-numerics.md](./references/eigen-and-numerics.md) |
| Проверки входов, `assert` vs `throw`, DLL-обёртки (`Wrapper`), `CMakeLists.txt` | [references/errors-and-boundaries.md](./references/errors-and-boundaries.md) |
| Тесты Catch2 (`tests/*_test.cpp`, `tests/includes/`) | [references/testing-cpp.md](./references/testing-cpp.md) |
| Правка legacy-модуля или ревью C++-кода | [references/anti-patterns.md](./references/anti-patterns.md) |

---

## 3. Чеклист самопроверки перед коммитом

1. **Форматирование только по diff:** применён ли `clang-format` к изменённым строкам без захвата нетронутых участков legacy-файла?
2. **Чистота заголовков:** нет ли `using namespace` в `.hpp`, глобальных `using` вне `GPN`, зависимостей ядра/обёрток от `tests/includes/`?
3. **Типобезопасность и память:** нет ли `const_cast` для снятия константности с полей, C-style кастов `(RealType)x`, неявных операторов приведения, `dynamic_cast`, затенения шаблонных параметров конструктора или смешения `Eigen::Index` (`ptrdiff_t`) с `1ull` (`size_t`)?
4. **Ошибки в Release:** не спрятаны ли проверки внешнего ввода, `tau > 0`, отказа `SparseLU` и `NaN`/`Inf` под одним лишь `assert` (вырезаемым в `Release`)?
5. **Размер и декомпозиция:** не вырос ли новый заголовок за ~300–400 строк и не дублирует ли новый решатель существующую сборку СЛАУ/`applyBC`?
6. **Тесты и предупреждения:** собраны и пройдены ли целевые тесты в `Release` (и перед финализацией – полный `ctest` последовательно без `-j` в `Release` и `Debug`) с нулём новых предупреждений MSVC?
7. **Регистрация долга:** если при правке замечен старый антипаттерн, зафиксирован ли он через `/draft` вместо раздувания diff?
