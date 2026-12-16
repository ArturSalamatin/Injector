---
tags: [черновик, план, TOOL, architecture, plan-task, audit-plan, cpp-style]
date: 2026-12-16
status: черновик
source: сессия 2026-12-16
branch: tool/tool-002/architecture-map-planning-integration
base: project-setup
priority: P1
labels: [tool, docs, tools]
related: [TOOL-001]
---

# Черновик TOOL-002: Карта архитектуры C++20, интеграция в plan-task/audit-plan и очистка чужих следов

## Метаданные задачи
- **Канонический заголовок:** `TOOL-002: Карта архитектуры (абстракции и реализации), интеграция cpp-style в plan-task/audit-plan и очистка чужих следов`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `tool/tool-002/architecture-map-planning-integration`
- **Метки GitHub:** `[tool, docs, tools]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** После создания навыка `cpp-style` и чекера `check_cpp_style.py` (`TOOL-001`, коммиты `faa8bd8`, `9645323`, `e463e2b`, `0ba7b02`) проведён аудит описания архитектуры проекта в `AGENTS.md`, `.agents/project/`, `vault/atlas/` и навыков планирования/аудита (`plan-task`, `audit-plan`). Выявлено:
  1. Нигде нет исчерпывающей карты «абстрактный шаблон / базовый класс / интерфейс / тег $\leftrightarrow$ конкретные реализации $\leftrightarrow$ контракт (методы, `using`, концепты) $\leftrightarrow$ точки сборки в фабриках и обёртках».
  2. Навыки `plan-task` и `audit-plan` ссылаются на `vault/atlas/` и `models-and-notation.md` формально, но не требуют анализа точек расширения архитектуры при постановке новых задач и вообще не учитывают `cpp-style` и `check_cpp_style.py`.
  3. В справочниках `plan-task` (особенно `type-bug.md`, `type-debt.md`, `type-val.md`, `common.md`) обнаружены рудименты из другого проекта («специальность 1.1.9», «плёнки», `Bi_m`, `Draft/`, «положениях на защиту», опечатки).
- **Входит в задачу (In-scope):**
  1. Создание актуальной машинно-ориентированной карты архитектуры `.agents/project/architecture-map.md` по реальным заголовкам `Injector/`, `LowCompressible/`, `GasProducer/` (с полным разбором всех абстракций, конкретных реализаций, контрактов и сценариев расширения).
  2. Актуализация обзорных заметок `vault/atlas/` (приведение в соответствие текущему коду и перекрёстная привязка к `.agents/project/architecture-map.md`).
  3. Интеграция `architecture-map.md` и `cpp-style` (включая `check_cpp_style.py`) в `plan-task` (`SKILL.md`, `references/common.md`, `type-feat.md`, `type-debt.md`, `type-bug.md`, `type-res.md`, `type-val.md`), `audit-plan` (`SKILL.md`, `references/dimensions.md`, `references/checklists.md`) и `.agents/agents/plan-auditor/agent.md` (если нужно), а также добавление краткой ссылки в `AGENTS.md` (с контролем лимита 24 000 байт).
  4. Вычистка чужих предметных следов и опечаток в `plan-task/references/` (список зафиксирован в §1.1).
- **Не входит (Out-of-scope):**
  - Изменение C++-кода ядра `Injector/`, `LowCompressible/`, `GasProducer/` и тестов `tests/` (архитектурный рефакторинг уже вынесен в `BUG-002` и `DEBT-002`–`DEBT-007`).
  - Создание/правка `scientific-style` или LaTeX-документов `reports/`, `plans-2027/`.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` – (улучшает качество планирования последующих `FEAT-*`, `BUG-002`, `DEBT-002`–`DEBT-007`)
  - `Зависит от:` `TOOL-001` (реализована; `.agents/skills/cpp-style/` и `.agents/scripts/check_cpp_style.py` уже в `project-setup`)

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)

