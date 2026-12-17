---
name: cpp-style
description: >-
  Полный стандарт написания, рефакторинга и рецензирования кода на C++20 и CMake
  в проекте InjectorGPN (Injector/, LowCompressible/, GasProducer/, tests/).
  Обязателен при правке или создании любых .hpp/.h/.cpp и CMakeLists.txt,
  а также на этапе реализации задач (/implement).
---

# Навык cpp-style: стандарт C++20 для InjectorGPN

Навык регламентирует архитектуру, шаблоны C++20, работу с Eigen, обработку ошибок, границы модулей и тестирование в `InjectorGPN`. Механическая типографика кода (скобки `Allman`, отступ 4 пробела, `NamespaceIndentation: All`, `ColumnLimit: 120`, выравнивание указателей/ссылок `Left` – `const T& x`) вынесена в [.clang-format](../../../.clang-format).

Автоматическая проверка нового кода и diff:
```powershell
python .agents/scripts/check_cpp_style.py --diff
python .agents/scripts/check_cpp_style.py <путь/к/файлу.hpp>
```

---

## 1. Маршрутизация: какие справочники читать

Перед правкой или созданием C++/CMake-файлов **обязательно прочитай** профильные справочники под свою задачу:

| Тип задачи / затрагиваемые файлы | Обязательные файлы для чтения |
|---|---|
| Новый файл, структура `struct`/`class`, `#include`, именование, Doxygen | [references/layout-and-naming.md](./references/layout-and-naming.md) |
| Шаблоны C++20, концепты, `Empty*`-заглушки, владение, `cptr`, `const_cast` | [references/templates-and-ownership.md](./references/templates-and-ownership.md) |
| Сетки (`Z`/`R`), Eigen-массивы, `SparseLU`, регуляризация, решатели | [references/eigen-and-numerics.md](./references/eigen-and-numerics.md) |
| `assert` vs `throw`, `Release`-безопасность, изоляция `tests/includes/`, DLL, CMake | [references/errors-and-boundaries.md](./references/errors-and-boundaries.md) |
| Тесты Catch2 (`tests/*_test.cpp`, `tests/includes/`), предельные кейсы | [references/testing-cpp.md](./references/testing-cpp.md) |
| Правка legacy-модуля, ревью или фиксация техдолга | [references/anti-patterns.md](./references/anti-patterns.md) |

---

## 2. Оглавление именных правил по справочным файлам

### 2.1. Структура, заголовки и именование ([layout-and-naming.md](./references/layout-and-naming.md))
1. **Декомпозиция 300–400 строк** – новый заголовок не раздувается; расширение монолита выносится в отдельный `.hpp`.
2. **Порядок блоков в `.hpp`** – `@file`-шапка $\to$ `#pragma once` $\to$ STL $\to$ внешние библиотеки $\to$ `<Injector/...>` $\to$ `namespace GPN`, без дублирующихся `#include`.
3. **Запрет `using namespace` в заголовках** – полная квалификация `std::`, `Eigen::`, `Eigen::last`, `GPN::`; ноль глобальных `using` в `.h` обёрток.
4. **Анатомия `struct` и порядок инициализации** – алиасы и `using Base::...;` $\to$ `static_assert`/`requires` $\to$ конструкторы/copy-move $\to$ публичный интерфейс $\to$ `protected:`/`private:` снизу; порядок в списке инициализации строго совпадает с порядком полей.
5. **Именование и единицы** – `PascalCase`, `snake_case`, `PascalCase_t`, `is_...`, единицы и физические типы (`PointTD::T`, `PointTD::P`) в Doxygen по глоссарию `vault/knowledge/glossary.md`.
6. **Мёртвый код** – не оставлять закомментированных конструкторов и отладочных простыней.

