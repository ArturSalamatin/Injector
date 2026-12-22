---
tags: [черновик, план, TOOL, plan-task, audit-plan, субагенты, conversationId]
date: 2026-12-22
status: черновик
source: сессия 2026-12-22 (/plan-task TOOL-004 и перенос TOOL-008 из SUP-RScF-MONG-2026)
branch: tool/tool-006/subagent-launch-id-gate
base: project-setup
priority: P1
labels: [tool, tools]
related: [TOOL-004]
---

# Черновик TOOL-006: Жёсткий гейт `conversationId` при запуске субагентов в `plan-task` и `audit-plan`

## Метаданные задачи
- **Канонический заголовок:** `TOOL-006: Жёсткий гейт conversationId при запуске субагентов в plan-task и audit-plan`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `tool/tool-006/subagent-launch-id-gate`
- **Метки GitHub:** `[tool, tools]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** в ходе `/plan-task TOOL-004` после завершения Раунда 1 (`plan-auditor`, вердикт `⚠️`, `next-round: нужен`, `found: 🔴 0 🟡 2 🔵 3`, `auto-fixed: 5`, `decisions: 0`) агент вывел карточку Раунда 1 и завершил ход фразой «Запускаю обязательный контрольный Раунд 2 аудита (`plan-auditor`, чистый контекст).» **без фактического вызова `invoke_subagent`**. Цикл аудита молча остановился, пока пользователь не спросил «ты запустил?». Кроме того, при попытке зарегистрировать `plan-auditor` через `define_subagent` в начале цикла инструмент вернул ошибку `agent "plan-auditor" already exists, please use a different name` (агент был зарегистрирован нативно).
- **Прецедент в соседнем проекте:** аналогичный инцидент уже был решён в репозитории `D:\Lessons\Grants\2027\SUP-RScF-MONG-2026` задачей `TOOL-008` (`#42`, влита 2026-12-21, мерж-коммит `9b837e92`, диапазон `ad4cdc1..b056d98`).
- **Входит в задачу (In-scope):**
  - перенести двухфазный протокол подтверждения запуска `invoke_subagent` (`conversationId`) и запрет преждевременного обещания запуска в `.agents/skills/plan-task/SKILL.md` (`### 1.`, `### 2.`, `### 3.`);
  - добавить в `.agents/skills/plan-task/SKILL.md` (`### 1.`, п. 1) явную обработку ошибки `already exists` от `define_subagent` (не считать блокером, сразу переходить к `invoke_subagent`);
  - добавить в `.agents/skills/plan-task/SKILL.md` (`### 2.`) проверку целостности плана `check_plan_integrity.py` при `auto-fixed > 0` до запуска следующего раунда (чтобы не тратить раунд на поиск дублей);
  - обновить описание режима субагента в `.agents/skills/audit-plan/SKILL.md` (L54): добавить требование подтверждения запуска фактическим `conversationId` и ссылку на `plan-task/SKILL.md` (`### 1.`, п. 3), попутно исправив устаревшую формулировку `навыков plan-*` на `навыка plan-task`.
- **Не входит (Out-of-scope):**
  - перенос правок для `manuscript-orchestrator` (`SKILL.md`, `references/phases.md`, `references/state-machine.md`) – такого навыка в `Injector` нет;
  - перенос правок в `.agents/skills/review-after/SKILL.md` и `.agents/skills/review-paper/SKILL.md` – в `Injector` эти навыки не используют `invoke_subagent`, `define_subagent`, `send_message`, `conversationId` или `NEEDS_DECISION`;
  - изменение `.agents/agents/plan-auditor/agent.md`, `.agents/hooks.json` и Python-скриптов `.agents/scripts/*.py`;
  - изменение C++-кода, `CMakeLists.txt`, `CHANGELOG.md`.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `–`
  - `Зависит от:` `–`
  - `Связана с:` `TOOL-004` (сессия-триггер, `#116`)

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Живой инцидент в `Injector` (`/plan-task TOOL-004`, 2026-12-22):**
  - `define_subagent` для `Name: "plan-auditor"` вернул ошибку: `Encountered error in tool execution: agent "plan-auditor" already exists, please use a different name`.
  - После ответа Раунда 1 (`round: 1 | verdict: ⚠️ | next-round: нужен | found: 🔴 0 🟡 2 🔵 3 | auto-fixed: 5 | decisions: 0 (блокирующих: 0)`) агент вывел текстовый анонс запуска Раунда 2 без tool call `invoke_subagent`, из-за чего ход завершился и управление вернулось пользователю.
  - После напоминания пользователя Раунд 2 был запущен (`conversationId: 9eb60cec-ce2d-4444-b777-0e2d580bb`) и завершился с вердиктом `✅` (`found: 🔴 0 🟡 0 🔵 0`).
