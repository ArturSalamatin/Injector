# InjectorGPN — CLAUDE.md

## Обзор проекта

Численная симуляция закачки газа в пласт и гидродинамики скважин.
Язык: **C++20**. Тесты: **Catch2 v3.6.0**. Линейная алгебра: **Eigen**.
Парсинг конфигов: **nlohmann_json**. Опциональная поддержка **OpenMP**.

Пространство имён верхнего уровня: `GPN`.

---

## Сборка

**Каталог сборки**: `build-vscode/`
**Платформа**: Windows 10, MSVC (через CMake + MSBuild)

```bash
# Debug
cmake --build build-vscode/ --config Debug

# Release
cmake --build build-vscode/ --config Release
```

После добавления нового теста в `tests/CMakeLists.txt` необходимо перегенерировать проект:

```bash
cmake -S . -B build-vscode/
```

---

## Тесты

Три активных теста в `tests/CMakeLists.txt`:

| Цель | Файл | Данные |
|------|------|--------|
| `GasFlow_test` | `tests/GasFlow_test.cpp` | `gasflow_test_data.json`, `gasflow_field_gas_test_data.json`, CSV-таблицы |
| `thermodynamic_parameters_test` | `tests/thermodynamic_parameters_test.cpp` | `gasflow_test_data.json` |
| `compressible_fluid_field_RFP_control_test` | `tests/compressible_fluid_field_RFP_control_test.cpp` | `heatflow_test_data.json` |

Запуск всех тестов:

```bash
ctest --test-dir build-vscode/ -C Debug --output-on-failure
```

Запуск конкретного теста:

```bash
build-vscode/tests/Debug/GasFlow_test.exe
```

Тест-данные (JSON, CSV) копируются автоматически `POST_BUILD`-командами в CMake рядом с бинарником.
CSV-таблицы свойств газа лежат в `tests/test_data/input/` (field gas) и `tests/test_data/` (point gas).

---

## Структура проекта

```
Injector/
├── Grids/             # 1D/2D сетки, GridRefiners, Defines.h
├── History/           # Запись истории (HistoryRecord, временные ряды)
├── Model/
│   ├── Collector/     # Коллекторы (газ/жидкость), тепловые данные
│   ├── Heat/          # Решатели температуры (TemperatureField, HeatSolver, JT)
│   ├── Hydrodynamic/  # Компрессибельный/несжимаемый флюид, SomeFluidField
│   ├── Phases/        # Газовые и жидкостные свойства, термодинамика
│   ├── ReservoirProduction/ # Интерфейсы добычи
│   └── Well/          # Модели скважины, управление (RFP, BHP, Rate)
├── Properties/        # Logs, FlowField, FaceProperties, JT_FieldFactory
└── Solver/
    ├── FullImplicit/  # FullImplicitSolver (тепло и давление)
    ├── SplittingMethod/ # Метод расщепления
    ├── BoundaryConditions.hpp
    ├── EquationView.hpp  # BaseSolverData, BaseNonlinearSolver, EmptyJT
    └── State2D.hpp
tests/
├── GasFlow_test.cpp
├── test_data/         # JSON-конфиги, CSV-таблицы
└── CMakeLists.txt
```

---

## Ключевые классы и паттерны

### Двухмерные поля
- `GridNodeValues2D` = `Eigen::ArrayXXd` (размер `nz × nr`)
- `FaceValuesContainer` — значения на гранях ячеек
- Индексация `grid2D->to_linear(row, col)` → линейный индекс для вектора/матрицы

### Решатель температуры (`FullImplicitSolver`)
```
advance(tau):
  time_factor.start_divide_by_time_step(tau)  → init_guess_by_dt = capacity/tau
  jt_factor.init(tau)                          → JT_spatial + JT_temporal/tau
  assemble_matrix()
  assemble_RHS():
    rhs = (init_guess_by_dt * T^n + jt_factor.values()).reshaped()
  applyBC()
  solve_linear_problem()
```

### Джоуль-Томсон эффект (`JT_FieldFactory.hpp`)
- `create_spatial`: `sum(mass_flux * delta_P) * gas.JT` — для каждой ячейки
- `create_temporal`: `delta_P * volumes * porosity * adiabatic_factor`
- `EmptyJT` (в `EquationView.hpp`) — заглушка для `PointGas` (нет FlowFactory)
- `JT<FlowFactory_t>` — реальные вычисления для `FieldGas`
- Выбор в компайл-тайм через `std::conditional_t` в `TemperatureField`

### Фабричный паттерн
Везде используются фабрики: `CollectorHeatDataFactory`, `FluidRatesFactory`, `GridsFactory`, `LogsFactory`, `WellFactory`.
Умные указатели: `cptr<T>` = `std::shared_ptr<const T>`.

### Граничные условия температуры (`HeatBC`)
- **West** (ствол скважины): BC type I или type II (нулевой поток)
- **East** (внешняя граница): geothermal temperature (type I), если давление внешней границы ≥ соседней ячейки
- **South** (устье): входной поток = `heat_flux * T_inlet`
- **North** (забой): входной поток = `heat_flux * T_bottom`

---

## Соглашения по коду

- Только заголовочные файлы (`.hpp`/`.h`), реализация — в шаблонах
- Строгое разделение: `const &` для входных параметров, `cptr<T>` для хранения фабрик
- Конструкторы: move ctor = default, copy ctor = delete (для структур с `GridNodeValues2D`)
- `[[maybe_unused]]` на параметрах-заглушках при использовании `if constexpr`
- Assertions через `assert()` для инвариантов размеров массивов
- Тесты организованы `#pragma region / #pragma endregion` по смысловым блокам

---

## Работа с тестами (`GasFlow_test.cpp`)

Тест покрывает два сценария: **PointGas** (скалярная газовая модель) и **FieldGas** (полевая газовая модель с JT-эффектом).

Структура регионов:
- `SETUP` — инициализация сеток, газа, истории, фабрик
- `VERIFY-*-PRESSURE-*` — верификация давления
- `VERIFY-*-HEAT-FLUX-*` — верификация тепловых потоков
- `VERIFY-FIELD-GAS-TEMPERATURE-RHS` — верификация правой части уравнения температуры

Важно: при проверке `rhs` после `set_temperature_field` необходимо захватить `T_prev` **до** вызова `set_temperature_field`.

---

## Флаги компилятора

| Компилятор | Флаги |
|-----------|-------|
| MSVC | `/MP /DEBUG /bigobj` |
| GCC/Clang | `-Wall -Wextra -pedantic -Werror` |
