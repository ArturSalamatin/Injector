## Описание
В цикле независимого аудита планов (`plan-task` → `plan-auditor` → `audit-plan`) отсутствует жёсткий гейт подтверждения запуска субагента через фактический идентификатор `conversationId`, нет обработки ошибки `already exists` от `define_subagent` и не зафиксирована проверка целостности плана `check_plan_integrity.py` при `auto-fixed > 0`.

В ходе `/plan-task TOOL-004` (2026-12-22) это привело к двум сбоям: при попытке зарегистрировать `plan-auditor` инструмент `define_subagent` вернул ошибку `agent "plan-auditor" already exists, please use a different name`, а после завершения Раунда 1 (`verdict: ⚠️`, `next-round: нужен`, `found: 🔴 0 🟡 2 🔵 3`, `auto-fixed: 5`, `decisions: 0`) агент вывел текстовый анонс запуска Раунда 2 без фактического вызова `invoke_subagent`. Цикл аудита молча остановился до напоминания пользователя.

Задача переносит проверенное решение из прецедента `TOOL-008` (`#42`, влито 2026-12-21 в `SUP-RScF-MONG-2026`, по данным черновика `00-draft.md`) в два файла навыков `Injector` с сохранением локальной специфики проекта.

## Границы задачи
- **Входит (In-scope):**
  - перенести двухфазный протокол подтверждения запуска `invoke_subagent` (`conversationId`) и запрет преждевременного обещания запуска в `.agents/skills/plan-task/SKILL.md` (`### 1.`, `### 2.`, `### 3.`);
  - добавить в `.agents/skills/plan-task/SKILL.md` (`### 1.`, п. 1) явную обработку ошибки `already exists` от `define_subagent` (не считать блокером, сразу переходить к `invoke_subagent`);
  - добавить в `.agents/skills/plan-task/SKILL.md` (`### 2.`) проверку целостности плана `.agents/skills/audit-plan/scripts/check_plan_integrity.py` при `auto-fixed > 0` до запуска следующего раунда;
  - обновить описание режима субагента в `.agents/skills/audit-plan/SKILL.md` (L54): добавить требование подтверждения запуска фактическим `conversationId` и ссылку на `plan-task/SKILL.md` (`### 1.`, п. 3), попутно исправив устаревшую формулировку `навыков plan-*` на `навыка plan-task`.
- **Не входит (Out-of-scope):**
  - перенос правок для `manuscript-orchestrator` – каталог `.agents/skills/manuscript-orchestrator/` в `Injector` отсутствует;
  - перенос правок в `.agents/skills/review-after/SKILL.md` и `.agents/skills/review-paper/SKILL.md` – в `Injector` эти навыки содержат 0 совпадений по `invoke_subagent|define_subagent|send_message|conversationId|NEEDS_DECISION|plan-auditor`;
  - изменение `.agents/agents/plan-auditor/agent.md`, `.agents/hooks.json` и Python-скриптов `.agents/scripts/*.py`;
  - изменение C++-кода, `CMakeLists.txt`, `CHANGELOG.md`.

