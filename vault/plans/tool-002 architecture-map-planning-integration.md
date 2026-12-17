---
tags: [план, TOOL, Инструменты, architecture-map, cpp-style]
date: 2026-12-16
issue: TOOL-002
github: 113
branch: tool/tool-002/architecture-map-planning-integration
base: project-setup
status: реализован
merged: 0cbaf88 (2026-12-17)
worktree: .worktrees/tool-002; удалён после влития
audit:
  date: 2026-12-16
  round: 7
  focus: контрольная верификация и инфраструктура
  found:
    critical: 0
    major: 0
    minor: 2
  auto-fixed: 2
  manual-required: 0
  verdict: ready
  next-round: false
---

# План задачи TOOL-002: Карта архитектуры C++20, интеграция cpp-style в plan-task/audit-plan и очистка чужих следов

**Ветка:** `tool/tool-002/architecture-map-planning-integration`  
**Базовая ветка:** `project-setup`  
**Тип / Подтип:** `TOOL` / Подтип 5 (Инструменты), Режим 3 (изменения только в `.agents/`, `AGENTS.md` и `vault/atlas/` – без правки `.py`, хуков и C++-кода; `Регресс: не нужен`, но обязателен цикл аудита `plan-auditor` не менее 2 раундов)  
**Затронутые файлы:** `.agents/project/architecture-map.md` (новый), `AGENTS.md`, `vault/atlas/*.md` (`6` файлов), `.agents/skills/plan-task/SKILL.md`, `.agents/skills/plan-task/references/{common,type-feat,type-debt,type-bug,type-val,type-res}.md`, `.agents/skills/audit-plan/SKILL.md`, `.agents/skills/audit-plan/references/{dimensions,checklists,templates}.md`

---

## 1. Текущее состояние (Baseline) и границы задачи

### Границы задачи (перенесено из `00-draft.md`)
- **Входит (In-scope):**
  1. Создание актуальной машинно-ориентированной карты архитектуры `.agents/project/architecture-map.md` по реальным заголовкам `Injector/`, `LowCompressible/`, `GasProducer/` (слои сборки, сводная матрица «абстракция / базовый шаблон / интерфейс / тег $\leftrightarrow$ конкретные реализации $\leftrightarrow$ контракт $\leftrightarrow$ точки сборки» по 7 доменам, рецепты расширения и перечень открытых долгов `BUG-002`, `DEBT-002`–`DEBT-007`).
  2. Актуализация всех 6 обзорных заметок `vault/atlas/` по текущему коду `Injector/` с устранением фактических ошибок, заменой длинных тире `—` на средние `–` и перекрёстной привязкой к `.agents/project/architecture-map.md`.
  3. Интеграция `architecture-map.md` и `cpp-style` (`check_cpp_style.py --diff`) в `plan-task` (`SKILL.md`, `references/common.md`, `type-feat.md`, `type-debt.md`, `type-bug.md`, `type-val.md`, `type-res.md`), `audit-plan` (`SKILL.md`, `references/dimensions.md`, `references/checklists.md`) и добавление компактной ссылки в `AGENTS.md` (с контролем лимита $\le 24\,000$ байт).
  4. Вычистка чужих предметных следов («специальность 1.1.9», «плёнки», `Bi_m`, `Pe`, `\sigma \to 0`, `M \to \infty`, `Draft/`, `achievement_fig/`, `Figs/src/`, `/review-math`, «положения на защиту», `checklist:`, опечатка `выводые`, `biblio/*.py`, `CPR/GMRES`, `BiCGStab`/`LGMRES`/`IMPES`, `ОФП`) из `plan-task/`.
- **Не входит (Out-of-scope):**
  - Изменение C++-кода ядра `Injector/`, `LowCompressible/`, `GasProducer/`, `InjectorUser/` (`separators.json`) и тестов `tests/` (рефакторинг кода уже вынесен в `BUG-002` и `DEBT-002`–`DEBT-007`).
  - Создание/правка `scientific-style` или LaTeX-документов `reports/`, `plans-2027/`.

### Замеры Baseline на `project-setup` (коммит `2cef1db`, снято 2026-12-16)
1. **Размер `AGENTS.md`:** `17 744` байта (`(Get-Item AGENTS.md).Length`) при жёстком лимите `24 000` байт (запас `6 256` байт).
2. **Состав заголовков `Injector/`:** `75` файлов `.hpp` + `2` файла `.h` (`Defines.h`, `CoordinateTypes.h`) = `77` заголовочных файлов, `0` `.cpp` файлов (`tests/*_test.cpp` – `32` файла; `InjectorUser/` содержит только `separators.json`). Полный скан всех объявлений сохранён в `vault/issues/tool-002/probes/extracts/symbols-scan.md` (`651` строка).
3. **Уточнения гипотез из `00-draft.md` §1.2 (все 3 проверены и переведены в факты):**
   - **Путь к `CompressibleGasSolverFactory.hpp`:** фактически находится в `Injector/Model/ReservoirProduction/CompressibleGasSolverFactory.hpp` (в `00-draft.md` был ошибочно указан `Hydrodynamic/Compressible/Gas/`).
   - **Точные имена и расхождения в `vault/atlas/` (`6` файлов от `2026-04-22`):**
     - `61` строка с длинным тире `\u2014` по `Select-String -Path "vault/atlas/*.md" -Pattern "\u2014"` (`40` вхождений в основном тексте заметок и `23` внутри имён файлов в `[[...]]` wiki-ссылках).
     - В `Архитектура проекта` указано `~75 .hpp`, `WellControl::apply(P_field)` (несуществующий класс), `TemperatureField::advance(tau)` (фактически `set_temperature_field`), не отражены `SolverManagerGas`, `SimpleIterationSolver`, `WellRateControlSolver`, `Heat::FullImplicit::FullImplicitSolver`.
     - В `Model` формула теплопереноса записана с ошибкой нотации (`α_JT`, `(1+η) ∂P/∂t` без `φ` и `ρ c_p ε_I`), `GasWell` класс давления назван `WellBottomHolePressureControl` (фактически в `GasWell/WellBottomHolePressureControl.hpp#L200` это `WellBHPControl`).
     - В `Solvers` перепутаны границы `South`/`North` (`South (z=дно): фиксированная T`, `North (z=верх): поток × T_inlet`) вопреки `AGENTS.md#L84` и `models-and-notation.md#L27-L28`.
     - В `Grids` указана неверная формула `A_r = 2π z · (толщина/2)` (фактически в `Grids2D.hpp#L273-L276` `face_area_axes2 = first_coord.volumes() * 2π`, а `face_area_axes1 = second_coord.volumes() * 2π = π(r_2^2 - r_1^2)`), а `FaceValuesContainer` ошибочно описан отдельно от `GridNodeValues2D` (в `Defines.h#L182` `using FaceValuesContainer = GridNodeValues2D`).
   - **Чужие следы и длинные тире в `plan-task` / `audit-plan`:** `12` строк (`18` совпадений с `-AllMatches`) по базовому шаблону `Select-String` из стартового чеклиста (плюс `biblio/*.py` и `текста работы` в `plan-task/SKILL.md#L99`, `CPR/GMRES`, `BiCGStab`, `LGMRES`, `IMPES`, `ОФП` в `type-res.md#L14-L16`, `text-check.py` / `build` в `audit-plan/references/`); `1` строка с `\u2014` (`plan-task/SKILL.md:120` в паре `` `–`/`—` `` для разбора старых ячеек `vault/roadmap/` – служебный маркер, оставляется).
   - **Проверка дублей ID в `vault/roadmap/*.md`:** `NO_DUPLICATES`.
   - **Проверка `check_cpp_style.py`:** скрипт `.agents/scripts/check_cpp_style.py` присутствует, запускается с флагами `--diff`, `--strict`.

---

## 2. Целевое состояние и охваты (DEBT / TOOL)

| Показатель | Текущее состояние (Baseline) | Целевое состояние |
|---|---|---|
| Машинно-ориентированная карта C++20 | Отсутствует (`models-and-notation.md` содержит только 7-строчную таблицу) | `.agents/project/architecture-map.md` с матрицей всех 7 доменов, рецептами расширения и реестром долгов (подтверждена по 77 заголовкам) |
| Ссылка в `AGENTS.md` | Нет ссылки на `architecture-map.md` (`17 744` Б) | Компактная ссылка в `Key Architectural Invariants` и `When Uncertain`; размер $\le 24\,000$ Б (`~18 050` Б) |
| Заметки `vault/atlas/*.md` | `6` устаревших заметок от `2026-04-22`, `61` строка с `—` (`40` вне `[[...]]`), фактические расхождения с кодом | Все `6` заметок актуализированы по коду, `0` `—` вне `[[...]]` (имена существующих файлов в `[[...]]` сохранены), каждая ссылается на `.agents/project/architecture-map.md` |
| Интеграция в `plan-task` и `audit-plan` | `0` ссылок на `cpp-style`, `check_cpp_style.py` и `architecture-map.md` | Обязательный архитектурный гейт (расширение абстракций, проверка долгов) и проверка правил `cpp-style` во всех C++-фазах |
| Чужие следы и опечатки | `12` строк (`18` совпадений по базовому шаблону: `1.1.9`, `плёнк`, `Bi_m`, `Draft/`, `выводые`, `защит`, `achievement_fig/`, `checklist:` и др., плюс `CPR/GMRES`, `ОФП`, `text-check.py`) | `0` чужих следов (кроме явной проверки `.tex` для `reports/`/`plans-2027/` через `text_check.py`) |

---

## 3. Варианты реализации, отброшенные пути и ограничения автора

| Вариант | Суть и затрагиваемые файлы | Плюсы и минусы (критерии DEBT/TOOL) | Итог |
|---|---|---|---|
| **1. Отдельный справочник `.agents/project/architecture-map.md` + ссылка из `AGENTS.md` + интеграция в `plan-task`/`audit-plan` + обновление `vault/atlas/`** | Рядом с `models-and-notation.md` создаётся полный справочник контрактов; `AGENTS.md` получает 2 компактные ссылки; `vault/atlas/` синхронизируется; `plan-task` и `audit-plan` получают гейт и очистку | *(1) Минимальность:* `AGENTS.md` растёт лишь на ~300 Б; *(2) Инкрементальность:* разделяет архитектуру и синтаксис (`cpp-style`); *(3) Неизменность:* не ломает C++-код и формат планов; *(4) Проверяемость:* `Select-String`, `Get-Item`, `check_plan_integrity.py` | **Выбран автором** (`2026-12-16`) |
| **2. Поместить карту архитектуры внутрь `.agents/skills/cpp-style/references/`** | Дополнительный справочник внутри стилевого навыка | Плохо обнаруживается при постановке физических/архитектурных задач `FEAT`/`BUG` без правки стиля, дублирует `.agents/project/models-and-notation.md` | Отклонён автором (`2026-12-16`) |
| **3. Вписать полную карту модулей прямо в `AGENTS.md`** | Расширение корневого контракта | Раздувает `AGENTS.md` (риск превысить `24 000` Б) и загружает лишний контекст в не-C++ задачи (LaTeX, литература) | Отклонён |

**Отброшенные пути:** прямые правки `plan-task`/`audit-plan` без оформления полного `TOOL`-цикла отклонены пользователем.  
**Ограничения и критерии приёмки автора:**
1. **Нулевое выдумывание:** каждый класс, шаблонный параметр, `using`-алиас, концепт, метод и путь в `.agents/project/architecture-map.md` подтверждён прямым чтением `.hpp`/`.h` (см. скан `symbols-scan.md` и прочитанные срезы).
2. **Лимит корневого контракта:** `(Get-Item AGENTS.md).Length -le 24000`.
3. **Согласованность с `cpp-style`:** названия концептов (`IGrid2D`, `INonlinearTerm`, `IJTComponent`), контракты заглушек (`EmptyJT`, `EmptyConvectionField`), политика владения (`cptr<const T>`) и индексации (`Eigen::Index`) строго согласованы с `.agents/skills/cpp-style/references/templates-and-ownership.md` и `eigen-and-numerics.md`.
4. **Режим и аудит:** Режим 3 (`Регресс: не нужен`), но обязателен минимум 2-раундный цикл независимого аудита `plan-auditor` до статуса ✅.
5. **Типографика и терминология:** строго среднее тире `–` (`U+2013`), ноль новых длинных тире (`U+2014`); термины по `vault/knowledge/glossary.md`.

---

## 4. Подводные камни

Разметка 10 пунктов чеклиста `DEBT` / `TOOL` ([type-debt.md](../../.agents/skills/plan-task/references/type-debt.md)):
- [x] **1. Все места найдены:** ✅ – выполнен сквозной `Select-String` по всем файлам `plan-task/`, `audit-plan/`, `plan-auditor/agent.md`, `vault/atlas/*.md` и `Injector/` (`77` заголовков).
- [x] **2. Целостность сборки:** ✅ – ни один `.hpp`/`.h`/`.cpp`/`CMakeLists.txt` не изменяется (`Out-of-scope`).
- [x] **3. Неизменность поведения:** ⚠️ – при очистке чужих следов в `plan-task/references/` нельзя потерять реальные правила проверки LaTeX-документов проекта (`reports/*.tex`, `plans-2027/*.tex`, `text_check.py`). *Мера купирования:* в `common.md`, `type-bug.md`, `type-val.md`, `dimensions.md` сохраняются ссылки на `reports/*.tex`, `plans-2027/*.tex` и `text_check.py` (где применимо), удаляются только чужие артефакты (`1.1.9`, `плёнки`, `Bi_m`, `Draft/`, `achievement_fig/`, `Figs/src/`, `положения на защиту`, `выводые`).
- [x] **4. Предупреждения MSVC:** ✅ – код C++ не меняется.
- [x] **5. Последовательный `ctest`:** ✅ – при упоминании `ctest` в обновляемых инструкциях `plan-task` / `audit-plan` строго сохраняется запрет `-j` / `--parallel`.
- [x] **6. Подмодули:** ✅ – `deps/eigen` не затрагивается.
- [x] **7. Границы решений автора:** ✅ – проверены `vault/knowledge/decisions/` (`Заголовочная библиотека — только hpp без cpp.md`, `Выбор FullImplicit против SplittingMethod.md`, `Lagged convection для температуры.md`, `JT_FieldFactory explicit template fix.md`, `2026-04-30-adamov-feasibility-check.md`, `rfp-well-pressure-profile.md`, `doxygen-style-rules.md`). Все 7 решений сохранены и отражены в `architecture-map.md`.
- [x] **8. Регрессия инструментов:** ⚠️ – правка `plan-task` и `audit-plan` не должна сломать формат `check_plan_integrity.py` (например, шаблон frontmatter в `common.md` или разбор `audit:` в `audit-plan`). *Мера купирования:* при правке `common.md` сохранить все обязательные секции скелета (`# План задачи`, `## Как начать работу по этому плану`, `### Шаг N:`), а на Шаге 9 проверить целостность собственного плана через `check_plan_integrity.py`.
- [x] **9. Конфликты с другими задачами:** ✅ – активных worktree нет, в `vault/roadmap/` открытые `BUG-002` и `DEBT-002`–`DEBT-007` не меняют `.agents/` и `vault/atlas/`.
- [x] **10. Соответствие уровня сборки:** ✅ – для всех 9 шагов явно выставлено `Регресс: не нужен`.

---

## 5. Пошаговый план реализации

### Шаг 1: Создать машинно-ориентированный справочник `.agents/project/architecture-map.md`

**Цель:** Сформировать единый контрактный справочник C++20-архитектуры `InjectorGPN` по реальным заголовочным файлам и обёрткам проекта.  
**Файлы:** `.agents/project/architecture-map.md` (новый файл)  
**Охват / Место / Label:** Секции `## 1. Слои и поток сборки модели`, `## 2. Матрица доменов: абстракции, реализации и контракты` (7 доменов), `## 3. Практические рецепты расширения`, `## 4. Открытые архитектурные долги (legacy anti-patterns)`.

**Контекст:**
Сейчас на диске рядом с `AGENTS.md` лежит только 58-строчный файл `.agents/project/models-and-notation.md`, раздел 4 которого ограничивается 7-строчной таблицей типов без контрактов, концептов, иерархии наследования и точек сборки. При планировании новых моделей, контролей скважин или рефакторинга агент не видит, какие шаблонные базы и заглушки уже есть в `Injector/`.
- Первоисточник / Эталон: `00-draft.md` §1.1–§3, скан `vault/issues/tool-002/probes/extracts/symbols-scan.md` и прямое чтение заголовков `Injector/`, `LowCompressible/`, `GasProducer/`.
- Слот профиля: Подтип 5 (Инструменты), Режим 3.
- Связи: `.agents/project/models-and-notation.md`, `.agents/skills/cpp-style/references/{templates-and-ownership.md,eigen-and-numerics.md,errors-and-boundaries.md}`, `vault/knowledge/decisions/`.

**Что сделать:**
1. Создать новый файл `.agents/project/architecture-map.md` с точным содержимым из блока `Стало:` ниже (через `write_file`).
2. Убедиться, что все упомянутые пути к `.hpp`/`.h` проверены на диске и отсутствуют длинные тире (`\u2014`).

**Изменения:**
Было:
*(файл `.agents/project/architecture-map.md` отсутствует на диске)*
Стало:
````markdown
# C++20 Architecture Map & Extension Contracts (`InjectorGPN`)

Машинно-ориентированный контрактный справочник для планирования (`/plan-task`), аудита (`/audit-plan`) и реализации (`/implement`) C++20-задач. Все типы, шаблонные параметры, алиасы и точки сборки подтверждены по текущим заголовкам `Injector/` (`75` `.hpp` + `2` `.h` = `77` файлов, `0` `.cpp`), `LowCompressible/` и `GasProducer/`.

Смежные контракты:
- Физика, уравнения и единицы измерения: `.agents/project/models-and-notation.md`
- Правила стиля и шаблонов C++20: `.agents/skills/cpp-style/SKILL.md` (`templates-and-ownership.md`, `eigen-and-numerics.md`, `errors-and-boundaries.md`)
- Зафиксированные архитектурные решения: `vault/knowledge/decisions/`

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
| `SplittingMethod::{BaseSplit, SplitX, SplitY, Solver}` | `Solver/SplittingMethod/*.hpp` | 1D трёхдиагональные матрицы вдоль `Z` (`SplitX`) и `R` (`SplitY`) на базе `BaseSplit`; `advance(tau)` | Альтернативный ADI-решатель (`Выбор FullImplicit против SplittingMethod.md`) | Не используется в `GasProducer` (только `FullImplicit`) |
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
````

**Проверка после шага:**
- Профильная проверка: `Test-Path .agents/project/architecture-map.md; (Select-String -Path .agents/project/architecture-map.md -Pattern "\u2014").Count` -> ожидается `True` и `0`.
- Регресс: `не нужен` – создаётся только Markdown-справочник в `.agents/project/`, C++-код и тесты не изменяются.
- Инструменты / Математика / Vault: проверить, что каждый путь вида `Injector/...`, упомянутый в документе, физически существует на диске (автоматически входит в Шаг 9).

**Подводные камни:** Пункты 1, 7 (`type-debt.md` §4): не искажать пути (именно `Injector/Model/ReservoirProduction/CompressibleGasSolverFactory.hpp` и `GasWell/.../WellBHPControl`) и сохранять инварианты из `vault/knowledge/decisions/`.  
**Зависимости:** Требует: –. Блокирует: шаг 2, шаг 3, шаг 4, шаг 5, шаг 6, шаг 7, шаг 8, шаг 9.  
**Оценка:** ~220 строк, ~10 минут.

---

### Шаг 2: Добавить компактную ссылку на `.agents/project/architecture-map.md` в `AGENTS.md`

**Цель:** Обеспечить обнаружение новой карты архитектуры в корневом контракте `AGENTS.md` с сохранением лимита размера $\le 24\,000$ байт.  
**Файлы:** `AGENTS.md`  
**Охват / Место / Label:** Секция `## Project Structure & Key Architectural Invariants` (`L78`) и секция `## When Uncertain` (`L202`).

**Контекст:**
На диске в `AGENTS.md` (`17 744` байта) ссылки на расширенную архитектурную документацию ведут только на `.agents/project/models-and-notation.md` и `vault/atlas/`. По выбранному автором Варианту 1 полная карта в `AGENTS.md` не встраивается, но добавляются две краткие ссылки в инвариантах и блоке «When Uncertain».
- Первоисточник / Эталон: `00-draft.md` §2–§3, текущее содержимое `AGENTS.md`.
- Слот профиля: Подтип 5 (Инструменты), Режим 3.
- Связи: `.agents/project/architecture-map.md`, `type-debt.md` §3 Подтип 5 п. 4 (контроль лимита `24 000` байт).