- **Поиск защитных правил в `Injector` (2026-12-22):**
  - Поиск по `.agents/` и `vault/` (`второй раунд|раунд 2|invoke_subagent.*(?:без|не )|не запус|не вызва|одного хода|в том же ходе|текстовый анонс|запускаю`) не выявил ни одного существующего правила или хука, запрещающего текстовый анонс запуска субагента без вызова `invoke_subagent`.
  - Проверка вызовов субагентов по 4 навыкам `Injector`:
    - `.agents/skills/plan-task/SKILL.md`: использует `plan-auditor` и `invoke_subagent` (L150–L172);
    - `.agents/skills/audit-plan/SKILL.md`: описывает режим субагента `plan-auditor` (L54, L166);
    - `.agents/skills/review-after/SKILL.md`: 0 совпадений по `invoke_subagent|define_subagent|send_message|conversationId|NEEDS_DECISION|plan-auditor`;
    - `.agents/skills/review-paper/SKILL.md`: 0 совпадений;
    - `.agents/skills/manuscript-orchestrator/`: не существует (`False`).
- **Текущие формулировки в `Injector`:**
  - `.agents/skills/plan-task/SKILL.md:150`: инструкция вызывать `define_subagent`, если `plan-auditor` отсутствует в системном перечне, без указания обработки ошибки `already exists`.
  - `.agents/skills/plan-task/SKILL.md:151-156`: описание вызова `invoke_subagent` без гейта подтверждения `conversationId`.
  - `.agents/skills/plan-task/SKILL.md:166-168`: нет проверки `check_plan_integrity.py` при `auto-fixed > 0` и нет требования двухфазного вывода карточки раунда.
  - `.agents/skills/plan-task/SKILL.md:171`: «Следующий раунд запускается автоматически, если `блокирующих: 0`, номер раунда $N < 3$ и выполняется одно из условий: `next-round: нужен` либо план меняет `.agents/`, `AGENTS.md`, `*/CMakeLists.txt`, `CMakePresets.json` и пройден только Раунд 1 ($N = 1$).» – без указания, что переход считается выполненным только после получения фактического `conversationId`.
  - `.agents/skills/audit-plan/SKILL.md:54`: `**Режим субагента (`plan-auditor`):** запускается автоматически из навыков `plan-*` через `invoke_subagent` (...)`.
- **Эталонное решение в `D:\Lessons\Grants\2027\SUP-RScF-MONG-2026`:**
  - Задача `TOOL-008` (`#42`, влита 2026-12-21, мерж `9b837e92`, ветка `tool/tool-008/subagent-launch-id-gate`, diff `ad4cdc1..b056d98`).
  - В `plan-task/SKILL.md` (индекс `3f403ed..15d30ba`) изменены 3 блока (в сумме `+9/-4` строк):
    1. `### 1.`, п. 1: добавлено предложение об ошибке `already exists` от `define_subagent`.
    2. `### 1.`, п. 3: добавлен гейт подтверждения запуска (`conversationId`) с запретом писать «запускаю раунд» / «раунд запущен» до ответа `invoke_subagent` (в том числе в том же сообщении, где вызывается инструмент), требованием вывести `Раунд <N> запущен (conversationId: <ID>)` после ответа инструмента и явной диагностикой `Раунд <N> НЕ запущен: инструмент не вернул conversationId`.
    3. `### 2.`: добавлен прогон `check_plan_integrity.py` при `auto-fixed > 0` до следующего раунда и правило двухфазного вывода при переходе к Раунду `N+1` (сначала `invoke_subagent`, затем – после ответа с валидным `conversationId` – карточка Раунда `N` со строкой `Раунд <N+1> запущен (conversationId: <ID>)`).
    4. `### 3.`: добавлено «Переход считается выполненным **только** после подтверждения фактическим `conversationId` по гейту `### 1.` (п. 3); завершать ход обещанием запуска без tool-call запрещено.»
  - В `audit-plan/SKILL.md` (индекс `469d83a..a6edc8d`, L55): добавлено «с обязательным подтверждением запуска фактическим `conversationId` в вызывающей сессии (см. `plan-task/SKILL.md`, `### 1.`, п. 3; ...)».

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- **Проверка остальных ссылок на `plan-*` и `invoke_subagent`:** перед правкой в `/plan-task` проверить grep'ом, нет ли других файлов в `.agents/` (например, `implement/SKILL.md`, `audit-plan/references/*.md`), ссылающихся на порядок запуска `plan-auditor` или старое имя `навыков plan-*`.
- **Учёт среды Claude Code:** проверить, нужно ли уточнять формулировку `conversationId` для среды Claude Code (в эталоне `TOOL-008` написано: «с непустым `conversationId` (в Antigravity) или подтверждённого ответа/идентификатора запущенного агента (в Claude Code)»).
- **Нужен ли дополнительный гейт в `### 4.3` (`Реакция на решения автора`):** в `.agents/skills/plan-task/SKILL.md:177` есть повторный запуск раунда после решений автора (`запустить следующий раунд аудита (п. 1)`) – проверить, достаточно ли ссылки на `п. 1` (куда добавится п. 3) или стоит явно упомянуть гейт `conversationId` и там.
- **Проверка `check_plan_integrity.py` при `auto-fixed > 0`:** проверить, не дублируется ли это требование с существующим в `.agents/agents/plan-auditor/agent.md` и совместимо ли с `Injector`'s `plan-task/SKILL.md`.

