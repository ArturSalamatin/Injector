# C++20 Architecture Map & Extension Contracts (`InjectorGPN`)

Машинно-ориентированный контрактный справочник для планирования (`/plan-task`), аудита (`/audit-plan`) и реализации (`/implement`) C++20-задач. Все типы, шаблонные параметры, алиасы и точки сборки подтверждены по текущим заголовкам `Injector/` (`75` `.hpp` + `2` `.h` = `77` файлов, `0` `.cpp`), `LowCompressible/` и `GasProducer/`.

Смежные контракты:
- Физика, уравнения и единицы измерения: `.agents/project/models-and-notation.md`
- Правила стиля и шаблонов C++20: `.agents/skills/cpp-style/SKILL.md` (`templates-and-ownership.md`, `eigen-and-numerics.md`, `errors-and-boundaries.md`)
- Зафиксированные архитектурные решения: `vault/knowledge/decisions/`

Крупные заголовочные файлы (всегда сначала искать символ, затем читать срезами $\le 100$ строк):
- `Injector/Model/Collector/SomeCollector.hpp` (1959 строк)
- `Injector/Model/Completion.hpp` (1931 строка)
- `Injector/Properties/LogsFactory.hpp` (1342 строки)
- `Injector/Properties/Logs.hpp` (900 строк)
- `Injector/Model/Phases/GasPhaseProperties.hpp` (897 строк)
- `Injector/Solver/FullImplicit/Solver.hpp` (693 строки)
- `Injector/Grids/GridRefiners.hpp` (636 строк)
- `Injector/Solver/FullImplicit/WellRateControlSolver.hpp` (615 строк)

---

## 1. Слои и поток сборки модели

```text
JSON-конфигурация (tests/test_data/*.json, gas_launch.json)
  │
  ▼
Точки входа: DLL + CLI (используют legacy-хелперы tests/includes/ до закрытия DEBT-003)
  ├── LowCompressible: Wrapper.h / Wrapper.cpp (::Wrapper / WrapperFactory, GPN::LiquidLogs, Hydrodynamic::CompressibleFluidField)
  └── GasProducer:     GasWrapper.h / GasWrapper.cpp (GasProducer::Wrapper, GasHydrodynamic::CompressibleGasField)
  │
  ▼
Оркестрация по временной истории (Injector/Solver/SolverManager.hpp)
  ├── EqSolver::SolverManager<History_t, Solver_t>                         (один решатель -> advance/save_state)
  └── EqSolver::SolverManagerGas<History_t, RatesSolver_t, TempSolver_t>   (rates_solver->set_flow_field -> temperature_solver->set_temperature_field, перехват PhysicallyUnfeasibleRegime)
  │
  ▼
Модельный слой (Injector/Model/*)
  ├── Collector & Completion: SomeCollector, LiquidCollector, GasCollector, MediumProperties, Completion, ExtrudedCasingFactory
  ├── Phases: PhaseProperties, FluidFactory, ThermodynamicParameters, GasPhaseProperties, GasFactory
  ├── Well: Well (IWellDesign, Well_Explicit, Well_KH), CrossFlow, Well*Control (LC), GasWell::Well*Control (GP)
  ├── Hydrodynamic & ReservoirProduction: SomeFluidField -> Incompressible/Compressible/CompressibleGas, SomeRatesFactory, *SolverFactory
  └── Heat: TemperatureField, HeatBC, HeatSolver (FullImplicitSolver), CompressibleGasTempSolverFactory
  │
  ▼
Решатели, сетки и свойства (Injector/Solver/*, Grids/*, Properties/*, History/*)
  ├── Solver: FullImplicit::{Solver, WellRateControlSolver, SimpleIterationSolver}, SplittingMethod::Solver, BoundaryConditions, EquationView, CapacityTerm
  ├── Grids: CoordinateSystem2D/3D, GeneralCoordinate, AxesGrid, GridRefiners, StructuredGrid2D, Grid2DMap<3ll, ...> (CylinderGridRock)
  └── Properties & History: Field, Logs, LogsFactory, FaceInterpolatedField, FlowField, JT_FieldFactory, History
```

---

## 2. Матрица доменов: абстракции, реализации и контракты

### 2.1. Сетки и координаты (`Injector/Grids/`)

