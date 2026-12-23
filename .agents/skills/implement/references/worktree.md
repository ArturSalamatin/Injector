# Регламент изоляции и работы в Git Worktree

Справочник для навыка `implement`. Задаёт правила изоляции рабочего пространства, защиты от порчи основного каталога и управления окружением сборки.

---

## 1. Архитектура изоляции

При реализации задачи репозиторий разделяется на две независимые зоны:

| Зона | Физический путь | Ветка Git | Назначение |
|---|---|---|---|
| **Основной каталог** | `<КОРЕНЬ>` | `<base>` (текущая активная ветка) | Общие файлы Vault (реестры, индексы), подготовка планов, слияние веток |
| **Рабочее дерево (Worktree)** | `<W>` = `<КОРЕНЬ>\.worktrees\<id-lowercase>` | `<тип>/<id>/<slug>` | Реализация кода, тестов, документации и локальных правок плана |

---

## 2. Ключевые правила работы

### 2.1. Исключительность правок в `<W>`
- Любые операции создания (`write_file`), редактирования (`edit_file`) и чтения файлов реализации выполняются **строго по абсолютному пути внутри `<W>`**.
- Использование относительных путей запрещено, так как они могут разрешиться в основной каталог `<КОРЕНЬ>`, испортив базовую ветку.

### 2.2. Контроль чистоты основного каталога
- Перед созданием worktree фиксируется снимок состояния кода:
  ```powershell
  git -C <КОРЕНЬ> status --porcelain -- Injector/ LowCompressible/ GasProducer/ InjectorUser/ tests/ CMakeLists.txt CMakePresets.json plans-2027/ reports/
  ```
- После каждого атомарного шага реализации агент обязан повторно проверять чистоту основного каталога.
- Если в `<КОРЕНЬ>` обнаружены незакоммиченные файлы:
  - Если это результат случайной правки агента – немедленно перенести файл в `<W>` и вернуть исходное состояние в `<КОРЕНЬ>`;
  - Если это правка параллельной сессии пользователя – не трогать.

### 2.3. Специфика окружения сборки и тестов

#### Python:
- В проекте нет отдельного `.venv/` и корневого `scripts/`: проверочные утилиты лежат в `.agents/scripts/`, а пробы задач – в `vault/issues/<id-lowercase>/probes/`.
- Запуск ведётся системным `python` (с проверкой `python -m py_compile` и запуском проб прямо из `<W>`):
  ```powershell
  python -m py_compile "<W>\vault\issues\<id-lowercase>\probes\<script>.py"
  python "<W>\vault\issues\<id-lowercase>\probes\<script>.py"
  ```

#### C++ (CMakePresets + Visual Studio 2022 + Catch2 в `tests/`):
- Внутри `<W>` создаётся **отдельная сборочная директория** `<W>\build` (бинарники `LowCompressible`, `GasProducer`) и `<W>\build_tests` (тесты Catch2):
  ```powershell
  $jsonCache = if (Test-Path "<КОРЕНЬ>\build\_deps\json-src") { "-DFETCHCONTENT_SOURCE_DIR_JSON=<КОРЕНЬ>\build\_deps\json-src" } else { "" }
  cmake -S "<W>" -B "<W>\build" -G "Visual Studio 17 2022" $jsonCache
  cmake --build "<W>\build" --config Release
  if (Test-Path "<КОРЕНЬ>\build_tests\_deps\catch2-src") {
      cmake -S "<W>\tests" -B "<W>\build_tests" -G "Visual Studio 17 2022" -DFETCHCONTENT_SOURCE_DIR_CATCH2="<КОРЕНЬ>\build_tests\_deps\catch2-src" $jsonCache
  } else {
      cmake -S "<W>\tests" -B "<W>\build_tests" -G "Visual Studio 17 2022" $jsonCache
  }
  cmake --build "<W>\build_tests" --config Release
  ctest --test-dir "<W>\build_tests" -C Release --output-on-failure
  ```
- **Запрет параллельных тестов:** `ctest` запускается **строго последовательно** (без `-j`, `--parallel`, `CTEST_PARALLEL_LEVEL`), так как тесты разделяют файлы `test_data/`.
- Использование бинарников или тестов из `<КОРЕНЬ>\build` / `<КОРЕНЬ>\build_tests` категорически запрещено (они собраны из кода базовой ветки `<base>`).
- Игнорируемые git-файлы (`<W>\build`, `<W>\build_tests`, `<W>\_work`) удаляются при `/merge`: нужные результаты расчётов перед `/merge` переносятся в `<КОРЕНЬ>\_work\`.

### 2.4. Подмодуль `deps/eigen` в Worktree (git submodule)
- `git worktree add` оставляет каталоги подмодулей пустыми, а сборка берёт Eigen из `deps/eigen`.
- В `<W>` обязательно инициализируется `deps/eigen` с локальным `--reference` (без сети):
  ```powershell
  git -C "<W>" submodule update --init --reference "<КОРЕНЬ>\.git\modules\deps\eigen" deps/eigen
  ```
  (если `--reference` отказал – повторить без него).
- Подмодуль `.doxygen/awesome-css` инициализируется в `<W>` только если задача затрагивает сборку Doxygen (`docs` / `docs-html`). Подмодуль `deps/eigen` внутри задачи не правится.

---

## 3. Запрещённые операции в Worktree

1. **Запрет `git stash`:**
   Хранилище `stash` является общим для всех рабочих деревьев репозитория. Применение `git stash` в worktree приводит к перемешиванию незакоммиченных изменений с основным каталогом и чужими ветками.
2. **Запрет встроенных команд переключения контекста:**
   Команды типа `EnterWorktree` / `ExitWorktree` не используются, так как они создают временные ветки по умолчанию без привязки к локальным стандартам проекта.
3. **Запрет коммитов в `<КОРЕНЬ>` из сессии реализации:**
   Все коммиты кода, тестов и артефактов задачи выполняются строго с ключом `-C <W>`.