### 1.3. Точные фрагменты кода
*(см. 1.1: целевые строки `.agents/skills/plan-task/SKILL.md:150-172` и `.agents/skills/audit-plan/SKILL.md:54`; дословные блоки «Было» и «Стало» формируются на этапе `/plan-task` с учётом отличий `Injector` от `SUP-RScF-MONG-2026`, в частности условия обязательного Раунда 2 для `*/CMakeLists.txt` и `CMakePresets.json` и сохранения фразы про `SystemPrompt` после YAML frontmatter).*

### 1.4. Минимальная команда воспроизведения
Не применимо (сбой относится к дисциплине исполнения инструкций LLM-агентом, а не к коду; подтверждается историей текущей сессии `/plan-task TOOL-004` и отсутствием гейта в `.agents/skills/plan-task/SKILL.md:150-172`).

### 1.5. Почему не поймали существующие проверки
В `Injector` нет ни текстового гейта в `plan-task/SKILL.md`, ни автоматического хука на пропуск вызова `invoke_subagent` перед текстовым анонсом перехода к следующему раунду.

### 1.6. Краевые условия / режимы
- `define_subagent` возвращает `already exists` при повторном использовании уже зарегистрированного нативного `plan-auditor` (Antigravity).
- Обязательный Раунд 2 срабатывает при `N = 1`, `блокирующих: 0` и изменении `.agents/`, `AGENTS.md`, `*/CMakeLists.txt` или `CMakePresets.json` **даже если** в отчёте указано `next-round: не нужен`.
- Повторный запуск раунда после решений автора в `### 4.3` (`plan-task/SKILL.md:177`).
- Случай `decisions > 0` или неполного списка заголовков находок (включается полный текст отчёта внутри двухфазного вывода).
- Случай сбоя `invoke_subagent` (ответ без `conversationId` или ошибка вызова).
- Режим `--no-audit` (цикл не запускается, гейт не срабатывает).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Порт `TOOL-008` из `SUP-RScF-MONG-2026` под `Injector`** | Точечно обновить `.agents/skills/plan-task/SKILL.md` (`### 1.` п. 1 и п. 3, `### 2.`, `### 3.`) и `.agents/skills/audit-plan/SKILL.md` (L54), сохранив специфику `Injector` (`SystemPrompt` после YAML frontmatter, обязательный Раунд 2 для `*/CMakeLists.txt` и `CMakePresets.json`) | Минимальная правка в 2 файлах; проверено практикой в `SUP-RScF-MONG-2026`; не затрагивает отсутствующие навыки | **Предварительный** (решение пользователя перенести после разбора `SUP-RScF-MONG-2026`) |
| **2. Минимальная фраза «вызывать `invoke_subagent` в том же ходе, что и карточка раунда»** | Короткое дополнение в `### 3.` без двухфазного вывода, без гейта `conversationId` и без обработки `already exists` | Меньше строк, но слабее защищает от галлюцинации обещания запуска в том же сообщении и не закрывает реальный сбой `define_subagent` / `auto-fixed > 0` | Отклонён в пользу Варианта 1 |
| **3. Полное копирование `TOOL-008` вместе с `review-after` и `manuscript-orchestrator`** | Перенести все 6 файлов из `SUP-RScF-MONG-2026` | Избыточно и некорректно: `manuscript-orchestrator` отсутствует, а `review-after` в `Injector` не использует субагентов | Отклонён |

