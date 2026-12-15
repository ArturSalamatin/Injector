# Аудит стиля C++20 и архитектуры кодовой базы `InjectorGPN`

- **Дата:** 2026-12-15
- **Объект разбора:** Срезы кодовой базы `Injector/`, `LowCompressible/`, `GasProducer/`, `tests/`, `CMakeLists.txt`, `.clang-format`.
- **Проверенные файлы:** `Injector/Grids/Defines.h`, `Injector/Grids/CoordinateTypes.h`, `Injector/Grids/CoordinateSystem.hpp`, `Injector/Grids/Grids1D.hpp`, `Injector/Grids/Grids2D.hpp`, `Injector/Properties/PhysicalField.hpp`, `Injector/Properties/JT_FieldFactory.hpp`, `Injector/Properties/FaceProperties.hpp`, `Injector/Properties/LogsFactory.hpp`, `Injector/Model/Well/WellFactory.hpp`, `Injector/Model/Well/WellBottomHolePressureControl.hpp`, `Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp`, `Injector/Model/Phases/GasPhaseProperties.hpp`, `Injector/Model/Phases/GasFactory.hpp`, `Injector/Model/Collector/SomeCollector.hpp`, `Injector/Model/Collector/MediumProperties.hpp`, `Injector/Model/Completion.hpp`, `Injector/Model/ExtrudedCasingFactory.hpp`, `Injector/Solver/FullImplicit/Solver.hpp`, `Injector/Solver/FullImplicit/WellRateControlSolver.hpp`, `Injector/Solver/FullImplicit/SimpleIterationSolver.hpp`, `Injector/Solver/BoundaryConditions.hpp`, `Injector/Solver/State2D.hpp`, `LowCompressible/Wrapper.h`, `LowCompressible/Wrapper.cpp`, `LowCompressible/Defines.h`, `GasProducer/GasWrapper.h`, `GasProducer/GasWrapper.cpp`, `GasProducer/Defines.h`, `tests/gas_field_SurfaceRate_control_test.cpp`, `tests/includes/base_test_context.hpp`, `CMakeLists.txt`, `tests/CMakeLists.txt`, `.clang-format`.

## 1. Дословный запрос пользователя

> в проекте есть навык scientific-style, который регламентирует написание текста. Аналогично я хочу иметь навык, который регламентирует правила написания кода на C++ в текущем проекте. В этом проекте уже есть большая кодовая база, написанная лично мной и отражающая мой стиль программирования и организации кода. Хочу оформить этот стиль в виде навыка с прогрессивным раскрытием. Навык должен подключаться в работу при написании кодов в рахмках решения задач в команде implement.
>
> В то же время я понимаю, что какие-то особенности моего стиля неверны, ошибочны, слишком усложняют. С этой точки зрения я хочу видеть не просто слепое копирвоание моих стилей, а их критику с обозначением точек роста и улучшением.

Уточнения пользователя:
1. Нельзя раздувать diff; предложения по рефакторингу оформляются через `/draft`.
2. Найденные проблемы регистрируются одновременно как антипаттерн в навыке и как задачи в `vault/roadmap/`.
3. Чистая типографика кода выносится в `.clang-format`; выравнивание ссылок/указателей – `Left` (`const T& x`).
4. Все 8 позиций завести отдельными задачами; имя навыка – `cpp-style`.

## 2. Сильные стороны стиля (канон)

1. Изоляция физических типов и обёрток (`DualNodesContainer`, `TubeInnerRadius`, удаление двусмысленного `size()` в `Grids1D.hpp#L432`).
2. Статический полиморфизм и policy-based дизайн без `dynamic_cast`, `if constexpr`, концепт `IStructuredGrid2D` (`CoordinateSystem.hpp#L119-L124`), `static_assert` на размерность/оси.
3. Фабрики `*Factory::create(...)`, разделяемое владение и `Eigen::Map` (`cMapGridNodeValues2D`).
4. Униформная инициализация `{}`.
5. Русский Doxygen (`@file`, `@brief`, `@details`, `@tparam`, `@param`, `@return`) с указанием физических единиц.
6. Catch2-сьюты с `#pragma region`, общими контекстами (`BaseTestContext`) и явными допусками (`exact_tol`, `tol`).

## 3. Замечания с точными ссылками и решения

