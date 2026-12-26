---
name: implement
description: >-
  Пошаговая реализация утверждённого плана задачи (BUG, DEBT, FEAT, VAL, TOOL, RES)
  в изолированном worktree с контролем тестов, пошаговыми коммитами и фиксацией в CHANGELOG.
  Используется при запросе на реализацию задачи по утверждённому плану.
---

# Навык implement: реализация плана задачи в изолированном worktree

Используется для пошаговой реализации утверждённого плана из `vault/plans/` в изолированном рабочем дереве (`.worktrees/<id>`) с гарантией чистоты основного каталога и непрерывным контролем тестового контура.

Справочник правил изоляции worktree: [references/worktree.md](./references/worktree.md).  
Чеклисты подготовки, коммитов и верификации: [references/checklists.md](./references/checklists.md).  
Шаблоны комментариев и протоколов замеров: [references/templates.md](./references/templates.md).

---

## Главные императивы реализации

1. **Изоляция в worktree:** Все изменения кода, тестов и локального vault выполняются строго внутри `<W>` (`.worktrees/<id-lowercase>`). Основной каталог `<КОРЕНЬ>` остаётся на базовой ветке.
2. **Только утверждённый план:** Реализация начинается только если статус плана – `готов к реализации` и пройден аудит (`audit-plan`: `found.critical == 0`, `unchecked-critical-autofix` не `true`, `next-round: false`, в последнем `audit-r<N>.md` фактическое `🔴 Критические: 0`).
3. **Пошаговая верификация:** После каждого атомарного шага плана запускается тестовый контур. Запрещено накапливать непроверенные изменения.
4. **Контроль утечки правок:** Перед началом и после каждого шага проверяется `git -C <КОРЕНЬ> status --porcelain`. Случайные правки в основном каталоге немедленно возвращаются на место.
5. **Чистые коммиты разработчика:** Коммиты выполняются от имени пользователя без каких-либо упоминаний ИИ, моделей или ассистентов.
6. **Запрет `git stash`:** Спрятанные изменения в `git stash` видны во всех worktree и могут разрушить контекст параллельных сессий.
7. **Профильные стандарты стиля и нулевое раздувание diff:**
   - Если план затрагивает C++20/CMake-код (`Injector/`, `LowCompressible/`, `GasProducer/`, `tests/`, `CMakeLists.txt`), перед редактированием **обязательно прочитать** `.agents/skills/cpp-style/SKILL.md` и релевантные справочники из его `references/`. Форматирование по `.clang-format` применять **строго к новым и изменённым строкам** (`python "C:\Program Files\LLVM\bin\git-clang-format" --diff` или `clang-format --lines=<start>:<end>`), не переформатируя чужие строки и не раздувая diff. Попутные идеи рефакторинга и найденные антипаттерны не исправлять вслепую в текущей ветке – фиксировать их через навык `draft`.
   - Если план затрагивает научный текст (`reports/`, `plans-2027/`, `Submissions/`, `vault/`), **обязательно прочитать** `.agents/skills/scientific-style/SKILL.md`.

---

## 0. Разбор аргументов

На вход поступает аргумент:
- Идентификатор задачи: `BUG-NNN`, `DEBT-NNN`, `FEAT-NNN`, `VAL-NNN`, `TOOL-NNN`, `RES-NNN`;
- Либо имя файла плана (например, `FEAT-001 base-model`).

Если аргумент не передан, агент запрашивает целевую задачу или план у пользователя.

---

## Фаза 1. Подготовка окружения (в основном каталоге `<КОРЕНЬ>`)