| Абстракция / База / Концепт | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `CoordinateSystem2D<Axes1_t, Axes2_t>`, `CoordinateSystem3D<...>` | `Grids/CoordinateSystem.hpp` | `using Axes1 = Axes1_t; using Axes2 = Axes2_t;`, `Dim() == 2` или `3` | `Cartesian2DCoordinates`, `CylinderCoordinates` (`Z`, `R_CylCoord`), `Cartesian3DCoordinates` | Теги осей объявлены в `CoordinateTypes.h` |
| `concept IStructuredGrid2D` | `Grids/CoordinateSystem.hpp` | Требует `Axes1`, `Axes2`, `Dim()` | Ограничивает `StructuredGrid2D<CoordinateSystem_t>` | Статический полиморфизм без `dynamic_cast` |
| `GeneralCoordinate` | `Grids/CoordinateTypes.h` | Статические `dual_steps(nodes)`, `mesh_steps(nodes)` | `CartesianCoordinate` (`X`, `Y`, `Z`), `R_CylCoord` (логарифм. центры и объёмы $(r_2^2-r_1^2)/2$), `CoordinateTypes::Time` (`History/TemporalGrid.hpp`) | Передаётся как `CoordinateType_t` в `AxesGrid` |
| `EmptyRefiner` / `AbstractRefinerRadial` | `Grids/GridRefiners.hpp` | `refine(DualNodesContainer / GridDualStencils / std::vector<RealType>) -> DualNodesContainer` (`AbstractRefinerRadial` – `virtual`) | Вертикальные: `EmptyRefiner`, `RefinerVerticle`, `RefinerVerticle_CrossFlow`; радиальные: `RefinerRadial_UniformWellHoles`, `RefinerRadial_LogWellHoles` | Передаётся в `GridDual` / `Grids::Factory::create_axes` |
| `GridDualStencils`, `GridDual`, `AxesGrid<CoordinateType_t>` | `Grids/Grids1D.hpp`, `ConcreteGrids.hpp`, `GridsFactory.hpp` | `mesh_size()`, `dual_size()`, `volumes()`, `size() = delete` в `AxesGrid`; `using Axes = CoordinateType_t` | `RGrid`, `ZGrid`, `XGrid`, `YGrid` (`ConcreteGrids.hpp`); `TemporalGridDual` (`TemporalGrid.hpp`) | Собирается через `Grids::Factory::create_axes<Coord>(...)` |
| `StructuredGrid2D<CoordinateSystem_t>` | `Grids/Grids2D.hpp` | `requires IStructuredGrid2D`, `to_linear(row, col)`, `to_twin(linear)`, `volumes()`, `first_coord()`, `second_coord()`, `Axes1Coordinate_t`, `Axes2Coordinate_t` | `StructuredCylinderGrid2DAxisymmetric` (умножает объёмы на $2\pi$; `face_area_axes1 = 2π * r_volumes`, `face_area_axes2 = 2π * z_volumes`), `StructuredXYGrid2D` | Фабрика `CylinderGridFactory::create(...)` |
| `Grid2DMap<left_margin, Grid2D_t>` | `Grids/Map/Grids2DMap.hpp`, `Grids1DMap.hpp` | Наследует `CoordinateSystem2D`, `using OriginalGrid = Grid2D_t`, `l_margin`, `map(GridNodeValues2D) -> Eigen::Map` (не владеет памятью) | `CylinderGridRock = Grid2DMap<3ll, StructuredCylinderGrid2DAxisymmetric>` (пропускает 3 зоны скважины) | Отделяет сетку коллектора `[r_w, r_e]` от полной сетки `[0, r_e]` |
| Алиасы контейнеров и указателей | `Grids/Defines.h` | `GridNodeValues2D = Eigen::ArrayXX<RealType>` (`nz x nr`), `FaceValuesContainer = GridNodeValues2D`, `cMapGridNodeValues2D` | `ptr<T> = std::shared_ptr<T>`, `cptr<T> = std::shared_ptr<T>` (см. `DEBT-002`), `ICFunctorBase`, `ICFunctorBase1D` | Используется во всех модулях `GPN` |

### 2.2. Свойства и временная история (`Injector/Properties/`, `Injector/History/`)