#### А. Текущее описание архитектуры в проекте и его пробелы
1. `AGENTS.md` (текущий размер на диске: **17 744 байта** при лимите 24 000 байт – есть ~6 256 байт запаса):
   - содержит таблицу каталогов и 5 коротких буллетов `Key Architectural Invariants` (header-only `Injector/`, `GridNodeValues2D`, `cptr<T>`, запрет `dynamic_cast`, `std::conditional_t` на примере `EmptyJT`/`FullJT`, 4 границы тепла `West`/`East`/`South`/`North`), ссылаясь на `.agents/project/models-and-notation.md` и `vault/atlas/`.
2. `.agents/project/models-and-notation.md` (58 строк):
   - раздел 1–3 (`L7-L44`): физические модели `M.1 LowCompressible`, `M.2 GasProducer`, `M.3 Incompressible`, области и критические знаки/единицы;
   - раздел 4 (`L48-L58`, `C++20 Template & Factory Mapping`): 7-строчная таблица соответствия «подсистема $\to$ файлы $\to$ ключевые типы» (`StructuredCylinderGrid2DAxisymmetric`, `CollectorDataFactory`, `SomeFluidField`, `SomeWell`, `FullImplicitSolver`, `TemperatureField`, `GridNodeValues2D`).
   - **Пробел:** отсутствуют сами контракты шаблонов/интерфейсов, перечень всех конкретных реализаций и правила подключения новых реализаций.
3. `vault/atlas/` (7 заметок от `2026-04-22`):
   - `Архитектура проекта — модульная FVM-библиотека на C++20.md` (57 строк): обзор слоёв `GasWrapper/Wrapper -> SolverManager -> Model -> Grids/Properties`.
   - `Model — коллектор, скважина, тепло, гидродинамика, фазы.md` (141 строка): краткие списки `SomeFluidField` (3 подкласса), 3 специализации `CollectorDataFactory`, `TemperatureField`, 4 контроля газа и 3 контроля жидкости.
   - `Solvers — FullImplicit и SplittingMethod.md` (78 строк): краткое описание `FullImplicit::Solver`, упоминание `SimpleIterationSolver.hpp` и `WellRateControlSolver.hpp`, схема `SplittingMethod::Solver` (`BaseSplit`, `SplitX`, `SplitY`) и `GeneralBC`.
   - Прочие заметки в `vault/atlas/`: `Grids — 1D и 2D структурированные сетки.md`, `Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP.md`, `Структура директорий и ключевые модули.md`.
   - **Пробел:** обзорны, датированы `2026-04-22`, не содержат точных контрактов расширения (`BCFunctorBase`, `EmptyConvectionField`, `EmptyJT`, `SomeRatesFactory`, `GridRefiner`, `History`, `EquationView`, `NonlinearTemporalTerm`/`NonlinearLaplaceTerm`), а также не описывают связку с `GasWrapper.cpp` / `Wrapper.cpp` (включая временную зависимость от `tests/includes/`, зафиксированную в `DEBT-003`).

#### Б. Проверенные в сессии шаблоны, базы, теги и конкретные реализации `Injector/`
Прямым чтением файлов в ходе сессий `TOOL-001` и `TOOL-002` подтверждены следующие узлы архитектуры:
- `Injector/Grids/CoordinateSystem.hpp` (`L35-L125`):
  - базовые шаблоны систем координат `CoordinateSystem2D<Axes1_t, Axes2_t>`, `CoordinateSystem3D<Axes1_t, Axes2_t, Axes3_t>`;
  - конкретные реализации: `Cartesian2DCoordinates`, `CylinderCoordinates`, `Cartesian3DCoordinates`;
  - теги осей `CoordinateTypes::{X, Y, Z, R_CylCoord}`;
  - C++20-концепт `GPN::Grids::IStructuredGrid2D` (`L119-L124`, требует `Axes1`, `Axes2`, `Dim()`).
- `Injector/Grids/CoordinateTypes.h` (`L32-L150+`):
  - база `GeneralCoordinate` (`dual_steps`, `mesh_steps`) $\to$ конкретные геометрии (подтверждена `CartesianCoordinate`; остальные проверить в `/plan-task`).
- `Injector/Grids/Grids2D.hpp` (`L42-L100+`):
  - шаблон `StructuredGrid2D<CoordinateSystem_t>` (ограничен `requires IStructuredGrid2D<CoordinateSystem_t>`), специализации `StructuredCylinderGrid2DAxisymmetric`, `StructuredXYGrid2D`, фабрика `CylinderGridFactory`.
