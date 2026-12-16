# Отчёт аудита плана: TOOL-002 (Раунд 5)

- **Файл плана:** `vault/plans/tool-002 architecture-map-planning-integration.md`
- **Тип задачи:** `TOOL`, подтип: `Подтип 5 (Инструменты), Режим 3`
- **Количество шагов:** `9`
- **Раунд:** `5` (фокус: `контрольная верификация и инфраструктура`)

---

## Сводка раунда

- 🔴 Критические: `1`
- 🟡 Существенные: `0`
- 🔵 Мелкие: `1`
- Автофикс: `2`
- Требует решения автора: `0` (из них блокирующих: `0`)

---

## Находки

- 🔴 **[Измерение 4B/6, шаг 9]** В скрипте финальной верификации Шага 9 команда `Select-String -Path @(...)` падает в PowerShell 5.1 с ошибкой привязки параметра `ParameterBindingException`
  > `$emDashNonAtlas = Select-String -Path @(".agents/project/architecture-map.md", (Get-ChildItem ".agents/skills/plan-task/references/*.md").FullName, ".agents/skills/audit-plan/SKILL.md", (Get-ChildItem ".agents/skills/audit-plan/references/*.md").FullName) -Pattern "\u2014"`
  **Суть:** В PowerShell 5.1 выражение `@("...", (Get-ChildItem ...).FullName, ...)` создаёт вложенный массив (`Object[]`, содержащий вложенные `Object[]`), который без выравнивания (`| ForEach-Object { $_ }`) не приводится к `System.String[]` при передаче в `-Path` командлета `Select-String`. Живой запуск команды на диске завершился исключением `Cannot convert 'System.Object[]' to the type 'System.String' required by parameter 'Path'` (`NON_ATLAS_EXIT:False`).
  **Риск:** При прогоне скрипта верификации Шага 9 в чистом worktree проверка отсутствия длинных тире прервётся с ошибкой исполнения.
  **Правка плана:** Шаг 9 (`L2391`) – вложенный массив в `-Path` заменён на плоский список путей и масок `".agents/project/architecture-map.md", ".agents/skills/plan-task/references/*.md", ".agents/skills/audit-plan/SKILL.md", ".agents/skills/audit-plan/references/*.md"` (живой запуск подтвердил `GLOB_SELECT_EXIT:True`).

- 🔵 **[Измерение 1A, §4]** В разделе «Подводные камни» (`L93`) указан относительный путь `[type-debt.md](../.agents/skills/plan-task/references/type-debt.md)` вместо `../../.agents/skills/plan-task/references/type-debt.md` (файл плана лежит в `vault/plans/`, на два уровня ниже корня). **Правка плана:** §4 (`L93`) – путь исправлен на `../../.agents/skills/plan-task/references/type-debt.md`.

---

## Результаты живого прогона

- **Сборка и тесты:** *не требуется (Режим 3 `TOOL` – изменяются только `.md` файлы в `.agents/`, `AGENTS.md` и `vault/atlas/`, C++-код, `CMakeLists.txt` и `tests/` не затрагиваются)*
- **Текстовые и скриптовые проверки (`check_plan_integrity.py` / `py_compile` / `check_cpp_style.py` / дубли ID / baseline):**
  - `check_plan_integrity.py` до и после автофикса: `PASS (lines=2473, h1=1, start=1, steps=9, rc=0)`;
  - `python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName` и `check_plan_integrity.py`: `rc=0`;
  - `python .agents/scripts/check_cpp_style.py --diff`: `0 ERROR, 0 WARN (rc=0)`;
  - дубли ID в `vault/roadmap/*.md`: `0`;
  - baseline на диске (`project-setup`): `AGENTS.md` = `17 744` Б; `vault/atlas/*.md` = `61` строка с `\u2014` (`38` вне `[[...]]` по Python-проверке); `plan-task`/`audit-plan` = `12` строк (`18` совпадений с `-AllMatches`) по базовому шаблону и `20` строк по расширенному шаблону Шага 9;
  - проверка синтаксиса исправленной команды `Select-String -Path "...", ".../*.md"` в PowerShell 5.1: `GLOB_SELECT_EXIT:True` (`NON_ATLAS:0 PLAN_SKILL:0 AGENTS:0`, `$allRepoHeaders`: `85`).
- **Пробы (`vault/issues/tool-002/probes/probe_tool-002_audit_r5.py`):** пройдена последовательная симуляция всех `54` блоков (`1` новый файл + `53` блока `Было:`/`Стало:`) с 100% совпадением на диске (`0` ошибок); размер `AGENTS.md` после Шага 2 = `17 941` Б UTF-8 (~`18 144` Б с CRLF $\le 24\,000$ Б); проверены `78` путей `.hpp`/`.h`/`.cpp` в `architecture-map.md` (`missing: []`), все `[[wikilink]]` в `vault/atlas/*.md`, относительные markdown-ссылки в `.agents/` и ключевые символы в `Injector/` (`AbstractRefinerRadial::refine`, `VolumetricHeatcapacity` vs `VolumetricHeatCapacity`, `WellBHPControl`, `WellSurfacePressureControl::pressure_bc_type`, `Grids2D.hpp`, `Defines.h`, `DefaultWellNumerics`, `TemperatureField::JT_t`, `EquationView`, `SolverManagerGas`, `SomeFluidField`, `CompressibleFluidSolverFactory`, `CompressibleGasSolverFactory`, `ZeroRatesFactory`, `PhasePropertiesJT`, `SplitX`/`SplitY`, `Well.hpp`, `History.hpp`, `Logs.hpp`, `Completion.hpp`, `ExtrudedCasingFactory.hpp`).
- **Блоки «Было»:** проверено `53` блока (+ `1` новый файл), совпадение: `100%`.
- **Контроль Git-базы:** ветка `project-setup`, `git rev-list --left-right --count project-setup...HEAD` = `0 0`.

---

## Требует решения от пользователя

Все выявленные проблемы исправлены автоматически.

---

## Вердикт

- **Вердикт:** `⚠️ Условно готов`
- **Следующий раунд:** `нужен`
- **Обоснование:** В Раунде 5 выявлен и исправлен автофиксом `1` критический 🔴 дефект в команде PowerShell 5.1 финальной верификации Шага 9 (`Select-String -Path @(...)`, падавшей с `ParameterBindingException`), а также `1` мелкая 🔵 неточность относительной ссылки в §4. Согласно регламенту `audit-plan` (`checklists.md` §1 п.1), внесённый автофикс критического замечания требует контрольной перепроверки на следующем раунде.
