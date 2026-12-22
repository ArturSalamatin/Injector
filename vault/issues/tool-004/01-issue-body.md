## Описание
При проверке внутреннего методического документа заказчика `refs/Combined Multilayer.pdf` скрипт `.agents/scripts/validate_paper_match.py` выдаёт ложное фатальное срабатывание `[FATAL HALLUCINATION_DETECTED]` по фамилии первого автора, когда автор указан только в метаданных PDF (`meta.txt`, строка `Author:`), но отсутствует в теле документа (`text.txt`). Из-за этого штатный гейт навыков `review-paper` и `review-after` возвращает код выхода `1`, а пакетный запуск `--all` фиксирует исторический дефект. Требуется добавить узкую резервную проверку фамилии первого автора строго по полю `Author:` в секции `pdfinfo` файла `meta.txt` с явным предупреждением `[WARN_AUTHOR_IN_META_ONLY]` вместо фатальной ошибки, не ослабляя проверку для обычных публикаций, где автор указан на первых страницах или последней странице статьи.

## Границы задачи
- **Входит (In-scope):**
  - добавить резервную проверку фамилии первого автора по значению поля `Author:` (из `pdfinfo` в `meta.txt`) при отсутствии совпадения в `text.txt` (первые 2 и последняя страницы);
  - при совпадении только в метаданных PDF возвращать предупреждение `[WARN_AUTHOR_IN_META_ONLY]` (код выхода `0` при отсутствии других критических ошибок) вместо `[FATAL HALLUCINATION_DETECTED]`;
  - защитить разбор `meta.txt` от ложного совпадения со строкой `note:` (где имя заметки и так содержит фамилию `Gumenyuk 2024 – ...`) и прочими служебными строками;
  - добавить модульные тесты (в том числе на сценарии `author` только в `meta.txt`, отсутствие автора везде, чужой `Author:` в `meta.txt` при совпадении имени в `note:`, отсутствие `meta.txt`) и проверить прогон на `Gumenyuk 2024`.
- **Не входит (Out-of-scope):**
  - изменение извлечённого текста `text.txt` для `Gumenyuk 2024` или иных первоисточников;
  - ослабление проверки подлинности для журнальных статей, где автор присутствует на титульной/последней странице (режим `text.txt` остаётся первичным без предупреждения);
  - изменение правил проверки заглавия, DOI, года и номеров уравнений;
  - переработка резервных backend'ов `pypdf`/`pymupdf`/`pdfplumber` в `extract_text.py` (сейчас они не записывают `Author:` – зафиксировано как открытый вопрос ниже) и чистка устаревшего ID `TOOL-043` в docstring `validate_paper_match.py`.

## Затрагиваемая инфраструктура
| Компонент | Путь | Текущее состояние / сбой | Целевое состояние |
|---|---|---|---|
| Скрипт валидации | `.agents/scripts/validate_paper_match.py` (L356–L368, `author_matches` L214–L231) | При отсутствии фамилии в `p12_norm` и `last_norm` сразу добавляет `[FATAL HALLUCINATION_DETECTED]` (код `1`), не обращаясь к `meta_text` (в отличие от проверки года на L395–L402, где `meta_text` уже читается) | При промахе по `text.txt` извлекает значение поля `Author:` из `meta.txt` (регистронезависимо, без чтения строк `note:`/`source_file:`) и при совпадении выдаёт `[WARN_AUTHOR_IN_META_ONLY]`; при отсутствии или несовпадении сохраняет `[FATAL HALLUCINATION_DETECTED]` |
| Скрипт извлечения PDF | `.agents/scripts/extract_text.py` (L28–L83) | Poppler `pdfinfo` пишет `Author:          Yuliya Gumenyuk` (выявлено в `Gumenyuk 2024` и `Beggs Brill 1973`); резервный Python-fallback (`pypdf`/`pymupdf`/`pdfplumber`) пишет только `backend:` и `Pages:` без `Author:` | В рамках `TOOL-004` не меняется (отмечено как ограничение) |
| Модульные тесты | `.agents/scripts/` (новый файл, по аналогии с `test_gh_safe.py`) | Для `validate_paper_match.py` автотестов нет | Покрыты ключевые ветки сопоставления автора по `text.txt` и `meta.txt` |
| Вызывающие навыки | `.agents/skills/review-paper/SKILL.md` (L170, L197), `.agents/skills/review-after/SKILL.md` (L76, L197), их `references/checklists.md` | Вызывают `validate_paper_match.py --note` / `--all [--strict]` | Поведение CLI сохраняется; для `Gumenyuk 2024` гейт проходит с предупреждением `[WARN_AUTHOR_IN_META_ONLY]` |

