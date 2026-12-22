---
tags: [план, TOOL, инструменты, validate_paper_match, литература]
date: 2026-12-22
issue: TOOL-004
github: 116
branch: tool/tool-004/validate-paper-match-pdf-meta
base: project-setup
status: реализован
worktree: .worktrees/tool-004; удалён после влития
merged: b546234d (2026-12-22)
audit:
  date: 2026-12-22
  round: 2
  focus: реализуемость
  found:
    critical: 0
    major: 0
    minor: 0
  auto-fixed: 0
  manual-required: 0
  verdict: ready
  next-round: false
---

# План задачи TOOL-004: Учёт метаданных PDF (`meta.txt`) при сверке автора в `validate_paper_match.py`

**Ветка:** `tool/tool-004/validate-paper-match-pdf-meta`  
**Базовая ветка:** `project-setup` (HEAD на момент аудита R1: `85984be2`, коммит плана поверх `88df61cb`; целевые файлы не менялись с `d35cf22c`, 2026-12-21)  
**Тип / Подтип:** `TOOL` / Подтип 5 (Инструменты), Режим 2 (Инструментальный `TOOL` в коде/хуках/сборке – `.agents/scripts/*.py`)  
**Источники / Эталон / Затронутые файлы:** [00-draft.md](../issues/tool-004/00-draft.md), GitHub Issue [#116](https://github.com/ArturSalamatin/Injector/issues/116), `.agents/scripts/validate_paper_match.py`, `.agents/scripts/test_validate_paper_match.py` (новый), `.agents/scripts/extract_text.py` (только чтение контракта формата `meta.txt`), `vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md`, `vault/knowledge/literature/full text/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах/meta.txt`.

---

## 1. Текущее состояние (Baseline) и границы задачи

### 1.1. Границы задачи (из `00-draft.md` и GitHub Issue `#116`)
- **Входит (In-scope):**
  1. Добавить в `.agents/scripts/validate_paper_match.py` резервную проверку фамилии первого автора строго по значению поля `Author:` внутри секции `pdfinfo:` файла `meta.txt` при отсутствии совпадения в `text.txt` (первые 2 страницы и последняя страница).
  2. При совпадении только в метаданных PDF возвращать предупреждение `[WARN_AUTHOR_IN_META_ONLY]` (без фатальной ошибки; код выхода `0` при отсутствии других критических ошибок) и информационную запись `Author match for '<note>': meta-author(<surname>)`.
  3. Защитить разбор `meta.txt` от самоподтверждения по служебным строкам (`note:`, `source_file:`, `warnings:` и любым строкам до заголовка `pdfinfo:`), поскольку строка `note:` уже содержит фамилию автора (`Gumenyuk 2024 – ...`).
  4. Добавить модульные тесты `.agents/scripts/test_validate_paper_match.py` (в стиле существующего `.agents/scripts/test_gh_safe.py`, запуск через `python -m pytest`).
  5. Подтвердить прохождение `--note` на `Gumenyuk 2024`, `--all` (6/6 без дефектов), регрессию остальных 5 расширенных заметок против `project-setup` и актуализировать устаревшее примечание в строке 25 заметки `Gumenyuk 2024`.
- **Не входит (Out-of-scope):**
  - изменение `text.txt` для `Gumenyuk 2024` или других первоисточников;
  - ослабление первичной проверки по `text.txt` для обычных журнальных статей (режим `text.txt` остаётся первичным и единственным без предупреждения);
  - изменение логики проверок заглавия (Проверка 2), DOI и года (Проверка 4), номеров уравнений (Проверка 5);
  - изменение резервных Python-backend'ов (`pypdf`/`pymupdf`/`pdfplumber`) в `.agents/scripts/extract_text.py` (сейчас они не пишут `Author:`) – зафиксировано в разделе 7;
  - чистка унаследованного ID `TOOL-043` в строках 3 и 451 docstring `.agents/scripts/validate_paper_match.py` – зафиксировано в разделе 7;
  - правки C++-кода, `CMakeLists.txt`, `CHANGELOG.md` и `vault/00-home/текущие приоритеты.md` (по правилам Режима 2 из `type-debt.md`).

### 1.2. Зафиксированные числа и факты Baseline (живой прогон на `project-setup`, `88df61cb`)

| Показатель | Команда / источник | Значение на `<base>` |
|---|---|---|
| Код выхода `--note` для `Gumenyuk 2024` | `python .agents/scripts/validate_paper_match.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"` | `EXIT=1`, `[FAIL] [FATAL HALLUCINATION_DETECTED]: First author surname (gumenyuk) not found in extracted PDF text for 'Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах'. Execution aborted.` |
| Проверка заглавия, уравнений и года для `Gumenyuk 2024` | Прямой импорт `validate_paper_match` | `title_sim = (0.7273, 0.7273, 0.6667)` (порог `0.60` пройден), `surnames = ['gumenyuk']`, `eq_refs = []`, `year = '2024'` (`in_text = False`, `in_meta = True`) |
| Пакетная проверка `--all` | `python .agents/scripts/validate_paper_match.py --all` | `проверено 6 заметок, успешно: 5, дефектов: 1, предупреждений: 3` (`EXIT=0`): 1 дефект (`Gumenyuk 2024`), 3 `WARN_OCR_EQ_UNVERIFIED` (`Beggs Brill 1973`: `['19', '22', '25']`; `Colebrook 1939`: `['15', '18', '14', '21']`; `Colebrook White 1937`: `['12']`) |
| Строки `Author:` в 6 файлах `meta.txt` | `Select-String -Path ".../meta.txt" -Pattern "^[Aa]uthor\s*:"` | Присутствует у 2 из 6: `Beggs Brill 1973` (`Author:          Beggs`) и `Gumenyuk 2024` (`Author:          Yuliya Gumenyuk`); у `Colebrook 1939`, `Colebrook White 1937`, `Haaland 1983`, `Schulkes Rinde Utvik 1999` строки `Author:` нет |
| Размер и кодировка `validate_paper_match.py` | Проверка байтов на диске | 570 строк, `CRLF` (`570`), `LF_only = 0`, `BOM = False` |
| Существующие тесты в `.agents/scripts/` | `Get-ChildItem .agents/scripts/test_*.py` | `['test_gh_safe.py']` (тестов для `validate_paper_match.py` нет) |
| Версия `pytest` | `python -m pytest --version` | `pytest 9.2.0` |
| Отслеживание в Git (`git ls-files`) | `git ls-files` | `.agents/scripts/validate_paper_match.py`, заметка `Gumenyuk 2024`, её `text.txt` и `meta.txt` отслеживаются Git и доступны в worktree |
| Вызывающие навыки | Поиск по `.agents/` | `.agents/skills/review-paper/SKILL.md` (L170, L197), `.agents/skills/review-after/SKILL.md` (L76, L197) и их `references/checklists.md` (CLI-интерфейс не меняется) |
| Статус `core.quotepath` | `git config --get core.quotepath` | `false` |

### 1.3. Проверка расхождений между черновиком `00-draft.md` и диском
- В `00-draft.md` указано `author: 'Yuliya Gumenyuk'`. Фактический формат в `vault/knowledge/literature/full text/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах/meta.txt` (создаётся `.agents/scripts/extract_text.py` L166 через Poppler `pdfinfo`) – это секция `pdfinfo:`, содержащая строку `Author:          Yuliya Gumenyuk` (заглавная `A`, выравнивание пробелами, без кавычек).
- В том же `meta.txt` строка 2 содержит `note: vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md`. Это подтверждает критическое ограничение безопасности: проверка вхождения фамилии по всему `meta_text` (как сделано для года в L394–L400) недопустима, так как дала бы ложное прохождение при любой подмене PDF.
- Гипотеза о причине сбоя полностью подтверждена: сходство заглавия (`0.7273 >= 0.60`) и год (`2024` в `meta.txt`) уже проходят, единственная ошибка – Проверка 3.

---

## 2. Профильный анализ (`TOOL`, Подтип 5, Режим 2)

### 2.1. Целевое состояние и числовые ориентиры

| Метрика | Было (`project-setup`) | Стало (после `TOOL-004`) |
|---|---|---|
| Код выхода `--note` для `Gumenyuk 2024` | `1` (`[FATAL HALLUCINATION_DETECTED]`) | `0` (`[WARN_AUTHOR_IN_META_ONLY]`) |
| `validate_paper_match.py --all` | `6 заметок, успешно: 5, дефектов: 1, предупреждений: 3` | `6 заметок, успешно: 6, дефектов: 0, предупреждений: 4` (3 прежних `WARN_OCR_EQ_UNVERIFIED` + 1 новый `WARN_AUTHOR_IN_META_ONLY` для `Gumenyuk 2024`) |
| Изменение результатов по остальным 5 расширенным заметкам | Эталон `<base>` | `0` отличий в `errors` и `warnings` (включая `Beggs Brill 1973`, где `Author: Beggs` есть в `meta.txt`, но совпадение идёт первично по `text.txt`) |
| Модульных тестов `validate_paper_match.py` | `0` | `1` файл `test_validate_paper_match.py` (`9` тестовых функций, `100%` pass в `pytest`) |
| Изменений в `extract_text.py`, `review-paper`, `review-after`, C++ | `0` | `0` (CLI-контракт сохранён) |

### 2.2. Таблица «Было – Стало» (инварианты поведения)

| Аспект | Было | Стало |
|---|---|---|
| Поиск автора в `text.txt` (p1–p2 exact, p1–p2 fuzzy для `len >= 6`, последняя страница exact) | Первичный, при совпадении – `info`, без `warning` | Без изменений (функция `author_matches` не трогается) |
| Поведение при промахе в `text.txt` | Немедленный `[FATAL HALLUCINATION_DETECTED]` (код `1`) | Резервная проверка строго по полю `Author:` в секции `pdfinfo:` файла `meta.txt`; при точном совпадении `\b<surname>\b` после `norm_text` – `[WARN_AUTHOR_IN_META_ONLY]` (код `0` при отсутствии других ошибок); при промахе, отсутствии `meta.txt`, пустом `Author:` или отсутствии секции `pdfinfo:` – прежний `[FATAL HALLUCINATION_DETECTED]` |
| Режим `--all --strict` | `errors` → `EXIT=1`, `warnings` → вывод `[WARN]` без `EXIT=1` | Без изменений: `[WARN_AUTHOR_IN_META_ONLY]` попадает в `warnings` (аналогично `[WARN_OCR_EQ_UNVERIFIED]`, `[WARN_DOI_MISSING_IN_FM]`, `[WARN_YEAR_NOT_FOUND]`) |
| Поиск в строках `note:`, `source_file:`, `warnings:` | Не выполнялся | Явно запрещён: парсер включается только после строки `^\s*pdfinfo\s*:\s*$` |
| Сигнатуры CLI (`--note`, `--all`, `--require-nonempty`, `--strict`, `--text`, `--meta`, `--threshold`, `--repo-root`) и коды выхода (`0`/`1`/`2`) | Действующие | Без изменений |

### 2.3. Разрешение открытых вопросов из GitHub Issue `#116`

1. **Точное vs fuzzy-совпадение в `Author:`:** принято **точное совпадение `\b<surname>\b` после `norm_text(...)`** (без fuzzy). Обоснование: поле `Author:` в `pdfinfo` является цифровым текстовым полем, а не OCR-слоем; нечёткое сравнение повышает риск ложного допуска чужого документа (например, похожих фамилий), тогда как `norm_text` уже снимает диакритику, лигатуры, регистр и цифры аффилиаций.
2. **Область парсинга в `meta.txt`:** строго **после строки-заголовка `^\s*pdfinfo\s*:\s*$`** (генерируется `extract_text.py` L166 как финальный блок файла). Внутри секции читается первая непустая строка `^\s*Author\s*:\s*(\S.*?)\s*$` (регистронезависимо, не совпадает с `AuthorEmail:` или `note:` и не захватывает одиночный пробел при пустом `Author:`).
3. **Поведение `[WARN_AUTHOR_IN_META_ONLY]` в режиме `--strict`:** остаётся предупреждением (`warnings`), как и существующие `WARN_OCR_EQ_UNVERIFIED`, `WARN_DOI_MISSING_IN_FM`, `WARN_YEAR_NOT_FOUND`. Код `validate_paper_match.py` L547–L559 уже различает `errors` (делающие `--strict` ненулевым) и `warnings`; менять семантику `--strict` не требуется.
4. **Многословные и составные `Author:`:** `norm_text(meta_author)` преобразует `"Gumenyuk, Yuliya; Ivanov, Petr"`, `"Yuliya Gumenyuk"` и `"Johannes van der Waals"` в единую строку слов, по которой последовательно проверяются кандидаты `surnames` (уже отсортированы по убыванию длины). Примечание: если в `Author:` указано несколько авторов и совпал второй автор, это соответствует существующему поведению `author_matches` для `p12_norm` и `last_norm` (поиск `\b<surname>\b` по всему блоку).
5. **Резервные backend'ы `extract_text.py` и устаревший ID `TOOL-043`:** остаются вне границ `TOOL-004` (вынесены в раздел 7).

---

## 3. Варианты реализации, отброшенные пути и ограничения автора

### 3.1. Сравнение вариантов (4 критерия `DEBT`/`TOOL`)

| Вариант | Суть | (1) Минимальность | (2) Инкрементальность | (3) Неизменность смысла | (4) Проверяемость | Решение |
|---|---|---|---|---|---|---|
| **Вариант 1 (выбран)** | Две малые чистые функции `extract_pdfinfo_author(meta_text)` и `meta_author_matches(surnames, meta_author)` + резервная ветка в Проверке 3 с `[WARN_AUTHOR_IN_META_ONLY]`, без fuzzy, строго после `pdfinfo:` + `pytest`-тесты | Высокая (~30 строк в скрипте, 0 изменений CLI/навыков) | Высокая (легко откатить или расширить отдельно на Python-fallback) | Высокая (`text.txt` остаётся первичным; предупреждение явно сигнализирует о проверке по метаданным) | Высокая (детерминированные unit-тесты + живой прогон + регрессия `<base>`) | **Принят** |
| **Вариант 2** | Считать `Author:` из `meta.txt` равнозначным `text.txt` (без предупреждения) | Высокая | Высокая | Низкая (ослабляет контроль подлинности для журнальных статей: отсутствие автора на титульной странице остаётся незамеченным) | Средняя | Отклонён (перенесено из `#116`) |
| **Вариант 3** | Добавить ручной CLI-флаг `--allow-meta-author` | Средняя (меняет CLI и вызовы в навыках) | Низкая (требует внешнего реестра исключений) | Средняя | Средняя (ломает автоматический `--all` для `Gumenyuk 2024`) | Отклонён (перенесено из `#116`) |
| **Вариант 4** | Искать `surname in meta_text` по всему файлу `meta.txt` (по аналогии с проверкой года L394–L400) | Очень высокая | Высокая | Критически низкая (дыра безопасности: строка `note:` содержит фамилию заметки и подтверждает любой подменённый PDF) | Низкая | **Запрещён** |

### 3.2. Зафиксированные решения (В1–В4)
- **В1:** Используется Вариант 1 с точным совпадением `\b<surname>\b` после `norm_text(...)` и без fuzzy-сравнения.
- **В2:** Парсинг `Author:` ограничен секцией после заголовка `pdfinfo:` (`extract_text.py` L166); любые строки выше `pdfinfo:` (`note:`, `source_file:`, `warnings:`) игнорируются.
- **В3:** Предупреждение `[WARN_AUTHOR_IN_META_ONLY]` помещается в `warnings` (включая режим `--strict`), а не в `errors`; при отсутствии автора в `text.txt` и в `pdfinfo: → Author:` сохраняется `[FATAL HALLUCINATION_DETECTED]` с кодом выхода `1`.
- **В4:** Модульные тесты размещаются в `.agents/scripts/test_validate_paper_match.py` на `pytest` (по образцу `.agents/scripts/test_gh_safe.py`, `pytest 9.2.0` подтверждён в среде); `CHANGELOG.md` и `vault/00-home/текущие приоритеты.md` не изменяются (Режим 2 из `type-debt.md`).

### 3.3. Ограничения и критерии приёмки автора
- Не менять `text.txt` `Gumenyuk 2024`.
- Не ослаблять проверку подлинности для обычных журнальных статей.
- Обеспечить защитную проверку того, что фамилия в строке `note:` не приводит к ложному успеху.
- Сохранить единый стиль типографики проекта (среднее тире `–`, U+2013, без длинного тире U+2014).

---

## 4. Подводные камни (`DEBT` / `TOOL`, 10 пунктов)

- [x] ✅ **1. Все места найдены:** проверены `.agents/scripts/validate_paper_match.py`, `.agents/scripts/extract_text.py`, все вызовы в `.agents/skills/review-paper/` и `.agents/skills/review-after/`, все 6 файлов `meta.txt` в `vault/knowledge/literature/full text/`, а также упоминания `TOOL-004` в `vault/`.
- [x] ✅ **2. Целостность сборки и границы слоёв:** C++/CMake не затрагиваются; Python-модуль `.agents/scripts/validate_paper_match.py` автономен, новый тест `.agents/scripts/test_validate_paper_match.py` следует существующему соглашению `test_gh_safe.py`.
- [x] ✅ **3. Неизменность поведения:** составлена Таблица «Было – Стало» (раздел 2.2); первичная функция `author_matches` не изменяется; на остальных 5 расширенных заметках проверяется совпадение `errors` и `warnings` с `<base>`.
- [x] ✅ **4. Предупреждения MSVC и стиль `cpp-style`:** неприменимо (C++-код не меняется). Для Python предусмотрена проверка `python -m py_compile` и отсутствие длинного тире (U+2014) / BOM в изменённых файлах.
- [x] ✅ **5. Последовательный `ctest`:** неприменимо (`Регресс: не нужен`, тесты C++ не запускаются).
- [x] ✅ **6. Подмодули:** `deps/eigen` не затрагивается; все целевые файлы (`validate_paper_match.py`, заметка и `meta.txt`/`text.txt` `Gumenyuk 2024`) отслеживаются Git и доступны в worktree.
- [x] ✅ **7. Границы решений автора:** проверен перечень `vault/knowledge/decisions/` – конфликтующих решений нет; сохранены все ограничения `00-draft.md` и `#116`.
- [ ] ⚠️ **8. Регрессия инструментов:** при правке `validate_paper_match.py` существует риск незаметно сломать существующие 5 заметок или допустить самоподтверждение через строку `note:` / дублирование ключа `Author:`. *Мера купирования:* в Шаге 2 добавлены явные негативные тесты на `note:`, `source_file:`, строку `Author:` до `pdfinfo:`, чужой `Author:`, пустой `Author:` и отсутствие `meta.txt`; в Шаге 3 выполняется программная регрессионная сверка всех 6 заметок против `git show project-setup:.agents/scripts/validate_paper_match.py` (временная копия в `_work/2026-12-22_base_validate_paper_match.py` создаётся через Python без BOM и удаляется после сверки).
- [x] ✅ **9. Конфликты с другими задачами:** `TOOL-005` (`#114`) уже влит 2026-12-22 (`1e319bb`) и содержит 0 правок в `validate_paper_match.py`; `TOOL-003` (`#115`) затрагивает только `.agents/skills/scientific-style/`; `DEBT-014` учитывает `TOOL-004` при последующем пересмотре 6 заметок; `RES-003` не меняет `.agents/scripts/`.
- [x] ✅ **10. Соответствие уровня сборки:** для всех шагов указано `Регресс: не нужен` с обоснованием (затрагиваются только `.agents/scripts/*.py` и одна заметка `vault/`).

---

## 5. Пошаговый план реализации

### Шаг 1: Добавить разбор `Author:` из секции `pdfinfo:` и резервную ветку в Проверке 3

**Цель:** Реализовать в `.agents/scripts/validate_paper_match.py` узкую резервную проверку фамилии первого автора по полю `Author:` в секции `pdfinfo:` файла `meta.txt` с выдачей `[WARN_AUTHOR_IN_META_ONLY]` при отсутствии совпадения в `text.txt`.  
**Файлы:** `.agents/scripts/validate_paper_match.py`  
**Охват / Место / Label:** новые функции `extract_pdfinfo_author` и `meta_author_matches` сразу после `author_matches` (L249, перед `is_ocr_meta` на L252); правка блока Проверки 3 в `validate_single_note` (L352–L367).

**Контекст:**
Сейчас `author_matches(surnames, p12_norm, last_norm)` проверяет только первые 2 страницы (точно и fuzzy для `len >= 6`) и последнюю страницу (точно). При промахе Проверка 3 (L352–L367) сразу добавляет `[FATAL HALLUCINATION_DETECTED]`, не обращаясь к `meta_text`, хотя `meta_text` уже загружается на L323–L326 и используется в Проверке 4 (год, L397). В документах без выходных данных на титульной странице (как внутренний регламент `Gumenyuk 2024`) фамилия автора записана только в секции `pdfinfo:` (`Author:          Yuliya Gumenyuk`). При этом строка 2 того же файла `meta.txt` содержит `note: vault/knowledge/literature/Gumenyuk 2024 – ...`, поэтому искать фамилию разрешено строго в значении поля `Author:` после заголовка `pdfinfo:`.
- Первоисточник / Эталон: `00-draft.md`, GitHub Issue `#116`, контракт формата `.agents/scripts/extract_text.py` (L155–L167).
- Слот профиля: `TOOL` / Подтип 5 (Инструменты) / Режим 2 (`.agents/scripts/*.py`).
- Связи: В1–В3 раздела 3.2; вызывающие навыки `review-paper` и `review-after` (CLI-интерфейс сохраняется).

**Что сделать:**
1. После функции `author_matches` (перед `def is_ocr_meta`) добавить две чистые функции:
   - `extract_pdfinfo_author(meta_text: str) -> str`: включает чтение только после строки `^\s*pdfinfo\s*:\s*$` (регистронезависимо) и возвращает значение первой непустой строки `^\s*Author\s*:\s*(\S.*?)\s*$` (регистронезависимо; `\S` исключает backtracking-захват пробела при пустом `Author:`); иначе возвращает `""`.
   - `meta_author_matches(surnames: list[str], meta_author: str) -> tuple[bool, str]`: нормализует `meta_author` через `norm_text(...)` и проверяет строгое совпадение `\b<surname>\b` по `surnames` (без fuzzy); возвращает `(True, f"meta-author({s})")` либо `(False, "miss")`.
2. В `validate_single_note` (Проверка 3, L352–L367) при `not matched` вызвать `extract_pdfinfo_author(meta_text)` и `meta_author_matches(surnames, meta_author)`.
   - Если `meta_matched` истинно: добавить `warnings.append(...)` с тегом `[WARN_AUTHOR_IN_META_ONLY]` (без добавления в `errors`) и `info.append(f"Author match for '{note_name}': {meta_method}")`.
   - Если `meta_matched` ложно: оставить дословное сообщение `[FATAL HALLUCINATION_DETECTED]`.
3. Сохранить кодировку UTF-8 без BOM и переводы строк `CRLF` (как в исходном файле).

**Изменения:**

*Правка 1 (L245–L252):*
Было:
```python
    for s in surnames:
        if re.search(rf"\b{re.escape(s)}\b", last_norm):
            return True, f"exact-lastpage({s})"

    return False, "miss"


def is_ocr_meta(meta_text: str) -> bool:
```
Стало:
```python
    for s in surnames:
        if re.search(rf"\b{re.escape(s)}\b", last_norm):
            return True, f"exact-lastpage({s})"

    return False, "miss"


def extract_pdfinfo_author(meta_text: str) -> str:
    """Извлекает значение поля Author из секции pdfinfo файла meta.txt.

    Парсинг включается строго после строки-заголовка 'pdfinfo:' (финальный блок
    meta.txt в extract_text.py), чтобы исключить ложное совпадение со строками
    'note:', 'source_file:' или 'warnings:'.
    """
    in_pdfinfo = False
    for line in meta_text.splitlines():
        if not in_pdfinfo:
            if re.match(r"^\s*pdfinfo\s*:\s*$", line, re.IGNORECASE):
                in_pdfinfo = True
            continue
        m = re.match(r"^\s*Author\s*:\s*(\S.*?)\s*$", line, re.IGNORECASE)
        if m:
            return m.group(1)
    return ""


def meta_author_matches(surnames: list[str], meta_author: str) -> tuple[bool, str]:
    """Проверяет точное совпадение фамилии первого автора с полем Author из pdfinfo."""
    meta_author_norm = norm_text(meta_author)
    if not meta_author_norm:
        return False, "miss"

    for s in surnames:
        if re.search(rf"\b{re.escape(s)}\b", meta_author_norm):
            return True, f"meta-author({s})"

    return False, "miss"


def is_ocr_meta(meta_text: str) -> bool:
```

*Правка 2 (L352–L367):*
Было:
```python
    # Проверка 3: Фамилия первого автора
    surnames = extract_first_author_surnames(fm.get("author", ""), note_name)
    if not surnames:
        warnings.append(f"[WARN_NO_AUTHOR_IN_NOTE] В заметке '{note_name}' не удалось определить первого автора")
    else:
        p12_text = extract_pages_slice(full_text, max_pages=2)
        p12_norm = norm_text(p12_text)
        last_norm = norm_text(last_page_slice(full_text))
        matched, method = author_matches(surnames, p12_norm, last_norm)
        if not matched:
            errors.append(
                f"[FATAL HALLUCINATION_DETECTED]: First author surname ({'/'.join(surnames)}) "
                f"not found in extracted PDF text for '{note_name}'. Execution aborted."
            )
        else:
            info.append(f"Author match for '{note_name}': {method}")
```
Стало:
```python
    # Проверка 3: Фамилия первого автора
    surnames = extract_first_author_surnames(fm.get("author", ""), note_name)
    if not surnames:
        warnings.append(f"[WARN_NO_AUTHOR_IN_NOTE] В заметке '{note_name}' не удалось определить первого автора")
    else:
        p12_text = extract_pages_slice(full_text, max_pages=2)
        p12_norm = norm_text(p12_text)
        last_norm = norm_text(last_page_slice(full_text))
        matched, method = author_matches(surnames, p12_norm, last_norm)
        if not matched:
            meta_author = extract_pdfinfo_author(meta_text)
            meta_matched, meta_method = meta_author_matches(surnames, meta_author)
            if meta_matched:
                warnings.append(
                    f"[WARN_AUTHOR_IN_META_ONLY] Заметка '{note_name}': фамилия первого автора "
                    f"({meta_method}) найдена только в метаданных PDF (meta.txt, Author: '{meta_author}'), "
                    f"но отсутствует в тексте text.txt (требуется проверка титульной страницы)"
                )
                info.append(f"Author match for '{note_name}': {meta_method}")
            else:
                errors.append(
                    f"[FATAL HALLUCINATION_DETECTED]: First author surname ({'/'.join(surnames)}) "
                    f"not found in extracted PDF text for '{note_name}'. Execution aborted."
                )
        else:
            info.append(f"Author match for '{note_name}': {method}")
```

**Проверка после шага:**
- Профильная проверка:
  - `python -m py_compile .agents/scripts/validate_paper_match.py` → `EXIT=0`.
  - `python .agents/scripts/validate_paper_match.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"` → `EXIT=0`, в выводе присутствуют `[WARN] [WARN_AUTHOR_IN_META_ONLY]` и `[INFO] Author match for '...': meta-author(gumenyuk)`.
  - `python -c "import pathlib; b=pathlib.Path('.agents/scripts/validate_paper_match.py').read_bytes(); assert not b.startswith(b'\xef\xbb\xbf') and '\u2014' not in b.decode('utf-8'), 'BOM or em-dash'"` → `EXIT=0`.
- Регресс: `не нужен` – изменение затрагивает только `.agents/scripts/validate_paper_match.py`, C++-код и тесты Catch2 не меняются.
- Инструменты / Математика / Vault: проверить сохранение точной строки `[FATAL HALLUCINATION_DETECTED]` при промахе (см. Шаг 2) и неизменность `author_matches`.

**Подводные камни:** п. 3 (неизменность первичной проверки по `text.txt`), п. 8 (защита от самоподтверждения по `note:`), п. 10 (`Регресс: не нужен`).  
**Зависимости:** Требует: нет. Блокирует: Шаг 2, Шаг 3, Шаг 4.  
**Оценка:** ~35 новых строк, ~10 минут.

---

### Шаг 2: Добавить модульные тесты `.agents/scripts/test_validate_paper_match.py`

**Цель:** Покрыть автотестами `pytest` все ветки сопоставления автора в `validate_paper_match.py`, включая защиту от ложного совпадения по служебным строкам `meta.txt`, отказ от fuzzy-допуска в метаданных и поведение CLI в режиме `--all --strict`.  
**Файлы:** `.agents/scripts/test_validate_paper_match.py` (новый)  
**Охват / Место / Label:** `9` тестовых функций `pytest` по стилю существующего `.agents/scripts/test_gh_safe.py`.

**Контекст:**
В `.agents/scripts/` нет автотестов для `validate_paper_match.py` (присутствует только `test_gh_safe.py`, в среде установлен `pytest 9.2.0`). Использование `tmp_path` из `pytest` позволяет полностью изолировать тесты без изменения реальных файлов `vault/`.
- Первоисточник / Эталон: раздел 3.1 и критерии приёмки GitHub Issue `#116`; стиль `.agents/scripts/test_gh_safe.py`.
- Слот профиля: `TOOL` / Подтип 5 (Инструменты) / Режим 2.
- Связи: Шаг 1 (`extract_pdfinfo_author`, `meta_author_matches`, `validate_single_note`, `main`).

**Что сделать:**
Создать `.agents/scripts/test_validate_paper_match.py` с 9 тестовыми функциями:
1. `test_author_in_text_ignores_meta_warning` – автор в `text.txt` (p1–p2) и в `meta.txt` → `errors == []`, нет `[WARN_AUTHOR_IN_META_ONLY]`, `info` содержит `exact-p12(beggs)`.
2. `test_author_in_last_page_ignores_meta_warning` – автор только на последней странице `text.txt` → `errors == []`, нет `[WARN_AUTHOR_IN_META_ONLY]`, `info` содержит `exact-lastpage(smith)`.
3. `test_author_in_pdfinfo_meta_only_warns_without_error` – автора нет в `text.txt`, но он есть в `pdfinfo:` → `Author:          Yuliya Gumenyuk` → `errors == []`, ровно 1 предупреждение `[WARN_AUTHOR_IN_META_ONLY]`, `info` содержит `meta-author(gumenyuk)`.
4. `test_note_and_pre_pdfinfo_lines_do_not_bypass_check` – фамилия присутствует в `note:`, `source_file:`, `warnings:` и даже в строке `Author: Gumenyuk` *до* заголовка `pdfinfo:`, но отсутствует в `text.txt` и в секции `pdfinfo:` → остаётся `[FATAL HALLUCINATION_DETECTED]`.
5. `test_wrong_pdfinfo_author_still_fails` – в `pdfinfo:` указан чужой `Author: Totally Different`, в `text.txt` автора нет → остаётся `[FATAL HALLUCINATION_DETECTED]`.
6. `test_missing_meta_file_or_empty_author_still_fails` – параметризованно для отсутствующего `meta.txt`, пустого `Author:          ` и `AuthorEmail: gumenyuk@example.com` (без `Author:`) → остаётся `[FATAL HALLUCINATION_DETECTED]`.
7. `test_meta_author_uses_exact_match_with_diacritics_and_particles` – опечатка `Author: Yuliya Gumeniuk` (fuzzy) отклоняется с `[FATAL HALLUCINATION_DETECTED]`; диакритика/регистр `Author:   GÜMENYUK, Yuliya` и составная фамилия `Author: Johannes van der Waals` принимаются с `[WARN_AUTHOR_IN_META_ONLY]`.
8. `test_cli_strict_all_treats_meta_author_as_warning` – синтетический мини-репозиторий в `tmp_path` с `index-literature.md` и заметкой, где автор только в `meta.txt`: `main(["--all", "--strict", "--repo-root", str(tmp_path)])` возвращает `0` и печатает `[WARN_AUTHOR_IN_META_ONLY]`; `main(["--note", ...])` возвращает `0`.
9. `test_real_gumenyuk_meta_extracts_author` – проверка `extract_pdfinfo_author` на реальном файле `vault/knowledge/literature/full text/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах/meta.txt` (ожидается `"Yuliya Gumenyuk"`).

**Изменения:**
Новый файл: `.agents/scripts/test_validate_paper_match.py`
```python
#!/usr/bin/env python3
"""Модульные тесты резервной проверки автора по meta.txt в validate_paper_match.py (TOOL-004)."""

from __future__ import annotations

import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import validate_paper_match as vpm  # noqa: E402

TITLE = "Thermal Multilayer Flow Model"
NOTE_TEXT = (
    "---\n"
    'author: "Gumenyuk, Yuliya"\n'
    "year: 2024\n"
    f'title: "{TITLE}"\n'
    "status: расширенная\n"
    "---\n\n"
    "# Note\n"
)


def _write_case(
    case_dir: Path,
    note_stem: str,
    note_body: str,
    pdf_text: str,
    meta_body: str | None,
) -> tuple[Path, Path, Path]:
    case_dir.mkdir(parents=True, exist_ok=True)
    note_path = case_dir / f"{note_stem}.md"
    text_path = case_dir / "text.txt"
    meta_path = case_dir / "meta.txt"
    note_path.write_text(note_body, encoding="utf-8")
    text_path.write_text(pdf_text, encoding="utf-8")
    if meta_body is not None:
        meta_path.write_text(meta_body, encoding="utf-8")
    return note_path, text_path, meta_path


def test_author_in_text_ignores_meta_warning(tmp_path: Path) -> None:
    note_body = (
        "---\n"
        'author: "Beggs, H. D."\n'
        "year: 1973\n"
        f'title: "{TITLE}"\n'
        "status: расширенная\n"
        "---\n\n# Note\n"
    )
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nH. D. Beggs and J. P. Brill\n"
    meta_body = (
        "source_file: refs/test.pdf\n"
        "note: vault/knowledge/literature/Beggs 1973.md\n"
        "pdfinfo:\n"
        "Author:          Beggs\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Beggs 1973", note_body, pdf_text, meta_body)
    errors, warnings, info = vpm.validate_single_note(note_path, text_path, meta_path)
    assert errors == []
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)
    assert any("exact-p12(beggs)" in item for item in info)


def test_author_in_last_page_ignores_meta_warning(tmp_path: Path) -> None:
    note_body = (
        "---\n"
        'author: "Smith, John"\n'
        "year: 2020\n"
        f'title: "{TITLE}"\n'
        "status: расширенная\n"
        "---\n\n# Note\n"
    )
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody\n=== стр. 2 ===\nMore\n=== стр. 3 ===\nAffiliation: John Smith\n"
    meta_body = "pdfinfo:\nAuthor:          John Smith\n"
    note_path, text_path, meta_path = _write_case(tmp_path, "Smith 2020", note_body, pdf_text, meta_body)
    errors, warnings, info = vpm.validate_single_note(note_path, text_path, meta_path)
    assert errors == []
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)
    assert any("exact-lastpage(smith)" in item for item in info)


def test_author_in_pdfinfo_meta_only_warns_without_error(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nInternal specification without author on title page.\n"
    meta_body = (
        "source_file: refs/Combined Multilayer.pdf\n"
        "note: vault/knowledge/literature/Gumenyuk 2024.md\n"
        "total_pages: 6\n"
        "pdfinfo:\n"
        "Author:          Yuliya Gumenyuk\n"
        "Creator:         Microsoft Word 2019\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, info = vpm.validate_single_note(note_path, text_path, meta_path)
    assert errors == []
    meta_warns = [w for w in warnings if "[WARN_AUTHOR_IN_META_ONLY]" in w]
    assert len(meta_warns) == 1
    assert any("meta-author(gumenyuk)" in item for item in info)


def test_note_and_pre_pdfinfo_lines_do_not_bypass_check(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody with no author surname.\n"
    meta_body = (
        "source_file: refs/Gumenyuk_2024.pdf\n"
        "note: vault/knowledge/literature/Gumenyuk 2024 – test.md\n"
        "warnings: Gumenyuk mention before pdfinfo\n"
        "Author: Yuliya Gumenyuk\n"
        "pdfinfo:\n"
        "Creator: Microsoft Word 2019\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, _ = vpm.validate_single_note(note_path, text_path, meta_path)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e and "gumenyuk" in e for e in errors)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)


def test_wrong_pdfinfo_author_still_fails(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody with no author surname.\n"
    meta_body = (
        "note: vault/knowledge/literature/Gumenyuk 2024.md\n"
        "pdfinfo:\n"
        "Author:          Totally Different\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, _ = vpm.validate_single_note(note_path, text_path, meta_path)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e for e in errors)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)


@pytest.mark.parametrize(
    "meta_body",
    [
        None,
        "pdfinfo:\nAuthor:          \nCreator: Word\n",
        "pdfinfo:\nAuthorEmail: gumenyuk@example.com\n",
        "source_file: refs/doc.pdf\nnote: Gumenyuk 2024.md\n",
    ],
)
def test_missing_meta_file_or_empty_author_still_fails(tmp_path: Path, meta_body: str | None) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody with no author surname.\n"
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, _ = vpm.validate_single_note(note_path, text_path, meta_path)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e for e in errors)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)
    if meta_body is not None:
        assert vpm.extract_pdfinfo_author(meta_body) == ""
    assert vpm.extract_pdfinfo_author("pdfinfo:\nAuthor:   \nAuthor:   Real Name\n") == "Real Name"


def test_meta_author_uses_exact_match_with_diacritics_and_particles(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nNo author in body.\n"

    n1, t1, m1 = _write_case(
        tmp_path / "fuzzy",
        "Gumenyuk 2024",
        NOTE_TEXT,
        pdf_text,
        "pdfinfo:\nAuthor:          Yuliya Gumeniuk\n",
    )
    errors_f, warnings_f, _ = vpm.validate_single_note(n1, t1, m1)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e for e in errors_f)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings_f)

    n2, t2, m2 = _write_case(
        tmp_path / "diacritic",
        "Gumenyuk 2024",
        NOTE_TEXT,
        pdf_text,
        "pdfinfo:\nAuthor:          G\u00dcMENYUK, Yuliya\n",
    )
    errors_d, warnings_d, _ = vpm.validate_single_note(n2, t2, m2)
    assert errors_d == []
    assert any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings_d)

    van_note = (
        "---\n"
        'author: "van der Waals, Johannes"\n'
        "year: 1873\n"
        f'title: "{TITLE}"\n'
        "status: расширенная\n"
        "---\n\n# Note\n"
    )
    n3, t3, m3 = _write_case(
        tmp_path / "particle",
        "van der Waals 1873",
        van_note,
        pdf_text,
        "pdfinfo:\nAuthor:          Johannes van der Waals\n",
    )
    errors_p, warnings_p, info_p = vpm.validate_single_note(n3, t3, m3)
    assert errors_p == []
    assert any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings_p)
    assert any("meta-author(waals)" in item for item in info_p)


def test_cli_strict_all_treats_meta_author_as_warning(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    lit_dir = tmp_path / "vault" / "knowledge" / "literature"
    ft_dir = lit_dir / "full text" / "Gumenyuk 2024"
    ft_dir.mkdir(parents=True)
    (lit_dir / "Gumenyuk 2024.md").write_text(NOTE_TEXT, encoding="utf-8")
    (ft_dir / "text.txt").write_text(f"=== стр. 1 ===\n{TITLE}\nBody.\n", encoding="utf-8")
    (ft_dir / "meta.txt").write_text(
        "note: vault/knowledge/literature/Gumenyuk 2024.md\n"
        "pdfinfo:\nAuthor:          Yuliya Gumenyuk\n",
        encoding="utf-8",
    )
    (lit_dir / "index-literature.md").write_text("[[Gumenyuk 2024]]\n", encoding="utf-8")

    rc_all = vpm.main(["--all", "--strict", "--repo-root", str(tmp_path)])
    out_all = capsys.readouterr().out
    assert rc_all == 0
    assert "[WARN_AUTHOR_IN_META_ONLY]" in out_all

    rc_note = vpm.main(["--note", "Gumenyuk 2024", "--repo-root", str(tmp_path)])
    out_note = capsys.readouterr().out
    assert rc_note == 0
    assert "[WARN_AUTHOR_IN_META_ONLY]" in out_note


def test_real_gumenyuk_meta_extracts_author() -> None:
    repo_root = SCRIPTS_DIR.parent.parent
    meta_path = (
        repo_root
        / "vault"
        / "knowledge"
        / "literature"
        / "full text"
        / "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"
        / "meta.txt"
    )
    assert meta_path.is_file()
    meta_text = meta_path.read_text(encoding="utf-8-sig")
    assert vpm.extract_pdfinfo_author(meta_text) == "Yuliya Gumenyuk"
```
*(Примечание: в `test_meta_author_uses_exact_match_with_diacritics_and_particles` `G\u00dcMENYUK` через NFKD нормализуется в `gumenyuk`, поэтому диакритический тест проверяет снятие умляута при точном совпадении букв. Случай `van der Waals, Johannes` проверяет одиночный токен `meta-author(waals)`, поскольку существующая `extract_first_author_surnames` вне рамок `TOOL-004` распознаёт только односложные частицы `de/del/van/von/la/le/di/da` непосредственно перед последним токеном.)*

**Проверка после шага:**
- Профильная проверка:
  - `python -m py_compile .agents/scripts/test_validate_paper_match.py` → `EXIT=0`.
  - `python -m pytest .agents/scripts/test_validate_paper_match.py -v` → `12 passed` (8 одиночных + 4 параметризованных сценария `test_missing_meta_file_or_empty_author_still_fails`).
- Регресс: `не нужен` – новый автономный Python-тест, C++/CMake не затрагиваются.
- Инструменты / Математика / Vault: проверить, что в `tmp_path` не остаются мусорные файлы внутри репозитория.

**Подводные камни:** п. 8 (тесты на самоподтверждение, чужого автора, пустой `Author:`, fuzzy-отказ и `--strict`).  
**Зависимости:** Требует: Шаг 1. Блокирует: Шаг 3.  
**Оценка:** ~240 строк, ~10 минут.

---

### Шаг 3: Регрессионная сверка против `project-setup` и живой прогон `--all`

**Цель:** Доказать отсутствие регрессии на остальных 5 расширенных заметках по сравнению с базовой версией `project-setup:.agents/scripts/validate_paper_match.py` и подтвердить ожидаемый итог пакетного режима `--all`.  
**Файлы:** временный файл `_work/2026-12-22_base_validate_paper_match.py` (создаётся и удаляется в рамках шага; в git не попадает).  
**Охват / Место / Label:** все 6 расширенных заметок в `vault/knowledge/literature/index-literature.md`.

**Контекст:**
Согласно требованиям Режима 2 (`type-debt.md`), изменение скрипта `.agents/scripts/*.py` обязательно проверяется живым запуском и сравнением с версией на базовой ветке `<base>`. Временная копия базового скрипта пишется строго в `_work/` через Python без BOM и удаляется сразу после сравнения.
- Первоисточник / Эталон: `git show project-setup:.agents/scripts/validate_paper_match.py`.
- Слот профиля: `TOOL` / Подтип 5 / Режим 2.
- Связи: п. 8 чеклиста `DEBT`/`TOOL`.

**Что сделать:**
1. Извлечь базовую версию скрипта в `_work/2026-12-22_base_validate_paper_match.py` через `python` (без `Out-File`/`Set-Content`).
2. Прогнать `validate_single_note` базовой и новой версий по всем заметкам из `index-literature.md`:
   - убедиться, что для всех 5 заметок, кроме `Gumenyuk 2024`, списки `errors` и `warnings` полностью совпадают;
   - убедиться, что для `Gumenyuk 2024` в новой версии `errors == []` и добавлено ровно 1 предупреждение `[WARN_AUTHOR_IN_META_ONLY]`.
3. Выполнить живой прогон `python .agents/scripts/validate_paper_match.py --all` и `--all --strict`.
4. Удалить `_work/2026-12-22_base_validate_paper_match.py`.

**Изменения:**
Код репозитория не изменяется (проверочный шаг).

**Проверка после шага:**
- Профильная проверка:
  ```powershell
  New-Item -ItemType Directory -Force -Path "_work" | Out-Null
  try {
      python -c "import subprocess, pathlib; data = subprocess.check_output(['git', 'show', 'project-setup:.agents/scripts/validate_paper_match.py']); pathlib.Path('_work/2026-12-22_base_validate_paper_match.py').write_bytes(data)"
      python -c "import importlib.util, pathlib, sys; sys.path.insert(0, '.agents/scripts'); import validate_paper_match as new_m; spec = importlib.util.spec_from_file_location('base_vpm', '_work/2026-12-22_base_validate_paper_match.py'); base_m = importlib.util.module_from_spec(spec); spec.loader.exec_module(base_m); lit = pathlib.Path('vault/knowledge/literature'); ft = lit / 'full text'; notes = new_m.parse_expanded_notes_from_index(lit / 'index-literature.md'); assert len(notes) == 6, notes; g = 'Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах'; [print(n, 'OK') for n in notes if n != g and (lambda be, bw, bi, ne, nw, ni: (be == ne and bw == nw) or (_ for _ in ()).throw(AssertionError((n, be, ne, bw, nw))))(*base_m.validate_single_note(lit/f'{n}.md', ft/n/'text.txt', ft/n/'meta.txt'), *new_m.validate_single_note(lit/f'{n}.md', ft/n/'text.txt', ft/n/'meta.txt'))]; ge, gw, gi = new_m.validate_single_note(lit/f'{g}.md', ft/g/'text.txt', ft/g/'meta.txt'); assert ge == [] and sum('[WARN_AUTHOR_IN_META_ONLY]' in w for w in gw) == 1, (ge, gw); print(g, 'META_WARN_OK')"
  } finally {
      if (Test-Path -LiteralPath "_work/2026-12-22_base_validate_paper_match.py") {
          Remove-Item -LiteralPath "_work/2026-12-22_base_validate_paper_match.py" -Force
      }
  }
  python .agents/scripts/validate_paper_match.py --all
  if ($LASTEXITCODE -ne 0) { throw "--all failed" }
  python .agents/scripts/validate_paper_match.py --all --strict
  if ($LASTEXITCODE -ne 0) { throw "--all --strict failed" }
  ```
  Ожидаемый результат: `5` строк `<имя> OK`, `Gumenyuk 2024 ... META_WARN_OK`, для `--all` и `--all --strict` – `проверено 6 заметок, успешно: 6, дефектов: 0, предупреждений: 4`, `EXIT=0`.
- Регресс: `не нужен` – проверочный шаг, C++/CMake не затрагиваются.
- Инструменты / Математика / Vault: временный файл в `_work/` удалён (`Test-Path "_work/2026-12-22_base_validate_paper_match.py"` → `False`).

**Подводные камни:** п. 8 (регрессия против `<base>` и удаление временного файла из `_work/`).  
**Зависимости:** Требует: Шаг 1, Шаг 2. Блокирует: Шаг 4.  
**Оценка:** ~5 минут.

---

### Шаг 4: Актуализировать примечание о `validate_paper_match.py` в заметке `Gumenyuk 2024`

**Цель:** Убрать устаревшее описание ложного срабатывания `[FATAL HALLUCINATION_DETECTED]` в заметке `Gumenyuk 2024` после фактического подтверждения прохода валидатора с `[WARN_AUTHOR_IN_META_ONLY]`.  
**Файлы:** `vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md`  
**Охват / Место / Label:** строка 25 (блок `> [!info] Статус и сопроводительные материалы`).

**Контекст:**
После Шагов 1–3 утверждение в строке 25 заметки («ожидаемое ложное срабатывание `[FATAL HALLUCINATION_DETECTED]`») станет неактуальным. Синхронизация заметки сразу в ветке задачи предотвращает расхождение базы знаний с поведением валидатора и упрощает последующий пересмотр заметки в `DEBT-014`.
- Первоисточник / Эталон: фактический вывод `validate_paper_match.py --note` из Шага 3.
- Слот профиля: `TOOL` / Подтип 5 / Режим 2 (актуализация связанной заметки Vault).
- Связи: `DEBT-014` (`vault/issues/debt-014/00-draft.md`), GitHub Issue `#116`.

**Что сделать:**
Заменить строку 25 в `vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md` на актуальный статус проверки (код `0`, предупреждение `[WARN_AUTHOR_IN_META_ONLY]`, ссылка на `TOOL-004` / `#116`).

**Изменения:**
Было:
```markdown
> - Проверка `validate_paper_match.py`: ожидаемое ложное срабатывание `[FATAL HALLUCINATION_DETECTED]: First author surname (gumenyuk) not found in extracted PDF text`, так как `Yuliya Gumenyuk` присутствует только в метаданных PDF (`meta.txt`), но не в основном тексте (`text.txt`). Для доработки валидатора зарегистрирована задача `TOOL-004`.
```
Стало:
```markdown
> - Проверка `validate_paper_match.py`: проходит с предупреждением `[WARN_AUTHOR_IN_META_ONLY]` (код `0`), так как `Yuliya Gumenyuk` указана в поле `Author:` секции `pdfinfo:` файла `meta.txt`, но отсутствует в теле `text.txt` (реализовано в `TOOL-004`, `#116`).
```

**Проверка после шага:**
- Профильная проверка:
  - `python .agents/scripts/check_registries.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"` → `EXIT=0`.
  - `python .agents/scripts/validate_paper_match.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"` → `EXIT=0`, `[WARN_AUTHOR_IN_META_ONLY]`.
- Регресс: `не нужен` – правка 1 строки в `vault/`.
- Инструменты / Математика / Vault: остальные разделы заметки не затронуты (строка `**GitHub issue:** [#116](...)` в конце заметки на момент аудита R1 присутствует только как предсуществующая незакоммиченная правка в основном каталоге и отсутствует на закоммиченной `project-setup`).

**Подводные камни:** п. 10 (`Регресс: не нужен`).  
**Зависимости:** Требует: Шаг 3. Блокирует: нет.  
**Оценка:** ~1 строка, ~2 минуты.

---

## 6. Стратегия проверки и Критерии завершения

| Проверка | Как выполняется | Ожидание | Что предотвращает |
|---|---|---|---|
| Синтаксис Python | `python -m py_compile .agents/scripts/validate_paper_match.py .agents/scripts/test_validate_paper_match.py` | `EXIT=0` | Синтаксические ошибки в скрипте и тесте |
| Модульные тесты | `python -m pytest .agents/scripts/test_validate_paper_match.py -v` | `12 passed`, `EXIT=0` | Самоподтверждение по `note:`, пропуск чужого `Author:`, тихий fuzzy-допуск, слом `text.txt` и `--strict` |
| Регрессия против `<base>` | Сверка `base_vpm` (`git show project-setup:.agents/scripts/validate_paper_match.py`) vs новый модуль на 6 заметках | 5 заметок побайтово идентичны по `errors`/`warnings`; `Gumenyuk 2024`: `errors == []`, 1 `[WARN_AUTHOR_IN_META_ONLY]` | Непреднамеренное изменение поведения на существующих статьях |
| Живой пакетный прогон | `python .agents/scripts/validate_paper_match.py --all` и `--all --strict` | `проверено 6 заметок, успешно: 6, дефектов: 0, предупреждений: 4`, `EXIT=0` | Расхождение CLI-вывода и кодов возврата |
| Валидатор реестров | `python .agents/scripts/check_registries.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"` | `EXIT=0` | Поломка целостности заметки/реестра после Шага 4 |
| Типографика и BOM | Проверка `validate_paper_match.py`, `test_validate_paper_match.py`, заметки `Gumenyuk 2024` на отсутствие `\u2014` и BOM | 0 вхождений | Нарушение правила тире `–` и кодировки UTF-8 без BOM |

**Definition of Done (`TOOL` / Режим 2):**
- все 4 шага выполнены в `.worktrees/tool-004` на ветке `tool/tool-004/validate-paper-match-pdf-meta`;
- целевые показатели раздела 2.1 достигнуты (`--all`: 6/6 успешно, 0 дефектов, 4 предупреждения; `pytest`: 12/12 passed);
- временный файл `_work/2026-12-22_base_validate_paper_match.py` удалён;
- `CHANGELOG.md` и `vault/00-home/текущие приоритеты.md` не изменялись (правило Режима 2);
- при финальной публикации результата обновлены `vault/roadmap/инструменты проекта.md` и GitHub Issue `#116` (`05-comment-done.md`).

---

## 7. Обнаруженные сопутствующие проблемы

*(Не блокируют `TOOL-004`; в `vault/roadmap/` в обход `/draft` не вносятся, при желании регистрируются отдельно после завершения задачи.)*
1. **Резервные backend'ы `.agents/scripts/extract_text.py` (L51–L84):** при отсутствии Poppler (`pdfinfo`/`pdftotext`) функции `pypdf`, `pymupdf` и `pdfplumber` записывают в `meta.txt` только `backend: ...` и `Pages: ...` без поля `Author:` (в отличие от `extract_with_poppler`). В таких средах резервная проверка `TOOL-004` не сработает.
2. **Унаследованный ID `TOOL-043` в docstring `.agents/scripts/validate_paper_match.py` (L3 и L451):** строки содержат ссылку на чужой идентификатор `(TOOL-043)` вместо `Injector`.
3. **Косвенное следствие для `DEBT-014`:** после влития `TOOL-004` риск ложного срабатывания на `Gumenyuk 2024` в `vault/issues/debt-014/00-draft.md` (L125) снимается – можно актуализировать при старте `DEBT-014`.

---

## 8. Верификация плана (3 раунда самоконтроля)

- **Раунд 1 (Полнота):**
  - Перенесены все границы `In-scope`/`Out-of-scope`, отброшенные варианты (Варианты 2, 3 и запрещённый Вариант 4) и ограничения автора из `00-draft.md` и GitHub Issue `#116`.
  - Учтены все 4 открытых вопроса из `#116` с явным обоснованием (раздел 2.3).
  - Размечены все 10 пунктов чеклиста `DEBT`/`TOOL` (раздел 4); единственный `⚠️` (п. 8) закрыт мерой купирования (негативные тесты + сверка с `<base>`).
  - Шагов `4 <= 15`, граф зависимостей ацикличен (1 → 2 → 3 → 4), у каждого шага указаны проверка и `Регресс: не нужен`.
- **Раунд 2 (Корректность и целостность структуры):**
  - Блоки `Было:` скопированы дословно с диска (`validate_paper_match.py` L245–L252, L352–L367; `Gumenyuk 2024` L25).
  - Шаг 2 содержит единый полный код `test_validate_paper_match.py` с `case_dir.mkdir(parents=True, exist_ok=True)` внутри `_write_case`.
  - Все числа Baseline подтверждены живыми вызовами инструментов (`EXIT=1`, `title_sim=0.7273`, `pytest 9.2.0`, 6 заметок, 2 `Author:` в `meta.txt`, `CRLF: 570`, `core.quotepath: false`).
  - Проверен тест `G\u00dcMENYUK` (`Ü` → NFKD `u` → `gumenyuk`).
  - Проверена целостность плана через `check_plan_integrity.py` (выполняется сразу после сохранения).
- **Раунд 3 (Автономность):**
  - Исполнитель в изолированном worktree `.worktrees/tool-004` может выполнить все 4 шага без контекста диалога: указаны точные пути, полные блоки «Было/Стало», полный код нового тестового файла, точные команды PowerShell 5.1 и ожидаемые выводы.

---

## Как начать работу по этому плану

1. Прочитай этот план целиком и связанный черновик `vault/issues/tool-004/00-draft.md`.
2. Все целевые файлы (`.agents/scripts/validate_paper_match.py`, заметка `Gumenyuk 2024`, её `text.txt` и `meta.txt`) отслеживаются Git и присутствуют в изолированном worktree.
3. Ветку `tool/tool-004/validate-paper-match-pdf-meta` и worktree `<W>` = `d:\Lessons\Grants\2025\GPN\Injector\.worktrees\tool-004` создаёт `/implement TOOL-004` от `project-setup` (вручную ветку не создавать; все команды и правки – строго внутри `<W>`). Подмодуль `deps/eigen` для данной задачи не нужен (C++ не собирается), но при стандартном создании worktree через `/implement` его инициализация безопасна.
4. Сними стартовый baseline строго в `<W>`:
   - `python -m py_compile "<W>\.agents\scripts\validate_paper_match.py"`
   - `python "<W>\.agents\scripts\validate_paper_match.py" --all` (ожидается `успешно: 5, дефектов: 1, предупреждений: 3`)
   - сборка C++ и `ctest` не выполняются (`Регресс: не нужен`).
5. Выполняй шаги последовательно от Шага 1 до Шага 4 в `<W>`, коммитя явные списки файлов и отделяя коммиты `fix:`/`test:` для `.agents/scripts/` от `vault:` для заметки `Gumenyuk 2024`.