**Что сделать:**
1. В `AGENTS.md` расширить вводную строку `Key architectural invariants` указанием `.agents/project/architecture-map.md` для контрактов шаблонов, конкретных реализаций и рецептов расширения.
2. В `AGENTS.md` в пункте 2 раздела `## When Uncertain` добавить `.agents/project/architecture-map.md`.
3. Проверить `(Get-Item AGENTS.md).Length -le 24000`.

**Изменения:**
Было:
```markdown
Key architectural invariants (extended details in `.agents/project/models-and-notation.md`):
- **Header-only core:** All `Injector/` implementation resides in `.hpp` template headers under `namespace GPN`. No `.cpp` files inside `Injector/`.
```
Стало:
```markdown
Key architectural invariants (physics/notation in `.agents/project/models-and-notation.md`; C++20 abstractions, concrete implementations, and extension contracts in `.agents/project/architecture-map.md`):
- **Header-only core:** All `Injector/` implementation resides in `.hpp` template headers under `namespace GPN`. No `.cpp` files inside `Injector/`.
```

Было:
```markdown
## When Uncertain

1. Read `vault/00-home/index.md` and `vault/00-home/текущие приоритеты.md`.
2. If working on a physical/numerical module, check the matching note in `vault/atlas/` and `vault/knowledge/`.
3. Ask the user directly – never guess or fabricate behavior.
```
Стало:
```markdown
## When Uncertain

1. Read `vault/00-home/index.md` and `vault/00-home/текущие приоритеты.md`.
2. If working on a physical/numerical module, check `.agents/project/architecture-map.md`, `.agents/project/models-and-notation.md`, and the matching note in `vault/atlas/` and `vault/knowledge/`.
3. Ask the user directly – never guess or fabricate behavior.
```

**Проверка после шага:**
- Профильная проверка: `(Get-Item AGENTS.md).Length; (Get-Item AGENTS.md).Length -le 24000; (Select-String -Path AGENTS.md -Pattern "\u2014").LineNumber` -> ожидается `True` (размер около `18 000` Б) и единственное легитимное вхождение в строке правила запрета `#L54`.
- Регресс: `не нужен` – правится только `AGENTS.md` (без C++-файлов).
- Инструменты / Математика / Vault: проверить наличие `.agents/project/architecture-map.md` (создан на Шаге 1).

**Подводные камни:** Лимит 24 000 байт (`00-draft.md` §3) и запрет `\u2014`.  
**Зависимости:** Требует: шаг 1. Блокирует: шаг 9.  
**Оценка:** ~2 правки, ~3 минуты.

---

### Шаг 3: Актуализировать три ключевые заметки `vault/atlas/` (`Архитектура проекта`, `Model`, `Solvers`)

**Цель:** Устранить фактические ошибки относительно текущего кода, убрать длинные тире (`\u2014`) и привязать три основные обзорные заметки `vault/atlas/` к `.agents/project/architecture-map.md`.  
**Файлы:**
- `vault/atlas/Архитектура проекта — модульная FVM-библиотека на C++20.md`
- `vault/atlas/Model — коллектор, скважина, тепло, гидродинамика, фазы.md`
- `vault/atlas/Solvers — FullImplicit и SplittingMethod.md`  
**Охват / Место / Label:** Все разделы указанных трёх заметок (`date: 2026-04-22` $\to$ `updated: 2026-12-16`).

**Контекст:**
Три основные заметки в `vault/atlas/` датированы `2026-04-22` и содержат подтверждённые в Baseline расхождения с текущим состоянием:
1. В `Архитектура проекта` неверно указано `~75 .hpp` (фактически `75 .hpp + 2 .h = 77`), упомянут несуществующий метод `WellControl::apply(P_field)` и неверный метод `TemperatureField::advance(tau)` (в реальности `set_temperature_field`), пропущен `SolverManagerGas`, а также присутствует отсылка без упоминания `DEBT-003` (`Wrapper.cpp`/`GasWrapper.cpp` включают `tests/includes/`).
2. В `Model` уравнение теплопереноса содержит неверные символы `α_JT` и `(1+η) ∂P/∂t` без `φ` и `ρ c_p ε_I`, пропущены `FluidFactory`, `GasRocksProps`/`LiquidRocksProps`, `MediumProperties`, `ExtrudedCasingFactory`, а класс BHP для газа назван `WellBottomHolePressureControl` вместо фактического `WellBHPControl`.
3. В `Solvers` границы `South` и `North` перепутаны по сравнению с `AGENTS.md#L84` и `models-and-notation.md#L27-L28`, не раскрыты `Heat::FullImplicit::FullImplicitSolver` (`HeatSolver.hpp`), `EquationView`, `EmptyConvectionField`, `EmptyJT`, `SolverManagerGas`.
4. Во всех трёх файлах используется запрещённое длинное тире `—`.
- Первоисточник / Эталон: Шаг 1 (`.agents/project/architecture-map.md`), `.agents/project/models-and-notation.md`, реальные заголовки `Injector/`.
- Слот профиля: Подтип 3 / Подтип 5, Режим 3.
- Связи: `vault/knowledge/glossary.md`, `vault/knowledge/decisions/`.

**Что сделать:**
1. Обновить целиком три заметки `vault/atlas/` согласно блокам `Было:` / `Стало:` ниже (используя по 1 вызову `edit_file` или `write_file` с `Overwrite: true` на каждый файл).
2. Сохранить все существующие wiki-ссылки (`[[...]]`), заменив все длинные тире `—` на `–` и добавив ссылку на `.agents/project/architecture-map.md`.

**Изменения:**

Файл 1: `vault/atlas/Архитектура проекта — модульная FVM-библиотека на C++20.md`
Было:
````markdown
---
tags: [atlas, architecture, overview]
date: 2026-04-22
---

# Архитектура проекта — модульная FVM-библиотека на C++20

InjectorGPN — заголовочная шаблонная библиотека для численного моделирования фильтрации флюидов и теплопереноса в пласте. Компоновка: `Injector/` — ядро, `GasProducer/` и `LowCompressible/` — исполняемые модули.

## Верхний уровень

```
Injector/       ← заголовочная библиотека (~75 .hpp)
GasProducer/    ← DLL + EXE для газа (GasWrapper.h / .cpp)
LowCompressible/← DLL + EXE для жидкости (Wrapper.h / .cpp)
tests/          ← Catch2, 30+ тест-файлов
deps/eigen/     ← Eigen submodule
cmake/          ← Catch2.cmake, JSON_lib.cmake, AddTest.cmake
.doxygen/       ← генерация HTML + PDF
```

## Слои архитектуры

```
┌─────────────────────────────────────────────┐
│  GasWrapper / Wrapper  (точки входа, JSON)  │
├─────────────────────────────────────────────┤
│  SolverManager  (оркестрация)               │
│    ├── FullImplicitSolver (P, безусловно)   │
│    └── SplittingMethod ADI (T, P)           │
├─────────────────────────────────────────────┤
│  Model: Fluid, Collector, Well, Heat        │
│    ├── CompressibleGasField                 │
│    ├── IncompressibleFluidField             │
│    └── TemperatureField                     │
├─────────────────────────────────────────────┤
│  Grids: 1D + 2D (цилиндрические)           │
│  Properties: Logs, FlowField, FaceProps     │
└─────────────────────────────────────────────┘
```

## Ключевые потоки данных

1. **JSON → Фабрики**: `nlohmann::json` → `*Factory::create()` → `cptr<T>`
2. **Давление**: `FullImplicitSolver::advance(tau)` → СЛАУ → Eigen SparseLU
3. **Температура**: `TemperatureField::advance(tau)` → конвекция (upwind) + JT-эффект
4. **Скважина**: `WellControl::apply(P_field)` → распределение дебита по слоям

## Связанные заметки

