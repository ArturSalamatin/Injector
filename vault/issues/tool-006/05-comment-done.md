## Реализация TOOL-006 завершена (не влита в `project-setup`)

- **Ветка:** `tool/tool-006/subagent-launch-id-gate` (базовая: `project-setup`)
- **Worktree:** `.worktrees/tool-006`
- **Коммиты реализации:**
  - `1c8e3de9` – `tool: добавить гейт conversationId и двухфазный вывод в plan-task`
  - `d7d97c64` – `tool: синхронизировать режим субагента в audit-plan с гейтом conversationId`
- **Режим:** `TOOL`, Подтип 5 (Инструменты), Режим 3 (`Регресс: не нужен`; `CHANGELOG.md` и `vault/00-home/текущие приоритеты.md` не изменялись).

### Изменённые файлы (`.agents/skills/`)
- `.agents/skills/plan-task/SKILL.md` (`+7/-5`, `41086 → 45089` Б): `conversationId` `0 → 12`, `already exists` `0 → 1`, `check_plan_integrity` `3 → 6` (добавлена проверка в `### 2.` при `auto-fixed > 0`), уточнены `### 3.` и `### 4.3`.
- `.agents/skills/audit-plan/SKILL.md` (`+1/-1`, `23420 → 23692` Б): заменено `навыков plan-*` → `навыка plan-task`, `plan-*` `1 → 0`, добавлена ссылка на `plan-task/SKILL.md`, `### 1.`, п. 3, требование `conversationId` и примечание о `already exists`.

### Результаты проверок (Шаг 3)
- Кодировка, BOM, CRLF, тире: `bom=False`, 0 одиночных LF, 0 `U+2014` в обоих файлах (`en_dash=33` в `plan-task`, `17` в `audit-plan`).
- Сбалансированность fenced-блоков: `plan-task` `fences=14`, `audit-plan` `fences=2`.
- Сводный Python-тест инвариантов `Injector`, перекрёстных ссылок и отсутствия чужих терминов (`manuscript-orchestrator`, `NEEDS_DECISION`, `MATLAB`, `Submissions/`): `ALL_CHECKS_PASSED`.
- Сборка C++ / `ctest`: не требуется (Режим 3, меняются только 2 Markdown-файла в `.agents/skills/`).

### Проверка 7 краевых сценариев (по `git diff project-setup -- .agents/skills/`)
1. `define_subagent` вернул `already exists` – `### 1.` п. 1 предписывает не считать блокером и сразу переходить к `invoke_subagent` (п. 2).
2. Обязательный Раунд 2 (`N = 1`, `блокирующих: 0`, `next-round: не нужен`, изменение `.agents/`/`AGENTS.md`/`*/CMakeLists.txt`/`CMakePresets.json`) – `### 3.` запускает Раунд 2, `### 2.` запрещает вывод карточки Раунда 1 без предварительного `invoke_subagent` и `conversationId`.
3. Повторный запуск после решений автора – `### 4.3` ссылается на `### 1.`, п. 1–3 с обязательным `conversationId` и уточняет двухфазный вывод для последующих переходов внутри цикла (`### 2.`).
4. `decisions > 0` или неполный список заголовков – `### 2.` требует включить полный текст отчёта в карточку Раунда `N` (после получения `conversationId` Раунда `N+1`, если переход выполняется).
5. Сбой `invoke_subagent` (ошибка или отсутствие `conversationId`) – `### 1.` п. 3 и `### 2.` требуют вывести `Раунд <N> НЕ запущен: инструмент не вернул conversationId` и остановить цикл.
6. `auto-fixed > 0` – `### 2.` требует запустить `check_plan_integrity.py`; при `rc != 0` выводится карточка Раунда `N` с диагностикой скрипта и цикл останавливается без перехода к `### 4.`.
7. Режим `--no-audit` – цикл аудита пропускается целиком, гейт не срабатывает.

### Следующий шаг
Интеграция ветки в `project-setup` через `/merge TOOL-006`.