1. **Поиск и проверка плана:**
   - Найти файл плана в `vault/plans/<id-lowercase>*`;
   - Проверить статус во frontmatter (и блок `audit:`):
     - `готов к реализации`:
       - если `audit.verdict: needs-rework`, `audit.next-round: true`, `audit.found.critical > 0` (или фактическое `🔴 Критические > 0` в последнем `audit-r<N>.md`), `audit.unchecked-critical-autofix: true` или есть нерешённые блокирующие пункты аудита $\to$ **СТОП**, предложить завершить аудит/решения автора через `/audit-plan <ID>` или `/plan-task <ID>`;
       - если блок `audit:` отсутствует (и план не помечен пользователем как `--no-audit`) $\to$ **СТОП**, предложить `/audit-plan <ID>` по правилу №2 (либо получить явное подтверждение продолжения без аудита);
       - иначе (`ready` или `conditionally-ready` при `found.critical == 0`, `next-round: false`, `unchecked-critical-autofix` не `true`, или явное согласие на `--no-audit`) $\to$ продолжить;
     - `готов к реализации (без аудита)` $\to$ предупредить пользователя, что план создан с `--no-audit`, и запросить явное подтверждение реализации без аудита либо предложить `/audit-plan <ID>`;
     - `на аудите` $\to$ **СТОП**, аудит плана ещё не завершён (либо остался непроверенный автофикс `🔴`); предложить запустить/завершить `/audit-plan <ID>`;
     - `в процессе` $\to$ режим возобновления работы;
     - `черновик` (или статус черновика `00-draft.md` без оформленного плана) $\to$ **СТОП**, уточнить по `vault/issues/<id-lowercase>/00-draft.md`: сначала оформить план (`/plan-task <ID>`) либо завершить аудит существующего файла плана (`/audit-plan <ID>`) с переводом в `готов к реализации`;
     - `реализован` $\to$ **СТОП**, задача уже выполнена, предложить `merge`;
     - `заблокирован` $\to$ **СТОП**, сообщить пользователю о блокировке;
     - `отменён` $\to$ **СТОП**, задача отменена.
2. **Проверка чистоты и синхронизации базовой ветки (`<base>`):**
   - Определить базовую ветку `<base>` из поля `base:` плана (или текущую активную ветку `git -C <КОРЕНЬ> branch --show-current`). В `Injector` базовая ветка всегда равна текущей активной ветке.
   - Проверить блокирующие задачи: для каждой зависимости ветка должна быть влита в `<base>` (`git merge-base --is-ancestor <ветка> <base>`, rc=0). Иначе – **СТОП**.
   - Убедиться, что основной каталог стоит на `<base>`:
     ```powershell
     git -C <КОРЕНЬ> branch --show-current
     ```
   - Зафиксировать состояние основного каталога (контроль рабочих каталогов):
     ```powershell
     git -C <КОРЕНЬ> status --porcelain -- Injector/ LowCompressible/ GasProducer/ InjectorUser/ tests/ CMakeLists.txt CMakePresets.json plans-2027/ reports/
     ```
   - Убедиться, что `.worktrees/` исключён в `.gitignore` или `.git/info/exclude` (`^/?\.worktrees/?$`).
3. **Предварительный коммит в `<base>` (при необходимости):**
   - Обновить во frontmatter плана `status: в процессе` и `worktree: .worktrees/<id-lowercase>`, а в табличной строке `vault/roadmap/<категория>.md` перевести колонку `Статус` в `🔵 В РАБОТЕ` (и при наличии `текущие приоритеты.md` – отметить задачу в секции `## В работе`).
   - Закоммитить материалы текущей задачи (`vault/plans/<id>*`, `vault/issues/<id>/`, `vault/roadmap/*.md`, `vault/00-home/index.md`, `текущие приоритеты.md`) с явным указанием путей; незакоммиченный код задачи в `<КОРЕНЬ>` – **СТОП**, вопрос пользователю.
     ```powershell
     git -C <КОРЕНЬ> add -- <явные_пути>
     git -C <КОРЕНЬ> commit -m "vault: <ID> начало реализации – план и материалы задачи" -- <явные_пути>
     ```