## Затрагиваемая инфраструктура
| Компонент | Путь | Текущее состояние / сбой | Целевое состояние |
|---|---|---|---|
| Навык планирования | `.agents/skills/plan-task/SKILL.md` (L150) | `define_subagent` вызывается без обработки ошибки `already exists` | Явно указано: при ошибке `already exists` не останавливаться, сразу переходить к `invoke_subagent` |
| Навык планирования | `.agents/skills/plan-task/SKILL.md` (L151–L157) | Вызов `invoke_subagent` описан без гейта подтверждения `conversationId` | Новый п. 3 в `### 1.`: гейт подтверждения запуска (непустой `conversationId` в Antigravity / ответ-идентификатор агента в Claude Code), запрет писать «запускаю раунд» / «раунд запущен» до ответа инструмента, запрет повторного запуска того же раунда после получения `conversationId`, диагностика сбоя |
| Навык планирования | `.agents/skills/plan-task/SKILL.md` (L159–L168) | Нет прогона `check_plan_integrity.py` при `auto-fixed > 0` и нет двухфазного вывода карточки раунда | При `auto-fixed > 0` проверять план через `check_plan_integrity.py` до следующего раунда; при переходе к Раунду `N+1` сначала вызывать `invoke_subagent`, затем выводить карточку Раунда `N` со строкой `Раунд <N+1> запущен (conversationId: <ID>)` |
| Навык планирования | `.agents/skills/plan-task/SKILL.md` (L170–L171) | Условие перехода не требует подтверждённого `conversationId` | Переход считается выполненным только после подтверждения фактическим `conversationId` по гейту `### 1.` (п. 3); завершать ход обещанием запуска без tool call запрещено |
| Навык аудита | `.agents/skills/audit-plan/SKILL.md` (L54) | Указано «из навыков `plan-*`» без требования подтверждать запуск `conversationId` | Замена `навыков plan-*` на `навыка plan-task`, добавлено требование подтверждения фактическим `conversationId` со ссылкой на `plan-task/SKILL.md` (`### 1.`, п. 3) |

*(Файл `.agents/skills/audit-plan/scripts/check_plan_integrity.py` существует и в рамках задачи не меняется. Рекурсивная проверка `.agents/` показала, что кроме `plan-task/SKILL.md` и `audit-plan/SKILL.md` активные упоминания `plan-auditor` / `invoke_subagent` / `define_subagent` встречаются только в `.agents/agents/plan-auditor/agent.md:2`, `.agents/skills/audit-plan/references/templates.md:155`, `.agents/skills/issue/SKILL.md:109` и `.agents/skills/plan-task/references/type-debt.md:22,23,27`, которые следует сверить в `/plan-task`.)*

## Согласованность с контуром проекта
- Задача относится строго к инфраструктуре ИИ-агента (`.agents/skills/`), поэтому корректно классифицирована как `TOOL` (Подтип 5, Режим 3 по `type-debt.md`).
- Правки затрагивают исключительно звено `plan-task` ↔ `audit-plan` цепочки `draft` → `issue` → `plan-task` → `audit-plan` → `implement` → `merge`; существующие хуки и скрипты не меняются, совместимость с Windows PowerShell 5.1 не нарушается.
- При переносе из `SUP-RScF-MONG-2026` сохраняется локальная специфика `Injector`:
  - загрузка в `SystemPrompt` только тела `.agents/agents/plan-auditor/agent.md` **после** закрытия YAML frontmatter `--- ... ---`;
  - список триггеров обязательного 2-раундового аудита (`.agents/`, `.agents/scripts/*.py`, `AGENTS.md`, `*/CMakeLists.txt`, `CMakePresets.json`);
  - шаблон поиска заголовков `^- \*\*Раунд:\*\*|^- (🔴|🟡|🔵) \*\*\[`;
  - режим `--no-audit` и запрет параллельных `edit_file`.
- **Открытые вопросы для `/plan-task`:**
  1. Нужна ли явная ссылка на гейт `conversationId` в `plan-task/SKILL.md` (`### 4.3`, L178), где описан повторный запуск раунда после решений автора, помимо ссылки на `п. 1`.
  2. Проверка, не дублируется ли прогон `check_plan_integrity.py` при `auto-fixed > 0` с инструкциями в `.agents/agents/plan-auditor/agent.md`.
  3. Проверка согласованности формулировки `conversationId` для обеих сред (Antigravity и Claude Code).
  4. Сверка `.agents/skills/audit-plan/SKILL.md:166` и `.agents/skills/audit-plan/references/templates.md:155` на предмет устаревших ссылок на `plan-*`.