## Воспроизведение и факты на диске
- Команда воспроизведения:
  ```powershell
  python .agents/scripts/validate_paper_match.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"
  ```
- Подтверждённый вывод:
  ```text
  [FAIL] [FATAL HALLUCINATION_DETECTED]: First author surname (gumenyuk) not found in extracted PDF text for 'Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах'. Execution aborted.
  EXIT=1
  ```
- Базовый прогон пакетного режима (`python .agents/scripts/validate_paper_match.py --all`):
  `проверено 6 заметок, успешно: 5, дефектов: 1, предупреждений: 3` (`EXIT=0`, единственный дефект – `Gumenyuk 2024`; 3 предупреждения `WARN_OCR_EQ_UNVERIFIED` относятся к `Beggs Brill 1973`, `Colebrook 1939`, `Colebrook White 1937`).
- Фактический формат `meta.txt` для `Gumenyuk 2024` (строки 1–8):
  - `source_file: refs/Combined Multilayer.pdf`
  - `note: vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md` *(уточнение к черновику: строка содержит фамилию, поэтому поиск по всему файлу `meta.txt` недопустим)*
  - `Author:          Yuliya Gumenyuk` *(под секцией `pdfinfo:`, с заглавной буквы и выравниванием пробелами, а не `'author': ...`)*
- По остальным 5 `meta.txt` в `vault/knowledge/literature/full text/`: строка `Author:` присутствует только у `Beggs Brill 1973` (`Author:          Beggs`); у `Colebrook 1939`, `Colebrook White 1937`, `Haaland 1983` и `Schulkes Rinde Utvik 1999` строки `Author:` нет.
- Сходство заглавия у `Gumenyuk 2024` уже проходит (ошибка возникает только на проверке 3 – фамилия первого автора).

## Согласованность с контуром проекта
- Задача относится строго к инфраструктуре ИИ-агента (`.agents/scripts/validate_paper_match.py`) и используется навыками `review-paper` и `review-after` (гейт подлинности первоисточника, прописанный в `AGENTS.md`).
- Совместимость с цепочкой `draft` → `issue` → `plan-task` → `audit-plan` → `implement` → `merge` и Windows PowerShell 5.1 сохраняется (интерфейс CLI, флаги `--note`, `--all`, `--strict`, `--text`, `--meta`, коды выхода `0`/`1`/`2` не меняются).
- Не пересекается с уже влитой задачей `TOOL-005` (`#114`): в плане `TOOL-005` специально зафиксировано `0` правок в `validate_paper_match.py` ради отсутствия конфликтов с `TOOL-004`.
- Учитывается в `DEBT-014` при последующем пересмотре 6 расширенных заметок (включая `Gumenyuk 2024`).

## Варианты решения и ограничения
1. **Вариант 1 (рекомендуемый): узкая резервная проверка по полю `Author:` из `meta.txt` с предупреждением `[WARN_AUTHOR_IN_META_ONLY]`.**
   - *Суть:* если `author_matches(surnames, p12_norm, last_norm)` вернул `False`, из `meta_text` извлекается строго значение строки `^\s*Author\s*:\s*(.+)$` (включая вариант с `pdfinfo:`), нормализуется через `norm_text(...)` и проверяется по тем же кандидатам `surnames` (слово `\b...\b`, без fuzzy или с явным порогом – уточнить в `/plan-task`). При совпадении добавляется `warnings.append("[WARN_AUTHOR_IN_META_ONLY] ...")` и `info` с методом `meta-author(...)`, без фатальной ошибки.
   - *Плюсы:* не ломает строгий режим для обычных статей; устраняет ложное срабатывание в `--note` и `--all`; защищает от самоподтверждения по строке `note:` в `meta.txt`; соответствует существующему паттерну чтения `meta_text` в проверке года (L395–L402).
   - *Минусы:* не сработает, если PDF был извлечён без `pdfinfo` (Python-fallback не пишет `Author:`).
2. **Вариант 2: считать `Author:` из `meta.txt` равнозначным телу `text.txt` (без предупреждения).**
   - *Отклонён:* ослабляет антигаллюцинационную проверку – позволяет скрыть несоответствие автора на титульной странице обычной журнальной статьи без явного сигнала ревьюеру.
3. **Вариант 3: добавить ручной CLI-флаг `--allow-meta-author`.**
   - *Отклонён:* ломает автоматический пакетный режим `--all` (флаг либо приходится включать глобально, что эквивалентно Варианту 2, либо он не решает кейс `Gumenyuk 2024`).