1. **UB при модификации `const`-полей через `const_cast`** (33 вхождения в 11 файлах `Injector/`, включая `SimpleIterationSolver.hpp#L57-L92,#L135-L139`, `HeatSolver.hpp#L63-L68,#L132-L133`, `CrossFlow.hpp#L75,#L132,#L367-L382`, `ThermodynamicParameters.hpp#L53,#L74,#L91`, `SomeWell.hpp`, `SomeCollector.hpp#L550-L552`, `MediumProperties.hpp#L152-L154`, `CapacityTerm.hpp#L67`) $\to$ **Запрещено**, заведено `BUG-002`.
2. **`cptr<T>` в `Defines.h#L195-L196` не содержит `const`** (`std::shared_ptr<T>` вместо `std::shared_ptr<const T>`) $\to$ **Исправить**, заведено `DEBT-002`.
3. **Зависимость ядра и DLL от `tests/includes/`** (`Completion.hpp#L23-L24`, `Wrapper.cpp#L43-L59`, `GasWrapper.cpp#L48-L66`, дубли `#include` в `GasWrapper.cpp#L52,#L56` и `#L48,#L63`) $\to$ **Запрещено**, заведено `DEBT-003`.
4. **Затенение шаблонного параметра в конструкторе и неиспользуемое поле `lu`** (`SimpleIterationSolver.hpp#L39-L52, #L112-L125`; `Solver.hpp#L526, #L540-L541`) $\to$ **Запрещено**, заведено `DEBT-004`.
5. **`using namespace` и глобальные псевдонимы в заголовках** (`Completion.hpp#L661`, `SomeCollector.hpp#L596`, `ExtrudedCasingFactory.hpp#L46`, `GasFactory.hpp#L326`, `GasWrapper.h#L16-L19`, `Wrapper.h#L16-L19`, `GasProducer/Defines.h`, `LowCompressible/Defines.h`) $\to$ **Запрещено**, заведено `DEBT-005`.
6. **Монолитные заголовки (900–1959 строк), копипаст решателей и раздутые списки шаблонов** (`SomeCollector.hpp`, `Completion.hpp`, `LogsFactory.hpp`, `Logs.hpp`, `GasPhaseProperties.hpp` c опечаткой `VolumeticHeatCapacity_t`, `WellRateControlSolver.hpp` как копия `Solver.hpp`) $\to$ **Декомпозиция и композиция**, заведено `DEBT-006`.
7. **Смешение `assert` и исключений при проверке входов, `tau > 0`, отказа LU и `NaN`/`Inf`** (`Solver.hpp#L152-L201`, `SimpleIterationSolver.hpp#L69`) $\to$ **Чёткая граница `assert` vs `throw` для Release**, заведено `DEBT-007`.
8. **Несоответствие `.clang-format` фактическому стилю** (`Attach` вместо `Allman`, `NamespaceIndentation: None` вместо `All`, `IncludeBlocks: Regroup`) $\to$ **Обновлён `.clang-format`** с `Allman`, `NamespaceIndentation: All`, `PointerAlignment: Left`, `ReferenceAlignment: Pointer`, `SortIncludes: Never`, `IncludeBlocks: Preserve`.
9. **Дополнительно в антипаттернах `cpp-style`:** смешение `nodes.size()` с `1ull` (`CoordinateTypes.h#L45-L49, #L128`), C-style касты (`Defines.h#L209`, `State2D.hpp#L53`), неявные операторы преобразования (`Defines.h#L91, #L252`, `Completion.hpp#L90`), неполный `if constexpr` (`Grids2D.hpp#L86-L94`), `#pragma warning(disable)` (`Completion.hpp#L26-L27`, `Wrapper.h#L20-L21`, `GasWrapper.h#L20-L21`), дублирование `find_program(PDFLATEX_EXECUTABLE)` (`CMakeLists.txt#L79-L81`).

## 4. Итоги регистрации и реализации

- Создан навык `.agents/skills/cpp-style/` (`SKILL.md` + 6 файлов в `references/`).
- Обновлён `.clang-format` и интегрирован `cpp-style` в `.agents/skills/implement/`.
- Зарегистрированы задачи `TOOL-001` (реализовано), `BUG-002` и `DEBT-002`–`DEBT-007` (бэклог) в `vault/roadmap/` с черновиками `vault/issues/<id>/00-draft.md`.
