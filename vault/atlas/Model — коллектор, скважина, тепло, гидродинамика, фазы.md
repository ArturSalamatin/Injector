---
tags: [atlas, model, physics]
date: 2026-04-22
---

# Model — коллектор, скважина, тепло, гидродинамика, фазы

## Физическая модель

### Фильтрация (гидродинамика)
```
∂(ρφ)/∂t + div(ρu) = 0,   u = -(k/μ)∇P
```
- **Сжимаемый газ**: реальный газ с z-фактором
- **Малосжимаемая жидкость**: линеаризованная сжимаемость
- **Метод**: Метод конечных объёмов (МКО) на структурированной сетке

### Теплоперенос
```
ρcp ∂T/∂t + ρcp u·∇T = div(λ∇T) + α_JT u·∇P + (1+η) ∂P/∂t
```
- **Конвекция**: противопоточная схема (flux2_pos / flux2_neg)
- **Джоуль–Томсон**: пространственный (`create_spatial`) + временной (`create_temporal`)
- **Адиабатический вклад**: коэффициент `adiabatic_weight`

---

## Collector/ — коллектор

**Файл**: `Model/Collector/SomeCollector.hpp`

Свойства пласта по слоям (одна запись на каждый расчётный слой):
- `permeability` — проницаемость, m²
- `porosity` — пористость
- `medium_compressibility` — сжимаемость среды (только жидкость)
- `heatConductivity`, `solidDensity`, `solidSpecificHeatCapacity` — тепловые свойства

Три специализации `CollectorDataFactory<Fluid_t, Grid2D_t>`:
- `PointGas` — постоянные свойства (не зависят от P)
- `FieldGas` — табличные свойства (зависят от P, CSV)
- `PhasePropertiesJT` — с полным JT

---

## Hydrodynamic/ — поле давления

### Иерархия классов
```
SomeFluidField<CollectorDataFactory_t, Grid2D_t, Fluid_t, Well_t, History_t>
  ├── CompressibleFluidField   ← жидкость, FullImplicitSolver
  ├── CompressibleGasField     ← газ, несколько стратегий управления
  └── IncompressibleFluidField ← аналитическое решение (без СЛАУ)
```

---

## Heat/ — тепловой решатель

**Файл**: `Model/Heat/TemperatureField.hpp`

```cpp
template<
    typename CollectorHeatDataFactory_t,
    typename FlowFactory_t,
    typename Grid2D_t,
    typename Fluid_t,
    typename History_t>
struct TemperatureField;
```

JT-эффект выбирается через `std::conditional_t`:
```cpp
using JT_t = std::conditional_t<
    std::is_same_v<Fluid_t, PointGas>,
    EmptyJT,          // PointGas: JT игнорируется
    FullJT>;          // FieldGas: полный расчёт
```

→ [[std conditional_t — выбор типа во время компиляции]]

---

## Phases/ — свойства фаз

Базовые типы — тег-обёртки с неявным преобразованием в `RealType`:
```cpp
struct Viscosity : SomeProperty { };
struct Density : SomeProperty { };
struct JouleThomson : SomeProperty { };  // единицы: K/bar → K/Pa при чтении
struct SpecificHeatCapacity : SomeProperty { };
struct HeatConductivity : SomeProperty { };
struct AdiabaticExpansion : SomeProperty { };
```

Два режима газа:
- `PhasePointProperties::PointGas` — постоянные свойства (по точке)
- `PhaseFieldProperties::FieldGas` — пространственно переменные из таблиц

---

## Well/ — модель скважины

### Стратегии управления скважиной

**Газ** (`Model/Well/GasWell/`):
| Класс | Управление |
|---|---|
| `WellSurfaceRateControl` | Поверхностный дебит |
| `WellSurfacePressureControl` | Давление на устье |
| `WellBottomHolePressureControl` | Забойное давление |
| `WellReservoirFlowProfileControl` | RFP — профиль притока в пласте |

**Жидкость** (`Model/Well/`):
- `WellBottomHoleRateControl`
- `WellBottomHolePressureControl`
- `WellReservoirFlowProfileControl`

### Распределение дебита по слоям
- `"KH"` — пропорционально произведению k×h (по умолчанию)
- `"explicit"` — заданные веса

### CrossFlow
`CrossFlow.hpp` — межпластовые перетоки между перфорированными интервалами.

---

## Completion/ — конструкция скважины

`Model/Completion.hpp`:
- НКТ (tube): внутренний радиус, толщина, λ, ρ, Cp
- Затрубное пространство (annulus)
- Обсадная колонна (column)
- Цементный камень (cement)

## Связанные заметки

- [[Solvers — FullImplicit и SplittingMethod]]
- [[Grids — 1D и 2D структурированные сетки]]
- [[Джоуль–Томсон — JT_FieldFactory и EmptyJT]]
- [[Управление скважиной — RFP и другие стратегии]]
- [[JSON-конфигурация — структура gas_launch.json]]