| Абстракция / База | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `Properties::Field<Grid2D_t>` | `Properties/PhysicalField.hpp` | `static_assert(Grid2D_t::Dim() == 2 && is_same_v<Axes1, Z>)`; хранит `GridNodeValues2D`, `values()`, `grid` | Алиасы: `Porosity`, `Permeability`, `Mobility`, `Pressure`, `MediumCompressibility`, `MediumHeatVolumetricCapacity`, `HeatConductivity`, `JT_SpatialComponent`, `JT_TemporalComponent`; наследник `ThermalDiffusivity` | Собирается через `Properties::FieldFactory::create(...)` |
| `InterpolatedDataContainer`, `StepProperty`, `StepPropertyGrid` | `Properties/Logs.hpp`, `LogsFactory.hpp`, `Factory.hpp` | Хранение одномерных профилей по слоям `grid.dual_steps.size()` (`size()`, `log_vals`); приватный валидатор `AssertNonNegative` | `IndicatorProperty` (`IsPermeable`, `IsPerforated`, `IsGhostLayer`, `IsDamaged`), `ExternalPressure`, `HydrostaticPressure`, `AdamovPressure`, `RateWeights`, `RFP`, `WFP`, `Permeability`, `Porosity`, `Geotherma` и др. | Фабрики в `LogsFactory.hpp` (`HydrodynamicLogsFactory`, `HeatLogsFactory`, `HydrostaticPressureFactory<Fluid_t, Grid_t>`, `AdamovPressureFactory`); синтетика для тестов – `RawDataFactory` (`Factory.hpp`) |
| `FaceInterpolator`, `FaceInterpolatedField<Grid_t>` | `Properties/FaceProperties.hpp` | Интерполяция узловых свойств на внутренние грани (`face_vals_axes1`, `face_vals_axes2`; для `R_CylCoord` – логарифмические веса) | Алиасы: `HeatConductivity`, `MediumHeatConductivity`, `Mobility`, `Permeability` | Фабрика `FaceInterpolatedFieldFactory::create(...)` |
| `ReservoirFlowField`, `HeatFlowField` | `Properties/FlowField.hpp` | Потоки на гранях `axes1_as_face_normal` (`dual_z x mesh_r`) и `axes2_as_face_normal` (`mesh_z x dual_r`); `HeatFlowField` добавляет `_pos` / `_neg` (upwind) | `FlowFactory::zero_flow`, `FlowFactory::horizontal_flow`, `ZFlowRateLog` | Используется в `SomeRatesFactory` и `HeatSolver` |
| `ZeroRatesFactory<Grid2D_t>` | `History/ZeroRatesFactory.hpp` | Интерфейс фабрики потоков без течения (`set_flow_field`, `get_spatial_JT_contribution()`, `get_heat_flow_in_axes*()`, `get_pressure_field()`) | Заглушка для режимов без закачки (`Q = 0`) | Используется в тепловых задачах без фильтрации |
| `JT_FieldFactory` | `Properties/JT_FieldFactory.hpp` | `create_spatial(rates_factory)` и `create_temporal(pressure_field)` для `PointGas` / `FieldGas` / `PhasePropertiesJT` | Выбор в `TemperatureField` через `std::conditional_t<is_same_v<Fluid_t, PointGas>, EmptyJT, CompressibleGasTempSolverFactory::JT<...>>` | См. также `EmptyJT` в `EquationView.hpp` |
| `History`, `Record`, `HistoryFactory` | `History/History.hpp`, `InjectorRegimes.hpp` | Поля `start_time`, `time_steps`, `z_ref`, `advance()`, `get_current_record()`, `size()`, `record_id()`; теги `Rate`, `Pressure`, `TimeStep`, `StartTime` | `InjectorRate`, `InjectorTemperature`, `BottomholePressure`, `SurfacePressure` (наследуют `StepPropertyGrid` + `AssertNonNegative`); режимы `InjectorRegimes::Type` (`FixedRate`, `FixedBottomHolePressure`, `FixedSurfacePressure`) | Собирается через `HistoryFactory` |

### 2.3. Фазы и термодинамика (`Injector/Model/Phases/`)

