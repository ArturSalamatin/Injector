---
tags: [pattern, smart-pointers, types]
date: 2026-04-22
---

# cptr и ptr – псевдонимы умных указателей

## Определение

```cpp
// Injector/Grids/Defines.h
template<typename T>
using cptr = std::shared_ptr<const T>;   // "const pointer" – владение + const

template<typename T>
using ptr = std::shared_ptr<T>;          // изменяемый указатель
```

## Правила использования

| Ситуация | Тип |
|---|---|
| Фабрика возвращает объект | `cptr<T>` |
| Хранение зависимости в конструкторе | `cptr<T>` |
| Временный изменяемый объект | `ptr<T>` |
| Локальные вычисления | stack-объект |

## Смысл `cptr`

`cptr<Grid2D>` = "у меня есть сетка, я её не изменяю, но она не удалится пока я жив".

Применяется при передаче `cptr` от фабрики в конструктор – гарантирует `const`-correctness для зависимостей.

## Пример

```cpp
struct TemperatureField {
    explicit TemperatureField(
        cptr<Grid2D_t> grid,
        cptr<History_t> history,
        cptr<CollectorHeatData_t> collector)
        : grid_(std::move(grid))
        , history_(std::move(history))
        , collector_(std::move(collector)) {}
private:
    cptr<Grid2D_t> grid_;
    cptr<History_t> history_;
    cptr<CollectorHeatData_t> collector_;
};
```

## Конструкторы: move/copy

Классы, содержащие `GridNodeValues2D` (Eigen):
- `= delete` для copy constructor/assignment
- `= default` для move (Eigen поддерживает move)

## Связанные заметки

- [[Фабричный паттерн – единственный способ создания объектов]]
- [[Стек технологий – C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
