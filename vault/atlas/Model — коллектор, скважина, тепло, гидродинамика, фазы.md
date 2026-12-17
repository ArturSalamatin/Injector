---
tags: [atlas, model, physics]
date: 2026-04-22
updated: 2026-12-16
---

# Model – коллектор, скважина, тепло, гидродинамика, фазы

Полная таблица контрактов, шаблонных параметров и точек сборки приведена в `.agents/project/architecture-map.md`, а строгие знаки и единицы – в `.agents/project/models-and-notation.md`.

## Физическая модель

### Фильтрация (гидродинамика)
$$\frac{\partial (\rho \phi)}{\partial t} + \operatorname{div}(\rho \mathbf{v}) = 0, \qquad \mathbf{v} = -\frac{k}{\mu}\nabla P$$
- **Сжимаемый газ (`GasProducer`):** реальный газ $P = Z(P, T)\rho R T$, нелинейная задача (`SimpleIterationSolver`).
- **Малосжимаемая жидкость (`LowCompressible`):** линейная пьезопроводность с эффективной сжимаемостью $c_t = c_f + c_r$ (`FullImplicit::Solver` / `WellRateControlSolver`).
- **Метод:** Метод конечных объёмов (МКО) на структурированной цилиндрической сетке.

### Теплоперенос
$$C_p^{\mathrm{eff}}\,\frac{\partial T}{\partial t} + \rho c_p\,\mathbf{v}\cdot\nabla T = \operatorname{div}(\lambda\nabla T) + \rho c_p \varepsilon_I (\mathbf{v}\cdot\nabla P) + \phi(1 + \rho c_p \varepsilon_I)\frac{\partial P}{\partial t}$$
где $1 + \rho c_p \varepsilon_I = \rho c_p \eta_S$ (единица в $(1 + \rho c_p \varepsilon_I)$ обязательна для предела идеального газа $T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$).
- **Конвекция:** противопоточная схема (`axes*_as_face_normal_pos` / `axes*_as_face_normal_neg` в `HeatFlowField`).
- **Джоуль–Томсон:** пространственный (`JT_FieldFactory::create_spatial`) и временной (`JT_FieldFactory::create_temporal`) вклады.
- **Адиабатический вклад:** коэффициент `adiabatic_factor` (`(1.0 + JT * rho * cp) * adiabatic_weight` в `PhasePropertiesJT`).

---

## Collector/ – коллектор

**Файлы:** `Model/Collector/SomeCollector.hpp`, `LiquidCollector.hpp`, `GasCollector.hpp`, `MediumProperties.hpp`

Свойства пласта по слоям (`CoreSampleLogs<Grid1D_t>`, `HeatMediumLogs<Grid1D_t>`):
- `is_permeable` – индикатор проницаемых слоёв ($0$ или $1$);
- `permeability` – проницаемость, м²;
- `porosity` – пористость;
- `medium_compressibility` – сжимаемость скелета породы $c_r$ (`LiquidLogs::Hydrodynamics::BaseHydrodynamics`);
- `heat_conductivity`, `solid_density`, `solid_specific_heat_capacity` – тепловые свойства (`HeatSolidLogs` / `HeatMediumLogs`).

Узловые и граневые контейнеры: `CommonBaseRocksProps` $\to$ `LiquidRocksProps` / `GasRocksProps` (`RocksProps`) и `RocksFaceProps`.
Три специализации `CollectorDataFactory<Fluid_t, Grid2D_Rocks_t>`:
- `PhasePointProperties::PointGas` – постоянные свойства (не зависят от $P, T$);
- `PhaseFieldProperties::FieldGas` – табличные свойства (CSV-таблицы $Z, \mu, c_p, \varepsilon_I, \eta_S$);
- `GPN::PhasePropertiesJT` – свойства жидкости с постоянным коэффициентом $\varepsilon_I$.

---

## Hydrodynamic/ и ReservoirProduction/ – поле давления и потоки

### Иерархия полей и фабрик потоков
```text
SomeFluidField<CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
  ├── CompressibleFluidField   ← жидкость (LC), через CompressibleFluidSolverFactory
  ├── CompressibleGasField     ← газ (GP), через CompressibleGasSolverFactory (Capacity + Laplace)
  └── IncompressibleFluidField ← аналитическое решение Дюпюи (без СЛАУ)

SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
  ├── CompressibleRatesFactory     (LC)
  ├── CompressibleGasRatesFactory  (GP)
  └── IncompressibleRatesFactory / HorizontalRatesFactory
```
Заглушка при нулевом расходе: `ZeroRatesFactory` (`History/ZeroRatesFactory.hpp`).

---

## Heat/ – тепловой решатель

**Файлы:** `Model/Heat/TemperatureField.hpp`, `HeatSolver.hpp`, `HeatBoundaryConditions.hpp`, `CompressibleGasTempSolverFactory.hpp`

```cpp
template <
    typename CollectorHeatDataFactory_t,
    typename FlowFactory_t,
    typename Grid2D_t,
    typename Fluid_t,
    typename History_t>
struct TemperatureField;
```

