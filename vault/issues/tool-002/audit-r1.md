# Отчёт аудита плана: TOOL-002 (Раунд 1)

- **Файл плана:** `vault/plans/tool-002 architecture-map-planning-integration.md`
- **Тип задачи:** `TOOL`, подтип: `Подтип 5 (Инструменты), Режим 3`
- **Количество шагов:** `9`
- **Раунд:** `1` (фокус: `предметная суть`)

---

## Сводка раунда

- 🔴 Критические: `3`
- 🟡 Существенные: `1`
- 🔵 Мелкие: `2`
- Автофикс: `5`
- Требует решения автора: `0` (из них блокирующих: `0`)

---

## Находки

- 🔴 **[Измерение 4B, шаги 2, 3, 4, 9]** Проверка `\u2014` на `AGENTS.md` и `vault/atlas/*.md` гарантированно падает из-за легитимных вхождений `—` в `AGENTS.md#L54` и в именах файлов `[[...]]`
  > `$emDashAtlasAndMap = Select-String -Path @(".agents/project/architecture-map.md", "AGENTS.md", (Get-ChildItem "vault/atlas/*.md").FullName, ...) -Pattern "\u2014"`
  > `if ($emDashAtlasAndMap) { $emDashAtlasAndMap; throw "Em-dash found!" }`
  **Суть:** В `AGENTS.md#L54` длинное тире `—` процитировано как антипример в правиле (`Never use the em-dash \`—\` (U+2014)`), а в 6 заметках `vault/atlas/*.md` все 23 сохраняемые wiki-ссылки `[[...]]` указывают на реально существующие на диске файлы `vault/`, чьи имена содержат `—` (`40` вхождений `—` вне `[[...]]` и `23` внутри `[[...]]`). Поэтому сырой поиск `\u2014` в Шагах 2, 3, 4 и Шаге 9 неизбежно срабатывает, несмотря на полную очистку текста заметок.
  **Риск:** Скрипт верификации Шага 9 гарантированно выбросит исключение `Em-dash found!` при реализации в worktree, либо исполнитель сломает существующие wiki-ссылки `[[...]]` / правило `AGENTS.md#L54`.
  **Правка плана:** проверка в Шагах 2, 3, 4, 9, §6 и §8 – уточнены команды проверки: для `vault/atlas/*.md` контролируется `0` вхождений `\u2014` вне `[[...]]` (с сохранением имён файлов), для `AGENTS.md` – отсутствие вхождений `\u2014` вне строки правила `#L54`.

- 🔴 **[Измерение 2, шаги 8, 9]** Неполная очистка ошибочного имени скрипта `text-check.py` (вместо `.agents/scripts/text_check.py`) в `audit-plan/references/`: пропущены `dimensions.md` (`L86`, `L143`) и `templates.md` (`L73`)
  > `Select-String -Path ".agents/skills/audit-plan/references/*.md" -Pattern "text-check\.py|рукописи статей|\u2014"` -> `0` совпадений
  **Суть:** На диске скрипт называется `.agents/scripts/text_check.py` (через подчёркивание). Шаг 8 заменял `text-check.py` только в `dimensions.md#L51` и `#L84`, пропустив `dimensions.md#L86` (`baseline находок text-check.py`), `dimensions.md#L143` и `.agents/skills/audit-plan/references/templates.md#L73` (последний файл отсутствовал в списке целей Шага 8).
  **Риск:** Профильная проверка Шага 8 и `$badTraces` в Шаге 9 гарантированно завершатся исключением `Foreign traces remain!`.
  **Правка плана:** «Стало» шага 8 и шапка плана – в Шаг 8 добавлен файл `.agents/skills/audit-plan/references/templates.md` (`L73`) и блоки `Было:`/`Стало:` для `dimensions.md` (`L86`, `L143`).

- 🔴 **[Измерение 4B, шаг 8]** Нерабочая команда PowerShell 5.1 `python -m py_compile .agents/scripts/*.py` в блоке `Стало:` для `audit-plan/references/checklists.md`
  > `python -m py_compile .agents/scripts/*.py`
  **Суть:** Живой запуск в Windows PowerShell 5.1 подтвердил, что Python не раскрывает маску `*.py` и падает с ошибкой `[Errno 22] Invalid argument: '.agents/scripts/*.py'`. Эквивалентная рабочая команда PowerShell 5.1: `python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName` (`EXIT=0`).
  **Риск:** После внедрения `TOOL-002` быстрый уровень проверки в каждом последующем аудите по `checklists.md` будет падать при запуске.
  **Правка плана:** «Стало» шага 8 – команда в `checklists.md` заменена на `python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName`.