| Абстракция / База | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `SomeProperty`, `StationaryPhaseProperties`, `PhaseProperties`, `PhasePropertiesJT` | `Phases/PhaseProperties.hpp` | Скалярные свойства с `operator RealType()`; `PhasePropertiesJT` хранит `JT(T, P)` (из К/бар $\to$ К/Па через `* 1e-5`) и `adiabatic_factor(T, P) = (1 + JT * rho * cp) * adiabatic_weight` | `Water`, `WaterJT`, `Viscosity`, `Density`, `SpecificHeatCapacity`, `HeatConductivity`, `JouleThomson`, `AdiabaticExpansion` | Фабрика `Phases::FluidFactory::create_water` / `create_water_JT` (`FluidFactory.hpp`) |
| `PointTD::TDProperty`, `ColumnTD::TDProperty`, `FieldTD::TDProperty`, `ConstTD::TDProperty` | `Phases/ThermodynamicParameters.hpp` | Строгие обёртки температуры и давления в точке, столбце, 2D-поле и константе | `PointTD::{T, P}`, `ColumnTD::{T, P}`, `FieldTD::{T, P}`, `ConstTD::{T, P}` | Предотвращают перепутывание аргументов `(T, P)` vs `(P, T)` |
| `BaseGas<4 params>`, `Gas<8 params>` | `Phases/GasPhaseProperties.hpp` | `BaseGas`: `viscosity`, `density`, `specific_heat_capacity`, `heat_conductivity`; `Gas` добавляет `K`, `volumetric_heat_capacity`, `joule_thomson`, `adiabatic_factor` и `operator()` по `(T, P)` | `PhasePointProperties::PointGas` (`SomePhasePointProperty`, постоянные) и `PhaseFieldProperties::FieldGas` (`SomePhaseTableProperty`, билинейные таблицы CSV; `VolumetricHeatcapacity` – опечатка регистра `c` в имени структуры) | Фабрики `GasPointFactory`, `GasFieldFactory`, `TableLinearPropertyFactory` (`GasFactory.hpp`) |

### 2.4. Коллектор и конструкция скважины (`Injector/Model/Collector/`, `Injector/Model/Completion.hpp`)

| Абстракция / База | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `CoreSampleLogs<Grid1D_t>`, `HeatSolidLogs`, `HeatMediumLogs`, `Logs::Hydrodynamics::BaseHydrodynamics` | `Collector/SomeCollector.hpp` | Набор 1D каротажных кривых по слоям (`is_permeable`, `permeability`, `porosity`, `ext_pressure`, тепловые свойства скелета) | `LiquidLogs::Hydrodynamics::BaseHydrodynamics` (`LiquidCollector.hpp`, добавляет `medium_compressibility`), `GasLogs::Hydrodynamics::BaseHydrodynamics` (`GasCollector.hpp`) | Агрегируют `Logs` для передачи в свойства 2D |
| `CommonBaseRocksProps<Grid2D_t, Base_t>`, `HeatProps`, `HeatFaceProps` | `Collector/SomeCollector.hpp`, `LiquidCollector.hpp`, `GasCollector.hpp` | Отображают 1D логи на `Grid2D_Rocks_t` / полную `Grid2D_t`; `RocksFaceProps` интерполируют на внутренние грани | `LiquidProperties::Rocks::LiquidRocksProps` (`RocksProps`), `LiquidFaceProperties::Rocks::RocksFaceProps`, `GasProperties::Rocks::GasRocksProps` (`RocksProps`), `GasFaceProperties::Rocks::RocksFaceProps` | Используются полями давления и `Well*` |
| `CollectorDataFactory<Gas_t, Grid2D_Rocks_t>` | `Collector/SomeCollector.hpp` | Методы `fluid()`, `permeability_log()`, `porosity_log()`, `is_permeable_log()`, `ext_pressure_log()`, `permeability_face_area_axes2()` / `laplace_factor()` | Специализации: `PhasePropertiesJT` (LC), `PointGas` (GP), `FieldGas` (GP) | Инстанцируется в `Wrapper.cpp` / `GasWrapper.cpp` и передаётся в `SomeFluidField` |
| `BaseCollectorHeatDataFactory<Grid2D_t>`, `CollectorHeatDataFactory<Gas_t, Grid2D_t>` | `Collector/SomeCollector.hpp` | Теплоёмкость и теплопроводность по узлам и граням для `HeatSolver` | `CollectorHeatDataFactory<PointGas, Grid2D_t>`, `CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>` (для `FieldGas` используется базовый шаблон) | Передаётся в `Heat::TemperatureField` |
| `MediumProperties<Fluid_t, Grid2D_Rocks_t>` | `Collector/MediumProperties.hpp` | Специализации для `PointGas` (константа `K`) и `FieldGas` (зависит от `T`, `P`) | `MediumProperties<PhasePointProperties::PointGas, ...>`, `MediumProperties<PhaseFieldProperties::FieldGas, ...>` | Вспомогательный контейнер проницаемости и массовой подвижности |
| `Ring`, `VarRingSimple`, `VarRing`, `Casing<Ring_t>`, `ExtrudedCasing` | `Model/Completion.hpp`, `ExtrudedCasingFactory.hpp` | `MaterialType` (`Flow`, `Tube`, `Annulus`, `Column`, `Cement`); проверка соосности колец `is_tight_casing` | `FlowRing`, `TubeRing`, `AnnulusRing`, `ColumnRing`, `CementRing`; `ExtrudedRing`, `VarExtrudedRing` | Собирается через `FactoryVarRing` / `ExtrudedCasingFactory::create(Casing<Ring>, grid_z)` / `VarExtrudedCasingFactory` |