4. **Создание изолированного worktree и настройка `deps/eigen` + CMake:**
   - Создать рабочую копию ветки задачи от `<base>`:
     ```powershell
     git -C <КОРЕНЬ> worktree add .worktrees/<id-lowercase> -b <ветка_задачи> <base>
     ```
   - Где `<W>` = `<КОРЕНЬ>\.worktrees\<id-lowercase>`.
   - Инициализировать обязательный подмодуль `deps/eigen` с `--reference` (`.doxygen/awesome-css` инициализируется только при сборке `docs`):
     ```powershell
     git -C <W> submodule update --init --reference <КОРЕНЬ>\.git\modules\deps\eigen deps/eigen
     ```
     (если `--reference` отказал – повторить без него).
   - Сконфигурировать сборку корневых бинарников (`<W>\build`) и автономного проекта тестов (`<W>\build_tests`), передавая локальные кеши `FetchContent` без сетевого клонирования:
     ```powershell
     $jsonCache = if (Test-Path "<КОРЕНЬ>\build\_deps\json-src") { "-DFETCHCONTENT_SOURCE_DIR_JSON=<КОРЕНЬ>\build\_deps\json-src" } else { "" }
     cmake -S <W> -B <W>\build -G "Visual Studio 17 2022" $jsonCache
     if (Test-Path "<КОРЕНЬ>\build_tests\_deps\catch2-src") {
         cmake -S <W>\tests -B <W>\build_tests -G "Visual Studio 17 2022" -DFETCHCONTENT_SOURCE_DIR_CATCH2="<КОРЕНЬ>\build_tests\_deps\catch2-src" $jsonCache
     } else {
         cmake -S <W>\tests -B <W>\build_tests -G "Visual Studio 17 2022" $jsonCache
     }
     ```
   - Снять стартовый baseline в `<W>`: `cmake --build <W>\build --config Release`, `cmake --build <W>\build_tests --config Release` и `ctest --test-dir <W>\build_tests -C Release --output-on-failure` (строго последовательно, без `-j`!).

---

## Фаза 2. Пошаговая реализация (строго в `<W>`)

Для каждого атомарного шага, описанного в плане:

1. **Редактирование файлов:**
   - Все операции чтения и записи производятся строго по абсолютным путям `<W>/...`;
   - Запрещено менять файлы в `<КОРЕНЬ>`;
   - Для C++-правок: соблюдать `cpp-style`, прогонять `clang-format` строго на изменённые строки (`python "C:\Program Files\LLVM\bin\git-clang-format" --diff` в `<W>`, не `git clang-format` из-за ошибки MS Store alias / пробела в `.bat`, либо `clang-format --lines=<start>:<end> -i <файл>`) и проверять `python .agents/scripts/check_cpp_style.py --diff --repo <W>` + чеклист `.agents/skills/cpp-style/SKILL.md` перед коммитом шага.
2. **Локальная компиляция и запуск тестов (строго последовательно!):**
   - Собрать и запустить целевые тесты из `<W>`:
     - C++: `cmake --build <W>\build --config Release`; `cmake --build <W>\build_tests --config Release`; `ctest --test-dir <W>\build_tests -C Release -R "<фильтр>" --output-on-failure` (никогда не использовать `ctest -j` или `--parallel`, так как тесты разделяют `test_data/` и выходы);
     - LaTeX: `powershell -NoProfile -ExecutionPolicy Bypass -File "<W>\plans-2027\build.ps1" -Documents main,work-plan,details` (LuaLaTeX) или 2 прохода `xelatex -interaction=nonstopmode` из каталога файла (в `reports/`), а также `text_check.py` / `check_tex.py`;
     - Python-скрипты/пробы: `python -m py_compile <файл.py>` и живой прогон.
   - При падении тестов или новых предупреждениях MSVC – устранить дефект до перехода к следующему шагу.
   - Если упал посторонний тест, проверить на точке ветвления: `git -C <W> switch --detach $(git -C <W> merge-base <base> HEAD)` → сборка и `ctest -R "<тест>"` → возврат `git -C <W> switch <branch>`.
3. **Контроль чистоты основного каталога:**
   - Сверить `git -C <КОРЕНЬ> status --porcelain -- Injector/ LowCompressible/ GasProducer/ InjectorUser/ tests/ CMakeLists.txt CMakePresets.json plans-2027/ reports/`. Если появились свои случайные правки – перенести их в `<W>` и вернуть исходный текст в `<КОРЕНЬ>`.
4. **Атомарный коммит шага в ветку задачи:**
   - Отделять коммиты кода от коммитов `vault:` (без `git add .` и без упоминаний ИИ):
     ```powershell
     git -C <W> add -- <изменённые_файлы>
     git -C <W> commit -m "<тип>: <краткое описание шага>" -- <изменённые_файлы>
     ```