- `Injector/Properties/PhysicalField.hpp` (`L36-L100+`):
  - шаблон `Field<Grid2D_t>` с `static_assert` на `Dim() == 2` и `Axes1 == Z`; фабрика `FieldFactory`.
- `Injector/Properties/Logs.hpp` (`L27-L100+`) и `LogsFactory.hpp` (`L34-L100+`):
  - базовые контейнеры `InterpolatedDataContainer : private StepPropertyContainer`, `StepProperty`, `StepPropertyGrid`;
  - фабрики каротажей (`IsPermeableFactory`, `IsGhostLayerFactory` и др.).
- `Injector/Properties/JT_FieldFactory.hpp` (`L26-L120+`) и `Injector/Solver/EquationView.hpp` (`L35-L100+`):
  - compile-time теги и заглушки: `EmptyConvectionField`, `EmptyJT` (`init(tau)`, `values()`);
  - `EquationView<Coefs_t>` для унифицированной модификации строк `SpMatrix` при применении ГУ;
  - `JT_FieldFactory::create_spatial` / `create_temporal`.
- `Injector/Model/Phases/ThermodynamicParameters.hpp` (`L18-L100+`) и `GasPhaseProperties.hpp` (`L31-L100+`):
  - обёртки термодинамических точек/профилей/полей `PointTD::{T, P}`, `ColumnTD`, `FieldTD`, `ConstTD`;
  - базовый `BaseGas<4 params>` $\to$ `Gas<8 params>` $\to$ режимы `PhasePointProperties::PointGas` и `PhaseFieldProperties::FieldGas`.
- `Injector/Model/Collector/SomeCollector.hpp` (`L33-L100+`) и `GasCollector.hpp` (`L27-L100+`):
  - `IsPermeableLog`, `CoreSampleLogs<Grid1D_t>`, `CommonBaseRocksProps<Grid2D_t, Base_t>` $\to$ `GasProperties::Rocks::GasRocksProps<Grid2D_t, Base_t>` (и псевдоним `RocksProps<Grid2D_t>`), аналогично для жидкости (`LiquidCollector.hpp` – уточнить в `/plan-task`).
- `Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp` (`L46-L100`) и `CompressibleGasSolverFactory.hpp` (`L27-L100`):
  - наследование `CompressibleGasRatesFactory : public FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>` с `using Base = ...; using Base::...;`;
  - вложенные нелинейные операторы `CompressibleGasSolverFactory::{Capacity<Gas_t>, Laplace<...>}` (методы `operator()(P)`, `D_DP(P)`, `init_capacity()`, диагональная регуляризация `+ (1.0 - is_permeable())`, `Copy = delete`, `Move = default`).
- `Injector/Model/Well/WellFactory.hpp`, `CrossFlow.hpp`, `WellBottomHolePressureControl.hpp`, `WellBottomHoleRateControl.hpp`, `GasWell/WellSurfaceRateControl.hpp`:
  - базовый полиморфный интерфейс ГУ: `BoundaryConditions::GeneralBC::BCFunctorBase` (`BoundaryConditions.hpp#L61-L100+`), возвращающий `BC_descriptor` (`BC_I`, `BC_II`, `BC_II_Newton`, `BC_III`);
  - конкретные реализации BC-функторов (`BotHolePresFunctorBC`, `BotHoleRateFunctorBC`, `SurfaceRateFunctorBC`, ...).
- `Injector/Solver/FullImplicit/Solver.hpp`, `WellRateControlSolver.hpp`, `SimpleIterationSolver.hpp`, `Injector/Model/Heat/HeatSolver.hpp`, `Injector/Solver/SplittingMethod/BaseSplit.hpp`, `SplitX.hpp`:
  - базовые/общие шаблоны решателей: `FullImplicit::Solver<Grid2D_t, Capacity_t, ConvectionTermFactory_t, BC_t>`, `WellRateControlSolver` (копия с доп. неизвестным $P_{\mathrm{bot}}$), `SimpleIterationSolver` (`NonlinearTemporalTerm`, `NonlinearLaplaceTerm`), `Heat::NonlinearTemporalTerm`, `SplittingMethod::BaseSplit` $\to$ `SplitX`, `SplitY`.