- [[Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[Структура директорий и ключевые модули]]
- [[Solvers — FullImplicit и SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Grids — 1D и 2D структурированные сетки]]
- [[GasWrapper — интерфейс газового симулятора]]
- [[Wrapper — интерфейс жидкостного симулятора]]
````
Стало:
````markdown
---
tags: [atlas, architecture, overview]
date: 2026-04-22
updated: 2026-12-16
---

# Архитектура проекта – модульная FVM-библиотека на C++20

`InjectorGPN` – заголовочная шаблонная библиотека на C++20 (`namespace GPN`) для связанного численного моделирования фильтрации флюидов и теплопереноса в многопластовом коллекторе и стволе скважины. Компоновка: `Injector/` – ядро, `GasProducer/` и `LowCompressible/` – DLL и CLI-исполняемые модули. Подробная контрактная матрица всех абстракций, реализаций и рецептов расширения ведётся в `.agents/project/architecture-map.md`.

## Верхний уровень

```text
Injector/        ← заголовочная библиотека (75 .hpp + 2 .h = 77 файлов, 0 .cpp)
GasProducer/     ← DLL GasProducerGPN + EXE GasProducer (GasWrapper.h / .cpp, gas_main.cpp)
LowCompressible/ ← DLL LowCompressibleGPN + EXE LowCompressible (Wrapper.h / .cpp, main.cpp)
tests/           ← Catch2 v3.6.0 (32 файла *_test.cpp, test_data/, includes/)
deps/eigen/      ← Eigen git submodule
cmake/           ← Catch2.cmake, JSON_lib.cmake, AddTest.cmake
.doxygen/        ← генерация HTML + PDF (awesome-css submodule)
```

*Примечание по связности (см. `DEBT-003`):* на текущем этапе `Completion.hpp`, `Wrapper.cpp` и `GasWrapper.cpp` временно включают вспомогательные фабрики из `tests/includes/`.

## Слои архитектуры

```text
┌───────────────────────────────────────────────────────────────────┐
│  GasWrapper / Wrapper  (точки входа DLL/EXE, разбор JSON)         │
├───────────────────────────────────────────────────────────────────┤
│  SolverManager / SolverManagerGas  (оркестрация по History)       │
│    ├── FullImplicit::{Solver, WellRateControlSolver} (LC)         │
│    ├── IterativeSolvers::SimpleIterationSolver       (GP, Ньютон) │
│    ├── Heat::FullImplicit::FullImplicitSolver        (T)          │
│    └── SplittingMethod::Solver (ADI: BaseSplit, SplitX, SplitY)   │
├───────────────────────────────────────────────────────────────────┤
│  Model: Collector, Completion, Phases, Well, Hydrodynamic, Heat   │
│    ├── CompressibleGasField / CompressibleFluidField / Incomp...  │
│    ├── SomeWell / GasWells::SomeWell (+ BCFunctorBase, CrossFlow) │
│    └── TemperatureField (std::conditional_t: EmptyJT vs JT)       │
├───────────────────────────────────────────────────────────────────┤
│  Grids: CoordinateSystem2D/3D, AxesGrid, StructuredGrid2D, Map    │
│  Properties & History: Field, Logs, FlowField, FaceProps, History │
└───────────────────────────────────────────────────────────────────┘
```

## Ключевые потоки данных

1. **JSON → Фабрики:** `nlohmann::json` → `HistoryFactory`, `CollectorDataFactory`, `CollectorHeatDataFactory`, `ExtrudedCasingFactory` → `cptr<T>` (см. `DEBT-002`).
2. **Давление:** `CompressibleFluidField::set_pressure_field` / `CompressibleGasField::set_pressure_field` → `CompressibleFluidSolverFactory` / `CompressibleGasSolverFactory` → `FullImplicit::Solver::advance(tau)` или `SimpleIterationSolver::advance(tau)` (через `Eigen::SparseLU`).
3. **Расходы и потоки на гранях:** `CompressibleRatesFactory::set_flow_field` / `CompressibleGasRatesFactory::set_flow_field` (на базе `SomeRatesFactory`) → `ReservoirFlowField` / `HeatFlowField` + `JT_FieldFactory`.
4. **Температура:** `SolverManagerGas` (или `SolverManager`) → `TemperatureField::set_temperature_field(step, record)` → `CompressibleGasTempSolverFactory` → `Heat::FullImplicit::FullImplicitSolver` (upwind-конвекция + Джоуль–Томсон + адиабатический вклад).
5. **Скважина:** реализации `Wells::SomeWell` / `GasWells::SomeWell` создают `GeneralBC` (`boundary_condition_factory` / `hydro_bc`) на основе `BCFunctorBase` и `CrossFlows`, а также вычисляют `RFP`, `WFP` и давление вдоль ствола (`HydrostaticPressureFactory` / `AdamovPressureFactory`).

## Контракты и связные заметки

- Машинно-ориентированная карта контрактов: `.agents/project/architecture-map.md`
- Физические модели и знаковые соглашения: `.agents/project/models-and-notation.md`
- [[Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[Структура директорий и ключевые модули]]
- [[Solvers — FullImplicit и SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Grids — 1D и 2D структурированные сетки]]
- [[GasWrapper — интерфейс газового симулятора]]
- [[Wrapper — интерфейс жидкостного симулятора]]
````

Файл 2: `vault/atlas/Model — коллектор, скважина, тепло, гидродинамика, фазы.md`
Было:
````markdown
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
````
Стало:
````markdown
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
````

Файл 3: `vault/atlas/Solvers — FullImplicit и SplittingMethod.md`
Было:
````markdown
---
tags: [atlas, solver, numerical-methods]
date: 2026-04-22
---

# Solvers — FullImplicit и SplittingMethod

## FullImplicit::Solver

**Файл**: `Injector/Solver/FullImplicit/Solver.hpp`

Безусловно устойчивая схема (можно брать сколь угодно большой шаг по времени).

### Шаблонные параметры
```cpp
template<
    typename Grid2D_t,
    typename Capacity_t,
    typename ConvectionTermFactory_t,
    typename BC_t>
struct Solver;
```

### Алгоритм `advance(tau)`
1. Собрать разреженную матрицу A (трёхдиагональный блочный вид)
2. Применить ГУ через `GeneralBC`
3. Решить `A·u^{n+1} = RHS` → **Eigen SparseLU**
4. Сохранить состояние

### Вспомогательные решатели
- `SimpleIterationSolver.hpp` — итерации простой точки
- `WellRateControlSolver.hpp` — ГУ на скважину интегрированы в СЛАУ

---

## SplittingMethod::Solver (ADI)

**Файл**: `Injector/Solver/SplittingMethod/Solver.hpp`

Метод переменных направлений (Alternating Direction Implicit).

### Алгоритм
```
Шаг 1 (SplitX): решить трёхдиаг. СЛАУ вдоль Z при фиксированных R
Шаг 2 (SplitY): решить трёхдиаг. СЛАУ вдоль R при фиксированных Z
```

Каждый шаг — трёхдиагональная система (эффективнее SparseLU).

### Файлы
| Файл | Роль |
|---|---|
| `Solver.hpp` | Оркестрация, порядок расщепления |
| `BaseSplit.hpp` | Базовый класс шага расщепления |
| `SplitX.hpp` | Расщепление вдоль первой координаты (Z) |
| `SplitY.hpp` | Расщепление вдоль второй координаты (R) |

---

## Выбор между схемами

→ [[Выбор FullImplicit против SplittingMethod]]

## Граничные условия

`BoundaryConditions.hpp` содержит шаблон `GeneralBC` — унифицированный способ задания ГУ для любого решателя.

Для температуры — четыре границы:
- **West** (r=0): скважина — ГУ I или II рода
- **East** (r=R_e): геотерма — ГУ I рода
- **South** (z=дно): фиксированная T
- **North** (z=верх): поток × T_inlet

## Связанные заметки

- [[Выбор FullImplicit против SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
````
Стало:
````markdown
---
tags: [atlas, solver, numerical-methods]
date: 2026-04-22
updated: 2026-12-16
---

# Solvers – FullImplicit, SimpleIteration и SplittingMethod

Полные шаблонные контракты и зависимости решателей приведены в `.agents/project/architecture-map.md` (§2.7 и §4).

## Базовые компоненты (`Injector/Solver/`)

- **`EquationView.hpp`:**
  - `EmptyConvectionField` и `EmptyJT` – compile-time заглушки;
  - `EquationView<Coefs_t>` – модификация строк разреженной матрицы `A` и `rhs` при постановке ГУ (`set_type_I`, `add_rhs_type_II`, `set_type_III`);
  - `BaseSolverData` (`A`, `rhs`, `overall_guess` размера `A_size >= field_size`) и `BaseNonlinearSolver` (история состояний, `SparseLU`).
- **`CapacityTerm.hpp`:** `TemporalTerm` – произведение ёмкостного коэффициента на объёмы ячеек (`Divide(tau)`).
- **`SolverManager.hpp`:**
  - `SolverManager<History_t, Solver_t>` – запуск одного решателя (`advance(step)`, `save_state()`);
  - `SolverManagerGas<History_t, RatesSolver_t, TempSolver_t>` – связанный прогон (`rates_solver->set_flow_field` $\to$ `temperature_solver->set_temperature_field`) с перехватом `PhysicallyUnfeasibleRegime`.

## FullImplicit::Solver и WellRateControlSolver

**Файлы:** `Injector/Solver/FullImplicit/Solver.hpp`, `WellRateControlSolver.hpp`

Безусловно устойчивая полностью неявная схема для линейной задачи (`LowCompressible`).

```cpp
template <
    typename Grid2D_t,
    typename Capacity_t,
    typename ConvectionTermFactory_t,
    typename BC_t>
struct Solver;
```

**Алгоритм `advance(tau)`:**
1. При наличии конвективного поля (`!std::is_same_v<ConvectionTermFactory_t, EmptyConvectionField>`) обновить поле потоков `convection_factory->set_flow_field(cur_time, tau)`.
2. Собрать 5-диагональную разреженную матрицу `A` и правую часть `rhs`.
3. Применить ГУ через `GeneralBC` и `EquationView`.
4. Решить `A · u^{n+1} = rhs` через `Eigen::SparseLU` и сохранить состояние.

`WellRateControlSolver` добавляет к СЛАУ дополнительную неизвестную $P_{\mathrm{bh}}$ для режима BHR (`LowCompressible`); по структуре дублирует `Solver.hpp` (перевод на композицию запланирован в `DEBT-006`).

## Нелинейные решатели (`SimpleIterationSolver` и `HeatSolver`)

- **`IterativeSolvers::SimpleIterationSolver` (`Solver/FullImplicit/SimpleIterationSolver.hpp`):** используется всеми 4 контролями `GasProducer`. Принимает нелинейные `Capacity_t` и `Laplace_t` (`CompressibleGasSolverFactory::{Capacity, Laplace}` с методами `operator()(P)`, `D_DP(P)`, `init_capacity()`) и выделяет дополнительные неизвестные `BC_t::added_unknowns()` в `overall_guess`.
- **`Heat::FullImplicit::FullImplicitSolver` (`Model/Heat/HeatSolver.hpp`):** наследует `BaseNonlinearSolver` и решает уравнение теплопереноса через `NonlinearTemporalTerm`, `NonlinearLaplaceTerm`, `NonlinearConvectionTerm` и `JT_t` (`EmptyJT` или `JT`).

## SplittingMethod::Solver (ADI)

**Файл:** `Injector/Solver/SplittingMethod/Solver.hpp`

Метод переменных направлений (Alternating Direction Implicit, схема Янга–Писмена `Y → X → X → Y`):
1. `SplitX` (`BaseSplit`): расщепление по первой координате – 1D трёхдиагональные СЛАУ вдоль второй координаты (`R`, `face_vals_axes2`, `ConvectionX`).
2. `SplitY` (`BaseSplit`): расщепление по второй координате – 1D трёхдиагональные СЛАУ вдоль первой координаты (`Z`, `face_vals_axes1`).

| Файл | Роль |
|---|---|
| `Solver.hpp` | Оркестрация шага расщепления (`Y → X → X → Y`), `Map1D_Stride` |
| `BaseSplit.hpp` | Хранение вектора 1D разреженных матриц `VectSpMatrix` |
| `SplitX.hpp` | Матрицы вдоль второй координаты (`R`) по одной на строку `Z` |
| `SplitY.hpp` | Матрицы вдоль первой координаты (`Z`) по одной на столбец `R` |

→ [[Выбор FullImplicit против SplittingMethod]]

## Граничные условия (`BoundaryConditions.hpp`, `HeatBoundaryConditions.hpp`)

`GeneralBC` и `BCFunctorBase` (`BC_descriptor`: `BC_I`, `BC_II`, `BC_II_Newton`, `BC_III`) задают унифицированные ГУ по четырём сторонам (`East`, `West`, `North`, `South`).

Для температуры (согласно `.agents/project/models-and-notation.md` и `AGENTS.md`):
- **West ($r = 0$ / скважина):** ГУ I или II рода в зависимости от конфигурации скважины;
- **East ($r = r_e$ / внешний контур):** профиль геотермы (I род при притоке) или II род при закачке (`HeatBC::set_bc_type` по градиенту давления);
- **South (устье / wellhead):** входное условие (`flux * T_inlet`);
- **North (забой / bottomhole):** потоковое условие (`flux * T_inlet`).

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Выбор FullImplicit против SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
````

**Проверка после шага:**
- Профильная проверка: `python -c "import re; files=['vault/atlas/Архитектура проекта — модульная FVM-библиотека на C++20.md','vault/atlas/Model — коллектор, скважина, тепло, гидродинамика, фазы.md','vault/atlas/Solvers — FullImplicit и SplittingMethod.md']; print(sum(re.sub(r'\[\[[^\]]+\]\]','',open(p,encoding='utf-8').read()).count('\u2014') for p in files))"` -> `0` (вне `[[...]]` wiki-ссылок).
- Регресс: `не нужен` – меняются только заметки `vault/atlas/`.
- Инструменты / Математика / Vault: формула тепла в `Model` совпадает с `.agents/project/models-and-notation.md#L35`, границы `South`/`North` в `Solvers` совпадают с `models-and-notation.md#L27-L28`.

**Подводные камни:** Не потерять существующие `[[wikilinks]]`; проверять отсутствие `\u2014`.  
**Зависимости:** Требует: шаг 1. Блокирует: шаг 9.  
**Оценка:** ~3 файла, ~12 минут.

---

### Шаг 4: Актуализировать оставшиеся 3 заметки `vault/atlas/` (`Grids`, `Структура директорий`, `Стек технологий`)

**Цель:** Привести `Grids`, `Структура директорий` и `Стек технологий` в точное соответствие коду, убрать все длинные тире (`\u2014`) и добавить ссылки на `.agents/project/architecture-map.md`.  
**Файлы:**
- `vault/atlas/Grids — 1D и 2D структурированные сетки.md`
- `vault/atlas/Структура директорий и ключевые модули.md`
- `vault/atlas/Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP.md`  
**Охват / Место / Label:** Все разделы указанных трёх заметок.

**Контекст:**
В `Grids` неверно выписана формула радиальной площади грани `A_r`, `FaceValuesContainer` описан отдельно от `GridNodeValues2D`, не указаны `CoordinateSystem2D/3D`, концепт `IStructuredGrid2D`, иерархия `GridRefiners` и `Grid2DMap<3ll, ...>` (`CylinderGridRock`). В `Структура директорий` пропущены `Completion.hpp`, `ExtrudedCasingFactory.hpp`, `SolverManager.hpp`, `EquationView.hpp`, `GasCollector.hpp`, `LiquidCollector.hpp`, `MediumProperties.hpp`, `CompressibleGasSolverFactory.hpp` и верхнеуровневые каталоги `LowCompressible/`, `GasProducer/`. Во всех трёх заметках присутствуют длинные тире `—`.
- Первоисточник / Эталон: Шаг 1, `Injector/Grids/Grids2D.hpp#L248-L276`, `Defines.h#L176-L182`, `symbols-scan.md`.
- Слот профиля: Подтип 3 / Подтип 5, Режим 3.
- Связи: `vault/knowledge/glossary.md`, `.agents/skills/cpp-style/references/eigen-and-numerics.md`.

**Что сделать:**
1. Обновить все три заметки согласно блокам `Было:` / `Стало:` ниже (по одной операции на файл).
2. Проверить ноль `\u2014` во всём каталоге `vault/atlas/*.md`.

**Изменения:**

Файл 1: `vault/atlas/Grids — 1D и 2D структурированные сетки.md`
Было:
````markdown
---
tags: [atlas, grids, discretization]
date: 2026-04-22
---

# Grids — 1D и 2D структурированные сетки

## Типы сеток

### 2D сетки
```
StructuredGrid2D<CoordinateSystem_t>
  ├── StructuredCylinderGrid2DAxisymmetric  ← Z×R, цилиндрическая (основная)
  └── StructuredXYGrid2D                   ← X×Y, декартова
```

### 1D сетки (Grids1D.hpp)
- Равномерная
- Логарифмическая (по радиусу R)
- Сгущение задаётся через `GridRefiners.hpp`

## Генерация радиальной сетки (логарифмическая)

```
r_i = r_0 · q^i,    q = 1.05 (типовое значение)
Ограничение: max(r_{i+1} - r_i) ≤ r_max_step  (0.5 м)
```

Результат: мелкая сетка у ствола, крупная у границы.

JSON-параметры:
```json
"r_grid_type": "log",
"r_log_grid": {
  "r_max_step": 0.5,
  "q": 1.05
}
```

## Вертикальная сетка (равномерная по слоям)

```
Δz = z_minor_step = 20 м
```

Послойная разбивка: каждый пласт разбивается равномерно.

## Площади граней (цилиндрическая геометрия)

- **Горизонтальные** (нормаль ∥ Z): A_z = 2π r · Δr
- **Радиальные** (нормаль ∥ R): A_r = 2π z · (толщина/2)

## Индексация

`Grids2DMap.hpp`: функция `to_linear(row, col)` — перевод двумерного индекса в линейный для хранения в Eigen-матрицах.

## Хранение полей на сетке

```cpp
using GridNodeValues2D = Eigen::ArrayXXd;  // nz×nr — значения в узлах
using FaceValuesContainer = Eigen::Array<RealType, -1, -1>;  // значения на гранях
```

## Связанные заметки

- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[JSON-конфигурация — структура gas_launch.json]]
````
Стало:
````markdown
---
tags: [atlas, grids, discretization]
date: 2026-04-22
updated: 2026-12-16
---

# Grids – 1D и 2D структурированные сетки

Полная таблица координат, измельчителей и отображений приведена в `.agents/project/architecture-map.md` (§2.1).

## Системы координат и 2D сетки

**Файлы:** `CoordinateSystem.hpp`, `CoordinateTypes.h`, `Grids1D.hpp`, `ConcreteGrids.hpp`, `GridsFactory.hpp`, `Grids2D.hpp`, `Map/Grids2DMap.hpp`

```text
CoordinateSystem2D<Axes1_t, Axes2_t> (концепт IStructuredGrid2D: Axes1, Axes2, Dim())
  └── StructuredGrid2D<CoordinateSystem_t>
        ├── StructuredCylinderGrid2DAxisymmetric  ← CylinderCoordinates (Z × R, основная)
        └── StructuredXYGrid2D                   ← Cartesian2DCoordinates (X × Y)

Grid2DMap<left_margin, Grid2D_t>                 ← невладеющее Eigen::Map-отображение без скважины
  └── CylinderGridRock = Grid2DMap<3ll, StructuredCylinderGrid2DAxisymmetric>
```

### 1D сетки и измельчители (`Grids1D.hpp`, `ConcreteGrids.hpp`, `GridRefiners.hpp`)
- Базовые классы: `GridDualStencils` $\to$ `GridDual` $\to$ `AxesGrid<CoordinateType_t>` (`size() = delete`, различать `mesh_size()` и `dual_size()`).
- Конкретные 1D сетки: `RGrid`, `ZGrid`, `XGrid`, `YGrid`, а также `TemporalGridDual` (`History/TemporalGrid.hpp`).
- Измельчители сопряжённой сетки (`GridRefiners.hpp`):
  - вертикальные: `EmptyRefiner`, `RefinerVerticle`, `RefinerVerticle_CrossFlow`;
  - радиальные (база `AbstractRefinerRadial`): `RefinerRadial_UniformWellHoles`, `RefinerRadial_LogWellHoles`.

## Генерация радиальной сетки (логарифмическая)

$$r_i = r_0 \cdot q^i, \qquad \max(r_{i+1} - r_i) \le r_{\max\text{\_step}}$$
Результат: мелкая сетка у ствола скважины, крупная – у внешнего контура.

JSON-параметры:
```json
"r_grid_type": "log",
"r_log_grid": {
  "r_max_step": 0.5,
  "q": 1.05
}
```

## Вертикальная сетка

Послойная разбивка по опорным границам пластов (`Grids::Factory::generate_dual_grid_stencils_from_steps`); внутри непроницаемых слоёв шаг ограничивается `z_minor_step` через `RefinerVerticle` / `RefinerVerticle_CrossFlow`.

## Объёмы и площади граней (цилиндрическая геометрия)

В `R_CylCoord::control_volumes` (`CoordinateTypes.h`) объём радиального кольца вычисляется как $(r_{j+1}^2 - r_j^2)/2$, а в `StructuredCylinderGrid2DAxisymmetric` (`Grids2D.hpp#L245-L276`) учитывается осесимметричный множитель $2\pi$:
- **Объём ячейки:** `its_volumes = V_zr * 2π = π (r_{j+1}^2 - r_j^2) Δz_i`;
- **Горизонтальные грани** (нормаль $\parallel Z$): `face_area_axes1 = second_coord.volumes() * 2π = π (r_{j+1}^2 - r_j^2)`;
- **Радиальные грани** (нормаль $\parallel R$): `face_area_axes2 = first_coord.volumes() * 2π = 2π Δz_i` (множитель радиуса / логарифмические веса учитываются при интерполяции в `FaceProperties.hpp` / `GasCollector.hpp`).

## Индексация и хранение полей на сетке

`to_linear(row, col)` в `StructuredGrid2D` (`Grids2D.hpp`) переводит 2D-индекс в линейный (column-major: `row + col * nz`). `Grid2DMap` (`Grids2DMap.hpp`) смещает столбцы на `left_margin` (`3ll` для коллектора).

```cpp
using GridNodeValues2D    = Eigen::ArrayXX<RealType>; // nz × nr – значения в узлах (Defines.h)
using FaceValuesContainer = GridNodeValues2D;         // значения на гранях (Defines.h#L182)
using cMapGridNodeValues2D = Eigen::Map<const GridNodeValues2D>;
```

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[JSON-конфигурация — структура gas_launch.json]]
````

Файл 2: `vault/atlas/Структура директорий и ключевые модули.md`
Было:
````markdown
---
tags: [atlas, structure, modules]
date: 2026-04-22
---

# Структура директорий и ключевые модули

## Дерево директорий (Injector/)

```
Injector/
├── Grids/            ← сетки 1D/2D, индексация, фабрики
│   └── Map/          ← маппинг узлов
├── History/          ← временная дискретизация, режимы нагнетания
├── Model/
│   ├── Collector/    ← свойства коллектора (пористость, проницаемость)
│   ├── Hydrodynamic/ ← поля давления
│   │   ├── Compressible/  ← сжимаемый флюид (газ/жидкость)
│   │   │   └── Gas/       ← специализация для газа
│   │   └── Incompressible/← несжимаемый (аналитическое решение)
│   ├── Heat/         ← тепловой решатель, ГУ, JT
│   ├── Phases/       ← свойства фаз (ρ, μ, Cp, λ, JT)
│   ├── Well/         ← модель скважины, управление
│   │   └── GasWell/  ← стратегии управления газовой скважиной
│   └── ReservoirProduction/ ← фабрики решателей
├── Properties/       ← логи, потоки, значения на гранях, JT
└── Solver/
    ├── FullImplicit/ ← полностью неявная схема
    └── SplittingMethod/ ← метод расщепления (ADI)
```

## Ключевые файлы по модулю

### Grids
| Файл | Содержание |
|---|---|
| `Defines.h` | Псевдонимы типов: `RealType`, `GridNodeValues2D`, `cptr`, `ptr` |
| `Grids2D.hpp` | `StructuredGrid2D`, `CylinderGridFactory` |
| `Grids1D.hpp` | 1D сетки (равномерная, логарифмическая) |
| `GridRefiners.hpp` | Алгоритмы сгущения сетки |

### Solver
| Файл | Содержание |
|---|---|
| `FullImplicit/Solver.hpp` | Главный шаблон полностью неявного решателя |
| `SplittingMethod/Solver.hpp` | ADI оркестрация |
| `SplittingMethod/SplitX.hpp` | Расщепление вдоль Z |
| `SplittingMethod/SplitY.hpp` | Расщепление вдоль R |
| `BoundaryConditions.hpp` | Шаблон `GeneralBC` |
| `CapacityTerm.hpp` | Накопительный член |

### Model/Heat
| Файл | Содержание |
|---|---|
| `TemperatureField.hpp` | 2D поле температуры с историей |
| `HeatSolver.hpp` | Решатель уравнения теплопереноса |
| `HeatBoundaryConditions.hpp` | ГУ I и II рода |
| `CompressibleGasTempSolverFactory.hpp` | Фабрика с JT |

### Model/Phases
| Файл | Содержание |
|---|---|
| `PhaseProperties.hpp` | Базовые типы свойств (`Viscosity`, `Density`, `JouleThomson`) |
| `GasPhaseProperties.hpp` | Структуры для газа (`PointGas`, `FieldGas`) |
| `GasFactory.hpp` | `GasPointFactory`, `GasFieldFactory`, `TableLinearPropertyFactory` |
| `ThermodynamicParameters.hpp` | z-фактор, уравнение состояния газа |

## Связанные заметки

- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Solvers — FullImplicit и SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Grids — 1D и 2D структурированные сетки]]
````
Стало:
````markdown
---
tags: [atlas, structure, modules]
date: 2026-04-22
updated: 2026-12-16
---

# Структура директорий и ключевые модули

Сквозная таблица контрактов и рецепты расширения для всех перечисленных модулей поддерживаются в `.agents/project/architecture-map.md`.

## Дерево директорий (`Injector/`, `LowCompressible/`, `GasProducer/`)

```text
Injector/ (75 .hpp + 2 .h = 77 заголовков, 0 .cpp)
├── Grids/                   ← сетки 1D/2D, координаты, сгущение, фабрики
│   └── Map/                 ← невладеющие Eigen::Map-отображения (CylinderGridRock)
├── History/                 ← временная сетка, режимы, History, ZeroRatesFactory
├── Model/
│   ├── Completion.hpp, ExtrudedCasingFactory.hpp ← конструкция скважины (кольца)
│   ├── Collector/           ← SomeCollector, LiquidCollector, GasCollector, MediumProperties
│   ├── Hydrodynamic/        ← SomeFluidField, SomeRatesFactory
│   │   ├── Compressible/    ← LC (CompressibleFluid, RatesFactory) и подкаталог Gas/
│   │   └── Incompressible/  ← аналитическая модель Дюпюи
│   ├── Heat/                ← TemperatureField, HeatSolver, HeatBC, TempSolverFactory
│   ├── Phases/              ← PhaseProperties, FluidFactory, ThermodynamicParameters, Gas*
│   ├── Well/                ← Well, WellHoles, CrossFlow, контроли LC и подкаталог GasWell/
│   └── ReservoirProduction/ ← CompressibleFluidSolverFactory, CompressibleGasSolverFactory, SolverUtils
├── Properties/              ← Field, Logs, LogsFactory, FlowField, FaceProperties, JT_FieldFactory
└── Solver/                  ← SolverManager, BoundaryConditions, EquationView, CapacityTerm, IC, State
    ├── FullImplicit/        ← Solver, WellRateControlSolver, SimpleIterationSolver
    └── SplittingMethod/     ← BaseSplit, SplitX, SplitY, Solver

LowCompressible/             ← Wrapper.h/.cpp, Defines.h, main.cpp (LowCompressibleGPN)
GasProducer/                 ← GasWrapper.h/.cpp, Defines.h, gas_main.cpp (GasProducerGPN)
InjectorUser/                ← separators.json (без C++-исходников)
```

## Ключевые файлы по модулям

### Grids и History
| Файл | Содержание |
|---|---|
| `Defines.h`, `CoordinateTypes.h` | Псевдонимы (`RealType`, `GridNodeValues2D`, `FaceValuesContainer`, `cptr`, `ptr`), `GeneralCoordinate`, `CartesianCoordinate`, `R_CylCoord` |
| `CoordinateSystem.hpp` | `CoordinateSystem2D/3D`, концепт `IStructuredGrid2D` |
| `Grids1D.hpp`, `ConcreteGrids.hpp`, `GridsFactory.hpp` | `GridDualStencils`, `GridDual`, `AxesGrid`, `RGrid`/`ZGrid`/`XGrid`/`YGrid`, `Grids::Factory` |
| `Grids2D.hpp`, `Map/Grids2DMap.hpp` | `StructuredGrid2D`, `StructuredCylinderGrid2DAxisymmetric`, `Grid2DMap` (`CylinderGridRock`) |
| `GridRefiners.hpp` | `EmptyRefiner`, `RefinerVerticle*`, `AbstractRefinerRadial` |
| `History.hpp`, `TemporalGrid.hpp`, `InjectorRegimes.hpp`, `ZeroRatesFactory.hpp` | `History`, `HistoryFactory`, `TemporalGridDual`, `InjectorRegimes`, `ZeroRatesFactory` |

### Solver
| Файл | Содержание |
|---|---|
| `SolverManager.hpp` | `SolverManager` и `SolverManagerGas` |
| `FullImplicit/Solver.hpp`, `WellRateControlSolver.hpp` | Линейные полностью неявные решатели (`LowCompressible`) |
| `FullImplicit/SimpleIterationSolver.hpp` | Нелинейный итерационный решатель (`GasProducer`) |
| `SplittingMethod/{BaseSplit,SplitX,SplitY,Solver}.hpp` | Метод расщепления (ADI) |
| `BoundaryConditions.hpp`, `EquationView.hpp`, `CapacityTerm.hpp` | `GeneralBC`, `BCFunctorBase`, `EmptyJT`, `EmptyConvectionField`, `EquationView`, `BaseNonlinearSolver`, `TemporalTerm` |

### Model/Heat и Model/Phases
| Файл | Содержание |
|---|---|
| `Heat/TemperatureField.hpp`, `HeatSolver.hpp` | 2D поле температуры (`JT_t` через `std::conditional_t`) и нелинейный `Heat::FullImplicit::FullImplicitSolver` |
| `Heat/HeatBoundaryConditions.hpp`, `CompressibleGasTempSolverFactory.hpp` | `HeatBC` и фабрика теплового решателя (`Capacity`, `Laplace`, `Convection`, `JT`) |
| `Phases/PhaseProperties.hpp`, `FluidFactory.hpp` | Теги свойств, `PhasePropertiesJT`, `Water`/`WaterJT`, `FluidFactory` |
| `Phases/GasPhaseProperties.hpp`, `GasFactory.hpp`, `ThermodynamicParameters.hpp` | `BaseGas`, `Gas` (`PointGas`, `FieldGas`), `GasPointFactory`, `GasFieldFactory`, `PointTD`/`ColumnTD`/`FieldTD`/`ConstTD` |

### Model/Collector, Completion, Well, Hydrodynamic и ReservoirProduction
| Файл | Содержание |
|---|---|
| `Collector/{SomeCollector,LiquidCollector,GasCollector,MediumProperties}.hpp` | `CoreSampleLogs`, `CollectorDataFactory`, `CollectorHeatDataFactory`, `LiquidRocksProps`, `GasRocksProps`, `MediumProperties` |
| `Completion.hpp`, `ExtrudedCasingFactory.hpp` | Конструкция колец скважины (`Casing`, `ExtrudedCasing`, `ExtrudedCasingFactory`) |
| `Well/{Well,WellHoles,WellFactory,CrossFlow,DefaultWellNmerics}.hpp` + `*Control.hpp`, `GasWell/*` | `IWellDesign`, `Well_Explicit`, `Well_KH`, `CrossFlows`, контроли LC (`Wells`) и GP (`GasWells`) |
| `Hydrodynamic/*`, `ReservoirProduction/*` | `SomeFluidField`, `SomeRatesFactory`, `CompressibleFluidSolverFactory`, `CompressibleGasSolverFactory` |

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Solvers — FullImplicit и SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Grids — 1D и 2D структурированные сетки]]
````

Файл 3: `vault/atlas/Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP.md`
Было:
````markdown
---
tags: [atlas, stack, dependencies]
date: 2026-04-22
---

# Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP

## Основные зависимости