---

## Фаза 3. Финальная верификация и замеры

1. **Полный регрессионный прогон (оба конфига последовательно):**
   - Запустить полный цикл сборки и тестов для `Release` и `Debug` (никогда не запускать `ctest -j`):
     ```powershell
     cmake --build <W>\build --config Release
     cmake --build <W>\build_tests --config Release
     ctest --test-dir <W>\build_tests -C Release --output-on-failure
     cmake --build <W>\build --config Debug
     cmake --build <W>\build_tests --config Debug
     ctest --test-dir <W>\build_tests -C Debug --output-on-failure
     ```
   - При > 5 тестах фильтровать вывод `| Select-Object -Last 30` или по `FAILED`.
   - Сравнить с baseline число тестов, время, добавленные тесты, предупреждения MSVC (0 новых предупреждений вне `deps/eigen`/`Catch2` – проверка: `($out | Select-String -Pattern "warning (C|LNK)[0-9]" | Where-Object { $_.Line -notmatch "deps\\eigen|deps/eigen|catch2" })`) и расхождения Debug vs Release; для C++ выполнить финальный контроль стиля по всей ветке: `python .agents/scripts/check_cpp_style.py --diff --repo "<W>" --base <base>`.
   - При изменении `Wrapper.*`/`GasWrapper.*`/`main.cpp`/`gas_main.cpp` – выполнить smoke-прогон `LowCompressible.exe`/`GasProducer.exe` строго из рабочей папки `<W>\_work\smoke_<lc|gp>\`, скопировав туда `.exe`/`.dll`, `injector_launch.json`/`gas_launch.json`, `separators.json` и `input/*.csv` (для `GasProducer`) и подав пустой ввод в `stdin` (`"" | .\LowCompressible.exe`) из-за блокирующего `getchar()` в `main.cpp`/`gas_main.cpp`.
2. **Визуальная верификация и результаты расчётов:**
   - Если план предусматривает CSV/графики/LaTeX-документы, убедиться в отработке бинарников (`LowCompressible`, `GasProducer`), Python-проб и сборке `reports/*.tex`/`plans-2027/`.
   - Нужные результаты из `<W>\_work\` перед `/merge` скопировать в `<КОРЕНЬ>\_work\`, так как игнорируемые файлы удаляются вместе с worktree.
3. **Обзор изменений:**
   - Проверить `git -C <W> log --oneline <base>..HEAD` и `git -C <W> diff --stat <base>...HEAD` (отсутствие артефактов, отладочного кода, смешения `vault:` и кода).

---

## Фаза 4. Финализация результатов реализации

1. **Обновление статуса плана:**
   - Во frontmatter плана в `<W>/vault/plans/<id-lowercase> <slug>.md` установить `status: реализован`.
2. **Обновление `CHANGELOG.md`:**
   - Внести запись о реализованных изменениях (если менялся код, тесты или формальные документы) в раздел `## [Unreleased]` файла `<W>/CHANGELOG.md`.
3. **Обновление реестра roadmap и базы знаний:**
   - В `<W>/vault/roadmap/<категория>.md` обновить колонку `Статус` в табличной строке задачи на `✅ РЕАЛИЗОВАНО (не влит)` и при необходимости создать/обновить заметки в `vault/atlas/` или `vault/knowledge/debugging/`.
   - Если `github:` в frontmatter плана не `null`, сформировать `vault/issues/<id-lowercase>/05-comment-done.md` и опубликовать в GitHub Issue через `gh issue comment --body-file` (при `github: null` шаг пропускается с пометкой в отчёте).
4. **Финальный коммит задачи:**
   ```powershell
   git -C <W> add -- CHANGELOG.md <изменённые_файлы_vault>
   git -C <W> commit -m "vault: <ID> фиксация завершения реализации и обновление документации" -- CHANGELOG.md <изменённые_файлы_vault>
   ```
5. **Отчёт пользователю:**
   - Вывести резюме: изменённые модули, число пройденных тестов (Release/Debug), предупреждения, хеш последнего коммита ветки задачи;
   - Предложить слияние: «Для интеграции ветки в `<base>` вызовите `/merge <ID>`».