- `Injector/History/History.hpp` (`L35-L100`):
  - тонкие обёртки над `StepPropertyGrid` (`InjectorRate`, `InjectorTemperature`, `BottomholePressure`, `SurfacePressure`) + приватное наследование валидатора `AssertNonNegative`.

#### В. Пробелы в `plan-task` / `audit-plan` и найденные чужие следы (Grep подтверждён)
1. **Отсутствие `cpp-style` и архитектурной матрицы в планировании и аудите:**
   - В `plan-task/SKILL.md` (`L65`), `type-feat.md` (`L11, L23-L24, L42, L85`), `type-debt.md` (`L43-L46`), `type-bug.md` (`L24`), `audit-plan/SKILL.md` (`L88`), `audit-plan/references/dimensions.md` (`L40`) нет ни одной ссылки на `.agents/skills/cpp-style/SKILL.md` и `.agents/scripts/check_cpp_style.py`.
   - В `plan-task/references/common.md` (`L17`) есть упоминание `check_cpp_style.py` только в контексте проверки самой инфраструктуры (слой 5), но нет в слое 1 (`Ядро и бинарники`) и в Фазе 4 (самоконтроль).
   - Нигде в `plan-task` (`type-feat.md`, `type-debt.md`) и `audit-plan/references/dimensions.md` не сформулирован обязательный гейт архитектурного проектирования: какую именно существующую абстракцию/шаблон/концепт расширяет задача, какие конкретные реализации выступают образцом, и какие точки сборки (`*Factory`, `SolverManager`, `Wrapper`/`GasWrapper`) затрагиваются.
2. **Подтверждённые чужие следы и опечатки в `plan-task/references/`:**
   - `.agents/skills/plan-task/references/common.md:80`: `checklist: <пункт чеклиста защиты или null>` (от диссертации/защиты).
   - `.agents/skills/plan-task/references/type-bug.md:21`: ссылки на несуществующие колонки `(**Где**, **Что не так**, **Приоритет к защите**, **Подробности**)` вместо реальных 7 табличных колонок `известные баги.md` (`ID | Название | Приоритет | Статус | План | Ветка | Описание`).
   - `.agents/skills/plan-task/references/type-bug.md:43`: `## 3. Пять архетипов ошибок (специальность 1.1.9)` (чужой шифр специальности).
   - `.agents/skills/plan-task/references/type-bug.md:47`: `бесконечная интенсивность внешнего массообмена $\mathrm{Bi}_m \to \infty$, поршневое вытеснение при числе Пекле $\mathrm{Pe} \to \infty$, вырождение в монодисперсный слой при $\sigma \to 0$, классическая модель при $M \to \infty$` (примеры из модели плёночной экстракции, а не из `InjectorGPN`).
   - `.agents/skills/plan-task/references/type-bug.md:54`: `($\varepsilon$ как толщина плёнки и малый параметр)` (то же).
   - `.agents/skills/plan-task/references/type-bug.md:102`: аналогичные пределы в чеклисте подводных камней (`$M \to \infty$, $\mathrm{Bi}_m \to \infty$, $\mathrm{Pe} \to \infty$, $\sigma \to 0$`).
   - `.agents/skills/plan-task/references/type-bug.md:106,118`: «положениях на защиту» / «аннотация и выводы».
   - `.agents/skills/plan-task/references/type-debt.md:11`: ссылка на чужую папку `Draft/`.
   - `.agents/skills/plan-task/references/type-val.md:103`: `итог отражён в главе, выводах, выводы рукописи, положениях на защиту и аннотация и выводые.` (чужой контекст диссертации + опечатка `выводые`).

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
1. **Недочитанные файлы `Injector/` для полноты `architecture-map.md`:** в текущей сессии не читались (нужно прочитать ключевые срезы на этапе планирования/реализации `TOOL-002`):
   - `Injector/Grids/Grids1D.hpp`, `ConcreteGrids.hpp`, `GridsFactory.hpp`, `GridRefiners.hpp`, `Map/Grids1DMap.hpp`, `Map/Grids2DMap.hpp`;
   - `Injector/Properties/Factory.hpp`, `FlowField.hpp`, `FaceProperties.hpp`;
   - `Injector/Model/Phases/PhaseProperties.hpp`, `FluidFactory.hpp`, `GasFactory.hpp`;
   - `Injector/Model/Collector/LiquidCollector.hpp`, `MediumProperties.hpp`;
   - `Injector/Model/Hydrodynamic/SomeFluidField.hpp`, `SomeRatesFactory.hpp`, `Incompressible/*`, `Compressible/CompressibleFluid.hpp`, `CompressibleFluidSolver.hpp`, `CompressibleRatesFactory.hpp`, `Compressible/Gas/CompressibleGasFluid.hpp`;
   - `Injector/Model/ReservoirProduction/CompressibleFluidSolverFactory.hpp`, `SolverUtils.hpp`;
   - `Injector/Model/Well/Well.hpp`, `WellHoles.hpp`, `WellReservoirFlowProfileControl.hpp`, `GasWell/WellBottomHolePressureControl.hpp`, `GasWell/WellReservoirFlowProfileControl.hpp`, `GasWell/WellSurfacePressureControl.hpp`;
   - `Injector/Model/Heat/TemperatureField.hpp`, `HeatBoundaryConditions.hpp`, `CompressibleGasTempSolverFactory.hpp`;
   - `Injector/Solver/SolverManager.hpp`, `InitialCondition.hpp`, `SplittingMethod/Solver.hpp`, `SplittingMethod/SplitY.hpp`;
   - `Injector/History/InjectorRegimes.hpp`, `TemporalGrid.hpp`, `ZeroRatesFactory.hpp`;
   - `Injector/Model/ExtrudedCasingFactory.hpp`, `InjectorUser/` (что находится в этом каталоге).