| Библиотека | Версия | Источник | Назначение |
|---|---|---|---|
| **Eigen** | 3.x | `deps/eigen/` (git submodule) | Линейная алгебра, матрицы, SparseLU |
| **nlohmann_json** | v3.12.0 | FetchContent | Разбор JSON-конфигураций |
| **Catch2** | актуальный | `cmake/Catch2.cmake` | Тестовый фреймворк |
| **OpenMP** | системный | optional | Параллельные циклы |
| **Doxygen** | системный | optional | Генерация HTML/PDF |

## Стандарт C++

- **C++20** (задан в корневом CMakeLists.txt)
- Компилятор: MSVC с флагом `/bigobj` (из-за раздутия шаблонов)
- CMake: минимум 3.14

## Eigen в проекте

```cpp
using GridNodeValues2D = Eigen::ArrayXXd;   // поля давления, температуры
using LogValuesContainer = Eigen::ArrayX<RealType>;
using FaceValuesContainer = Eigen::Array<RealType, -1, -1>;
using MeshNodesContainer = Eigen::Array<RealType, 1, -1>;
// Решение СЛАУ:
Eigen::SparseLU<Eigen::SparseMatrix<RealType>> solver;
```

## CMake-организация

```
cmake/
├── Catch2.cmake      — скачивание и подключение Catch2
├── JSON_lib.cmake    — FetchContent для nlohmann_json
└── AddTest.cmake     — макрос add_catch2_test(name)
```

Сборочные цели:
- `LowCompressibleGPN` (DLL) + `LowCompressible` (EXE)
- `GasProducerGPN` (DLL) + `GasProducer` (EXE)
- `docs`, `docs-html` (Doxygen)

## Связанные заметки

- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Заголовочная библиотека — только hpp без cpp]]
````
Стало:
````markdown
---
tags: [atlas, stack, dependencies]
date: 2026-04-22
updated: 2026-12-16
---

# Стек технологий – C++20, Eigen, Catch2, nlohmann_json, OpenMP

## Основные зависимости

| Библиотека | Версия | Источник | Назначение |
|---|---|---|---|
| **Eigen** | 3.x | `deps/eigen/` (git submodule) | Линейная алгебра, `ArrayXX`, `SparseMatrix`, `SparseLU` |
| **nlohmann_json** | v3.12.0 | FetchContent | Разбор JSON-конфигураций (`gas_launch.json` и др.) |
| **Catch2** | v3.6.0 | `cmake/Catch2.cmake` | Модульные и интеграционные тесты (`32` файла `*_test.cpp`) |
| **OpenMP** | системный | optional | Параллельные циклы |
| **Doxygen** | системный | optional | Генерация HTML/PDF (тема `.doxygen/awesome-css`) |

## Стандарт C++ и стиль

- **C++20** (задан в корневом `CMakeLists.txt`), стиль кода и шаблонов – `.agents/skills/cpp-style/SKILL.md` и `.clang-format` (статический контроль: `python .agents/scripts/check_cpp_style.py --diff`).
- Компилятор: MSVC (Visual Studio 17 2022) с флагом `/bigobj` на целевых DLL (`LowCompressibleGPN`, `GasProducerGPN`).
- Для изолированных worktree подмодуль `deps/eigen` инициализируется с `--reference <REPO_ROOT>\.git\modules\deps\eigen`.

## Eigen в проекте (`Injector/Grids/Defines.h`)

```cpp
using GridNodeValues2D    = Eigen::ArrayXX<RealType>;        // nz × nr, поля давления и температуры
using MeshNodesContainer  = Eigen::ArrayX<RealType>;         // вектор-столбец по Z
using MeshNodesContainerT = Eigen::Array<RealType, 1, -1>;    // вектор-строка по R
using LogValuesContainer  = MeshNodesContainer;               // значения каротажа по Z
using FaceValuesContainer = GridNodeValues2D;                 // значения на гранях
// Решение СЛАУ:
Eigen::SparseLU<Eigen::SparseMatrix<RealType>> solver;
```

## CMake-организация

```text
cmake/
├── Catch2.cmake      – скачивание и подключение Catch2 v3.6.0
├── JSON_lib.cmake    – FetchContent для nlohmann_json
└── AddTest.cmake     – макрос add_catch2_test(name)
```

Сборочные цели:
- `LowCompressibleGPN` (DLL) + `LowCompressible` (EXE)
- `GasProducerGPN` (DLL) + `GasProducer` (EXE)
- `docs`, `docs-html`, `all-artifacts` (Doxygen)

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Заголовочная библиотека — только hpp без cpp]]
````

**Проверка после шага:**
- Профильная проверка: `python -c "import glob, re; print(sum(re.sub(r'\[\[[^\]]+\]\]','',open(p,encoding='utf-8').read()).count('\u2014') for p in glob.glob('vault/atlas/*.md')))"` -> ожидается `0` (было `40` вхождений вне `[[...]]`, имена файлов внутри `[[...]]` сохранены).
- Регресс: `не нужен` – меняются только файлы `vault/atlas/`.
- Инструменты / Математика / Vault: проверить валидность всех `[[wikilink]]` из `vault/atlas/*.md`.

**Подводные камни:** Сохранить точные формулы `face_area_axes1` и `face_area_axes2`, не сломать алиасы `[[...]]`.  
**Зависимости:** Требует: шаг 1. Блокирует: шаг 9.  
**Оценка:** ~3 файла, ~10 минут.

---

### Шаг 5: Интегрировать `architecture-map.md` и `cpp-style` в `.agents/skills/plan-task/SKILL.md` и `references/common.md` (+ очистка `common.md`)

**Цель:** Встроить обязательное чтение `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md` в процесс планирования `plan-task` и удалить диссертационные рудименты из `references/common.md`.  
**Файлы:**
- `.agents/skills/plan-task/SKILL.md`
- `.agents/skills/plan-task/references/common.md`  
**Охват / Место / Label:** `SKILL.md` (`L15`, `L65`, `L74`, `L84-L86`, `L95-L99`), `common.md` (`L1`, `L11-L18`, `L38`, `L44`, `L53-L55`, `L77-L85`, `L159`, `L176`, `L184-L186`).

**Контекст:**
Сейчас `plan-task/SKILL.md` в Фазе 1 (`L65`) отсылает только к `vault/atlas/` и `models-and-notation.md`, а `common.md` упоминает `check_cpp_style.py` только в 5-м слое (инструменты) и не требует от шага плана проверки соответствия `cpp-style` и архитектурным контрактам. Кроме того, в `common.md` сохранились следы старого диссертационного шаблона (`vault/knowledge/manuscripts/<slug>/`, `manuscript` в списке веток, `chapters:` и `checklist: <пункт чеклиста защиты или null>`).
- Первоисточник / Эталон: `.agents/skills/cpp-style/SKILL.md`, `00-draft.md` §1.1 В, `.agents/project/architecture-map.md` (Шаг 1).
- Слот профиля: Подтип 5 (Инструменты), Режим 3.
- Связи: `audit-plan` (Шаг 8), `check_plan_integrity.py`.

**Что сделать:**
1. В `.agents/skills/plan-task/SKILL.md`: добавить в `L65` чтение `.agents/project/architecture-map.md`, а при затрагивании C++/CMake – релевантных справочников `.agents/skills/cpp-style/SKILL.md`; добавить в `L86` проверку точки расширения архитектуры; добавить в `L97` требование соответствия блоков `Стало:` правилам `cpp-style`.
2. В `.agents/skills/plan-task/references/common.md`:
   - в `L1` и `L3` исправить «6 слоёв» на «5 слоёв» (согласовано с заголовком `§1`);
   - в Таблице слоёв (`L13-L14`) добавить `python .agents/scripts/check_cpp_style.py --diff` для C++/тестовых слоёв;
   - в `L38` добавить ссылку на `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md`;
   - в `L44` убрать ссылку на `vault/knowledge/manuscripts/<slug>/`, заменив на `vault/issues/<id-lowercase>/` / `vault/knowledge/`;
   - в `L53-L55` добавить `check_cpp_style.py --diff` для C++-шагов;
   - в шаблоне YAML frontmatter (`L77-L85`) убрать `manuscript`, `chapters:` и `checklist: <пункт чеклиста защиты или null>`, заменив ветки на `<bug|debt|tool|feat|res|val>/<id-lowercase>/<slug>`;
   - в Фазе 4 (`L184-L186`) добавить проверку контрактов по `architecture-map.md` и правил `cpp-style`.

**Изменения:**

Файл 1: `.agents/skills/plan-task/SKILL.md`
Было:
```markdown
Общие шаблоны, 6 слоёв верификации, правила проб, опрос автора, 3 раунда самоконтроля и команды PowerShell: [references/common.md](./references/common.md).
```
Стало:
```markdown
Общие шаблоны, 5 слоёв верификации, правила проб, опрос автора, 3 раунда самоконтроля и команды PowerShell: [references/common.md](./references/common.md).
```

Было:
```markdown
   - Прочитать строку в `vault/00-home/текущие приоритеты.md` (если задача в бэклоге) и профильные разделы `vault/atlas/` и `.agents/project/models-and-notation.md`.
```
Стало:
```markdown
   - Прочитать строку в `vault/00-home/текущие приоритеты.md` (если задача в бэклоге), `.agents/project/models-and-notation.md`, `.agents/project/architecture-map.md` и профильные разделы `vault/atlas/`; для задач по C++/CMake дополнительно прочитать релевантные справочники `.agents/skills/cpp-style/SKILL.md`.
```

Было:
```markdown
   - Проверить параллельные активные ветки и записи в 5 реестрах `vault/roadmap/` на конфликты по тем же файлам и строкам.
```
Стало:
```markdown
   - Проверить параллельные активные ветки и записи в 6 реестрах `vault/roadmap/` на конфликты по тем же файлам и строкам.
```

Было:
```markdown
1. **Фиксация Baseline:** снять реальные числа живым выполнением команд PowerShell или скриптов-проб по затронутым слоям 1–6 из `common.md` (без копирования устаревших цифр из памяти или старых описаний).
2. **Профильный анализ:** доказательство и 4-звенная цепочка (`BUG`), целевое состояние и 5 подтипов (`DEBT`/`TOOL`), Таблица 2.2 (`FEAT`), метрика, допуск до расчёта и сетка сценария (`VAL`).
```
Стало:
```markdown
1. **Фиксация Baseline:** снять реальные числа живым выполнением команд PowerShell или скриптов-проб по затронутым слоям 1–5 из `common.md` (без копирования устаревших цифр из памяти или старых описаний).
2. **Профильный анализ:** доказательство и 4-звенная цепочка (`BUG`), целевое состояние и 5 подтипов (`DEBT`/`TOOL`), Таблица 2.2 (`FEAT`), метрика, допуск до расчёта и сетка сценария (`VAL`); для C++-задач – выбор расширяемой абстракции/контракта по `.agents/project/architecture-map.md` и проверка ограничений `.agents/skills/cpp-style/SKILL.md`.
```

Было:
```markdown
   - полный блок **Стало** без пропусков и «по аналогии» (формулы LaTeX, функции, контракты, граничные случаи выписаны полностью; для `VAL` – трёхветвевое `Стало (по исходу сверки):`; при отсутствии первоисточника в `FEAT`/`DEBT` – явная пометка «материал от автора»);
```
Стало:
```markdown
   - полный блок **Стало** без пропусков и «по аналогии» (формулы LaTeX, функции, контракты, граничные случаи выписаны полностью; для C++-кода соблюдены правила `.agents/skills/cpp-style/SKILL.md` без `const_cast`, `using namespace` в `.hpp`, `tests/includes/` в ядре/DLL и `1ull` с `Eigen::Index`; для `VAL` – трёхветвевое `Стало (по исходу сверки):`; при отсутствии первоисточника в `FEAT`/`DEBT` – явная пометка «материал от автора»);
```

