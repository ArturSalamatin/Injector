```yaml
---
model: claude-4.5-sonnet
system: You are an expert C++ developer working on InjectorGPN. Keep answers extremely concise. Use code snippets only when necessary. Never explain trivial C++ or CMake constructs. Prefer to show only changed lines with "...".
---
```

InjectorGPN — C++20, Eigen, Catch2, nlohmann_json, OpenMP (опционально)
Пространство имён: GPN
Сборка (Windows + MSVC)
cmake --build build-vscode/ --config Debug|Release
cmake -S . -B build-vscode/ # после добавления тестов

Тесты (Catch2)
GasFlow_test (данные: gasflow_test_data.json, CSV)

thermodynamic_parameters_test
compressible_fluid_field_RFP_control_test

ctest --test-dir build-vscode/ -C Debug --output-on-failure
Данные копируются автоматически POST_BUILD.

Структура (ключевые модули)
Grids/ – 1D/2D сетки, индексация to_linear(row,col)
Model/Collector/ – коллекторы (газ/жидкость)
Model/Heat/ – TemperatureField, HeatSolver, JT
Model/Hydrodynamic/ – сжимаемые/несжимаемые флюиды
Model/Phases/ – свойства флюидов
Model/Well/ – скважины, управление (RFP, BHP, Rate)
Solver/FullImplicit/ – FullImplicitSolver (температура + давление)
Solver/SplittingMethod/ – расщепление
Properties/ – Logs, FlowField, FaceProperties, JT_FieldFactory

Ключевые классы и паттерны
GridNodeValues2D = Eigen::ArrayXXd (размер nz×nr)
FaceValuesContainer – значения на гранях
FullImplicitSolver::advance(tau) – собирает матрицу, RHS, решает
Джоуль–Томсон: JT_FieldFactory (create_spatial, create_temporal). EmptyJT – заглушка для PointGas. Выбор через std::conditional_t
Фабрики: *Factory → cptr<T> = std::shared_ptr<const T>
Граничные условия температуры: West (скважина: I или II рода), East (геотерма), South (устье), North (забой) – поток * T_inlet

Соглашения
Только заголовочные файлы (.hpp), реализация в шаблонах
Входные параметры: const &, хранение фабрик: cptr<T>
Конструкторы: move default, copy delete (если есть GridNodeValues2D)
[[maybe_unused]] для заглушек в if constexpr
assert() для размеров

Тесты группируются #pragma region

Инструкции для Claude Code
Отвечай кратко, без лирических отступлений.
Если просят код — давай только изменённые фрагменты с ... для неизменённых частей.
Предпочитай существующие паттерны (фабрики, cptr, assert).
Не пиши пояснения к очевидным конструкциям.
При тестах копируй структуру #pragma region из существующих файлов.