2. **Остаточные чужие следы в остальных справочниках:** Grep по `type-feat.md`, `type-res.md`, `type-val.md`, `common.md`, `audit-plan/` с более широким набором ключевых слов («диссертац», «автореферат», «защита», «положения», «глава») – проверить на этапе планирования, чтобы за один проход вычистить все артефакты из всех файлов `plan-task` и `audit-plan`.
3. **Заметки `vault/atlas/` кроме трёх прочитанных:** проверить актуальность `Grids — 1D и 2D структурированные сетки.md`, `Структура директорий и ключевые модули.md`, `Стек технологий — ...md` и `GasWrapper`/`Wrapper` заметок (упомянутых в ссылках).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Справочник `.agents/project/architecture-map.md` + интеграция в `plan-task`/`audit-plan` + обновление `vault/atlas/`** | Единый машинно-ориентированный контракт «абстракции $\leftrightarrow$ реализации $\leftrightarrow$ точки сборки» рядом с `models-and-notation.md`, краткая ссылка из `AGENTS.md`, встраивание в `plan-task`/`audit-plan`, чистка чужих следов | Обслуживает сразу все процессы (`plan-task`, `audit-plan`, `implement`), не раздувает `AGENTS.md` (остаётся в пределах лимита 24 000 Б) и не застревает в `cpp-style` | **Выбран** (решение автора 2026-12-16) |
| **2. Поместить карту архитектуры внутрь `.agents/skills/cpp-style/references/`** | Дополнительный справочник внутри навыка стиля | Хуже обнаруживается на этапе планирования физических/архитектурных задач, дублирует `models-and-notation.md` | Отклонён (решение автора 2026-12-16) |
| **3. Вписать полную карту модулей прямо в `AGENTS.md`** | Расширение корневого контракта | Раздувает `AGENTS.md` (риск превышения лимита 24 000 Б и роста контекста в каждом чате, включая LaTeX/литературу) | Отклонён |

### Отброшенные гипотезы и тупиковые пути
- Вносить правки в `plan-task`/`audit-plan` «в лоб» без отдельного `TOOL`-цикла отклонено пользователем: изменения оформляются по полному процессу (`TOOL-002` $\to$ `/plan-task` $\to$ `/implement`) с одновременной зачисткой чужих предметных следов.