**Критическое ограничение безопасности:** категорически запрещено проверять `surname in meta_text` по всему тексту `meta.txt`, поскольку строка `note:` (и потенциально `source_file:`) содержит имя заметки Vault с фамилией автора и полностью обессмыслит проверку при подмене PDF.

**Открытые вопросы для `/plan-task`:**
- допускается ли нечёткое (fuzzy) совпадение в `Author:` из `meta.txt` или строгое `\b<surname>\b` (учитывая возможную транслитерацию кириллицы/латиницы, например `Гуменюк` vs `Yuliya Gumenyuk` – здесь латиница уже есть в имени файла);
- нужно ли парсить строку `Author:` строго после маркера `pdfinfo:`, чтобы избежать совпадений в других секциях (если появятся);
- обрабатывать ли в рамках `TOOL-004` многострочные/разделённые запятыми значения `Author:` и поведение `warn` в режиме `--strict` (остаётся предупреждением, как `WARN_OCR_EQ_UNVERIFIED`, или требует отдельного флага);
- нужно ли оставить замечание о `extract_text.py` (Python-fallback без `Author:`) отдельной задачей.

## Проверочные пробы и критерии приёмки
- `python -m py_compile .agents/scripts/validate_paper_match.py` завершается с кодом `0`.
- Новый набор модульных тестов (`unittest` в `.agents/scripts/`, запуск через `python -m unittest ...`) проверяет:
  1. совпадение автора в `text.txt` (p1–p2 и последняя страница) – без `[WARN_AUTHOR_IN_META_ONLY]`;
  2. отсутствие в `text.txt`, но наличие в `Author:` (`pdfinfo` в `meta.txt`) – `errors == []`, присутствует `[WARN_AUTHOR_IN_META_ONLY]`;
  3. отсутствие в `text.txt` и в `Author:`, но наличие фамилии в строке `note:` / `source_file:` – остаётся `[FATAL HALLUCINATION_DETECTED]`;
  4. чужой `Author:` в `meta.txt` при отсутствии автора в `text.txt` – остаётся `[FATAL HALLUCINATION_DETECTED]`;
  5. отсутствие `meta.txt` при отсутствии автора в `text.txt` – остаётся `[FATAL HALLUCINATION_DETECTED]`;
  6. пустое значение `Author:` – остаётся `[FATAL HALLUCINATION_DETECTED]`.
- `python .agents/scripts/validate_paper_match.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"` завершается с кодом `0` и выводит `[WARN_AUTHOR_IN_META_ONLY]`.
- `python .agents/scripts/validate_paper_match.py --all` даёт `успешно: 6, дефектов: 0` (3 существующих `WARN_OCR_EQ_UNVERIFIED` + 1 новый `WARN_AUTHOR_IN_META_ONLY` для `Gumenyuk 2024`).
- Регрессия против `project-setup` (через `git show project-setup:.agents/scripts/validate_paper_match.py`) подтверждает, что остальные 5 расширенных заметок не изменили статус и набор ошибок/предупреждений.

## Укрупнённый план
1. Снять снимок текущего поведения (`--note` на `Gumenyuk 2024` и `--all` на 6 заметках – уже зафиксирован выше).
2. Добавить чистую функцию извлечения поля `Author:` из секции `pdfinfo` файла `meta.txt` и резервную ветку в проверке 3 `validate_single_note` с предупреждением `[WARN_AUTHOR_IN_META_ONLY]`.
3. Добавить модульные тесты в `.agents/scripts/` для всех граничных случаев (включая защиту от строки `note:`).
4. Выполнить `py_compile`, модульные тесты, живой прогон `--note`/`--all` и регрессионную сверку с `project-setup`; при необходимости обновить примечание в заметке `Gumenyuk 2024` (строка 25) о статусе `TOOL-004`.

## Ветка
`tool/tool-004/validate-paper-match-pdf-meta` (база: `project-setup`)

## Приоритет
`P2`

## Связанные issues и задачи
- Связанные: `RES-003` (аудит `Combined Multilayer.pdf`), `DEBT-014` (пересмотр 6 расширенных заметок с учётом `TOOL-004`), `TOOL-005` (`#114`, влит 2026-12-22 – без пересечения файлов).
- Блокирует: `–`
- Зависит от: `–`

## Связанные заметки vault
- `vault/issues/tool-004/00-draft.md`
- `vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md`
- `vault/knowledge/literature/full text/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах/meta.txt`
- `vault/roadmap/инструменты проекта.md`
