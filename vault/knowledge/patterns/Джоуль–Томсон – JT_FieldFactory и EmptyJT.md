---
tags: [pattern, physics, joule-thomson, heat]
date: 2026-04-22
---

# Джоуль–Томсон – JT_FieldFactory и EmptyJT

## Физика

Эффект Джоуля–Томсона – изменение температуры газа при дросселировании (фильтрации через пористую среду):

```
ΔT = α_JT · ΔP
```

В уравнении теплопереноса:
```
... + α_JT · u · ∇P + η · ∂P/∂t = ...
       ↑ пространственный   ↑ временной
```

## Реализация в коде

**Файл**: `Injector/Properties/JT_FieldFactory.hpp`

### Два компонента

| Метод | Физический смысл |
|---|---|
| `JT_FieldFactory::create_spatial(...)` | Пространственный вклад: `α_JT · u · ∇P` |
| `JT_FieldFactory::create_temporal(...)` | Временной вклад: `(1 + η) · ∂P/∂t` |

### Единицы

Коэффициент JT в CSV задаётся в **K/bar**, при чтении автоматически переводится в **K/Pa**:
```cpp
// PhaseProperties.hpp
struct JouleThomson : SomeProperty {
    static constexpr RealType bar_to_Pa = 1e5;
    JouleThomson(RealType val_in_Kbar) : SomeProperty{val_in_Kbar / bar_to_Pa} {}
};
```

## Выбор реализации

Через `std::conditional_t`:
```cpp
using JT_t = std::conditional_t<
    std::is_same_v<Fluid_t, PointGas>,
    EmptyJT,   // жидкость или PointGas – JT игнорируется
    FullJT>;   // газ FieldGas – полный расчёт
```

- `EmptyJT` – заглушка (нулевой вклад), используется для `LowCompressible`
- `FullJT` – полный расчёт, используется для `GasProducer` с `FieldGas`

## Где используется

`TemperatureField.hpp` – включает `JT_t` как член класса, вызывает на каждом `advance(tau)`.

## Связанные заметки

- [[std conditional_t – выбор типа во время компиляции]]
- [[Model – коллектор, скважина, тепло, гидродинамика, фазы]]
- [[GasWrapper – интерфейс газового симулятора]]
- [[Lagged convection для температуры]]