### Ограничения и критерии приёмки от автора
1. **Единый источник истины без выдумывания:** каждый класс, шаблонный параметр, метод и путь в `.agents/project/architecture-map.md` должен быть подтверждён прямым чтением `.hpp` файлов репозитория (строго по правилу `AGENTS.md`).
2. **Лимит `AGENTS.md`:** итоговый размер `AGENTS.md` обязан оставаться $\le 24\,000$ байт (сейчас 17 744 Б).
3. **Оформление `TOOL-002` по режиму 3 / режиму 2 (`type-debt.md`):** если правятся только `.md` в `.agents/` и `vault/`, действует Режим 3 (`Регресс: не нужен`, но обязателен цикл `plan-auditor` минимум 2 раунда для изменений `.agents/`, согласно `plan-task/SKILL.md#L142` и `audit-plan/references/checklists.md#L17`).
4. **Типографика:** строго среднее тире `–` (`U+2013`), ноль символов длинного тире (`U+2014`); термины по `vault/knowledge/glossary.md`.

## 3. Архитектура выбранного решения

1. **Создать `.agents/project/architecture-map.md`** со структурой:
   - Слои и поток сборки модели (от JSON/`Wrapper`/`GasWrapper` до `SolverManager` и `Injector/`).
   - Сводная матрица «Абстракция / Базовый шаблон / Интерфейс / Тег $\to$ Файл $\to$ Контракт (требуемые методы/типы/концепты) $\to$ Конкретные реализации $\to$ Точки регистрации/сборки» по всем доменам:
     1. `Grids` (`CoordinateSystem2D/3D`, `GeneralCoordinate`, `GridRefiner`, `AxesGrid`, `StructuredGrid2D`, `Grid2DMap`);
     2. `Properties` & `History` (`Field`, `StepProperty`, `StepPropertyGrid`, `FaceProperties`, `FlowField`, `JT_FieldFactory`, `History`, `InjectorRegimes`);
     3. `Model/Phases` (`PointTD`/`ColumnTD`/`FieldTD`, `BaseGas`/`Gas`, `PointGas` vs `FieldGas`, `PhaseProperties`);
     4. `Model/Collector` & `Completion` (`CoreSampleLogs`, `CommonBaseRocksProps`, `CollectorDataFactory`, `CollectorHeatDataFactory`, `ExtrudedCasingFactory`);
     5. `Model/Hydrodynamic` & `ReservoirProduction` (`SomeFluidField`, `SomeRatesFactory`, `Capacity`/`Laplace` фабрики, `Incompressible`/`Compressible`/`Gas`);
     6. `Model/Well` (`SomeWell`, `BCFunctorBase`, контроли жидкости и газа RFP/BHP/BHR/THP, `CrossFlow`, `AdamovPressureFactory`);
     7. `Model/Heat` & `Solver` (`TemperatureField`, `HeatSolver`, `FullImplicit::Solver`, `SimpleIterationSolver`, `WellRateControlSolver`, `SplittingMethod::Solver` + `BaseSplit`/`SplitX`/`SplitY`, `EquationView`, `BoundaryConditions`, `EmptyConvectionField`/`EmptyJT`, `SolverManager`).
   - **Практические рецепты расширения («Как правильно добавить X»):** (а) новый контроль скважины, (б) новую модель флюида/термодинамики, (в) новый решатель или ГУ, (г) новый сгуститель сетки `GridRefiner`.
   - **Открытые архитектурные долги (краткие ссылки на `BUG-002`, `DEBT-002`–`DEBT-007`)**, чтобы планировщик не копировал legacy-костыли (например, зависимость `Wrapper` от `tests/includes/`, копипаст `WellRateControlSolver`).