### Отброшенные гипотезы и тупиковые пути
- Проверка Python-скрипта или `hooks.json` как причины пропуска Раунда 2 не проводилась – по трассировке сессии пропуск произошёл исключительно на стороне текста LLM без вызова `invoke_subagent`.

### Ограничения и критерии приёмки от автора
- Зарегистрировать через `/draft` (локально в Vault, без GitHub Issue и без коммитов до `/issue` / `/plan-task`).
- Сохранить все действующие правила `Injector` в `plan-task/SKILL.md` (включая `SystemPrompt` после закрытия YAML frontmatter, `*/CMakeLists.txt` и `CMakePresets.json`, режим `--no-audit`, запрет параллельных `edit_file`).
- Строго использовать среднее тире `–` (U+2013), без длинного тире (U+2014).

## 3. Архитектура выбранного решения
- **Тип / Режим по `type-debt.md`:** `TOOL` / Подтип 5 (Инструменты), Режим 3 (правки только в `.agents/skills/*.md`, без `.py`, хуков и C++-кода; **`Регресс: не нужен`**, но обязательно **минимум 2 раунда аудита** `plan-auditor`, `CHANGELOG.md` и `текущие приоритеты.md` по завершении реализации не требуют кодового лога).
- **Затрагиваемые файлы (2 шт.):**
  1. `.agents/skills/plan-task/SKILL.md`:
     - `### 1.`, п. 1: обработка `already exists` от `define_subagent` → сразу переходить к `invoke_subagent`.
     - `### 1.`, п. 3: гейт подтверждения запуска `conversationId` (двухсредовая формулировка Antigravity / Claude Code, запрет анонса до/в одном сообщении с вызовом, диагностика сбоя).
     - `### 2.`: прогон `check_plan_integrity.py` при `auto-fixed > 0` + правило двухфазного вывода карточки Раунда `N` после получения `conversationId` Раунда `N+1`.
     - `### 3.`: условие перехода выполнено только после фактического `conversationId`.
  2. `.agents/skills/audit-plan/SKILL.md`:
     - L54: уточнение ссылки на `plan-task/SKILL.md` (`### 1.`, п. 3) и требование подтверждения запуска фактическим `conversationId`; правка `навыков plan-*` → `навыка plan-task`.
- **Ориентировочные шаги `/plan-task`:**
  1. Правка `.agents/skills/plan-task/SKILL.md` (`### 1.`, `### 2.`, `### 3.`, при необходимости ссылка в `### 4.3`).
  2. Правка `.agents/skills/audit-plan/SKILL.md` (L54).
  3. Проверочный шаг: сверка перекрёстных ссылок, отсутствия `U+2014` и BOM, согласованности нумерации пунктов `### 1.` п. 3 / `### 2.` / `### 3.`, проверка, что обязательное правило для `*/CMakeLists.txt` и `CMakePresets.json` и `SystemPrompt` сохранены, и ручная проверка сценария перехода.

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Не затереть специфику `Injector` при переносе из `SUP-RScF-MONG-2026`:** в `Injector` формулировка `SystemPrompt` (только тело файла **после** закрытия YAML frontmatter `--- ... ---`), список обязательных 2-раундовых триггеров (`.agents/`, `.agents/scripts/*.py`, `AGENTS.md`, `*/CMakeLists.txt`, `CMakePresets.json`, без MATLAB/`Submissions/`) и шаблон поиска заголовков `^- \*\*Раунд:\*\*|^- (🔴|🟡|🔵) \*\*\[` отличаются от `SUP-RScF-MONG-2026` – брать только саму логику гейта, не копировать файл целиком.
- **Проверить нумерацию пунктов:** в `audit-plan/SKILL.md` ссылка должна указывать ровно на актуальный подзаголовок и номер пункта (`plan-task/SKILL.md`, `### 1.`, п. 3).
- **Риск дублирующего запуска `invoke_subagent`:** правило должно явно запрещать повторный вызов `invoke_subagent` для того же раунда после получения `conversationId`.
- **Риск нарушения типографики:** проверить изменённые файлы на отсутствие длинного тире (U+2014) и BOM.
- **Обязательный аудит самого плана `TOOL-006`:** так как задача меняет `.agents/skills/`, при `/plan-task TOOL-006` требуется минимум **2 раунда** `plan-auditor` (проверить, что сам цикл на `TOOL-006` не допустит ту же ошибку!).

**GitHub issue:** [#117](https://github.com/ArturSalamatin/Injector/issues/117)