- 🟡 **[Измерение 0A, шаги 5, 7, 8]** Остаточные диссертационные следы и несогласованность числа слоёв/реестров в `plan-task` (`SKILL.md`, `common.md`, `type-val.md`) и `audit-plan/references/dimensions.md`
  > `Общие шаблоны, 6 слоёв верификации...` (`plan-task/SKILL.md#L15`); `в 5 реестрах` (`#L74`); `слоям 1–6` (`#L84`); `по 6 слоям` (`#L98`); `затронутые главы` (`common.md#L159`); `выводы глав` (`common.md#L176`); `остановка перед правкой положений` (`type-val.md#L82`); `(`refs/`, `refs/`, ...)` (`dimensions.md#L39`)
  **Суть:** Шаг 5 исправлял `6 слоёв` на `5 слоёв` в `common.md`, но оставлял `6 слоёв` и `5 реестрах` (фактически `6` реестров `vault/roadmap/*.md`) в `plan-task/SKILL.md`, а также не затронул `затронутые главы` / `выводы глав` в `common.md` и `положений` в `type-val.md#L82`; в `dimensions.md#L39` оставался дубль `refs/, refs/`.
  **Риск:** Внутреннее противоречие между `SKILL.md` и `common.md`, сохранение диссертационных формулировок в шаблонах планирования.
  **Правка плана:** «Стало» шагов 5, 7, 8 – добавлены точечные замены `Было:`/`Стало:` в `plan-task/SKILL.md`, `common.md`, `type-val.md` и `dimensions.md`.

- 🔵 **[Измерение 6, шаг 1]** В схеме слоёв `.agents/project/architecture-map.md` (строка `136`) для `LowCompressible` не указано имя класса обёртки (`::Wrapper / WrapperFactory`) в отличие от `GasProducer::Wrapper` в строке `137`. **Правка плана:** «Стало» шага 1 – добавлено `(::Wrapper / WrapperFactory, ...)` в строку `LowCompressible`.

- 🔵 **[Измерение 1A, §1 Baseline]** В §1 плана (`L32`) указан коммит снятия Baseline `2cef1db`, тогда как после коммита плана на диске `HEAD` = `45b0b62` (`git diff --stat 2cef1db..HEAD` по целевым файлам плана пуст). **Правка плана:** не требуется (базовая ветка `project-setup` актуальна, `0 0`).

---

## Результаты живого прогона

- **Сборка и тесты:** *не требуется (Режим 3 `TOOL` – изменяются только `.md` файлы в `.agents/`, `AGENTS.md` и `vault/atlas/`, C++-код и `tests/` не затронуты)*
- **Текстовые проверки (`check_plan_integrity.py` / `py_compile` / `check_cpp_style.py`):** `check_plan_integrity.py` до и после автофикса: `PASS (lines=2420, h1=1, start=1, steps=9, rc=0)`; `python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName`: `EXIT=0` (тогда как `python -m py_compile .agents/scripts/*.py` падает с `[Errno 22]`); `python .agents/scripts/check_cpp_style.py --help`: `EXIT=0`; `(Get-Item AGENTS.md).Length` = `17 744` Б (после Шага 2: `~17 941` LF / `~18 144` CRLF $\le 24\,000$ Б).
- **Пробы (`vault/issues/tool-002/probes/probe_tool-002_audit_r1.py`):** пройдена полная симуляция пошагового применения всех `49` блоков `Было:`/`Стало:`; проверено `77` заголовков `Injector/` (`75 .hpp + 2 .h`, `0 .cpp`), `32` файла `tests/*_test.cpp`, все пути `architecture-map.md`, `BUG-002` / `DEBT-002`–`DEBT-007` в `vault/roadmap/`, `[[wikilinks]]` в `vault/atlas/*.md` (`0` битых ссылок) и остаточные паттерны (`0` нецелевых совпадений после автофикса).
- **Блоки «Было»:** проверено `49` блоков, совпадение: `100%` (каждый фрагмент уникален на диске).
- **Контроль Git-базы:** ветка `project-setup`, `git rev-list --left-right --count project-setup...HEAD` = `0 0` (`HEAD` = `45b0b62`).

---

## Требует решения от пользователя

Все выявленные проблемы исправлены автоматически.

---

## Вердикт

- **Вердикт:** `⚠️ Условно готов`
- **Следующий раунд:** `нужен`
- **Обоснование:** В Раунде 1 выявлены и устранены автофиксом `3` критических 🔴 (ломающиеся проверки `\u2014`, пропуски `text-check.py` и нерабочий синтаксис `py_compile` в PowerShell 5.1) и `1` существенное 🟡 замечание; согласно регламенту `audit-plan` (`checklists.md` §1), после исправления 🔴 и для планов, модифицирующих `.agents/`, требуется Раунд 2 (фокус: *Реализуемость*) для независимой перепроверки обновлённого плана.