### 2.5. Гидродинамика и фабрики решателей (`Injector/Model/Hydrodynamic/`, `ReservoirProduction/`)

| Абстракция / База | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `SomeFluidField<CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>` | `Hydrodynamic/SomeFluidField.hpp` | Хранит ссылки на `overall_temperature`, `overall_pressure`, `P_prev`, `collector_data_factory`, `well`, `grid2D_rocks`; предоставляет `current_pressure()`, `delta_pressure()`, `set_time(...)` | `IncompressibleFluidField` (аналитика Дюпюи), `CompressibleFluidField` (LC, `Well_t::solver_type`), `GasHydrodynamic::CompressibleGasField` (GP, пересоздаёт солвер на шаге) | Использует `using Solver_t = typename Well_t::template solver_type<...>` |
| `CompressibleFluidSolver<Solver_t>` | `Hydrodynamic/Compressible/CompressibleFluidSolver.hpp`, `Gas/CompressibleGasSolver.hpp` | Обёртка над `ptr<Solver_t>`: `advance(tau)`, `get_state()`, `get_problem_matrix()`, `get_problem_rhs()` | `GasHydrodynamic::CompressibleGasSolver<Solver_t>` (алиас `CompressibleFluidSolver<Solver_t>`) | Создаётся фабриками из `ReservoirProduction/` |
| `SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>` | `Hydrodynamic/SomeRatesFactory.hpp` | Вычисляет потоки через грани (`axes1_as_face_normal`, `axes2_as_face_normal`), `HeatCapacityMultiplier`, `set_flow_field(t, t_step)`, `get_pressure_field()` | `IncompressibleRatesFactory`, `HorizontalRatesFactory`, `CompressibleRatesFactory`, `GasFaceProperties::CompressibleGasRatesFactory` (наследует `using Base::...`) | Передаётся как `rates_factory` в `SolverManagerGas` и `TemperatureField` |
| `CompressibleFluidSolverFactory` | `ReservoirProduction/CompressibleFluidSolverFactory.hpp` | Статические перегрузки `create_solver_ptr(well, fluid_field)` для трёх контролей LC + регуляризация `(1.0 - is_permeable)` | Перегрузки для `WellBottomHoleRateControl` (`WellRateControlSolver`), `WellBottomHolePressureControl` (`Solver`), `WellReservoirFlowProfileControl` (`Solver`) | Вызывается из `CompressibleFluidField` |
| `CompressibleGasSolverFactory` | `ReservoirProduction/CompressibleGasSolverFactory.hpp` | Вложенные `Capacity<Gas_t>` (`operator()(P)`, `D_DP(P)`, `init_capacity()`, диагональная регуляризация `+ (1.0 - is_permeable())`) и `Laplace<Gas_t>`; `Copy = delete`, `Move = default`; `create_solver_ptr(...)` | Инстанцируется с `Fluid_t = PointGas` или `FieldGas` и `Well_t::solver_type` (`SimpleIterationSolver`) | Вызывается на каждом шаге в `CompressibleGasField::set_pressure_field` |
| `Utils::Utils` | `ReservoirProduction/SolverUtils.hpp` | `make_corrected_capacity_term(is_permeable, grid2D_rocks)` | Утилита для регуляризации непроницаемых слоёв | Используется при инициализации ёмкостных членов |

### 2.6. Скважина, контроли и ЗКЦ (`Injector/Model/Well/`)