Член Джоуля–Томсона выбирается на этапе компиляции через `std::conditional_t` (`TemperatureField.hpp#L77-L80`):
```cpp
using JT_t = std::conditional_t<
    std::is_same_v<Fluid_t, PhasePointProperties::PointGas>,
    GPN::EqSolver::EmptyJT,                              // PointGas: нулевая матрица
    CompressibleGasTempSolverFactory::JT<FlowFactory_t>>; // FieldGas / PhasePropertiesJT
```
В `CompressibleGasTempSolverFactory::create_solver_ptr` диспетчеризация выполняется через `if constexpr`. Полностью неявный шаг решается в `Heat::FullImplicit::FullImplicitSolver` (`NonlinearTemporalTerm`, `NonlinearLaplaceTerm`, `NonlinearConvectionTerm`) с динамическим выбором ГУ восточной границы (`HeatBC::set_bc_type`).

→ [[std conditional_t — выбор типа во время компиляции]]

---

## Phases/ – свойства фаз и термодинамика

**Файлы:** `Model/Phases/PhaseProperties.hpp`, `FluidFactory.hpp`, `ThermodynamicParameters.hpp`, `GasPhaseProperties.hpp`, `GasFactory.hpp`

Базовые теги скалярных свойств (наследуют `SomeProperty` с `operator RealType()`, см. правило `cpp-style`):
- `Viscosity`, `Density`, `SpecificHeatCapacity`, `HeatConductivity`, `AdiabaticExpansion`;
- `JouleThomson(RealType value)` – автоматически переводит К/бар $\to$ К/Па умножением на `1e-5` (`PhaseProperties.hpp#L62-L64`).
Агрегаты: `StationaryPhaseProperties` $\to$ `PhaseProperties` $\to$ `PhasePropertiesJT`, обёртки `Water` / `WaterJT` (`FluidFactory`).

Термодинамические обёртки `ThermodynamicParameters.hpp`: `PointTD::{T, P}`, `ColumnTD::{T, P}`, `FieldTD::{T, P}`, `ConstTD::{T, P}`.
Газовые свойства: `BaseGas<4>` $\to$ `Gas<8>` с двумя псевдонимами:
- `PhasePointProperties::PointGas` (`GasPointFactory`) – постоянные свойства;
- `PhaseFieldProperties::FieldGas` (`GasFieldFactory`, `TableLinearPropertyFactory`) – интерполяция CSV-таблиц по $(T, P)$.

---

## Well/ – модель скважины и ЗКЦ

**Базовая конструкция (`Well.hpp`, `WellHoles.hpp`, `WellFactory.hpp`, `CrossFlow.hpp`, `DefaultWellNmerics.hpp`):**
- `IWellDesign` $\to$ `Well_Explicit` (`"explicit"` веса) $\to$ `Well_KH` (`"KH"` веса пропорционально $k \cdot h$);
- `WellHoles` (`tube_inner_radius < column_outer_radius < sandface_radius`, создаётся в `WellHolesFactory`);
- `CrossFlows` (`CrossFlowsHandler`, `SingleCrossFlow`) – заколонные перетоки (ЗКЦ) в цементном кольце и хранение параметров формулы Адамова (`rho_s`, `rho_m`, `p_m`, `d`, `f`).

### Стратегии управления скважиной

**Газ** (`Model/Well/GasWell/`, все наследуют `GasWells::SomeWell` и используют `SimpleIterationSolver`):
| Класс | Режим и особенности |
|---|---|
| `WellSurfaceRateControl` | BHR при пользовательских $(P_s, T_s)$ из JSON (не СТУ!), с `AdamovPressureFactory` |
| `WellSurfacePressureControl` | THP (давление на устье); задаёт `pressure_bc_type` (без `hydro_bc_type`) |
| `WellBHPControl` | Забойное давление (BHP); внимание: имя класса `WellBHPControl`, а не `WellBottomHolePressureControl` |
| `WellReservoirFlowProfileControl` | RFP – заданный профиль притока в пласт (использует плотность $\rho_s$) |

**Жидкость** (`Model/Well/`, наследуют `Wells::SomeWell` и `DefaultWellNumerics<0|1>`):
- `WellBottomHoleRateControl` (`added_vars = 1`, `WellRateControlSolver`)
- `WellBottomHolePressureControl` (`added_vars = 0`, `FullImplicit::Solver`)
- `WellReservoirFlowProfileControl` (`added_vars = 0`, `FullImplicit::Solver`)

---

## Completion/ – конструкция скважины

`Model/Completion.hpp`, `Model/ExtrudedCasingFactory.hpp`:
- Перечисление зон `MaterialType`: `Flow`, `Tube`, `Annulus`, `Column`, `Cement`.
- Кольца: `Ring` / `VarRingSimple` / `VarRing` (`FlowRing` .. `CementRing`) $\to$ `Casing<Ring_t>` $\to$ `ExtrudedCasing` (`ExtrudedCasingFactory::create`, `VarExtrudedCasingFactory`) с проверкой соосности `is_tight_casing`.

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- Физика и знаки: `.agents/project/models-and-notation.md`
- [[Solvers — FullImplicit и SplittingMethod]]
- [[Grids — 1D и 2D структурированные сетки]]
- [[Джоуль–Томсон — JT_FieldFactory и EmptyJT]]
- [[Управление скважиной — RFP и другие стратегии]]
- [[JSON-конфигурация — структура gas_launch.json]]