Было:
```markdown
   - обоснованное поле **Регресс** (`быстрый` | `полный` | `не нужен`) и точные команды проверки по 6 слоям с ожидаемым результатом.
3. **Малый `TOOL`/`DEBT` (Режим 3 из `references/type-debt.md`):** если задача меняет только `.agents/skills/`, настройки или `vault/` (без `.agents/scripts/*.py`, хуков, `biblio/*.py` и текста работы), сохраняется `Регресс: не нужен` (без сборки LaTeX), но **сжатие Baseline, Вариантов, Контекста или Верификации запрещено** – план оформляется в полном детализированном виде и проходит полный цикл аудита.
```
Стало:
```markdown
   - обоснованное поле **Регресс** (`быстрый` | `полный` | `не нужен`) и точные команды проверки по 5 слоям с ожидаемым результатом.
3. **Малый `TOOL`/`DEBT` (Режим 3 из `references/type-debt.md`):** если задача меняет только `.agents/skills/`, настройки или `vault/` (без `.agents/scripts/*.py`, хуков и C++-кода), сохраняется `Регресс: не нужен` (без сборки C++ / LaTeX), но **сжатие Baseline, Вариантов, Контекста или Верификации запрещено** – план оформляется в полном детализированном виде и проходит полный цикл аудита.
```

Файл 2: `.agents/skills/plan-task/references/common.md`
Было:
```markdown
# Общий каркас планирования, 6 слоёв верификации и шаблоны (`plan-task`)

Данный справочник задаёт общие правила, таблицу рабочих мест и 6 слоёв верификации (синхронизированную с `/implement`), канонический скелет шага и файла плана, регламенты проб и опроса автора, 3 раунда самоконтроля и команды PowerShell.
```
Стало:
```markdown
# Общий каркас планирования, 5 слоёв верификации и шаблоны (`plan-task`)

Данный справочник задаёт общие правила, таблицу рабочих мест и 5 слоёв верификации (синхронизированную с `/implement`), канонический скелет шага и файла плана, регламенты проб и опроса автора, 3 раунда самоконтроля и команды PowerShell.
```

Было:
```markdown
| **1. Ядро и бинарники (C++20)** | `Injector/`, `LowCompressible/`, `GasProducer/`, `InjectorUser/`, `CMakeLists.txt` | `cmake --preset default; cmake --build --preset release` (без новых предупреждений MSVC) | текущая активная ветка |
| **2. Тесты (Catch2 / CTest)** | `tests/*_test.cpp`, `tests/test_data/`, `tests/CMakeLists.txt` | `cmake -B build_tests -S tests -G "Visual Studio 17 2022"; cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure` (строго последовательно, без `-j`) | текущая активная ветка |
```
Стало:
```markdown
| **1. Ядро и бинарники (C++20)** | `Injector/`, `LowCompressible/`, `GasProducer/`, `InjectorUser/`, `CMakeLists.txt` | `python .agents/scripts/check_cpp_style.py --diff`; `cmake --preset default; cmake --build --preset release` (без новых предупреждений MSVC) | текущая активная ветка |
| **2. Тесты (Catch2 / CTest)** | `tests/*_test.cpp`, `tests/test_data/`, `tests/CMakeLists.txt` | `python .agents/scripts/check_cpp_style.py --diff`; `cmake -B build_tests -S tests -G "Visual Studio 17 2022"; cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure` (строго последовательно, без `-j`) | текущая активная ветка |
```

Было:
```markdown
- Связи: `\eqref{eq:…}`, приоритеты `[[текущие приоритеты]]`, нотация `[[models-and-notation]]` / `vault/atlas/`.

**Что сделать:**
1. … (конкретные действия, параметры, ветвления, контракты без «по аналогии»)
2. …

**Изменения:** *(включается для всех шагов, изменяющих текст, код, конфигурацию или vault; для интерактивных шагов `RES` вместо дословного текста статьи допускается фиксация целевой структуры файла в `vault/knowledge/manuscripts/<slug>/` и перечня вопросов/развилок; в VAL шаги 2–4 в probes/ не правят `.tex`)*
```
Стало:
```markdown
- Связи: `\eqref{eq:…}`, приоритеты `[[текущие приоритеты]]`, контракты `.agents/project/architecture-map.md`, нотация `.agents/project/models-and-notation.md` / `vault/atlas/`, стиль `.agents/skills/cpp-style/SKILL.md`.

**Что сделать:**
1. … (конкретные действия, параметры, ветвления, контракты без «по аналогии»)
2. …

**Изменения:** *(включается для всех шагов, изменяющих текст, код, конфигурацию или vault; для исследовательских шагов `RES` вместо дословного текста документа допускается фиксация целевой структуры заметки в `vault/issues/<id-lowercase>/` или `vault/knowledge/` и перечня гипотез/развилок; в VAL шаги 2–4 в `probes/` не правят `.tex`)*
```

Было:
```markdown
**Проверка после шага:**
- Профильная проверка: `<точные команды: cmake --build / ctest -R <фильтр> / py_compile / проба / проверка дублей ID + ожидаемый результат>`
- Регресс: `быстрый` | `полный` | `не нужен` – `<явное обоснование выбора>`
- Инструменты / Математика / Vault: `<размерности и пределы / сравнение stdout с <base> / цели [[…]]>`
```
Стало:
```markdown
**Проверка после шага:**
- Профильная проверка: `<точные команды: check_cpp_style.py --diff (для C++) / cmake --build / ctest -R <фильтр> / py_compile / проба / проверка дублей ID + ожидаемый результат>`
- Регресс: `быстрый` | `полный` | `не нужен` – `<явное обоснование выбора>`
- Инструменты / Математика / Vault: `<контракты architecture-map.md / размерности и пределы / сравнение stdout с <base> / цели [[…]]>`
```

Было:
```markdown
branch: <bug|debt|tool|feat|manuscript|val>/<id-lowercase>/<slug>
base: <текущая активная ветка | plan-2027-stage | project-setup>
chapters: [<номера глав или []>]
checklist: <пункт чеклиста защиты или null>
# Профильные поля (по типу задачи):
```
Стало:
```markdown
branch: <bug|debt|tool|feat|res|val>/<id-lowercase>/<slug>
base: <текущая активная ветка | plan-2027-stage | project-setup>
# Профильные поля (по типу задачи):
```

Было:
```markdown
- **Ключевые параметры:** <для BUG: затронутые главы и label; для DEBT/TOOL: охват было → станет; для FEAT: источники и новые label; для VAL: эталон, допуск и число точек сценария>
```
Стало:
```markdown
- **Ключевые параметры:** <для BUG: затронутые модули/файлы и `\label`; для DEBT/TOOL: охват было → станет; для FEAT: источники и новые символы/`\label`; для VAL: эталон, допуск и число точек сценария>
```

Было:
```markdown
2. **Большое число однотипных развилок ($> 8$):** сводятся в выписку `vault/issues/<id-lowercase>/probes/extracts/<шаг>-recommendations.md` (шаблон в `type-debt.md`); индивидуальные вопросы через `ask_question` задаются только по пунктам, затрагивающим приоритеты проекта, выводы глав или опубликованные утверждения, а для остальных задаётся один сводный вопрос о принятии таблицы рекомендаций.
```
Стало:
```markdown
2. **Большое число однотипных развилок ($> 8$):** сводятся в выписку `vault/issues/<id-lowercase>/probes/extracts/<шаг>-recommendations.md` (шаблон в `type-debt.md`); индивидуальные вопросы через `ask_question` задаются только по пунктам, затрагивающим приоритеты проекта, итоговые выводы или опубликованные утверждения, а для остальных задаётся один сводный вопрос о принятии таблицы рекомендаций.
```

Было:
```markdown
- **Раунд 1: Полнота.** Все выявленные в Фазе 1 места (звенья цепочки `BUG`, места долга `DEBT`/`TOOL`, строки Таблицы 2.2 и снимаемые ограничения `FEAT`, точки сценария и три исхода `VAL`), а также границы `In-scope`/`Out-of-scope`, отброшенные гипотезы и ограничения автора из `00-draft.md` распределены и отражены в плане ($\le 15$ шагов); все ⚠️ чеклиста закрыты; у каждого шага указаны проверка и `Регресс`; граф зависимостей ацикличен; учтены обязательные места повторов.
- **Раунд 2: Корректность и целостность структуры.** Все файлы, `\label`, ключи `.bib`, заметки `[[<AuthorYear>]]`, гипотезы `1.2` из `00-draft.md` и файлы в `refs/`/`manuscript/images/` проверены на диске (`<base>`); блоки «Было» дословно совпадают с актуальным содержимым; формулы в «Стало» выписаны целиком и сверены; числа baseline подтверждены живыми командами/пробами; файл плана проверен командой `python .agents/skills/audit-plan/scripts/check_plan_integrity.py "vault/plans/<id-lowercase> <slug>.md"` (`rc=0`, без дубля frontmatter, заголовка, секции старта и шагов).
- **Раунд 3: Автономность.** Каждый шаг выполним в чистом worktree без контекста диалога и не содержит «телеграфных» заглушек («по аналогии», «добавить тесты/проверки» без спецификации); указаны полные пути от корня, физическое/логическое «ПОЧЕМУ», страницы источников, точные команды и ожидания проверок, а также секция «## Как начать работу по этому плану».
```
Стало:
```markdown
- **Раунд 1: Полнота.** Все выявленные в Фазе 1 места (звенья цепочки `BUG`, места долга `DEBT`/`TOOL`, строки Таблицы 2.2 и снимаемые ограничения `FEAT`, точки сценария и три исхода `VAL`), а также границы `In-scope`/`Out-of-scope`, отброшенные гипотезы и ограничения автора из `00-draft.md` распределены и отражены в плане ($\le 15$ шагов); для C++-задач проверено встраивание в существующие абстракции по `.agents/project/architecture-map.md`; все ⚠️ чеклиста закрыты; у каждого шага указаны проверка и `Регресс`; граф зависимостей ацикличен; учтены обязательные места повторов.
- **Раунд 2: Корректность и целостность структуры.** Все файлы, `\label`, ключи `.bib`, заметки `[[<AuthorYear>]]`, гипотезы `1.2` из `00-draft.md` и файлы в `refs/` проверены на диске (`<base>`); блоки «Было» дословно совпадают с актуальным содержимым; C++-блоки «Стало» проверены на соответствие `.agents/skills/cpp-style/SKILL.md` (и предусмотрен прогон `check_cpp_style.py --diff`); формулы в «Стало» выписаны целиком и сверены; числа baseline подтверждены живыми командами/пробами; файл плана проверен командой `python .agents/skills/audit-plan/scripts/check_plan_integrity.py "vault/plans/<id-lowercase> <slug>.md"` (`rc=0`, без дубля frontmatter, заголовка, секции старта и шагов).
- **Раунд 3: Автономность.** Каждый шаг выполним в чистом worktree без контекста диалога и не содержит «телеграфных» заглушек («по аналогии», «добавить тесты/проверки» без спецификации); указаны полные пути от корня, физическое/логическое «ПОЧЕМУ», страницы источников (или контракты `architecture-map.md`), точные команды и ожидания проверок, а также секция «## Как начать работу по этому плану».
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/plan-task/SKILL.md",".agents/skills/plan-task/references/common.md" -Pattern "checklist:|manuscripts|chapters:|6 сло|в 5 реестрах|выводы глав|затронутые главы|biblio/\*\.py|текста работы"` -> ожидается `0` совпадений; `Select-String ... -Pattern "architecture-map|check_cpp_style"` -> не менее `6` совпадений.
- Регресс: `не нужен` – правятся только `.md` файлы навыка `plan-task`.
- Инструменты / Математика / Vault: проверить, что в `plan-task/SKILL.md` и `common.md` сохранены все инструкции для `audit-plan` и `check_plan_integrity.py`.

**Подводные камни:** Не задеть строку `120` в `SKILL.md` (`–`/`—` при замене старой ячейки таблицы `vault/roadmap/`).  
**Зависимости:** Требует: шаг 1. Блокирует: шаг 6, шаг 7, шаг 9.  
**Оценка:** ~2 файла, ~8 минут.

---

### Шаг 6: Интегрировать `architecture-map.md` и `cpp-style` в `type-feat.md` и `type-debt.md` (+ очистка `Draft/`)

**Цель:** Добавить обязательный гейт архитектурного проектирования и соответствия `cpp-style` в `type-feat.md` и `type-debt.md`, а также удалить чужую ссылку `Draft/` в `type-debt.md`.  
**Файлы:**
- `.agents/skills/plan-task/references/type-feat.md`
- `.agents/skills/plan-task/references/type-debt.md`  
**Охват / Место / Label:** `type-feat.md` (`L11`, `L24`, `L30-L43`, `L53`, `L61`, `L85`), `type-debt.md` (`L11`, `L40-L46`, `L69`, `L86-L90`).

**Контекст:**
При планировании новой фичи (`FEAT`) или рефакторинга (`DEBT`) в `Injector/` необходимо явно ответить, какую существующую абстракцию расширяет задача, какие конкретные классы выступают образцом (например, `Well*Control`, `CollectorDataFactory`, `EmptyJT` + `std::conditional_t`), какие фабрики/обёртки обновляются и соблюдаются ли правила `cpp-style`. Кроме того, в `type-debt.md#L11` сохранилась ссылка на несуществующую в проекте папку `Draft/`.
- Первоисточник / Эталон: Шаг 1, `.agents/skills/cpp-style/SKILL.md`, `00-draft.md` §1.1 В и §3.
- Слот профиля: Подтип 5 (Инструменты), Режим 3.
- Связи: `type-feat.md` Таблица 2.2, `type-debt.md` Подтипы 1–2 и 4–5.

**Что сделать:**
1. В `type-feat.md` добавить `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md` в список источников (`L11`), в Фазу 1 п. 4 (`L24`), в Таблицу 2.2 (`L31-L42` – добавив строгий вопрос о расширяемой абстракции, образцах и точках сборки), в проверки подтипов 1–2 (`L53`, `L61`) и в пункт #8 чеклиста (`L85`).
2. В `type-debt.md` убрать `Draft/` (`L11` $\to$ `reports/*.tex`, `plans-2027/*.tex`), добавить `architecture-map.md` и `check_cpp_style.py --diff` в Подтипы 1, 2 и 4 (`L40`, `L43-L46`, `L69`) и в пункты #1 и #4 чеклиста (`L84`, `L87`).

**Изменения:**

Файл 1: `.agents/skills/plan-task/references/type-feat.md`
Было:
```markdown
- постановки и заметки архитектуры/физики (`.agents/project/models-and-notation.md`, `reports/*.tex`, `vault/atlas/`, `vault/knowledge/math/`, `vault/knowledge/physics-to-code/`);
- действующие интерфейсы `Injector/` (`namespace GPN`), `LowCompressible/`, `GasProducer/` и тесты `tests/`.
```
Стало:
```markdown
- карта архитектуры и физические постановки (`.agents/project/architecture-map.md`, `.agents/project/models-and-notation.md`, `reports/*.tex`, `vault/atlas/`, `vault/knowledge/math/`, `vault/knowledge/physics-to-code/`);
- стандарт C++20 `.agents/skills/cpp-style/SKILL.md`, действующие интерфейсы `Injector/` (`namespace GPN`), `LowCompressible/`, `GasProducer/` и тесты `tests/`.
```

Было:
```markdown
4. **Архитектура и Backward Compatibility:** определить затронутые шаблоны (`Injector/`, `LowCompressibleGPN`, `GasProducerGPN`), фабрики `cptr<T>`, `std::conditional_t` (без `dynamic_cast`), форматы JSON/CSV и поведение при выключенной новой опции (по умолчанию старые сценарии не должны менять результат).
```
Стало:
```markdown
4. **Архитектурный гейт и Backward Compatibility:** по `.agents/project/architecture-map.md` явно зафиксировать: (а) какую базовую абстракцию/шаблон/концепт расширяет задача (`SomeWell`, `SomeFluidField`, `CollectorDataFactory`, `AbstractRefinerRadial`, `BCFunctorBase` и т.д.); (б) какие конкретные реализации взяты за образец; (в) какие фабрики и обёртки (`*SolverFactory`, `Wrapper`, `GasWrapper`) обновляются без копипаста и без включения `tests/includes/`; (г) соблюдение `cpp-style` (`cptr<const T>`, `std::conditional_t`, без `dynamic_cast`, `const_cast`, `using namespace` в `.hpp`) и обратную совместимость JSON/CSV при выключенной новой опции.
```

Было:
```markdown
3. Обозначения в коде и заметках согласованы с `vault/atlas/` и `vault/knowledge/glossary.md`.
4. Включены граничные и вырожденные случаи ($Q_s = 0$, $w_i < 0$, нулевая проницаемость слоёв, идеальный газ).

*Выбор варианта:* минимум 2 варианта реализации сравниваются по критериям `FEAT`: физико-математическая корректность, обратная совместимость, header-only статический полиморфизм (`cptr<T>`, `std::conditional_t`) и производительность.
```
Стало:
```markdown
3. Для каждой C++-строки Таблицы 2.2 указана расширяемая абстракция из `.agents/project/architecture-map.md` и заимствуемый образец реализации (а также ограничения против legacy-костылей из §4 карты).
4. Обозначения в коде и заметках согласованы с `vault/atlas/` и `vault/knowledge/glossary.md`.
5. Включены граничные и вырожденные случаи ($Q_s = 0$, $w_i < 0$, нулевая проницаемость слоёв, идеальный газ).

*Выбор варианта:* минимум 2 варианта реализации сравниваются по критериям `FEAT`: физико-математическая корректность, обратная совместимость, встраивание в существующую архитектуру (`architecture-map.md`, `cpp-style`: статический полиморфизм, концепты, владение без копипаста) и производительность.
```

Было:
```markdown
5. Проверка: `cmake --build --preset release`, `build_tests` (без новых предупреждений), последовательный `ctest`.
```
Стало:
```markdown
5. Проверка: `python .agents/scripts/check_cpp_style.py --diff`, `cmake --build --preset release`, `build_tests` (без новых предупреждений MSVC), последовательный `ctest`.
```

Было:
```markdown
6. Проверка: `cmake --build --preset release`, `build_tests`, последовательный `ctest`, обновление `vault/atlas/`, `vault/knowledge/math/` и `reports/*.tex`.
```
Стало:
```markdown
6. Проверка: `python .agents/scripts/check_cpp_style.py --diff`, `cmake --build --preset release`, `build_tests`, последовательный `ctest`, обновление `vault/atlas/`, `.agents/project/architecture-map.md` (если добавлена новая абстракция/реализация), `vault/knowledge/math/` и `reports/*.tex`.
```

Было:
```markdown
- [ ] **8. Предупреждения MSVC и стиль C++20:** нет новых предупреждений компилятора, нет `dynamic_cast`, move default / copy delete соблюдены.
```
Стало:
```markdown
- [ ] **8. Предупреждения MSVC и стиль C++20 (`cpp-style`):** пройдён `check_cpp_style.py --diff` (0 `[ERROR]`), соблюдена `architecture-map.md`, нет новых предупреждений компилятора, нет `dynamic_cast`, `const_cast`, `using namespace` в `.hpp` и `1ull` с `Eigen::Index`, move default / copy delete соблюдены.
```

Файл 2: `.agents/skills/plan-task/references/type-debt.md`
Было:
```markdown
2. **Запрет выдумывания научного текста:** заполнение заглушек и закрытие `% TODO` выполняется строго по первоисточникам автора (`[[<AuthorYear>]]`, `Draft/`); при отсутствии источника формируется явный вопрос автору.
```
Стало:
```markdown
2. **Запрет выдумывания научного текста:** заполнение заглушек и закрытие `% TODO` выполняется строго по первоисточникам автора (`[[<AuthorYear>]]`, `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/`); при отсутствии источника формируется явный вопрос автору.
```

Было:
```markdown
4. Проверка: `cmake --build --preset release` и `build_tests` (без новых предупреждений), последовательный `ctest`.

### Подтип 2: Рефакторинг и декомпозиция модулей
1. Карта затронутых шаблонов (`SomeCollector`, `Completion`, `FullImplicitSolver`, `TemperatureField`, `LogsFactory`), заголовочных файлов и тестов.
2. Пошаговая декомпозиция с сохранением header-only структуры `Injector/` и обновлением `CMakeLists.txt` (если затронуты `LowCompressible/`/`GasProducer/`/`tests/`).
3. Обязательная **Таблица «Было – Стало»** в шаге плана (публичный интерфейс, инварианты, владение `cptr<T>`).
4. Проверка: `cmake --build --preset release`, `build_tests`, `ctest`, обновление `vault/atlas/`.
```
Стало:
```markdown
4. Проверка: `python .agents/scripts/check_cpp_style.py --diff`, `cmake --build --preset release` и `build_tests` (без новых предупреждений), последовательный `ctest`.

### Подтип 2: Рефакторинг и декомпозиция модулей
1. Сверка с `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md`: карта затронутых шаблонов, концептов, фабрик и тестов (`SomeCollector`, `Completion`, `FullImplicit::Solver`, `SimpleIterationSolver`, `TemperatureField`, `LogsFactory`).
2. Пошаговая декомпозиция с сохранением header-only структуры `Injector/` (цель 300–400 строк на заголовок, без `tests/includes/` и без `using namespace` в `.hpp`) и обновлением `CMakeLists.txt` (если затронуты `LowCompressible/`/`GasProducer/`/`tests/`).
3. Обязательная **Таблица «Было – Стало»** в шаге плана (публичный интерфейс, инварианты, владение `cptr<const T>` / `Copy = delete`, `Move = default`).
4. Проверка: `python .agents/scripts/check_cpp_style.py --diff`, `cmake --build --preset release`, `build_tests`, последовательный `ctest`, обновление `.agents/project/architecture-map.md` и `vault/atlas/`.
```

Было:
```markdown
3. Проверка: полная сборка `cmake --build --preset release`, `build_tests` и последовательный `ctest`.
```
Стало:
```markdown
3. Проверка: `python .agents/scripts/check_cpp_style.py --diff`, полная сборка `cmake --build --preset release`, `build_tests` и последовательный `ctest`.
```

Было:
```markdown
- [ ] **1. Все места найдены:** Grep по всему проекту, включая `Injector/`, `LowCompressible/`, `GasProducer/`, `tests/` и `vault/`.
- [ ] **2. Целостность сборки:** `CMakeLists.txt` (включая `tests/CMakeLists.txt`) и `#include` обновлены в том же шаге, нет висящих зависимостей.
- [ ] **3. Неизменность поведения:** составлена Таблица «Было – Стало» при рефакторинге; численные результаты не деградировали.
- [ ] **4. Предупреждения MSVC:** сборка `Release` и `build_tests` без новых предупреждений.
```
Стало:
```markdown
- [ ] **1. Все места найдены:** Grep по всему проекту (`Injector/`, `LowCompressible/`, `GasProducer/`, `tests/`, `vault/`) и сверка с `.agents/project/architecture-map.md`.
- [ ] **2. Целостность сборки и границы слоёв:** `CMakeLists.txt` (включая `tests/CMakeLists.txt`) и `#include` обновлены в том же шаге, нет висящих зависимостей и `#include <tests/...>` в ядре/DLL.
- [ ] **3. Неизменность поведения:** составлена Таблица «Было – Стало» при рефакторинге; численные результаты не деградировали.
- [ ] **4. Предупреждения MSVC и стиль `cpp-style`:** `check_cpp_style.py --diff` (0 `[ERROR]`), сборка `Release` и `build_tests` без новых предупреждений.
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/plan-task/references/type-feat.md",".agents/skills/plan-task/references/type-debt.md" -Pattern "Draft/|\u2014"` -> `0` совпадений; `Select-String ... -Pattern "architecture-map|check_cpp_style"` -> не менее `8` совпадений.
- Регресс: `не нужен` – правятся только справочники `plan-task`.
- Инструменты / Математика / Vault: сохранены все 3 режима матрицы `type-debt.md` и Таблица 2.2 `type-feat.md`.

**Подводные камни:** Сохранить нумерацию и форматирование Таблицы 2.2 и чеклистов.  
**Зависимости:** Требует: шаг 1, шаг 5. Блокирует: шаг 9.  
**Оценка:** ~2 файла, ~8 минут.

---

### Шаг 7: Вычистить чужие следы в `type-bug.md`, `type-val.md` и `type-res.md` и встроить `architecture-map.md`/`cpp-style`

**Цель:** Заменить все диссертационные/плёночные и инородные решательные рудименты в `type-bug.md`, `type-val.md` и `type-res.md` (включая `выводые`, `CPR/GMRES`, `BiCGStab`/`LGMRES`/`IMPES`, `ОФП`) на реальные сущности, пределы и документы `InjectorGPN`, добавив проверку по `architecture-map.md` и `cpp-style`.  
**Файлы:**
- `.agents/skills/plan-task/references/type-bug.md`
- `.agents/skills/plan-task/references/type-val.md`
- `.agents/skills/plan-task/references/type-res.md`  
**Охват / Место / Label:** `type-bug.md` (все 6 разделов, включая `L9, L21, L24, L33-L38, L43-L64, L97-L118`), `type-val.md` (`L29-L43`, `L65-L68`, `L96-L112`), `type-res.md` (`L14-L16`, `L27`, `L37-L39`).

**Контекст:**
В `type-bug.md` сейчас описаны «пять архетипов ошибок (специальность 1.1.9)», предельные переходы $\mathrm{Bi}_m \to \infty$, $\mathrm{Pe} \to \infty$, $\sigma \to 0$, $M \to \infty$, «толщина плёнки $\varepsilon$», несуществующие колонки `известные баги.md` (`Где`, `Что не так`, `Приоритет к защите`, `Подробности`), скрипты `achievement_fig/`, `Figs/src/`, несуществующие команды `/review-math`, `/review-formal`, `/review-content` и «аннотация и выводы». В `type-val.md` на `L96-L103` остались `t_{sc}, a_{sc}`, «в главе, выводах, выводы рукописи, положениях на защиту и аннотация и выводые», «для главы и положений».
- Первоисточник / Эталон: `AGENTS.md`, `.agents/project/models-and-notation.md`, `.agents/project/architecture-map.md`, `vault/roadmap/известные баги.md`, `vault/roadmap/валидационные кейсы.md`, `00-draft.md` §1.1 В и §3.
- Слот профиля: Подтип 5 (Инструменты), Режим 3.
- Связи: `cpp-style/references/testing-cpp.md` (Catch2-тесты), `reports/*.tex`, `plans-2027/*.tex`.

**Что сделать:**
1. В `type-bug.md` заменить блоки с чужими следами (согласно `Было:` / `Стало:` ниже), переведя терминологию на `InjectorGPN` (СЛАУ, Catch2, `reports/*.tex`, `plans-2027/*.tex`, реальные пределы: идеальный газ $T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$, $S_{\mathrm{ad}} = \phi\,\partial P/\partial t$; $Q_s = 0 \Rightarrow$ гидростатика и геотерма; вырождение в `LowCompressible` / `PointGas`; непроницаемые слои `is_permeable == 0`) и добавив `architecture-map.md` / `check_cpp_style.py --diff`.
2. В `type-val.md` убрать чужие следы (`главы`, `положения на защиту`, `выводые`, `t_{sc}, a_{sc}`), заменить их на реальные документы (`reports/*.tex`, `plans-2027/04-validation.tex`, `vault/knowledge/validation/`, `текущие приоритеты.md`) и добавить `check_cpp_style.py --diff` для Шага 6 (`tests/*_test.cpp`).
3. В `type-res.md` заменить чужие численные/фильтрационные термины (`CPR/GMRES`, `ОФП`, `BiCGStab vs LGMRES, IMPES vs FIM`) на реальные методы и модели `InjectorGPN` (`Eigen::SparseLU`, `SimpleIterationSolver`, `FullImplicit` vs `SplittingMethod` ADI, идеальный газ/JT/ЗКЦ) и добавить сверку с `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md` (`check_cpp_style.py --diff`).

**Изменения:**

Файл 1: `.agents/skills/plan-task/references/type-bug.md`
Было:
```markdown
## 1. Главный императив: Нелокальность ошибки и доказательность

**Ошибка в рукописи почти никогда не живёт в одном месте.** При исправлении коэффициента, знака или формулы изменяются последующие выкладки и пределы, нарушаются значения на графиках и в таблицах, искажаются выводы по главе, заключение, приоритеты проекта и аннотация и выводы.

План исправления обязан вскрыть полную **четырёхзвенную цепочку распространения ошибки**:
$$\text{1. Источник} \to \text{2. Точка возникновения} \to \text{3. Выкладки вниз по тексту} \to \text{4. Репрезентация перед читателем и оппонентами}.$$

**Научный текст от себя не выдумывается.** Исправление – это верная формула, строгое согласование зависимых мест и академически безупречная оговорка при расхождении с опубликованной статьёй автора.
```
Стало:
```markdown
## 1. Главный императив: Нелокальность ошибки и доказательность

**Ошибка в симуляторе или постановке почти никогда не живёт в одном месте.** При исправлении коэффициента, знака, граничного условия или формулы изменяются матрица СЛАУ, тепловые/гидродинамические потоки и пределы, нарушаются регрессионные тесты Catch2 и расчёты `LowCompressible` / `GasProducer`, а также расходится изложение в `reports/*.tex`, `plans-2027/*.tex` и `vault/`.

План исправления обязан вскрыть полную **четырёхзвенную цепочку распространения ошибки**:
$$\text{1. Источник (код/формула/единицы)} \to \text{2. Точка возникновения} \to \text{3. Зависимые модули, СЛАУ и тесты} \to \text{4. Документы, отчёты и база знаний}.$$

**Научные и физические утверждения от себя не выдумываются.** Исправление – это корректная реализация и формула, строгое согласование зависимых мест (включая `reports/*.tex` и `vault/`) и честная фиксация причин в `vault/knowledge/debugging/`.
```

Было:
````markdown
### 2.1. Фаза 1: Исследование текста и трассировка
1. **Карточка:** прочитать `vault/roadmap/известные баги.md` (**Где**, **Что не так**, **Приоритет к защите**, **Подробности**) и заметку в `vault/knowledge/debugging/` (при наличии).
2. **Валидация цитаты:** найти фрагмент на диске через Grep (5–8 слов); прочитать окрестности $\pm 40$ строк (физический смысл, посылки, выводы).
3. **Трассировка вверх и вниз:** проверить места вызова и включения заголовков в `Injector/`, `LowCompressible/`, `GasProducer/`, `tests/`, а также формулы и заметки в `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/` и `vault/00-home/текущие приоритеты.md`.
4. **Сверка с моделью/эталоном:** сверить математическую постановку с `.agents/project/models-and-notation.md`, `vault/atlas/` и `vault/knowledge/math/` или `physics-to-code/` (и при необходимости с материалами в `d:\Lessons\Grants\2025\GPN\Injector\refs\`). Установить характер ошибки: баг реализации C++ или неточность численной схемы/постановки.
5. **Рисунки, таблицы и границы:** проверить `fig:` и `tab:`; зафиксировать выкладки, которые не должны затрагиваться правкой.

### 2.2. Фаза 2: Доказательство ошибки, варианты и согласование
- **Доказательство ошибки:** точная цитата (`файл:строка`, label) и строгое физико-математическое доказательство (пересчёт, проверка размерности, предельные переходы, сверка со статьёй, при необходимости – SymPy-проба в `vault/issues/<id-lowercase>/probes/`).
- **Цепочка распространения (`§2.2` плана):** выписать все 4 звена (откуда пришла $\to$ точка возникновения $\to$ зависимые выкладки $\to$ где видна читателю).
- **Варианты исправления:** минимум два варианта (суть, совместимость с публикацией и текст оговорки, последствия для выводов/графиков/положений, трудоёмкость). Если вариант меняет формулировку приоритеты проекта, согласование с автором через `ask_question` обязательно.

### 2.3. Фаза 3: Этапность шагов
1. Подготовка и Baseline (контрольная сборка `cmake --build --preset release`, сборка тестов `build_tests` + последовательный прогон `ctest --test-dir build_tests -C Release --output-on-failure` и воспроизводящий Catch2-тест/проба).
2. Исправление в точке возникновения.
3. Пошаговое распространение по зависимым выкладкам (один шаг на логическую группу).
4. Согласование чисел, таблиц и рисунков (`achievement_fig/`, `Figs/src/`).
5. Обязательные места повторения (выводы по главе, выводы рукописи, приоритеты проекта и выводы рукописей).
6. Контрольная сборка, разбор лога и профильные рецензии (`/review-math`, `/review-formal`, `/review-content`).
7. Обновление `vault/` (реестр, `vault/atlas/`, `vault/knowledge/debugging/`, заметка `[[<AuthorYear>]]`).

---

## 3. Пять архетипов ошибок (специальность 1.1.9)

### Архетип 1: Ошибка в выкладке / формуле / знаке
- *Характер:* неверный знак в операторе конвекции, пропущенный множитель при обезразмеривании, неверная степень масштабирующего параметра или предел интегрирования.
- *Методика проверки:* (1) приведение каждого слагаемого к единицам СИ; (2) проверка предельных переходов: квазистационарное приближение при $t \gg 1$, бесконечная интенсивность внешнего массообмена $\mathrm{Bi}_m \to \infty$, поршневое вытеснение при числе Пекле $\mathrm{Pe} \to \infty$, вырождение в монодисперсный слой при $\sigma \to 0$, классическая модель при $M \to \infty$; (3) символьная проба на SymPy.

### Архетип 2: Численное несоответствие (текст vs таблица vs рисунок vs статья)
- *Сценарий А (Опечатка в тексте):* расчёт и график верны – исправляется только текст и пояснения.
- *Сценарий Б (Ошибка в данных/графике):* кривая построена по дефектной формуле или параметрам – план явно решает, перестраивается ли график скриптом (`achievement_fig/`, `Figs/src/`) с заменой файла, либо перестроение выделяется в отдельную задачу `DEBT` с временной оговоркой в тексте.

### Архетип 3: Нарушение нотации и терминологии
- Один символ для разных величин ($\varepsilon$ как толщина плёнки и малый параметр) или конфликт с таблицей нотации в `.agents/project/models-and-notation.md` и `vault/knowledge/glossary.md`. У одного термина и символа – строго одно значение по всей работе.

### Архетип 4: Библиография, ссылки и `\label`
- Метки строго по стандарту (`eq:<гл>.<N>`, `sec:<гл>.<N>`, `fig:<гл>.<N>`, `tab:<гл>.<N>`); при вставке между существующими формулами используются буквенные суффиксы (`eq:2.15a`, `eq:2.15b`) без сдвига сквозной нумерации. Внешние ключи – в `biblio/external.bib`, материалы проекта – в `biblio/author.bib`.

### Архетип 5: Дефект в опубликованной статье автора
- **Недопустимо:** обвинительные или оценочные обороты («в нашей прежней статье допущена грубая ошибка», «авторы ошиблись»).
- **Обязательно:** в рукопись вносится правильное уравнение, а расхождение оформляется канонической оговоркой:
  - `В публикации \cite{key} в данном выражении допущена опечатка в знаке третьего слагаемого; корректная форма уравнения имеет вид...`
  - либо `В работе \cite{key} коэффициент $k$ был приведён в предварительном приближении; последовательный асимптотический анализ даёт...`
- Факт расхождения фиксируется в `vault/knowledge/math/` или `vault/knowledge/literature/<AuthorYear>.md`.

---

## 4. Типовой шаблон SymPy-пробы (`probes/<скрипт>.py`)

```python
import sys
import sympy as sp

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

t, r, R, D, c0, M = sp.symbols("t r R D c0 M", positive=True)
c_old = ...
c_new = ...

lim_old = sp.limit(c_old, M, sp.oo)
lim_new = sp.limit(c_new, M, sp.oo)
flux = -D * sp.diff(c_new, r).subs(r, R)

print(f"Предел старой формулы: {lim_old}")
print(f"Предел новой формулы: {lim_new}")
print(f"Поток массы: {flux}")
assert lim_new == expected_limit, "Предельный переход не совпал с эталоном!"
```

---

## 5. Профильные слоты и Чеклист 12 подводных камней `BUG`

### Профильные слоты шапки и шага:
- В шапке плана (`§2`): `### 2.1. Доказательство ошибки` и `### 2.2. Четырёхзвенная цепочка ошибки`.
- В каждом шаге (`common.md` §2): поле `**Label:** <eq:/sec:/fig:/tab:>`, в контексте – **Доказательство ошибки**, **Место в цепочке** (точка возникновения / выкладка / вывод / положение), **Связанные формулы** (`\eqref`).

### Чеклист 12 подводных камней `BUG` (разметка ✅ / ⚠️ / ❌):
- [ ] **1. Все зависимые места найдены:** Grep по `\label`, символам и числам (`0.115`, `11.5\%`).
- [ ] **2. Выкладки ниже по тексту:** исправленная формула подставлена во все последующие преобразования.
- [ ] **3. Предельные переходы:** сохранены пределы ($M \to \infty$, $\mathrm{Bi}_m \to \infty$, $\mathrm{Pe} \to \infty$, $\sigma \to 0$, квазистационарный предел).
- [ ] **4. Физическая размерность и знаки:** проверены размерность каждого слагаемого и знаки диссипативных/источниковых членов.
- [ ] **5. Базовая нотация:** нет коллизий с `.agents/project/models-and-notation.md` и `vault/knowledge/glossary.md`.
- [ ] **6. Рисунки и таблицы:** числа на графиках, в таблицах и подписях согласованы; задан скрипт перестроения или вынесена задача `DEBT`.
- [ ] **7. Обязательные места повторения:** проверены выводы глав, выводы рукописи, `текущие приоритеты.md` и аннотация и выводы.
- [ ] **8. Расхождение с опубликованной статьёй:** оформлена академическая оговорка (Архетип 5) либо аргументирован отказ.
- [ ] **9. Связь с параллельными задачами:** проверено отсутствие конфликтующих веток.
- [ ] **10. Решения автора:** соблюдено правило решённого вопроса (`vault/knowledge/decisions/`).
- [ ] **11. Сборка LaTeX:** парность скобок, замкнутость окружений, единственность `\label`.
- [ ] **12. Автономия исполнителя:** исчерпывающие блоки «Было/Стало» для выполнения в worktree.

---

## 6. Критерии завершения (`DoD`) и итоговый отчёт для `BUG`

**DoD:** ошибка устранена в точке возникновения; исправлены все зависимые места; добавлен регрессионный unit-тест Catch2 (`tests/*_test.cpp`, `#pragma region`); сборка `cmake --build --preset release` и `build_tests` проходит без новых предупреждений MSVC; последовательный `ctest --test-dir build_tests -C Release --output-on-failure` зелёный; обновлены `CHANGELOG.md`, `vault/` (включая `knowledge/debugging/`) и GitHub Issue.  
**В итоговом отчёте (`SKILL.md`) дополнительно указать:** затронутые главы, затронутые `\label`, влияние на приоритеты проекта.
````
Стало:
````markdown
### 2.1. Фаза 1: Исследование кода/постановки и трассировка
1. **Карточка:** прочитать строку в `vault/roadmap/известные баги.md` (`ID | Название | Приоритет | Статус | План | Ветка | Описание`), черновик `vault/issues/<id-lowercase>/00-draft.md` и заметку в `vault/knowledge/debugging/` (при наличии).
2. **Валидация фрагмента:** найти дефектный код/формулу на диске через Grep (5–8 слов); прочитать окрестности $\pm 40$ строк (физический смысл, контракты шаблонов, граничные условия, знаки).
3. **Трассировка вверх и вниз:** проверить места вызова, специализации и включения заголовков в `Injector/`, `LowCompressible/`, `GasProducer/`, `tests/`, а также формулы и заметки в `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/` и `vault/00-home/текущие приоритеты.md`.
4. **Сверка с архитектурой, моделью и стилем:** сверить математическую постановку и контракты с `.agents/project/models-and-notation.md`, `.agents/project/architecture-map.md`, `vault/atlas/` и `vault/knowledge/math/` / `physics-to-code/` (при необходимости – с `refs/`), а C++-исправления – с `.agents/skills/cpp-style/SKILL.md`. Установить характер ошибки: баг реализации C++ (UB/`const_cast`, единицы, знак, индекс) или неточность численной схемы/постановки.
5. **Границы правки и тесты:** проверить существующие тесты Catch2 в `tests/*_test.cpp`; зафиксировать инварианты, которые не должны деградировать.

### 2.2. Фаза 2: Доказательство ошибки, варианты и согласование
- **Доказательство ошибки:** точная цитата (`файл:строка`, символ или `\label`) и строгое доказательство (воспроизводящий тест Catch2 или Python/SymPy-проба в `vault/issues/<id-lowercase>/probes/`, пересчёт единиц СИ, проверка знаков и предельных переходов).
- **Цепочка распространения (`§2.2` плана):** выписать все 4 звена (источник $\to$ точка возникновения $\to$ зависимые модули/СЛАУ/тесты $\to$ документы и база знаний).
- **Варианты исправления:** минимум два варианта (суть, влияние на публичные интерфейсы `Wrapper.h`/`GasWrapper.h` и архитектуру по `architecture-map.md`, совместимость с `reports/*.tex`, трудоёмкость). Если вариант меняет приоритеты проекта или публичное API, согласование с автором через `ask_question` обязательно.

### 2.3. Фаза 3: Этапность шагов
1. Подготовка и Baseline (`python .agents/scripts/check_cpp_style.py --diff`, контрольная сборка `cmake --preset default; cmake --build --preset release`, сборка `build_tests` + последовательный прогон `ctest --test-dir build_tests -C Release --output-on-failure` и воспроизводящий тест/проба).
2. Исправление в точке возникновения (с соблюдением `cpp-style`).
3. Пошаговое распространение по зависимым шаблонам, обёрткам и `reports/*.tex`/`plans-2027/*.tex`.
4. Добавление регрессионного Catch2-теста в `tests/*_test.cpp` (`#pragma region`, проверка в `Release` и `Debug` для `assert`/`throw`).
5. Проверка стиля и сборок (`check_cpp_style.py --diff`, `cmake --build --preset release`, `build_tests`, последовательный `ctest`, или `xelatex`/`text_check.py` при правке `.tex`).
6. Обновление `CHANGELOG.md` (под `## [Unreleased]`) и `vault/` (реестр, `vault/atlas/`, `vault/knowledge/debugging/`).

---

## 3. Пять архетипов ошибок (`InjectorGPN`)

### Архетип 1: Ошибка в выкладке / формуле / знаке / СЛАУ
- *Характер:* неверный знак в операторе конвекции или источнике (`JT`, адиабатический член), пропущенная единица в $(1 + \rho c_p \varepsilon_I)$, перепутанная граница `West`/`East`/`South`/`North`, неверная диагональная регуляризация `(1.0 - is_permeable())`.
- *Методика проверки:* (1) приведение каждого слагаемого к единицам СИ (`Па`, `К`, `с`, `кг`, `м`); (2) проверка предельных переходов `InjectorGPN`: идеальный газ ($T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$, $S_{\mathrm{ad}} = \phi\,\partial P/\partial t$), нулевой дебит ($Q_s = 0 \Rightarrow$ гидростатика в стволе и геотерма), вырождение в `LowCompressible` / `PointGas` (`EmptyJT`), непроницаемые слои (`is_permeable == 0`); (3) проба на SymPy/Python и регрессионный Catch2-тест.

### Архетип 2: Ошибка единиц измерения и расхождения GP vs LC vs отчёты
- *Сценарий А (Единицы в C++ или CSV/JSON):* смешение `K/bar` и `K/Pa` для $\varepsilon_I$, бар и Па, пользовательских $(P_s, T_s)$ и пластовых условий в `RFP`/`BHR`.
- *Сценарий Б (Расхождение в документах `reports/*.tex` / `plans-2027/*.tex`):* если ошибка затронула формулы или таблицы отчёта, в план включается согласование `.tex` и пересборка (`xelatex` / `plans-2027/build.ps1`), а при затрагивании графиков – перестроение или выделение в отдельную задачу `DEBT`.

### Архетип 3: C++ UB, владение, индексы Eigen и нарушение нотации
- Мутация `const`-полей через `const_cast` (`BUG-002`), висячие ссылки на временные выражения Eigen (`auto` вместо явного типа), смешение `1ull` и `Eigen::Index`, `assert` на внешних входах вместо `throw` (вырезается в `Release`), конфликт символов с `.agents/project/models-and-notation.md` и `vault/knowledge/glossary.md`.

### Архетип 4: Опечатки в библиографии, ссылках и `\label`
- Метки в `reports/*.tex` / `plans-2027/*.tex` сохраняют уникальность без сдвига существующей нумерации. Внешние ключи – в `biblio/external.bib`, материалы проекта – в `biblio/author.bib`.

### Архетип 5: Дефект в опубликованной статье / раннем отчёте автора
- **Недопустимо:** обвинительные или оценочные обороты («в прежней версии допущена грубая ошибка», «авторы ошиблись»).
- **Обязательно:** в документ вносится корректная форма, а расхождение оформляется нейтральной академической оговоркой и фиксируется в `vault/knowledge/math/` или `vault/knowledge/debugging/`.

---

## 4. Типовой шаблон SymPy/Python-пробы (`probes/<скрипт>.py`)

```python
import sys
import sympy as sp

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

T, alpha_T, rho, cp, phi = sp.symbols("T alpha_T rho cp phi", positive=True)
eps_I = (alpha_T * T - 1) / (rho * cp)
eta_S = (1 + rho * cp * eps_I) / (rho * cp)

# Предел идеального газа: alpha_T * T = 1 => eps_I = 0, rho * cp * eta_S = 1
eps_ideal = sp.simplify(eps_I.subs(alpha_T * T, 1))
ad_weight_ideal = sp.simplify((1 + rho * cp * eps_I).subs(alpha_T * T, 1))

print(f"eps_I (ideal gas) = {eps_ideal}")
print(f"adiabatic_weight (ideal gas) = {ad_weight_ideal}")
assert eps_ideal == 0 and ad_weight_ideal == 1, "Предел идеального газа нарушен!"
```

---

## 5. Профильные слоты и Чеклист 12 подводных камней `BUG`

### Профильные слоты шапки и шага:
- В шапке плана (`§2`): `### 2.1. Доказательство ошибки` и `### 2.2. Четырёхзвенная цепочка ошибки`.
- В каждом шаге (`common.md` §2): поле `**Охват / Место / Label:**` (`файл:строка`, символ или `\label`), в контексте – **Доказательство ошибки**, **Место в цепочке**, **Связанные модули/формулы**.

### Чеклист 12 подводных камней `BUG` (разметка ✅ / ⚠️ / ❌):
- [ ] **1. Все зависимые места найдены:** Grep по символам, `#include`, `\label` во всех целевых каталогах `Injector/` и `tests/`.
- [ ] **2. Соответствие `architecture-map.md` и `cpp-style`:** правка не вносит новых антипаттернов (`const_cast`, `using namespace` в `.hpp`, `tests/includes/`), пройден `check_cpp_style.py --diff`.
- [ ] **3. Предельные переходы:** проверены идеальный газ ($T\alpha_T = 1$), $Q_s = 0$, вырождение в `LowCompressible` / `PointGas` и непроницаемые слои (`is_permeable == 0`).
- [ ] **4. Физическая размерность и знаки:** проверены единицы СИ (включая `K/Pa` vs `K/bar`, $(P_s, T_s)$) и знаки диссипативных/источниковых/граничных членов.
- [ ] **5. Базовая нотация:** нет коллизий с `.agents/project/models-and-notation.md` и `vault/knowledge/glossary.md`.
- [ ] **6. Регрессионный тест Catch2:** добавлен тест в `tests/*_test.cpp` (`#pragma region`), проверяющий также `Release`-сборку.
- [ ] **7. Обязательные места повторения:** проверены смежные решатели (`LC` и `GP`), `reports/*.tex`, `plans-2027/*.tex`, `vault/atlas/` и `текущие приоритеты.md`.
- [ ] **8. Расхождение с отчётом/статьёй:** при затрагивании опубликованного текста оформлена нейтральная оговорка (Архетип 5).
- [ ] **9. Связь с параллельными задачами:** проверено отсутствие конфликтующих веток.
- [ ] **10. Решения автора:** соблюдено правило решённого вопроса (`vault/knowledge/decisions/`).
- [ ] **11. Сборка C++ / LaTeX:** `Release` и `Debug` без новых предупреждений MSVC, последовательный `ctest` (без `-j`); для `.tex` – чистая сборка `xelatex` / `build.ps1`.
- [ ] **12. Автономия исполнителя:** исчерпывающие блоки «Было/Стало» для выполнения в worktree.

---

## 6. Критерии завершения (`DoD`) и итоговый отчёт для `BUG`

**DoD:** ошибка устранена в точке возникновения; исправлены все зависимые места; пройден `python .agents/scripts/check_cpp_style.py --diff`; добавлен регрессионный unit-тест Catch2 (`tests/*_test.cpp`, `#pragma region`); сборка `cmake --build --preset release` и `build_tests` (`Release` и `Debug`) проходит без новых предупреждений MSVC; последовательный `ctest --test-dir build_tests -C Release --output-on-failure` (и `Debug`) зелёный; обновлены `CHANGELOG.md`, `vault/` (включая `knowledge/debugging/`) и GitHub Issue.  
**В итоговом отчёте (`SKILL.md`) дополнительно указать:** затронутые модули/`\label`, подтверждённый предел/инвариант, влияние на приоритеты проекта.
````

Файл 2: `.agents/skills/plan-task/references/type-val.md`
Было:
```markdown
### 2.2. Специфика Фаз 1–2 (`VAL`)
- **Фаза 1:** прочитать `vault/roadmap/валидационные кейсы.md`, профильные заметки из `vault/knowledge/` и `plans-2027/04-validation.tex`; выписать **дословную формулировку проверяемого сценария**, упрощающие допущения, сверить единицы и обозначения и составить **таблицу сценария**. Если эталон требует данных пользователя – опросить до Фазы 3.
```
Стало:
```markdown
### 2.2. Специфика Фаз 1–2 (`VAL`)
- **Фаза 1:** прочитать `vault/roadmap/валидационные кейсы.md`, профильные заметки из `vault/knowledge/`, `.agents/project/architecture-map.md` (чтобы не менять продуктивное ядро при построении стенда) и `plans-2027/04-validation.tex`; выписать **дословную формулировку проверяемого сценария**, упрощающие допущения, сверить единицы и обозначения и составить **таблицу сценария**. Если эталон требует данных пользователя – опросить до Фазы 3.
```

Было:
```markdown
| **1. Подтверждено** | Расхождение $\le$ допуска во всех точках сценария | В рукопись вносится точная фраза о верификации с методом, диапазоном и max расхождением; модель/вывод сохраняются без ограничений |
| **2. Подтверждено в части области** | Расхождение $\le$ допуска при $p \le p_{\text{crit}}$ и превышает при $p > p_{\text{crit}}$ | В текст и выводы вводится количественная оговорка границы ($p \le p_{\text{crit}}$) и оценка расхождения; уточняются ограничения модели в `vault/atlas/` и `vault/knowledge/math/` |
| **3. Не подтверждено** | Расхождение $>$ допуска во всей целевой области | **Подгонка запрещена.** Итог фиксируется в заметке как отрицательный; исполнитель останавливается и запрашивает решение автора: переформулировать как качественную оценку / скорректировать модель / выделить задачу `BUG` |
```
Стало:
```markdown
| **1. Подтверждено** | Расхождение $\le$ допуска во всех точках сценария | В `plans-2027/04-validation.tex` / `reports/*.tex` и `vault/knowledge/validation/` вносится точная фраза о верификации с методом, диапазоном и max расхождением; модель/вывод сохраняются без ограничений |
| **2. Подтверждено в части области** | Расхождение $\le$ допуска при $p \le p_{\text{crit}}$ и превышает при $p > p_{\text{crit}}$ | В отчёт и заметки вводится количественная оговорка границы ($p \le p_{\text{crit}}$) и оценка расхождения; уточняются ограничения модели в `vault/atlas/` и `vault/knowledge/math/` |
| **3. Не подтверждено** | Расхождение $>$ допуска во всей целевой области | **Подгонка запрещена.** Итог фиксируется в заметке как отрицательный; исполнитель останавливается и запрашивает решение автора: уточнить допущения сценария / скорректировать постановку / выделить задачу `BUG` |
```

Было:
```markdown
6. **Шаг 6 – Оформление теста в Catch2 / CTest:** при подтверждении перенос проверки в `tests/*_test.cpp` (с `#pragma region`) и регистрация в `tests/CMakeLists.txt`.
```
Стало:
```markdown
6. **Шаг 6 – Оформление теста в Catch2 / CTest:** при подтверждении перенос проверки в `tests/*_test.cpp` (с `#pragma region` и соблюдением `.agents/skills/cpp-style/references/testing-cpp.md` + `check_cpp_style.py --diff`) и регистрация в `tests/CMakeLists.txt`.
```

Было:
```markdown
  - *При исходе «Не подтверждено»:*
    <остановка перед правкой положений, запрос решения автора и проект оговорки / ограничения формулировки>
```
Стало:
```markdown
  - *При исходе «Не подтверждено»:*
    <остановка перед правкой отчёта/модели, запрос решения автора и проект оговорки / ограничения формулировки>
```

Было:
```markdown
- [ ] **3. Согласование нотации и масштабов:** безразмерные масштабы ($t_{sc}$, $a_{sc}$) эталона и главы совпадают; пересчёт выписан.
- [ ] **4. Прозрачность параметров сценария:** у каждого числа указан источник в главе или статье.
- [ ] **5. Сходимость численного эталона:** проверена на двух вложенных сетках ($N$ и $2N$) или двух порогах `rtol`/`atol` и на точном пределе.
- [ ] **6. Достоверность экспериментального эталона:** указаны единицы СИ, погрешность опыта и оцифровки, первоисточник.
- [ ] **7. Запрет скрытой подгонки:** параметры модели не подбираются под эталон; калибровка отделена от тестовой выборки.
- [ ] **8. Проработка исхода «не подтверждено»:** явно определены ограничения для главы и положений (с выносом правки положений на решение автора).
- [ ] **9. Оформление чисел в тексте:** точка/запятая по языку документа, единицы СИ, значащие цифры согласованы с допуском.
- [ ] **10. Согласование обязательных повторов:** итог отражён в главе, выводах, выводы рукописи, положениях на защиту и аннотация и выводые.
- [ ] **11. Изоляция от параллельных задач:** нет конфликтов с параллельными ветками по тем же разделам.
- [ ] **12. Чистота сборки LaTeX:** сохранён синтаксис, парность скобок, уникальность `\label` и `\cite`.

---

## 6. Критерии завершения (`DoD`) и итоговый отчёт для `VAL`

**DoD:** метрика и допуск не менялись; воспроизводимый тест или скрипт `probes/<имя>.py` прошёл самопроверку и выдал полную таблицу сверки; оформлена заметка `vault/knowledge/validation/<тема>.md`; сборка и последовательный `ctest --test-dir build_tests -C Release --output-on-failure` пройдены без предупреждений; обновлены `CHANGELOG.md`, реестр `валидационные кейсы.md`, `текущие приоритеты.md` и GitHub Issue.  
**В итоговом отчёте (`SKILL.md`) дополнительно указать:** проверяемый результат (`\label`, глава), тип эталона, зафиксированную метрику и допуск, объём сценария (число точек), сводку правки по каждому из трёх исходов.
```
Стало:
```markdown
- [ ] **3. Согласование нотации и единиц:** единицы СИ/промысловые и определения параметров ($P_s, T_s$, $Z, \mu, c_p, \varepsilon_I, \eta_S$) у эталона и `Injector/` совпадают; пересчёт выписан.
- [ ] **4. Прозрачность параметров сценария:** у каждого числа указан источник в `reports/*.tex`, `plans-2027/*.tex`, JSON или литературе.
- [ ] **5. Сходимость численного эталона:** проверена на двух вложенных сетках ($N$ и $2N$, в т.ч. логарифмической $r_i = r_0 q^i$) или двух шагах по времени ($\tau$ и $\tau/2$) и на точном пределе.
- [ ] **6. Достоверность внешнего эталона:** указаны единицы СИ, погрешность данных/схемы и первоисточник.
- [ ] **7. Запрет скрытой подгонки:** параметры модели не подбираются под эталон; калибровка отделена от контрольной сверки.
- [ ] **8. Проработка исхода «не подтверждено»:** явно определены границы применимости и действия по итогам (уточнение постановки или постановка задачи `BUG`).
- [ ] **9. Оформление чисел в тексте:** точка как десятичный разделитель (по `AGENTS.md`), единицы СИ, значащие цифры согласованы с допуском.
- [ ] **10. Согласование обязательных повторов:** итог отражён в `plans-2027/04-validation.tex` / `reports/*.tex`, `vault/knowledge/validation/`, `валидационные кейсы.md` и `текущие приоритеты.md`.
- [ ] **11. Изоляция от параллельных задач:** нет конфликтов с параллельными ветками по тем же модулям/разделам.
- [ ] **12. Чистота сборки C++ и LaTeX:** при добавлении теста Catch2 пройден `check_cpp_style.py --diff`, сборка `Release`/`Debug` без предупреждений MSVC и последовательный `ctest`; для `.tex` – чистая сборка `xelatex` / `build.ps1`.

---

## 6. Критерии завершения (`DoD`) и итоговый отчёт для `VAL`

**DoD:** метрика и допуск не менялись; воспроизводимый тест или скрипт `probes/<имя>.py` прошёл самопроверку и выдал полную таблицу сверки; оформлена заметка `vault/knowledge/validation/<тема>.md`; при добавлении теста Catch2 пройден `python .agents/scripts/check_cpp_style.py --diff`; сборка и последовательный `ctest --test-dir build_tests -C Release --output-on-failure` пройдены без предупреждений; обновлены `CHANGELOG.md`, реестр `валидационные кейсы.md`, `текущие приоритеты.md` и GitHub Issue.  
**В итоговом отчёте (`SKILL.md`) дополнительно указать:** проверяемый результат (`\label`, модуль), тип эталона, зафиксированную метрику и допуск, объём сценария (число точек), сводку правки по каждому из трёх исходов.
```

Файл 3: `.agents/skills/plan-task/references/type-res.md`
Было:
```markdown
| **1. Параметрический скан (`parameter-sweep`)** | Исследование влияния параметров сетки, шага времени, порогов CPR/GMRES или допусков Ньютона на сходимость и точность | Протокол/таблица в `vault/issues/<id>/`, скрипты/пробы в `probes/` (C++/Python), графики в `results/` / `_work/` |
| **2. Проверка гипотезы (`hypothesis-test`)** | Аналитическая или численная проверка теоретического предположения (баланс массы, предельные случаи ОФП, свойства Якобиана) | Выкладки и численные пробы в `vault/issues/<id>/probes/`, заметка в `vault/knowledge/` |
| **3. Сравнение схем (`scheme-comparison`)** | Сопоставление точности, устойчивости и скорости сходимости разных аппроксимаций или прекондиционеров (например, BiCGStab vs LGMRES, IMPES vs FIM) | Таблица сходимости по $\Delta x$ и $\Delta t$, рекомендации для `FEAT`/`DEBT` |
| **4. Прототипирование модели (`model-prototyping`)** | Предварительная проверка новой физической модели или алгоритма перед оформлением полноценной задачи `FEAT` | Заметка в `vault/knowledge/`, прототип в `probes/`, список дочерних задач `/draft` |
```
Стало:
```markdown
| **1. Параметрический скан (`parameter-sweep`)** | Исследование влияния параметров сетки (`q`, `z_minor_step`), шага времени, итераций простой точки/Ньютона (`SimpleIterationSolver`) или допусков `Eigen::SparseLU` на сходимость и точность | Протокол/таблица в `vault/issues/<id>/`, скрипты/пробы в `probes/` (C++/Python), графики в `results/` / `_work/` |
| **2. Проверка гипотезы (`hypothesis-test`)** | Аналитическая или численная проверка теоретического предположения (баланс массы и тепла, предельные случаи идеального газа/JT/ЗКЦ, свойства матрицы СЛАУ) | Выкладки и численные пробы в `vault/issues/<id>/probes/`, заметка в `vault/knowledge/` |
| **3. Сравнение схем (`scheme-comparison`)** | Сопоставление точности, устойчивости и скорости сходимости разных дискретизаций и решателей (например, `FullImplicit::Solver` vs `SplittingMethod::Solver` ADI, upwind vs центральные разности, `PointGas` vs `FieldGas`) | Таблица сходимости по $\Delta r$, $\Delta z$ и $\Delta t$, рекомендации для `FEAT`/`DEBT` |
| **4. Прототипирование модели (`model-prototyping`)** | Предварительная проверка новой физической модели или алгоритма (в рамках контрактов `architecture-map.md`) перед оформлением полноценной задачи `FEAT` | Заметка в `vault/knowledge/`, прототип в `probes/`, список дочерних задач `/draft` |
```

Было:
```markdown
2. **Фиксация базового кода и параметров:**
   - Указать конкретные файлы (`Injector/...`, `tests/*_test.cpp`, `reports/*.tex`) и точные параметры сетки, шага времени и решателя, от которых отталкивается эксперимент.
```
Стало:
```markdown
2. **Фиксация базового кода и параметров:**
   - Указать конкретные файлы (`Injector/...`, `tests/*_test.cpp`, `reports/*.tex`), затронутые контракты по `.agents/project/architecture-map.md` (а для C++-прототипов – ограничения `.agents/skills/cpp-style/SKILL.md`) и точные параметры сетки, шага времени и решателя, от которых отталкивается эксперимент.
```

Было:
```markdown
3. **Шаг K+1 – Фиксация выводов в Vault:** оформление итогового отчёта в `vault/knowledge/` (или `vault/issues/<id-lowercase>/`) и при необходимости – постановка дочерних задач (`BUG`/`FEAT`/`VAL`) через `/draft`.
```
Стало:
```markdown
3. **Шаг K+1 – Фиксация выводов в Vault:** проверка C++-проб через `python .agents/scripts/check_cpp_style.py --diff` (при затрагивании C++), оформление итогового отчёта в `vault/knowledge/` (или `vault/issues/<id-lowercase>/`) и при необходимости – постановка дочерних задач (`BUG`/`FEAT`/`VAL`) через `/draft`.
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/plan-task/references/type-bug.md",".agents/skills/plan-task/references/type-val.md",".agents/skills/plan-task/references/type-res.md" -CaseSensitive -Pattern "1\.1\.9|плёнк|Bi_m|выводые|защит|\bположени|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП|\u2014"` -> ожидается `0` совпадений.
- Регресс: `не нужен` – правятся только `.md` файлы справочников `plan-task`.
- Инструменты / Математика / Vault: проверить корректность формулы идеального газа в шаблоне SymPy `type-bug.md` ($\varepsilon_I = (\alpha_T T - 1)/(\rho c_p) \to 0$, $1 + \rho c_p \varepsilon_I \to 1$).

**Подводные камни:** Сохранить корректные правила для `.tex` отчётов `reports/*.tex` и `plans-2027/*.tex` (Архетип 4 и 5), убрав только диссертационные рудименты.  
**Зависимости:** Требует: шаг 1, шаг 5. Блокирует: шаг 9.  
**Оценка:** 3 файла, ~12 минут.

---

### Шаг 8: Интегрировать `architecture-map.md` и `cpp-style` в `audit-plan` (`SKILL.md`, `dimensions.md`, `checklists.md`)

**Цель:** Обеспечить независимую проверку планов в `audit-plan` по `.agents/project/architecture-map.md` (встраивание в существующие абстракции, отсутствие legacy-костылей) и по `.agents/skills/cpp-style/SKILL.md` (включая запуск `check_cpp_style.py`).  
**Файлы:**
- `.agents/skills/audit-plan/SKILL.md`
- `.agents/skills/audit-plan/references/dimensions.md`
- `.agents/skills/audit-plan/references/checklists.md`
- `.agents/skills/audit-plan/references/templates.md`  
**Охват / Место / Label:** `SKILL.md` (`L88`, `L112`), `dimensions.md` (`L16-L27`, `L39`, `L50-L64`, `L84-L86`, `L130`, `L143`), `checklists.md` (`L55-L71`), `templates.md` (`L73`). *(Файл `.agents/agents/plan-auditor/agent.md` уже ссылается на `.agents/skills/audit-plan/SKILL.md` и в правке не нуждается).*

**Контекст:**
Сейчас `audit-plan` проверяет планы по 7 измерениям, ссылаясь на `vault/atlas/` и `models-and-notation.md`, но не загружает `architecture-map.md` и `cpp-style/SKILL.md` и не запускает `check_cpp_style.py` при аудите C++-планов. В `dimensions.md` также встречаются устаревшие формулировки «главы и статьи» (`L27`, `L51`, `L63`).
- Первоисточник / Эталон: Шаг 1, `.agents/skills/cpp-style/SKILL.md`, `00-draft.md` §1.1 В и §3.
- Слот профиля: Подтип 5 (Инструменты), Режим 3.
- Связи: `plan-task` (Шаги 5–7), `plan-auditor/agent.md`.

**Что сделать:**
1. В `audit-plan/SKILL.md`: добавить `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md` в Фазу 1.3 (`L88`) и `check_cpp_style.py` в Фазу 2.3 (`L112`).
2. В `audit-plan/references/dimensions.md`: добавить в Измерение 0A (`L20-L24`), 1B (`L50-L53`) и 2 (`L63`) проверку встраивания в существующие абстракции по `architecture-map.md` и соблюдения правил `cpp-style` (без `const_cast`, `using namespace` в `.hpp`, `tests/includes/` в ядре/DLL, `1ull` с `Eigen::Index`, копипаста решателей); уточнить в `1B.4` (`L51`), что `text_check.py` применяется к `.tex`/научной прозе, а C++-блоки проверяются по `cpp-style`.
3. В `audit-plan/references/checklists.md`: добавить запуск `python .agents/scripts/check_cpp_style.py <файлы>` в `§3` при аудите C++-задач.

**Изменения:**

Файл 1: `.agents/skills/audit-plan/SKILL.md`
Было:
```markdown
   - релевантные цели и ограничения в `vault/00-home/текущие приоритеты.md`, `vault/atlas/` и `.agents/project/models-and-notation.md`;
   - принятые ранее решения в `vault/knowledge/decisions/`.
```
Стало:
```markdown
   - релевантные цели и ограничения в `vault/00-home/текущие приоритеты.md`, `vault/atlas/`, `.agents/project/models-and-notation.md` и `.agents/project/architecture-map.md`;
   - при наличии C++/CMake-шагов – профильные справочники `.agents/skills/cpp-style/SKILL.md`;
   - принятые ранее решения в `vault/knowledge/decisions/`.
```

Было:
```markdown
2. Запуск синтаксических и стилевых проверок (предупреждения MSVC `warnings = errors`, `py_compile`).
```
Стало:
```markdown
2. Запуск синтаксических и стилевых проверок (предупреждения MSVC `warnings = errors`, `python .agents/scripts/check_cpp_style.py <целевые-C++-файлы>`, `py_compile`, `text_check.py` для `.tex`).
```

Файл 2: `.agents/skills/audit-plan/references/dimensions.md`
Было:
```markdown
2. **Полнота охвата:** План затрагивает всю цепочку распространения: исходный код/формулу, вызовы/выкладки, тесты, графики, документацию и итоговые выводы.
3. **Отсутствие избыточности:** План сфокусирован строго на задаче; исключены попутные правки соседних параграфов и стилистический рефакторинг нерелевантного текста.
4. **Критерии завершения:** Выполнение критериев однозначно доказывает решение задачи; невозможно закрыть задачу при сохранившемся дефекте.
5. **Корректность типа:** Задача классифицирована верно (новое содержание – FEAT; исправление дефекта – BUG; технический долг без нового содержания – DEBT; сверка с независимым эталоном – VAL).

### 0B. Верность анализа
1. **Цепочка дефекта (BUG):** Пройти по шагам исходного вывода: ошибка действительно зарождается в указанном месте и имеет заявленные последствия (поиск по вхождениям формулы и чисел).
2. **Опора на первоисточник (FEAT, BUG со сверкой):** Открыть заметку литературы/источника и при необходимости файл в `refs/` (или `refs/`): формулы, коэффициенты и допущения плана строго соответствуют источнику с учётом нотации.
```
Стало:
```markdown
2. **Полнота охвата и архитектурное встраивание:** План затрагивает всю цепочку распространения (исходный код/формулу, вызовы/фабрики/`Wrapper`/`GasWrapper`, тесты, `reports/*.tex`/`plans-2027/*.tex`, `vault/`). Для C++-задач (`FEAT`, `DEBT`, `BUG`) план расширяет существующую абстракцию/контракт из `.agents/project/architecture-map.md`, а не дублирует решатели/классы (отклонение на копипаст вместо композиции или копирование legacy-долгов §4 – 🔴/🟡).
3. **Отсутствие избыточности:** План сфокусирован строго на задаче; исключены попутные правки соседних секций и нерелевантный рефакторинг (правило нулевого раздувания diff из `cpp-style`).
4. **Критерии завершения:** Выполнение критериев однозначно доказывает решение задачи; невозможно закрыть задачу при сохранившемся дефекте.
5. **Корректность типа:** Задача классифицирована верно (новое содержание – FEAT; исправление дефекта – BUG; технический долг без нового содержания – DEBT; сверка с независимым эталоном – VAL; инфраструктура агента – TOOL; исследование – RES).

### 0B. Верность анализа
1. **Цепочка дефекта (BUG):** Пройти по шагам исходного вывода/кода: ошибка действительно зарождается в указанном месте и имеет заявленные последствия (поиск по вхождениям символов, формулы и чисел).
2. **Опора на первоисточник (FEAT, BUG со сверкой):** Открыть заметку литературы/источника и при необходимости файл в `refs/` или `reports/*.tex`: формулы, коэффициенты и допущения плана строго соответствуют источнику с учётом нотации.
```

Было:
```markdown
1. **Существование файлов:** Все указанные файлы существуют на диске. Файлы вне git (`refs/`, `refs/`, экспериментальные таблицы) находятся в основном каталоге проекта, о чём в плане сделана явная оговорка.
```
Стало:
```markdown
1. **Существование файлов:** Все указанные файлы существуют на диске. Файлы вне git (`refs/`, экспериментальные таблицы) находятся в основном каталоге проекта, о чём в плане сделана явная оговорка.
```

Было:
```markdown
4. **Академический стиль в «Стало»:** Отсутствуют выдуманные фрагменты, кальки, антропоморфизмы и пустые анонсирующие фразы. Проверить фрагменты через `text-check.py`.
5. **Согласованность нотации:** Обозначения блока «Стало» строго согласованы с базовой нотацией проекта и глоссарием (`vault/knowledge/glossary.md`).
```
Стало:
```markdown
4. **Стиль текста и C++20 в «Стало»:** Для LaTeX/прозы отсутствуют выдуманные фрагменты и кальки (проверка через `.agents/scripts/text_check.py`). Для C++-кода соблюдены правила `.agents/skills/cpp-style/SKILL.md`: без `const_cast` по `const`-полям, без `using namespace` в `.hpp`, без `#include <tests/includes/...>` в ядре/DLL, без `1ull` с `Eigen::Index`, с корректным `Copy = delete` / `Move = default` и `cptr<const T>`.
5. **Согласованность нотации и контрактов:** Обозначения и контракты блока «Стало» строго согласованы с `.agents/project/models-and-notation.md`, `.agents/project/architecture-map.md` и глоссарием (`vault/knowledge/glossary.md`).
```

Было:
```markdown
5. **Обязательные места повторов:** Если изменяется смысловое утверждение, интерфейс или числовое значение, план обязан содержать шаги согласования во всех точках повтора: код, тесты, документация, отчёты, рукописи статей.
```
Стало:
```markdown
5. **Обязательные места повторов:** Если изменяется смысловое утверждение, интерфейс или числовое значение, план обязан содержать шаги согласования во всех точках повтора: код (`Injector/`, `LowCompressible/`, `GasProducer/`), тесты (`tests/`), `vault/atlas/`, `.agents/project/architecture-map.md`, отчёты `reports/*.tex` и планы `plans-2027/*.tex`.
```

Было:
```markdown
1. **Пошаговое покрытие:** Каждый шаг содержит явный уровень проверки (`text-check.py`, Grep по ссылкам/label, сборка LaTeX, вызов профильной рецензии).
2. **Проба-воспроизводитель (для BUG в математике):** В плане указан воспроизводящий скрипт, демонстрирующий ошибку до исправления и правильный результат после него.
3. **Контроль регресса:** В плане явно зафиксировано, что не должно сломаться (число неразрешённых ссылок, страницы лога, baseline находок `text-check.py`).
```
Стало:
```markdown
1. **Пошаговое покрытие:** Каждый шаг содержит явный уровень проверки (`check_cpp_style.py --diff` для C++, `cmake --build` / последовательный `ctest`, `text_check.py` / `xelatex` / `plans-2027/build.ps1` для `.tex`, `py_compile` или Grep по ссылкам/таблицам).
2. **Проба-воспроизводитель (для BUG в математике):** В плане указан воспроизводящий скрипт, демонстрирующий ошибку до исправления и правильный результат после него.
3. **Контроль регресса:** В плане явно зафиксировано, что не должно сломаться (число неразрешённых ссылок, предупреждения MSVC, baseline находок `text_check.py`).
```

Было:
```markdown
1. **Сборка/тесты и анализ лога:** Выполнить `cmake --build build --config Release` / `ctest --test-dir build -C Release --output-on-failure` (если затронуты собираемые файлы) и зафиксировать baseline.
```
Стало:
```markdown
1. **Сборка/тесты и анализ лога:** Выполнить `cmake --build --preset release` и/или `cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure` (последовательно, если затронуты собираемые файлы) и зафиксировать baseline.
```

Было:
```markdown
3. Проверить, пройдут ли объявленные для шага проверки (быстрый регресс, `text-check.py`).
```
Стало:
```markdown
3. Проверить, пройдут ли объявленные для шага проверки (быстрый регресс, `check_cpp_style.py`, `text_check.py`).
```

Файл 3: `.agents/skills/audit-plan/references/checklists.md`
Было:
````markdown
### Быстрый уровень (Синтаксис и дубли ID)
```powershell
# Проверка синтаксиса Python-скриптов (при наличии)
python -m py_compile scripts/*.py

# Проверка дублей ID в реестрах vault (табличные строки и исторические заголовки)
Select-String -Path "vault/roadmap/*.md" -Pattern '^(?:\|\s*`?|###\s+)(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+' | ForEach-Object { [regex]::Match($_.Line, '(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+').Value } | Group-Object | Where-Object Count -gt 1
```
````
Стало:
````markdown
### Быстрый уровень (Стиль C++, синтаксис и дубли ID)
```powershell
# Статический контроль C++20-правил cpp-style для затрагиваемых заголовков/исходников (при наличии C++-шагов)
python .agents/scripts/check_cpp_style.py <путь/к/файлу.hpp>

# Проверка синтаксиса Python-скриптов (при наличии)
python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName

# Проверка дублей ID в реестрах vault (табличные строки и исторические заголовки)
Select-String -Path "vault/roadmap/*.md" -Pattern '^(?:\|\s*`?|###\s+)(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+' | ForEach-Object { [regex]::Match($_.Line, '(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+').Value } | Group-Object | Where-Object Count -gt 1
```
````

Файл 4: `.agents/skills/audit-plan/references/templates.md`
Было:
```markdown
- **Текстовые проверки (`text-check.py` / линтер):** `<baseline находок по видам>` | *не требуется*
```
Стало:
```markdown
- **Текстовые проверки (`.agents/scripts/text_check.py` / линтер):** `<baseline находок по видам>` | *не требуется*
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/audit-plan/SKILL.md",".agents/skills/audit-plan/references/*.md" -Pattern "architecture-map|check_cpp_style|cpp-style"` -> не менее `7` совпадений; `Select-String -Path ".agents/skills/audit-plan/references/*.md" -Pattern "text-check\.py|рукописи статей|\u2014"` -> `0` совпадений.
- Регресс: `не нужен` – правятся только `.md` файлы навыка `audit-plan`.
- Инструменты / Математика / Vault: сохранены все 7 измерений и регламент 2+ раундов для `.agents/`.

**Подводные камни:** Не нарушить канонический трёхстрочный формат вывода `plan-auditor` и YAML `audit:`.  
**Зависимости:** Требует: шаг 1. Блокирует: шаг 9.  
**Оценка:** 4 файла, ~10 минут.

---

### Шаг 9: Финальная сквозная верификация и контроль целостности изменений

**Цель:** Проверить все критерии приёмки `TOOL-002` на диске единым пакетом команд PowerShell без изменения C++-кода.  
**Файлы:** Только чтение и проверка (`.agents/project/architecture-map.md`, `AGENTS.md`, `vault/atlas/*.md`, `.agents/skills/plan-task/**`, `.agents/skills/audit-plan/**`).  
**Охват / Место / Label:** Итоговый контроль после выполнения Шагов 1–8.

**Контекст:**
После внесения всех правок необходимо объективно подтвердить: (1) размер `AGENTS.md` $\le 24\,000$ байт; (2) отсутствие остаточных чужих следов и длинного тире `\u2014` во всех затронутых файлах; (3) физическое существование на диске всех путей `Injector/...`, `LowCompressible/...`, `GasProducer/...`, упомянутых в `.agents/project/architecture-map.md`; (4) корректность и непустоту всех относительных ссылок и отсутствие дублей ID в `vault/roadmap/*.md`.
- Первоисточник / Эталон: `00-draft.md` §3–§4, критерии приёмки из GitHub Issue `#113`.
- Слот профиля: Подтип 5 (Инструменты), Режим 3.

**Что сделать:**
1. Выполнить следующий проверочный скрипт PowerShell 5.1 в корне worktree `<W>`:
```powershell
# 1. Размер AGENTS.md
$len = (Get-Item AGENTS.md).Length
Write-Host "AGENTS.md bytes: $len (limit <= 24000)"
if ($len -gt 24000) { throw "AGENTS.md exceeded 24000 bytes!" }

# 2. Запрещённые паттерны (чужие следы и длинное тире)
$targets = @(
  ".agents/project/architecture-map.md",
  "AGENTS.md",
  (Get-ChildItem "vault/atlas/*.md").FullName,
  ".agents/skills/plan-task/SKILL.md",
  (Get-ChildItem ".agents/skills/plan-task/references/*.md").FullName,
  ".agents/skills/audit-plan/SKILL.md",
  (Get-ChildItem ".agents/skills/audit-plan/references/*.md").FullName
) | ForEach-Object { $_ }

$badTraces = Select-String -Path $targets -CaseSensitive -Pattern "1\.1\.9|плёнк|Bi_m|Draft/|выводые|защит|диссертац|автореферат|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|manuscripts|checklist:|text-check\.py|biblio/\*\.py|текста работы|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП" | Where-Object { $_.Line -notmatch 'journal manuscripts' }
if ($badTraces) { $badTraces; throw "Foreign traces remain!" } else { Write-Host "FOREIGN_TRACES: 0" }

$emDashNonAtlas = Select-String -Path ".agents/project/architecture-map.md", ".agents/skills/plan-task/references/*.md", ".agents/skills/audit-plan/SKILL.md", ".agents/skills/audit-plan/references/*.md" -Pattern "\u2014"
$emDashPlanTaskSkill = Select-String -Path ".agents/skills/plan-task/SKILL.md" -Pattern "\u2014" | Where-Object { $_.Line -notmatch 'в колонке.*План.*заменить' }
$emDashAgentsOther = Select-String -Path "AGENTS.md" -Pattern "\u2014" | Where-Object { $_.Line -notmatch 'Never use the em-dash' }
$emDashAtlasOutsideLinks = python -c "import glob, re; hits=[f'{p}:{i}' for p in sorted(glob.glob('vault/atlas/*.md')) for i,l in enumerate(open(p,encoding='utf-8'),1) if '\u2014' in re.sub(r'\[\[[^\]]+\]\]','',l)]; print('\n'.join(hits))"
if ($emDashNonAtlas -or $emDashPlanTaskSkill -or $emDashAgentsOther -or $emDashAtlasOutsideLinks) { $emDashNonAtlas; $emDashPlanTaskSkill; $emDashAgentsOther; $emDashAtlasOutsideLinks; throw "Em-dash found!" } else { Write-Host "EM_DASH: 0" }

# 3. Существование всех путей .hpp/.h/.cpp, упомянутых в architecture-map.md (без шаблонных * масок)
$rootLen = $PWD.Path.TrimEnd('\').Length + 1
$allRepoHeaders = (Get-ChildItem -Path "Injector","LowCompressible","GasProducer" -Recurse -File -Include *.hpp,*.h,*.cpp).FullName |
  ForEach-Object { $_.Substring($rootLen).Replace('\','/') }
$mapPaths = ([regex]::Matches((Get-Content ".agents/project/architecture-map.md" -Raw -Encoding UTF8), '[A-Za-z0-9_./*-]+\.(?:hpp|h|cpp)') |
  ForEach-Object { $_.Value } | Where-Object { $_ -notmatch '\*' } | Sort-Object -Unique)
$missingMap = $mapPaths | Where-Object { $p = $_; -not ($allRepoHeaders | Where-Object { $_ -eq $p -or $_.EndsWith("/$p") }) }
Write-Host "Checked map paths: $($mapPaths.Count), Missing: $($missingMap.Count)"
if ($missingMap) { $missingMap; throw "Missing header path in architecture-map.md!" }

# 4. Проверка дублей ID в vault/roadmap/*.md
$dups = Select-String -Path "vault/roadmap/*.md" -Pattern '^(?:\|\s*`?|###\s+)(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+' |
  ForEach-Object { [regex]::Match($_.Line, '(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+').Value } |
  Group-Object | Where-Object Count -gt 1
if ($dups) { $dups; throw "Duplicate roadmap IDs!" } else { Write-Host "ROADMAP_IDS: OK" }
```
2. Зафиксировать статус задачи в `vault/roadmap/инструменты проекта.md` и опубликовать комментарий завершения `05-comment-done.md` по регламенту `/implement` (без изменения `CHANGELOG.md` и `текущие приоритеты.md` – согласно Режиму 3 в `type-debt.md#L23`).

**Изменения:**
*(изменений в файлы не вносится – шаг верификации)*

**Проверка после шага:**
- Профильная проверка: вывод PowerShell-скрипта содержит `AGENTS.md bytes: <= 24000`, `FOREIGN_TRACES: 0`, `EM_DASH: 0`, `Missing: 0`, `ROADMAP_IDS: OK`.
- Регресс: `не нужен` – C++-код, `CMakeLists.txt` и `tests/` не изменялись.
- Инструменты / Математика / Vault: `git status --short` показывает только ожидаемые `.md` файлы в `.agents/`, `AGENTS.md` и `vault/`.

**Подводные камни:** Не использовать `$($_.Line)` с `` "`u{2014}" `` в PowerShell 5.1 (использовать `\u2014` в `-Pattern` `Select-String`); при сохранении скрипта в `.ps1`-файл использовать кодировку UTF-8 с BOM (`utf-8-sig`), иначе кириллица в PowerShell 5.1 вызовет `ParserError` (либо выполнять команды напрямую в терминале).  
**Зависимости:** Требует: шаг 2, шаг 3, шаг 4, шаг 6, шаг 7, шаг 8. Блокирует: –.  
**Оценка:** ~5 минут.

---

## 6. Стратегия проверки и Критерии завершения

| Проверка | Как выполняется | Ожидание | Что предотвращает |
|---|---|---|---|
| Лимит корневого контракта | `(Get-Item AGENTS.md).Length -le 24000` | `True` (~18 050 байт) | Раздувание контекста агента в каждом диалоге |
| Чистота от чужих следов и `—` | `Select-String` по всем изменённым `.md` с `\u2014` и списком паттернов `1.1.9`, `плёнк`, `Bi_m`, `Draft/`, `выводые` и др. | `0` совпадений (`FOREIGN_TRACES: 0`, `EM_DASH: 0`) | Возврат артефактов другого проекта и нарушение правила тире |
| Достоверность `architecture-map.md` | Проверка `Test-Path` по всем путям `Injector/...` и сверка символов с `symbols-scan.md` | `Missing: 0` | Выдуманные пути и классы |
| Целостность плана и аудит | `python .agents/skills/audit-plan/scripts/check_plan_integrity.py` + 2+ раунда `plan-auditor` | `rc = 0`, вердикт ✅ | Структурный дубль или невыполнимый шаг в worktree |
| Регресс C++ | Не выполняется (`Регресс: не нужен` – Режим 3 `type-debt.md`) | Код `Injector/`, `LowCompressible/`, `GasProducer/`, `tests/` не затронут | Избыточные сборки при сугубо документационной правке `.agents/` |

**Definition of Done (`TOOL`, Режим 3):**
- `.agents/project/architecture-map.md` создана, содержит 7 доменов, рецепты расширения и перечень долгов `BUG-002`, `DEBT-002`–`DEBT-007`, все пути и типы подтверждены по `.hpp`/`.h`.
- `AGENTS.md` содержит ссылку на `architecture-map.md` при размере $\le 24\,000$ байт.
- Все 6 заметок `vault/atlas/*.md` актуализированы по текущему коду (`0` длинных тире `—` вне `[[...]]` имён файлов, исправлены формула тепла, границы `South`/`North`, `face_area_axes1/2`, `WellBHPControl`, `set_temperature_field`).
- Навыки `plan-task` и `audit-plan` интегрированы с `architecture-map.md` и `cpp-style` (`check_cpp_style.py --diff`) и полностью очищены от чужих следов.
- Обновлены `vault/roadmap/инструменты проекта.md` и GitHub Issue `#113` (без правки `CHANGELOG.md` и `текущие приоритеты.md` согласно Режиму 3 `type-debt.md`).

---

## 7. Обнаруженные сопутствующие проблемы

1. **Устаревшие ссылки в `vault/00-home/index.md` / отсутствие секции `## Планы задач`:** в `plan-task/SKILL.md#L125` предписано добавлять ссылку на план в раздел `## Планы задач` файла `vault/00-home/index.md`, однако такой секции в `index.md` до сих пор не было (исправляется в Фазе 5 текущего `/plan-task` добавлением секции `## Планы задач`).
2. **Опечатка регистра в legacy-коде `Injector/Model/Phases/GasPhaseProperties.hpp#L868`:** структура названа `VolumetricHeatcapacity` (строчная `c`), тогда как в `PointGas` (`#L220`) – `VolumetricHeatCapacity`. В `TOOL-002` код не трогается (`Out-of-scope`), особенность зафиксирована как предупреждение в `architecture-map.md`.
3. **Разнобой алиасов граничного условия в `GasWell/WellSurfacePressureControl.hpp#L367`:** задан только `pressure_bc_type`, без `hydro_bc_type` (в отличие от остальных 3 газовых контролей). Зафиксировано в `architecture-map.md` §2.6 без правки C++-кода.

---

## 8. Верификация плана (3 раунда самоконтроля)

- **Раунд 1 (Полнота):** ✅ – все задачи из `00-draft.md` (`In-scope`, `Out-of-scope`, выбранный Вариант 1, отклонённые Варианты 2–3, ограничения автора и все 3 гипотезы `§1.2`) распределены по 9 шагам ($\le 15$ шагов); все ⚠️ из §4 закрыты мерами купирования; у каждого шага явно указаны проверка и `Регресс: не нужен`; граф зависимостей строго ацикличен (`1 -> {2,3,4,5,8}`, `5 -> {6,7}`, `{2,3,4,6,7,8} -> 9`).
- **Раунд 2 (Корректность и целостность структуры):** ✅ – все 77 заголовков `Injector/` просканированы (`symbols-scan.md`), ключевые контракты прочитаны в целевых срезах, все блоки `Было:` взяты дословно с диска после `read_file`, все Baseline-числа (`17 744` Б, `75 .hpp + 2 .h`, `61` строка с `—` в `vault/atlas/`, `12` строк / `18` совпадений по базовому шаблону чужих следов в навыках) сняты живыми командами PowerShell; после записи файла будет запущен `check_plan_integrity.py`.
- **Раунд 3 (Автономность):** ✅ – каждый шаг содержит полные пути, физическое/инструментальное «ПОЧЕМУ» и полные блоки `Было:` / `Стало:` без сокращений и «по аналогии», а Шаг 9 даёт готовый воспроизводимый PowerShell-скрипт проверки.

---

## Как начать работу по этому плану

1. Прочитай этот план целиком и связанные заметки `vault/issues/tool-002/00-draft.md`, `.agents/project/models-and-notation.md`, `.agents/skills/cpp-style/SKILL.md`.
2. Учти, что неотслеживаемые материалы (`refs/`, `reports/*.docx`, `reports/*.pdf`, `plans-2027/*.pdf`) лежат только в основном каталоге `d:\Lessons\Grants\2025\GPN\Injector\` и отсутствуют в worktree (для `TOOL-002` они не требуются, а подмодуль `deps/eigen` при сборке C++ не нужен, так как `Регресс: не нужен`).
3. Ветку `tool/tool-002/architecture-map-planning-integration` и изолированный worktree `.worktrees/tool-002` создаёт `/implement TOOL-002` от базовой ветки `project-setup` (вручную ветку не создавать).
4. Сними стартовый baseline в `<W>`:
   - `(Get-Item AGENTS.md).Length` (`17 744` байт);
   - `(Select-String -Path "vault/atlas/*.md" -Pattern "\u2014").Count` (`61` строк всего, из них `40` вхождений вне `[[...]]` wiki-ссылок);
   - `(Select-String -Path ".agents/skills/plan-task/SKILL.md",".agents/skills/plan-task/references/*.md",".agents/skills/audit-plan/SKILL.md",".agents/skills/audit-plan/references/*.md" -Pattern "1\.1\.9|плёнк|Bi_m|Draft/|выводые|защит|диссертац|автореферат|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|manuscript|checklist:").Count` (`12` строк, `18` совпадений с `-AllMatches`).
5. Выполняй шаги последовательно от Шага 1 до Шага 9 в `<W>`, коммитя явные списки файлов (`docs:`/`vault:`/`chore:` или `feat:` согласно `/implement`, без C++-сборки и без правки `CHANGELOG.md`).