| Абстракция / База | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `IWellDesign` | `Model/Well/Well.hpp` | `is_permeable`, `is_perforated`, `RFP_weights`, `WFP_weights` (перенос ЗКЦ на `top_collector_cell_id()`); запрещает базовые `get_RFP`/`get_WFP` (`= delete`) | `Well_Explicit`, `Well_KH` (веса $k \cdot h$) | Передаётся как `CrossFlow_t` / часть конструкции скважины |
| `WellHoles`, `WellHolesFactory` | `Model/Well/WellHoles.hpp`, `WellFactory.hpp` | `tube_inner_radius < column_outer_radius < sandface_radius`, `get_stencils(r_min, r_max)` | `WellHolesFactory::create(Casing<VarRing>)` | Генерирует радиальные опорные узлы сетки |
| `CrossFlows`, `CrossFlowsHandler`, `SingleCrossFlow` | `Model/Well/CrossFlow.hpp` | Учёт ЗКЦ (`verticle_flux`), хранение параметров Адамова (`rho_s`, `rho_m`, `p_m`, `d`, `f`) | Базовый класс `CrossFlow_t` для `SomeWell` и `GasWells::SomeWell` | Подмешивается наследованием в `SomeWell` |
| `DefaultWellNumerics<added_vars>` | `Model/Well/DefaultWellNmerics.hpp` | `constexpr ptrdiff_t added_vars_count()` | `DefaultWellNumerics<0ll>` (`BHP`, `RFP`), `DefaultWellNumerics<1ll>` (`BHR`) | Используется в LC-контролях скважины |
| `Wells::SomeWell<...>` (LC) | `Model/Well/SomeWell.hpp` + `*Control.hpp` | Наследует `CrossFlow_t`; `Solution1D`, `SolutionPoint`; каждый контроль задаёт `hydro_bc_type`, `functor_type`, `grid_type`, `solver_type`, `hydro_bc` | `WellReservoirFlowProfileControl` (`RFP`, `Solver`), `WellBottomHolePressureControl` (`BHP`, `Solver`), `WellBottomHoleRateControl` (`BHR`, `WellRateControlSolver`) | ГУ в `BCFunctorBase` (`BotHolePresFunctorBC`, `BotHoleRateFunctorBC`, `RFPControlFunctorBC`) |
| `GasWells::SomeWell<...>` (GP) | `Model/Well/GasWell/SomeWell.hpp` + `*Control.hpp` | Наследует `CrossFlow_t`; `Solution1D`, `SolutionPoint`; каждый контроль задаёт `functor_type`, `pressure_bc_type`, `grid_type`, `solver_type`, `boundary_condition_factory(guess, added_unknowns_map)` | `WellReservoirFlowProfileControl` (`RFP`), `WellBHPControl` (**внимание:** имя класса – `WellBHPControl`, а не `WellBottomHolePressureControl`), `WellSurfaceRateControl` (BHR при пользовательских $(P_s, T_s)$), `WellSurfacePressureControl` (THP; не определяет `hydro_bc_type`, только `pressure_bc_type`) | Все 4 газовых контроля используют `SimpleIterationSolver` и `AdamovPressureFactory` (кроме особенностей BHP/RFP) |

### 2.7. Теплоперенос и решатели (`Injector/Model/Heat/`, `Injector/Solver/`)