## Варианты решения и ограничения
| Вариант | Суть | Плюсы и минусы | Статус |
|---|---|---|---|
| **1. Адаптированный порт `TOOL-008`** | Точечно обновить `.agents/skills/plan-task/SKILL.md` (`### 1.` п. 1 и п. 3, `### 2.`, `### 3.`) и `.agents/skills/audit-plan/SKILL.md` (L54), сохранив специфику `Injector` | Минимальная правка в 2 файлах; закрывает оба реальных сбоя (`define_subagent` `already exists` и пропуск вызова `invoke_subagent`) и проверку `check_plan_integrity.py` | **Выбран / предварительный** |
| **2. Минимальное дополнение в `### 3.`** | Одна фраза «вызывать `invoke_subagent` в том же ходе, что и карточка раунда» | Меньше строк, но не защищает от текстового обещания запуска до ответа инструмента и не закрывает `already exists` / `auto-fixed > 0` | Отклонён |
| **3. Полное копирование всех 6 файлов `TOOL-008`** | Включая `manuscript-orchestrator`, `review-after`, `review-paper` | Избыточно и некорректно: `manuscript-orchestrator` отсутствует, `review-after` и `review-paper` в `Injector` не используют субагентов | Отклонён |

- **Отброшенная гипотеза:** поиск причины пропуска Раунда 2 в Python-скриптах или `.agents/hooks.json` не проводился – сбой возник исключительно на стороне текста LLM без вызова `invoke_subagent`.
- **Ограничения автора:** использовать только среднее тире `–` (U+2013), не допускать длинного тире (U+2014) и BOM; сохранить все действующие правила `Injector` в `plan-task/SKILL.md`.

## Проверочные пробы и критерии приёмки
- **Регрессия по коду/скриптам:** не требуется (Режим 3, меняются только 2 Markdown-файла в `.agents/skills/`).
- **Проверки после правок:**
  - сверка перекрёстных ссылок и нумерации пунктов (`audit-plan/SKILL.md:54` → `plan-task/SKILL.md`, `### 1.`, п. 3);
  - проверка отсутствия `U+2014` и BOM в обоих изменённых файлах;
  - проверка сохранения формулировки `SystemPrompt` после YAML frontmatter, триггеров `*/CMakeLists.txt` и `CMakePresets.json`, флага `--no-audit`, шаблона `^- \*\*Раунд:\*\*|^- (🔴|🟡|🔵) \*\*\[` и запрета дублирующего запуска `invoke_subagent` после получения `conversationId`;
  - мысленная проверка краевых случаев: `already exists`, обязательный Раунд 2 при `next-round: не нужен`, `decisions > 0`, сбой `invoke_subagent` без `conversationId`, повторный запуск в `### 4.3`.
- **Обязательный аудит плана:** поскольку задача меняет `.agents/skills/`, при `/plan-task TOOL-006` требуется минимум **2 раунда** независимого аудита `plan-auditor`.

## Укрупнённый план
1. Снять снимок целевых блоков `.agents/skills/plan-task/SKILL.md` (L149–L178) и `.agents/skills/audit-plan/SKILL.md` (L54), закрыть открытые вопросы из черновика.
2. Внести точечные правки в `.agents/skills/plan-task/SKILL.md` (`### 1.` п. 1 и п. 3, `### 2.`, `### 3.`, при необходимости ссылка в `### 4.3`) и `.agents/skills/audit-plan/SKILL.md` (L54).
3. Выполнить проверки типографики (нет `U+2014`/BOM), согласованности ссылок и сохранения специфики `Injector`, а также проверить сценарий перехода между раундами.

## Ветка
`tool/tool-006/subagent-launch-id-gate` (база: `project-setup`)

## Приоритет
`P1`

## Связанные issues и задачи
- Связана с: `TOOL-004` ([#116](https://github.com/ArturSalamatin/Injector/issues/116)) – сессия-триггер инцидента
- Блокирует: `–`
- Зависит от: `–`
- Внешний прецедент (из `00-draft.md`): `TOOL-008` (`#42`, мерж `9b837e92`) в `SUP-RScF-MONG-2026`

## Связанные заметки vault
- `vault/issues/tool-006/00-draft.md`
- `vault/roadmap/инструменты проекта.md`
