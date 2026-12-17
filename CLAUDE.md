# Архивный контракт Claude Code (основной контракт – `AGENTS.md`)

> [!IMPORTANT]
> Канонический контракт проекта для всех агентов (включая Claude Code) – [AGENTS.md](./AGENTS.md). Этот файл сохранён только для обратной совместимости; все правила суб-агентов, запрета коммитов без команды пользователя, пути `vault/` (внутри репозитория) и работы со стилями берутся из `AGENTS.md`.

InjectorGPN – C++20, Eigen, Catch2, nlohmann_json, OpenMP
Пространство имён: GPN

Структура (ключевые модули)
- `Grids/` – 1D/2D сетки, индексация `to_linear(row, col)`
- `Model/Collector/` – коллекторы (газ/жидкость)
- `Model/Heat/` – `TemperatureField`, `HeatSolver`, `JT`
- `Model/Hydrodynamic/` – сжимаемые/несжимаемые флюиды
- `Model/Phases/` – свойства флюидов
- `Solver/FullImplicit/` – `FullImplicitSolver` (температура + давление)
- `Solver/SplittingMethod/` – расщепление
- `Properties/` – `Logs`, `FlowField`, `FaceProperties`, `JT_FieldFactory`

Ключевые классы и паттерны
- `GridNodeValues2D = Eigen::ArrayXXd` (размер `nz x nr`)
- `FaceValuesContainer` – значения на гранях
- `FullImplicitSolver::advance(tau)` – собирает матрицу, RHS, решает
- Джоуль–Томсон: `JT_FieldFactory` (`create_spatial`, `create_temporal`), `EmptyJT` – заглушка для `PointGas`, выбор через `std::conditional_t`
- Фабрики: `*Factory` → `cptr<const T>` (`std::shared_ptr<const T>`)
- Граничные условия температуры: `West` (скважина: I или II рода), `East` (геотерма), `South` (устье), `North` (забой) – поток `* T_inlet`

Соглашения (подробнее – в `AGENTS.md` и `.agents/skills/cpp-style/SKILL.md`)
- Только заголовочные файлы (`.hpp`), реализация в шаблонах
- Входные параметры: `const &`, хранение фабрик: `cptr<const T>`
- Конструкторы: `= default` move, `= delete` copy (если есть `GridNodeValues2D`)
- `dynamic_cast` и `const_cast` в `const`-поля не используются
- Тесты группируются `#pragma region` / `SECTION`

Коммиты и Obsidian Knowledge Vault
- Коммиты выполняются строго по правилам `AGENTS.md` (без самовольных коммитов вне регламентов `/plan-task`, `/implement`, `/merge`).
- База знаний Vault находится внутри репозитория: `vault/` (навигация – `vault/00-home/index.md`, приоритеты – `vault/00-home/текущие приоритеты.md`).

При старте сессии
Прочитай `vault/00-home/index.md` и `vault/00-home/текущие приоритеты.md`. Если задача касается модуля – прочитай заметку из `vault/atlas/` и `vault/knowledge/`.

При завершении (пользователь: «сохрани сессию»)
1. Создай заметку в `vault/sessions/` с датой
2. Обнови `vault/00-home/текущие приоритеты.md`
3. Если решение – создай в `vault/knowledge/decisions/`
4. Если баг – создай в `vault/knowledge/debugging/`