| Абстракция / База | Файл | Контракт (требования / члены) | Конкретные реализации | Точка сборки / примечание |
|---|---|---|---|---|
| `GeneralBC`, `BCFunctorBase`, `BC_descriptor` | `Solver/BoundaryConditions.hpp` | `BoundaryCondition::Side` (`East`, `West`, `North`, `South`), `BCType` (`undef`, `first`, `second`, `third`); `BC_descriptor::BC_I`, `BC_II`, `BC_II_Newton`, `BC_III` | Тепловые ГУ: `Heat::HeatBC<Fieldfactory_t>` (`HeatBoundaryConditions.hpp`, выбирает `East` BC по знаку градиента давления); гидродинамические: `RFPControlBC`, `BotHolePresBC`, `BotHoleRateBC`, `BHPControlBC`, `SurfaceRateControlBC`, `SurfacePressureControlBC` | Унифицированный интерфейс ГУ для всех 2D решателей |
| `EmptyConvectionField`, `EmptyJT` | `Solver/EquationView.hpp` | Compile-time заглушки: `EmptyConvectionField` (тег), `EmptyJT` (`init(tau)`, `values() -> Zero(rows, cols)`) | Используются в `CompressibleFluidSolverFactory` (`EmptyConvectionField`) и `TemperatureField<..., PointGas, ...>` (`EmptyJT`) | Согласуются с `IJTComponent` из `cpp-style` |
| `EquationView<Coefs_t>`, `BaseSolverData`, `BaseNonlinearSolver` | `Solver/EquationView.hpp` | `EquationView` (`set_type_I`, `add_rhs_type_II`, `set_type_III`), `BaseSolverData` (`A`, `rhs`, `overall_guess`, `A_size >= field_size`), `BaseNonlinearSolver` (история `states`, `SparseLU`) | База для `SimpleIterationSolver` и `Heat::FullImplicit::FullImplicitSolver` | Инварианты для `SimpleIterationSolver` и `HeatSolver` |
| `TemporalTerm` | `Solver/CapacityTerm.hpp` | `Divide(tau)`, `divide_by_time_step(tau)` | Используется в линейных решателях (`FullImplicit::Solver`, `SplittingMethod::Solver`) | Содержит legacy `const_cast` (см. `BUG-002`) |
| `FullImplicit::Solver`, `WellRateControlSolver` | `Solver/FullImplicit/Solver.hpp`, `WellRateControlSolver.hpp` | `advance(tau)`, `save_state()`, `get_state()`; `WellRateControlSolver` добавляет уравнение на суммарный дебит ($P_{\mathrm{bh}}$) | Используются в `CompressibleFluidField` (LC) | `WellRateControlSolver` дублирует логику `Solver` (см. `DEBT-006`) |
| `IterativeSolvers::SimpleIterationSolver` | `Solver/FullImplicit/SimpleIterationSolver.hpp` | Принимает нелинейные `Capacity_t` и `Laplace_t` (требуются `operator()(P)`, `D_DP(P)`, `init_capacity()` / аналоги), `BC_t::added_unknowns()` | Используется во всех 4 контролях `GasWell` (`CompressibleGasField`) | Содержит затенение `template <typename Capacity_t>` (см. `DEBT-004`) |
| `SplittingMethod::{BaseSplit, SplitX, SplitY, Solver}` | `Solver/SplittingMethod/*.hpp` | 1D трёхдиагональные матрицы вдоль `R` (`SplitX`, `face_vals_axes2`) и `Z` (`SplitY`, `face_vals_axes1`) на базе `BaseSplit`; `advance(tau)` | Альтернативный ADI-решатель (`Выбор FullImplicit против SplittingMethod.md`) | Не используется в `GasProducer` (только `FullImplicit`) |
| `TemperatureField`, `HeatSolver`, `CompressibleGasTempSolverFactory` | `Model/Heat/*.hpp` | `TemperatureField::set_temperature_field(dt, record)`; `JT_t = std::conditional_t<..., EmptyJT, JT<...>>`; `Heat::FullImplicit::{NonlinearTemporalTerm, NonlinearLaplaceTerm, NonlinearConvectionTerm, FullImplicitSolver}` | `CompressibleGasTempSolverFactory::create_solver_ptr(...)` с `if constexpr (is_same_v<JT_t, EmptyJT>)` | Обслуживает и LC (`PhasePropertiesJT`), и GP (`PointGas`/`FieldGas`) |
| `InitialCondition`, `FunctorIC`, `ICFactory`, `State1D`, `State2D` | `Solver/InitialCondition.hpp`, `State1D.hpp`, `State2D.hpp` | `ICFactory(t0, grid, ext_pressure)` заполняет `State2D` через `FunctorIC : ICFunctorBase` | Используется в `CompressibleFluidSolverFactory` и тестах | Базовые контейнеры состояний решателей |

---

## 3. Практические рецепты расширения («Как правильно добавить X»)

1. **Новый контроль скважины (LC или GP):**
   - Определить классы `NewControlFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase` и `NewControlBC : public BoundaryConditions::GeneralBC` (для GP задать `added_unknowns()`, если вводятся дополнительные неизвестные).
   - Создать класс скважины, наследующий `Wells::SomeWell<...>` (плюс `DefaultWellNumerics<N>`) или `GasWells::SomeWell<...>`, и объявить обязательные алиасы: `functor_type`, `pressure_bc_type` / `hydro_bc_type`, `grid_type`, `solver_type<G, C, L, B>`.
   - Для LC добавить перегрузку `CompressibleFluidSolverFactory::create_solver_ptr(...)` в `ReservoirProduction/CompressibleFluidSolverFactory.hpp`; для GP реализовать `boundary_condition_factory(guess, added_unknowns_map)` (совместимо с `SimpleIterationSolver`).
   - Подключить в JSON-разборе (`Wrapper.cpp` / `GasWrapper.cpp`) и добавить Catch2-тест в `tests/` по `cpp-style/references/testing-cpp.md`. **Не копировать** целиком `Solver.hpp` / `WellRateControlSolver.hpp` (правило композиции `eigen-and-numerics.md#L66`).

