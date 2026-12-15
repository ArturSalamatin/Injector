# Структура файлов, заголовки, анатомия типов и именование

## 1. Декомпозиция и размер файлов

**Правило.** Новый заголовочный файл не превышает мягкий порог **300–400 строк** и отвечает за один логический домен (одну модель, одну фабрику, один решатель или один набор родственных типов свойств).
- **Почему:** монолиты по 900–1959 строк (`SomeCollector.hpp`, `Completion.hpp`, `LogsFactory.hpp`, `Logs.hpp`, `GasPhaseProperties.hpp`) замедляют пересборку зависимых трансляций, провоцируют переполнение объектных файлов (требуя `/bigobj` на DLL) и затрудняют аудит.
- **При расширении существующего монолита:** не дописывать новую сущность в конец файла на 1000+ строк; выносить новый класс или фабрику в отдельный `.hpp` в той же поддиректории и подключать его явно там, где он нужен.

---

## 2. Порядок секций в `.hpp` и гигиена `#include`

Строгий порядок блоков сверху вниз:
1. **Doxygen-шапка файла** (`@file`, `@brief`, `@details` на русском с терминами из `vault/knowledge/glossary.md`).
2. **`#pragma once`** (вместо `#ifndef`-стражей).
3. **Заголовки стандартной библиотеки** (`<cassert>`, `<cmath>`, `<concepts>`, `<memory>`, `<vector>`, ...).
4. **Внешние библиотеки** (`<Eigen/Core>`, `<Eigen/SparseLU>`, `<nlohmann/json.hpp>`).
5. **Заголовки проекта** с угловыми скобками и путём от корня (`<Injector/Grids/Defines.h>`, `<Injector/Properties/Logs.hpp>`). Дублирование одного `#include` в файле (как в `GasWrapper.cpp#L48,#L63` и `#L52,#L56`) запрещено.
6. **Пространство имён `GPN`** и доменные подпространства (`Grids`, `Phases`, `Logs`, `EqSolver`, `Completion`, `GasHydrodynamic`, `GasWells`).

### Запрет `using namespace` и глобальных псевдонимов в заголовках

```cpp
// ПЛОХО (утекает во все .cpp, подключающие заголовок, или ломает перегрузки):
// Completion.hpp / SomeCollector.hpp / GasWrapper.h
using VR = std::vector<RealType>;
using json = nlohmann::json;
namespace GPN {
    void foo() {
        using namespace std;
        using namespace Eigen;
    }
}

// ХОРОШО:
namespace GPN::Completion
{
    void foo()
    {
        const auto n{std::min(a, b)};
        const auto tail_val{vec(Eigen::last)}; // вместо using namespace Eigen::placeholders;
    }
}
```
- В `.cpp` (тесты, `main.cpp`, `Wrapper.cpp`) локальные `using namespace GPN;` допустимы, но не в `.hpp`/`.h`.

---

## 3. Каноническая анатомия `struct` и порядок инициализации

В проекте преобладают `struct` (интерфейс открыт по умолчанию, закрытые детали выносятся в `protected:`/`private:` внизу файла). Внутри любого нового `struct` или `class` соблюдать единый порядок секций:

1. **Псевдонимы типов и вытягивание базы:** `using Base = ...;`, `using Base::field;` (для two-phase lookup), локальные `using Field_t = ...;`.
2. **Проверки времени компиляции:** `static_assert(...)`.
3. **Конструкторы, деструктор, copy/move-политика:** явные `= delete` / `= default`.
4. **Публичные методы интерфейса** (операторы вычисления, геттеры `const T& x() const noexcept`).
5. **Публичные поля данных** – только для простых агрегатов/DTO/тегов (как `Point`, `BC_descriptor`); поля состояния и кэша решателей должны быть в `protected:`/`private:`!
6. **Секция `protected:` / `private:`** – вспомогательные методы и поля хранения данных.

### Критическое правило порядка инициализации полей

В C++ поля класса инициализируются **в порядке их объявления в теле `struct`**, а не в порядке перечисления в списке инициализации конструктора. В проекте поля часто объявляются в конце структуры, а конструктор пишется в начале – расхождение порядка ведёт к `-Wreorder` и чтению неинициализированной памяти (как в `BaseTestContext`, где `initial_temperature{*initial_temperature_ptr}` читает указатель).

```cpp
// ПЛОХО: pointer объявлен ПОСЛЕ ссылки, хотя в конструкторе стоит раньше:
struct BadContext
{
    explicit BadContext(const json& data)
        : ptr{make_field(data)},
          ref{*ptr} // UB: ref инициализируется первым и разыменовывает мусор!
    {}
    State2D& ref;
    std::unique_ptr<State2D> ptr;
};

// ХОРОШО: порядок объявления полей 1-в-1 совпадает со списком инициализации:
struct GoodContext
{
    explicit GoodContext(const json& data)
        : ptr{make_field(data)},
          ref{*ptr}
    {}
    std::unique_ptr<State2D> ptr;
    State2D& ref;
};
```

---

## 4. Именование, единицы измерения и Doxygen

| Сущность | Правило | Примеры | Запрещено / опечатки из legacy |
|---|---|---|---|
| Типы, структуры, фабрики, концепты | `PascalCase` | `StructuredGrid2D`, `JT_FieldFactory`, `IStructuredGrid2D` | Смешение стилей в одном имени |
| Методы, поля, локальные переменные | `snake_case` | `mesh_size()`, `first_coord_size`, `is_permeable` | Опечатки (`verticle_flux` вместо `vertical_flux`) |
| Параметры шаблона и type-aliases | `PascalCase_t` | `Grid2D_t`, `Fluid_t`, `Capacity_t`, `RHS_t` | Опечатки (`VolumeticHeatCapacity_t`), затенение имени из внешнего шаблона |
| Бинарные индикаторы и предикаты | `is_...` | `is_permeable`, `is_perforated`, `is_damaged` | Неясные флаги (`flag1`, `status_val`) |
| Физические величины в аргументах | Strong types (`PointTD::T`, `PointTD::P`, `Thickness`, ...) | `fluid.K(PointTD::T{t}, PointTD::P{p})` | Передача голых `double` там, где легко перепутать $P$ и $T$ |

### Инициализация, комментарии и мёртвый код
- **Униформная инициализация `{}`:** по умолчанию использовать `Type name{expr};` для защиты от сужающих преобразований. Для `std::vector` и Eigen-матриц **размер** передавать круглыми скобками `std::vector<RealType>(n)`, `Eigen::ArrayX<RealType>(n)` (чтобы не вызвать `initializer_list`).
- **Doxygen на русском:** каждый публичный файл, структура, метод и поле снабжаются `@brief`, `@tparam`, `@param`, `@return`, `@throws` и единицами измерения (`[м]`, `[Па]`, `[К]`, `[кг/с]`, `[Вт/(м·К)]`), согласованными с `vault/knowledge/glossary.md`.
- **Комментарии внутри кода:** объясняют *почему* (выбор знака потока, физическое допущение, численная регуляризация), а не дублируют синтаксис.
- **Запрет мёртвого кода:** закомментированные старые конструкторы (как 40 строк в `Wrapper.h`/`GasWrapper.h`) и неиспользуемые forward-объявления (`class CustomVector;`) удаляются – история хранится в `git`.
- **Типографика:** строго по [.clang-format](../../../../.clang-format) (`Allman`, `IndentWidth: 4`, `NamespaceIndentation: All`, `ColumnLimit: 120`, `PointerAlignment: Left`).