2. **Обновить `AGENTS.md`:** добавить компактную ссылку на `.agents/project/architecture-map.md` (в разделе `Key Architectural Invariants` / `When Uncertain`), проверив размер $\le 24\,000$ Б.
3. **Обновить `vault/atlas/`:** синхронизировать заметки (`Архитектура проекта`, `Model`, `Solvers`, и при необходимости `Grids`, `Структура директорий`), устранить расхождения с текущим кодом и сослаться на `.agents/project/architecture-map.md`.
4. **Обновить `plan-task`:**
   - `SKILL.md`: добавить в Фазу 1 (`1.2` / `1.5`) и Фазу 2 обязательное чтение `.agents/project/architecture-map.md` и релевантного раздела `.agents/skills/cpp-style/SKILL.md` для всех задач по C++/CMake.
   - `references/common.md`: добавить в слой 1 (`Ядро и бинарники`) и Фазу 4 (3 раунда самоконтроля) ссылку на `cpp-style`, `architecture-map.md` и `python .agents/scripts/check_cpp_style.py --diff`; убрать чужое упоминание `checklist: <пункт чеклиста защиты или null>` на `L80`.
   - `references/type-feat.md`: добавить в Фазу 1–2 и Таблицу 2.2 обязательный архитектурный анализ («какая абстракция/шаблон расширяется, какие реализации взяты за образец, соблюдение контракта, какие фабрики/`Wrapper` обновляются») и сверку с `cpp-style`.
   - `references/type-debt.md`: добавить в Подтипы 1–2 проверку по `architecture-map.md` и `cpp-style` (`check_cpp_style.py`), заменить чужое `Draft/` на `L11`.
   - `references/type-bug.md`: вычистить чужие следы (`1.1.9`, «плёнки», `Bi_m`, `M \to \infty`, `Pe \to \infty`, `\sigma \to 0`, «Приоритет к защите», «положения на защиту»), заменить примеры предельных переходов на реальные для `InjectorGPN` (идеальный газ $T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$, нулевой дебит $Q_s = 0 \Rightarrow$ гидростатика/геотерма, вырождение в `LowCompressible` / `PointGas`, непроницаемые слои) и добавить сверку с `architecture-map.md`/`cpp-style`.
   - `references/type-val.md`, `type-res.md`: вычистить опечатку/чужие следы (`L103` в `type-val.md` «в главе, выводах, положениях на защиту и аннотация и выводые» и проверить остальное).
5. **Обновить `audit-plan`:**
   - `SKILL.md` и `references/dimensions.md`: в Измерении 0/1B/2 добавить проверку архитектурного встраивания (план расширяет существующую абстракцию из `architecture-map.md`, а не дублирует её) и соответствия блоков «Стало» правилам `cpp-style` (без `const_cast`, `using namespace` в `.hpp`, `tests/includes/` в ядре/DLL, `1ull` с `Eigen::Index`).
   - `references/checklists.md`: добавить в живой прогон (при наличии C++ в плане) запуск `check_cpp_style.py` для проверяемых/новых файлов (если применимо).

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Риск 1 (выдумывание контрактов по именам файлов):** нельзя описывать методы и шаблонные параметры `SomeFluidField`, `SomeWell`, `TemperatureField`, `SolverManager` по памяти или по старым заметкам `vault/atlas/` – при планировании/реализации обязательно прочитать реальные заголовки.
- **Риск 2 (цикл аудита для `TOOL`):** согласно `plan-task/SKILL.md#L142` и `audit-plan/references/checklists.md#L17`, план, изменяющий `.agents/`, должен пройти **минимум 2 раунда** `plan-auditor` до вердикта ✅.
- **Риск 3 (не трогать `cpp-style` без нужды / синхронизация с `cpp-style`):** проверить, что термины и контракты в `architecture-map.md` (особенно `cptr<const T>`, `EmptyJT`, `IGrid2D`, `INonlinearTerm`, `IJTComponent`) полностью согласованы с `.agents/skills/cpp-style/references/templates-and-ownership.md` и `eigen-and-numerics.md`.
- **Проверки для этапа `/plan-task` и `/implement`:**
  - `python .agents/skills/audit-plan/scripts/check_plan_integrity.py` (`rc = 0`);
  - проверка размера `AGENTS.md`: `(Get-Item AGENTS.md).Length -le 24000`;
  - поиск запрещённых остатков и длинного тире по изменённым файлам `.agents/` и `vault/atlas/`: `Select-String ... -Pattern "\u2014|1\.1\.9|плёнк|Bi_m|Draft/|выводые"` (должен вернуть 0 совпадений);
  - проверка валидности всех относительных ссылок и wiki-ссылок `[[...]]` в обновлённых `.md`.

**GitHub issue:** [#113](https://github.com/ArturSalamatin/Injector/issues/113)