### 2.2. Шаблоны C++20, владение и типобезопасность ([templates-and-ownership.md](./references/templates-and-ownership.md))
1. **Статический полиморфизм** – ноль `dynamic_cast`; выбор политик через `concept`, `std::conditional_t` и исчерпывающий `if constexpr ... else static_assert`.
2. **Two-phase lookup в шаблонных наследниках** – явные `using Base = ...; using Base::...;` или `this->`.
3. **Контракт `Empty*`-заглушек** – compile-time заглушки (`EmptyJT`, `EmptyConvectionField`) согласуются с боевым типом через общий концепт.
4. **Концепты вместо голого `auto` и длинных списков** – публичные конструкторы и решатели ограничиваются `concept`; вместо 6–8 шаблонных параметров передаётся политика свойств.
5. **Запрет затенения шаблонного параметра** – конструктор шаблонного класса не объявляет одноимённый `template <typename T>`.
6. **Матрица владения и копирования** – value-поля (`Field`, `State2D`) копируются/перемещаются; тяжёлые операторы/решатели (`Capacity`, `Solver`) запрещают копирование (`= delete`); невладеющие `const T&`/`Eigen::Map` допустимы только при гарантированном времени жизни владельца.
7. **Типобезопасность и запрет `const_cast`** – `cptr<const T>` (до закрытия `DEBT-002`), возврат по значению без `const`, запрет неявных `operator T()` и C-style кастов, абсолютный запрет `const_cast` для записи в `const`-поля.

### 2.3. Eigen и численный код ([eigen-and-numerics.md](./references/eigen-and-numerics.md))
1. **Ориентация сетки** – `GridNodeValues2D` (`nz x nr`), ось `Z` = столбец `.colwise()`, ось `R` = строка `.rowwise()`, отступ коллектора `l_margin == 3ll`, грани `dual_size() - 2`.
2. **Знаковые индексы** – только `Eigen::Index` / `std::ptrdiff_t` (`0ll`, `1ll`), без смешения с `1ull` и `size_t`.
3. **Ленивые выражения Eigen** – не возвращать и не переиспользовать `auto` expression templates при алиасинге; выносить буферы из циклов и резервировать триплеты.
4. **Кэширование `SparseLU` и регуляризация** – переиспользовать поле `lu` при постоянном паттерне матрицы; обнуляемые непроницаемые слои стабилизировать диагональной единицей `(1.0 - is_permeable())`.
5. **Композиция решателей** – выносить общую сборку СЛАУ и `applyBC` вместо копипаста файлов решателей.

### 2.4. Ошибки, границы модулей и DLL/CMake ([errors-and-boundaries.md](./references/errors-and-boundaries.md))
1. **`assert` vs `throw`** – `assert` только для внутренних инвариантов программиста; внешний ввод (JSON/CSV/DLL), `tau <= 0`, сбой `SparseLU` и `allFinite()` (`NaN`/`Inf`) – через исключения, активные в `Release`.
2. **Изоляция слоёв** – запрет `#include <tests/...>` в `Injector/`, `LowCompressible/` и `GasProducer/`.
3. **Границы DLL и предупреждения** – без экспорта STL/`nlohmann::json` (использовать PIMPL для новых DLL-API), ноль `#pragma warning(disable)` и 0 новых warning MSVC.

### 2.5. Тесты Catch2 ([testing-cpp.md](./references/testing-cpp.md))
1. **Структура и допуски** – `BaseTestContext`, `#pragma region`/`SECTION`, `exact_tol{1e-12}` / `tol{1e-8}`, матчеры `WithinRel`/`WithinAbs`.
2. **Научная верификация** – предельные переходы, баланс/инварианты, `.allFinite()`, негативные тесты `REQUIRE_THROWS_AS` (работающие в `Release`), строго последовательный `ctest` в `Release` и `Debug`.

---

## 3. Протокол нулевого раздувания diff и чеклист перед коммитом

- В `/implement` применять `.clang-format` **только к изменённым строкам** (или новым файлам); не переформатировать старый код.
- Любой обнаруженный в legacy-коде антипаттерн из [anti-patterns.md](./references/anti-patterns.md) **не чинить вслепую в чужом diff**, а оформлять через `/draft` (если ещё не заведён в `vault/roadmap/`).
- Перед коммитом:
  1. Запустить `python .agents/scripts/check_cpp_style.py --diff` (0 `[ERROR]`, разобраны все `[WARN]`).
  2. Прогнать `.clang-format` строго по диапазонам изменённых строк (в `<W>` через `python "C:\Program Files\LLVM\bin\git-clang-format" --diff` либо `clang-format --lines=<start>:<end> -i <файл>`; не вызывать `git clang-format` напрямую в PowerShell на Windows из-за ошибки `.bat`/MS Store alias).
  3. Собрать и выполнить целевые тесты последовательно в `Release` (и перед завершением задачи – полный `ctest` в `Release` и `Debug`).
