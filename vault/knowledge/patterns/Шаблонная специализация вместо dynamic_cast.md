---
tags: [pattern, templates, polymorphism]
date: 2026-04-22
---

# Шаблонная специализация вместо dynamic_cast

## Правило

В `InjectorGPN` **`dynamic_cast` не используется**. Полиморфизм реализуется через шаблонную специализацию и `std::conditional_t`.

## Зачем

`dynamic_cast` – рантайм-полиморфизм с накладными расходами RTTI. Шаблонная специализация:
- Разрешается на этапе компиляции (нулевые накладные расходы в рантайме)
- Позволяет компилятору генерировать разный код для разных флюидов
- Исключает ошибки "неправильного каста" – типы проверяются статически

## Пример: CollectorDataFactory

```cpp
// Общий шаблон (не специализирован)
template<typename Fluid_t, typename Grid2D_t>
struct CollectorDataFactory { /* ... */ };

// Специализация для PointGas (постоянные свойства)
template<typename Grid2D_t>
struct CollectorDataFactory<PhasePointProperties::PointGas, Grid2D_t> {
    static cptr<CollectorData> create(nlohmann::json const& j) { /* ... */ }
};

// Специализация для FieldGas (табличные свойства)
template<typename Grid2D_t>
struct CollectorDataFactory<PhaseFieldProperties::FieldGas, Grid2D_t> {
    static cptr<CollectorData> create(nlohmann::json const& j) { /* ... */ }
};
```

## Пример: EmptyJT vs FullJT

```cpp
// TemperatureField.hpp
using JT_t = std::conditional_t<
    std::is_same_v<Fluid_t, PhasePointProperties::PointGas>,
    GPN::EqSolver::EmptyJT,                           // заглушка
    CompressibleGasTempSolverFactory::JT<FlowFactory_t> // полный расчёт
>;
```

→ [[std conditional_t – выбор типа во время компиляции]]

## Где применяется

- `CollectorDataFactory` – 3 специализации по типу флюида
- `JT_t` выбор – EmptyJT vs FullJT
- `SomeFluidField` иерархия – разные решатели для газа/жидкости

## Связанные заметки

- [[std conditional_t – выбор типа во время компиляции]]
- [[Фабричный паттерн – единственный способ создания объектов]]
- [[Заголовочная библиотека – только hpp без cpp]]