2. **Новую модель флюида / термодинамики:**
   - Определить тип свойств по контракту `BaseGas` / `Gas` (`GasPhaseProperties.hpp`) или `PhasePropertiesJT` (`PhaseProperties.hpp`), согласовав строгие типы `PointTD::T`/`PointTD::P` и перевод единиц (например, К/бар $\to$ К/Па для `JouleThomson`).
   - Добавить специализацию `CollectorDataFactory<NewFluid_t, Grid2D_Rocks_t>` (и при необходимости `CollectorHeatDataFactory<NewFluid_t, Grid2D_t>` в `SomeCollector.hpp` и `MediumProperties<NewFluid_t, Grid2D_Rocks_t>`).
   - Проверить выбор JT-члена в `TemperatureField.hpp` (`using JT_t = std::conditional_t<...>`) и `CompressibleGasTempSolverFactory::create_solver_ptr` (`if constexpr`, либо концепт `IJTComponent`).
   - Зафиксировать физический/аналитический предел в Catch2 (например, $T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$, $1 + \rho c_p \varepsilon_I = \rho c_p \eta_S$).

3. **Новый решатель или граничное условие:**
   - Наследовать `BaseNonlinearSolver` / `BaseSolverData` и использовать `EquationView` для модификации строк разреженной матрицы `A` и `rhs`.
   - Соблюдать `Copy = delete`, `Move = default` для тяжёлых операторов/решателей, кэшировать `Eigen::SparseLU` (`analyzePattern` один раз при постоянном портрете), сохранять диагональную регуляризацию `(1.0 - is_permeable())` и проверять конечность/ошибки через исключения (`Release`-безопасность).
   - **Запрещено** использовать `dynamic_cast`, `const_cast` для записи в `const`-поля и `using namespace` в `.hpp`.

4. **Новый измельчитель сетки (`GridRefiner`):**
   - Для 1D вертикальных или общих осей реализовать структуру с перегрузками `refine(const GridDualStencils&)`, `refine(const DualNodesContainer&)`, `refine(const std::vector<RealType>&) -> DualNodesContainer` (по образцу `EmptyRefiner` / `RefinerVerticle`).
   - Для радиальных сеток на базе скважины унаследовать `AbstractRefinerRadial` (`Grids/GridRefiners.hpp`) и переопределить `refine(const std::vector<RealType>& r_stencils) const noexcept override`.
   - Проверить совместимость с `Grids::Factory::create_axes<CoordinateType_t>(refiner, stencils)` и знаковыми индексами `Eigen::Index`.

---

## 4. Открытые архитектурные долги (legacy anti-patterns – не копировать)

При проектировании новых задач по `plan-task` и аудите по `audit-plan` запрещено тиражировать следующие известные дефекты (зарегистрированы в `vault/roadmap/`):
- **`BUG-002`:** 33 случая `const_cast` для мутации `const`-полей в 11 файлах `Injector/` (в т.ч. `CapacityTerm.hpp#L67`, `SimpleIterationSolver.hpp#L57`, `CrossFlow.hpp#L75`, `ThermodynamicParameters.hpp`). В новом коде использовать приватные изменяемые поля и `const`-геттеры.
- **`DEBT-002`:** в `Grids/Defines.h#L196` `cptr<T>` пока тождественен `std::shared_ptr<T>` без `const`. В новом коде передавать `cptr<const T>` либо невладеющий `const T&` с документированием времени жизни.
- **`DEBT-003`:** `Completion.hpp`, `LowCompressible/Wrapper.cpp#L43-L59` и `GasProducer/GasWrapper.cpp#L48-L60` включают `<tests/includes/...>`. Новые модули `Injector/` и обёрток не должны ссылаться на `tests/`.
- **`DEBT-004`:** затенение имени шаблонного параметра в конструкторах `SimpleIterationSolver.hpp#L50` и неиспользуемое поле `lu` при локальном `SparseLU` в `Solver.hpp`.
- **`DEBT-005`:** `using namespace` в ряде старых `.hpp` (`Completion.hpp`, `SomeCollector.hpp`, `ExtrudedCasingFactory.hpp`, `GasFactory.hpp`) и глобальные `using VR`/`json` в `Wrapper.h` / `GasWrapper.h`.
- **`DEBT-006`:** монолитные заголовки 900–1959 строк (`SomeCollector.hpp`, `Completion.hpp`, `LogsFactory.hpp`, `Logs.hpp`, `GasPhaseProperties.hpp`) и дублирование кода в `Solver.hpp` / `WellRateControlSolver.hpp`. Новые заголовки держать в пределах 300–400 строк, общую сборку СЛАУ выносить в композицию.
- **`DEBT-007`:** использование `assert` вместо исключений для внешних входов (JSON/CSV/DLL), `tau <= 0` и проверок конечности (вырезаются в `Release`).
