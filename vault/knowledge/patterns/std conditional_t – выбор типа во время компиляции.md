---
tags: [pattern, templates, metaprogramming]
date: 2026-04-22
---

# std::conditional_t – выбор типа во время компиляции

## Паттерн

```cpp
using Type = std::conditional_t<Condition, TypeIfTrue, TypeIfFalse>;
```

В `InjectorGPN` используется для выбора реализации на основе типа флюида **на этапе компиляции** – без рантайм-ветвлений.

## Главный пример: выбор JT-реализации

```cpp
// В TemperatureField.hpp
using JT_t = std::conditional_t<
    std::is_same_v<Fluid_t, PhasePointProperties::PointGas>,
    GPN::EqSolver::EmptyJT,                               // PointGas: JT = 0
    CompressibleGasTempSolverFactory::JT<FlowFactory_t>   // FieldGas: полный JT
>;
```

- **PointGas**: `EmptyJT` – заглушка, возвращает нули, не читает таблиц
- **FieldGas**: `FullJT` – вычисляет `α_JT · u · ∇P` на каждом шаге

## Преимущества

1. **Нулевые накладные расходы**: мёртвый код для `EmptyJT` исключается компилятором
2. **Типобезопасность**: нельзя случайно включить JT для `PointGas`
3. **Явность**: намерение видно в типе, не скрыто в if-ветвлении

## Другие применения в проекте

- Выбор решателя (compressible vs incompressible) через шаблонный параметр
- Специализация `CollectorDataFactory<Fluid_t>` – разные `create()` для разных флюидов

## Связанные заметки

- [[Шаблонная специализация вместо dynamic_cast]]
- [[Джоуль–Томсон – JT_FieldFactory и EmptyJT]]
