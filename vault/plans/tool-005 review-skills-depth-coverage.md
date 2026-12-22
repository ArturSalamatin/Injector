---
tags: [план, TOOL, review-paper, review-after, литература]
date: 2026-12-22
issue: TOOL-005
github: 114
branch: tool/tool-005/review-skills-depth-coverage
base: project-setup
status: реализован
worktree: .worktrees/tool-005; удалён после влития
merged: 1e319bb (2026-12-22)
audit:
  date: 2026-12-22
  round: 3
  focus: инфраструктура
  found:
    critical: 0
    major: 0
    minor: 0
  auto-fixed: 0
  manual-required: 0
  verdict: ready
  next-round: false
---

# План задачи TOOL-005: Повышение глубины и ширины охвата навыков `review-paper` и `review-after`

**Ветка:** `tool/tool-005/review-skills-depth-coverage`  
**Базовая ветка:** `project-setup`  
**Тип / Подтип:** `TOOL` / Подтип 5 (Инструменты), Режим 2 (скрипты `.agents/scripts/*.py` + навыки `.agents/skills/`, минимум 2 раунда `plan-auditor`, `Регресс: не нужен`)  
**Затронутые файлы:** `.agents/scripts/extract_text.py`, `.agents/scripts/extract_structure.py` (новый), `.agents/scripts/check_note_coverage.py` (новый), `.agents/skills/review-paper/{SKILL.md,references/checklists.md,references/templates.md}`, `.agents/skills/review-after/{SKILL.md,references/checklists.md}`, `vault/issues/tool-005/probes/test_review_tools.py` (новый)

---

## 1. Текущее состояние (Baseline) и границы задачи

### 1.1. Границы задачи (из `vault/issues/tool-005/00-draft.md` и GitHub `#114`)
- **Входит (`In-scope`):**
  - усиление `.agents/scripts/extract_text.py` (расширенная OCR-эвристика без изменения CLI);
  - создание `.agents/scripts/extract_structure.py` (`structure.json` + `inventory.md` + `suspect_pages`);
  - создание `.agents/scripts/check_note_coverage.py` (обратное покрытие PDF → заметка, фантомные ссылки, учёт `References`, контроль `read:`, эвристики чистоты оценок/стиля, единичность глагола в `Направление N:`, проверка `bibkey` в `biblio/external.bib` и `vault/knowledge/glossary.md`, поиск проектных пересечений);
  - обновление `.agents/skills/review-paper/{SKILL.md,references/checklists.md,references/templates.md}` и `.agents/skills/review-after/{SKILL.md,references/checklists.md}` (слои P0 и P1: модульное ядро + профили `source_type`, `## Coverage`, карточки формул, эпистемические метки, два списка допущений, внутренняя согласованность, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, лог исключённых ссылок, жёсткий триггер остановки автокоммита в Фазе 9 `review-after`, чистка чужих доменных терминов и унификация формата `BibKey`).
- **Не входит (`Out-of-scope`):**
  - правка `.agents/scripts/validate_paper_match.py` (резервная проверка фамилии первого автора по `meta.txt` – предмет `TOOL-004`; вынесение проверок покрытия и `Appendix` в новый `check_note_coverage.py` полностью снимает пересечение с `TOOL-004`);
  - правка заметки `[[Schulkes Rinde Utvik 1999 – pipe flow with radial inflow]]` или отчёта `reports/BeggsBrill/BeggsBrill_statement.tex` (`FEAT-013`);
  - пересмотр политики именования PDF (`no-rename`) и базовых 6 инвариантов реестров (`index-literature.md` vs `cited-references.md`, `biblio/external.bib`);
  - перестройка существующего плоского формата `vault/knowledge/glossary.md` (в нём нет заголовков `## Термины` и `## Устойчивые обороты`, только общая таблица и `## Расхождения`);
  - правка `AGENTS.md` (текущий размер `17980` Б, лимит `<= 24000` Б);
  - автоматический разбор размерностей LaTeX-формул, оцифровка графиков из PDF и профили `standard` / `patent` / `software` / `dataset` (отложены до появления первых реальных источников).

### 1.2. Подтверждённый живыми командами Baseline на `project-setup` (база кода/навыков `82c4a46`, коммит плана `f4bcb45`, последние правки целевых файлов `69de27a`)
Источник замеров: проба `vault/issues/tool-005/probes/baseline_scan.py`, запуски `check_registries.py`, `validate_paper_match.py --all`, `git ls-files refs/`.

- **Валидаторы до правок:**
  - `python .agents/scripts/check_registries.py` → `rc=0`, 6 расширенных заметок, 1 предупреждение `[WARN_NO_EQ_NUMBERS]` на `Gumenyuk 2024`.
  - `python .agents/scripts/validate_paper_match.py --all` → `rc=0`, 5 успешно, 1 исторический дефект (`Gumenyuk 2024` – `TOOL-004`), 3 OCR-предупреждения (`Beggs Brill 1973`, `Colebrook 1939`, `Colebrook White 1937`).
- **Фактические `BibKey` в `biblio/external.bib` (6 шт., все `AuthorYear` / `AuthorYear_Keyword` PascalCase):**
  `BeggsBrill1973`, `Gumenyuk2024_PVT`, `Colebrook1939`, `Haaland1983`, `ColebrookWhite1937`, `Schulkes1999`.
- **Фактическая структура `vault/knowledge/glossary.md`:**
  заголовки только `# Двуязычный глоссарий InjectorGPN` и `## Расхождения`; число упоминаний ключей: `BeggsBrill1973: 0`, `Gumenyuk2024_PVT: 6`, `Colebrook1939: 7`, `Haaland1983: 5`, `ColebrookWhite1937: 7`, `Schulkes1999: 8`.
- **Состояние 6 PDF в `refs/` (отслеживаются в Git; в `refs/incoming/` ещё 11 файлов, включая `.djvu`):**

| Заметка / PDF | Стр. | Producer / Creator | `warnings:` в `meta.txt` | `iso_eq` | `trail_eq_no_op` | `ocr_noise_lines` | `tables` / `figs` / `app` | Ключи frontmatter |
|---|---:|---|---|---:|---:|---:|---|---|
| `Beggs Brill 1973` | 11 | Acrobat Paper Capture / Acrobat 6.01 | `Adobe Acrobat Paper Capture` | 4 | 1 | 28 | T1,T2 / F4,F5 / p10 | `...topic, read, source` |
| `Colebrook 1939` | 29 | Adobe PDF Lib 4.0 / `Acrobat Capture 3.0` | `NONE` (пропуск!) | 2 | 3 | 4 | – / F1,F5,F8 / p1,23 | `...chapters, read, source` |
| `Colebrook White 1937` | 16 | Acrobat Paper Capture / page2pdf | `Adobe Acrobat Paper Capture` | 2 | 0 | 4 | TII / F2,F6,F7,F10 / – | `...chapters, read, source` |
| `Gumenyuk 2024` | 6 | Microsoft Word 2019 | `NONE` | 0 | 0 | 0 | – / F1–F4 / – | `...topic, read, source` |
| `Haaland 1983` | 2 | Aspose.Pdf / Aspose Ltd. | `NONE` | 0 | 0 | 1 | – / F1 / – | `...chapters, read, source` |
| `Schulkes Rinde Utvik 1999` | 6 | itext-paulo / pdftk 1.12 | `NONE` (пропуск!) | 0 | 1 | 29 | T2 / F1,F2,F4,F5 / p6 | `...chapters, read, source` |

- **Статус верификации гипотез `1.2` из черновика `00-draft.md`:**
  1. *Канонический формат `BibKey`:* **подтверждено на диске** – все 6 записей в `biblio/external.bib` имеют формат `AuthorYear` / `AuthorYear_Keyword` (PascalCase ASCII). Расхождение в `.agents/skills/review-after/references/checklists.md:L70` (`smith2020`) подлежит исправлению.
  *(Примечание по `tables`/`figs`/`app` в таблице выше: исходный `baseline_scan.py` использовал якорь `^\s*` и не разбирал правую колонку `pdftotext -layout` – например, в `Schulkes 1999` реально есть `Table 1–3`, `Fig. 1–5`, `References` на стр. 5 и заголовок `APPENDIX` на стр. 6; в Шаге 2 добавлено разбиение строк по `\s{4,}`.)*
  2. *Порог OCR-эвристики на 6 PDF:* **подтверждено пробой `baseline_scan.py`** – условие `("paper capture" | "acrobat capture") OR iso_eq >= 5 OR trail_eq_no_op >= 2 OR ocr_noise_lines >= 5` срабатывает на **4 из 4** OCR/скан-PDF (`BeggsBrill1973`, `Colebrook1939`, `ColebrookWhite1937`, `Schulkes1999`) и даёт **0 ложных срабатываний** на чистых цифровых PDF (`Gumenyuk2024_PVT`, `Haaland1983`).
  3. *Раздельная проверка терминов и оборотов в `glossary.md`:* **подтверждено на диске** – в `glossary.md` нет отдельных подзаголовков `## Термины` / `## Устойчивые обороты`, поэтому `check_note_coverage.py` считает строки с `<BibKey>` в общей таблице и выделяет обороты по метке `оборот|collocation` в столбце `Пояснение` (либо внутри секции `## Устойчивые обороты`, если она появится позже). Для заметок с русскими заголовками (`## Задача`/`## Метод`/`## Результаты`/`## Замечания`) отсутствие `<BibKey>` в глоссарии не считается предупреждением; заметка `Beggs Brill 1973` имеет русское имя файла, но английские заголовки (`## Problem`, `## Method`, …), поэтому получает неблокирующее `[WARN] [GLOSSARY_MISSING]` без `--strict`.
  4. *Отсутствие новых полей frontmatter в старых заметках:* **подтверждено на диске** – ни одна из 6 заметок не содержит `bibkey`, `source_type`, `depth`, `val_ready`. В `check_note_coverage.py` они проверяются как опциональные предупреждения (строгий режим только при `--strict`).
  5. *Чужие доменные остатки в навыках (подтверждено `Select-String`):*
     - `.agents/skills/review-paper/SKILL.md:L138` (`по кинетике, свойствам, пористости`);
     - `.agents/skills/review-after/SKILL.md:L62` (`экспериментальных или кинетических констант`), `L99` (`кинетика, изотермы`), `L113` (`кинетические таблицы`), `L121` (`кинетические константы`), `L160` (`compressible porous bed model`);
     - `.agents/skills/review-after/references/checklists.md:L32` (`D_{eff}`, `k_f`, `долю свободной фракции`), `L70` (`smith2020`).
  6. *Выполнение `P0 + P1 + P2` в одном плане vs два этапа:* выбран единый план из 9 атомарных шагов ($\le 15$), поскольку навыки (`P0/P1`) ссылаются на конкретные CLI-флаги `extract_structure.py` и `check_note_coverage.py` (`P2`).

---

## 2. Профильный анализ (целевое состояние `DEBT`/`TOOL`)

### 2.1. Целевые показатели (`было → станет`)
| Метрика | Было | Станет |
|---|---:|---:|
| OCR-PDF из `refs/` с предупреждением `extract_text.py` | 2 / 4 (`BeggsBrill1973`, `ColebrookWhite1937`) | 4 / 4 (`+ Colebrook1939`, `+ Schulkes1999`) |
| Ложные OCR-предупреждения на чистых цифровых PDF (`Gumenyuk2024`, `Haaland1983`) | 0 / 2 | 0 / 2 |
| Детерминированный прединдексатор структуры PDF (`extract_structure.py`) | 0 | 1 (`structure.json` + `inventory.md` + `suspect_pages`) |
| Детерминированный аудит покрытия (`check_note_coverage.py`, `--strict`) | 0 | 1 (8 проверок `ERROR`/`WARN`) |
| Чужие доменные остатки (`D_{eff}`, `k_f`, `изотерм`, `кинетич`, `porous bed`) в 5 файлах навыков | 7 мест | 0 |
| Противоречий формата `BibKey` (`smith2020` vs `AuthorYear`) | 1 | 0 (единый `AuthorYear` / `AuthorYear_Keyword`) |
| Профилей типов источников (`source_type`) в `review-paper` | 1 плоский шаблон | Модульное ядро + 6 базовых профилей + 2 кратких правила (`review`, `book`/`thesis`) |
| Триггеров блокировки автокоммита в Фазе 9 `review-after` | 0 содержательных (только `< 6` заметок) | 5 стоп-триггеров (4 содержательных + `>= 6` заметок / неподтверждённые правки) |
| Правок в `.agents/scripts/validate_paper_match.py` (конфликт с `TOOL-004`) | риск пересечения | **0 строк** |
| Регрессионные `[FAIL]` на 6 существующих заметках без `--strict` | 0 | 0 |

### 2.2. Зафиксированные архитектурные решения
- **В1 (`BibKey`):** канонический формат – `AuthorYear` или `AuthorYear_Keyword` (PascalCase ASCII), как в `biblio/external.bib`.
- **В2 (нулевое пересечение с `TOOL-004`):** `.agents/scripts/validate_paper_match.py` не модифицируется; проверка `Appendix`, обратная полнота, фантомные ссылки, единичность глагола, глоссарий и проектные пересечения реализуются в новом `.agents/scripts/check_note_coverage.py`.
- **В3 (обратная совместимость):** новые поля frontmatter (`bibkey`, `source_type`, `depth`, `val_ready`) и новые проверки покрытия без `--strict` выдают `[WARN]`, а не `[FAIL]`. Флаг `--strict` переводит структурные пробелы покрытия в код возврата `1`.
- **В4 (порог визуального чтения `page_image`):** для статей объёмом `<= 15` стр. читаются все страницы с `MediaResolution: "high"`; для документов `> 15` стр. – минимум все страницы из `suspect_pages` (`structure.json`).
- **В5 (совместимость `glossary.md`):** существующая плоская 5-колоночная таблица не перестраивается; `check_note_coverage.py` выделяет устойчивые обороты по маркеру `оборот|collocation` в столбце `Пояснение` либо по будущему заголовку `## Устойчивые обороты`.
- **В6 (`extract_structure.py` отдельно от `extract_text.py`):** разделяет извлечение PDF (Poppler/Python backend) и разбор структуры `text.txt` (чистый stdlib Python, запускается и на уже извлечённых `full text/*/` без переизвлечения PDF).
- **В7 (BibTeX-типы):** в `templates.md` §4 добавляются шаблоны `@inproceedings` и `@techreport` (сверх существующих `@article`, `@book`, `@incollection`, `@phdthesis`), поскольку в `refs/` уже есть `@techreport{Gumenyuk2024_PVT}`.

---

## 3. Варианты реализации, отброшенные пути и ограничения автора

| Вариант | Суть | Критерии DEBT: (1) минимальность, (2) инкрементальность, (3) неизменность смысла, (4) проверяемость | Итог |
|---|---|---|---|
| **1. Полный охват P0 + P1 + P2 (`extract_structure.py` + `check_note_coverage.py`)** | Усиление `extract_text.py`, 2 новых детерминированных stdlib-скрипта, обновление 5 файлов навыков с модульными профилями `source_type`, чисткой домена и стоп-точкой | (1) средний объём, 0 правок `validate_paper_match.py`; (2) шаги 1–3, 4–8, 9 независимы; (3) полная обратная совместимость без `--strict`; (4) детерминированные автотесты и живая калибровка на 6 PDF | **Утверждён автором** (2026-12-22) |
| **2. Только Markdown-навыки без новых скриптов** | Править только `SKILL.md` и `references/`, не меняя `.agents/scripts/` | (1) минимум; (2) высоко; (3) высоко; (4) **низко** – сохраняются молчаливые пропуски битых inline-формул, пропущенных таблиц/графиков и двойных глаголов | Не выбран |
| **3. Расширение `validate_paper_match.py` и `check_registries.py` вместо нового скрипта** | Встроить проверки покрытия прямо в существующие 570 + 659-строчные файлы | (1) низкая – конфликт с `TOOL-004` и раздувание модулей; (2) ниже; (3) риск сломать 6 существующих заметок; (4) сложнее изолированно тестировать | Отклонён |

- **Отброшенные подходы (из `00-draft.md` и обсуждения):**
  - объединение с `TOOL-004` отклонено (разные корни проблем);
  - автоматический разбор размерностей LaTeX-формул, оцифровка графиков из PDF и профили `standard` / `patent` / `software` / `dataset` отложены до появления первых реальных источников.
- **Ограничения автора:**
  - не ломать существующие 6 расширенных заметок без `--strict`;
  - сохранять политику `no-rename` и базовые 6 инвариантов реестров;
  - использовать только среднее тире `–` (U+2013), нулевое присутствие длинного тире `U+2014`;
  - чёткое разделение слоёв P0 / P1 / P2.

---

## 4. Подводные камни (чеклист 10 пунктов `DEBT`/`TOOL`)

- [x] **1. Все места найдены:** проверены все 5 файлов навыков, `extract_text.py`, `check_registries.py`, `validate_paper_match.py`, `passport.json`, `biblio/external.bib`, `glossary.md` и все 6 `full text/` (см. §1.2).
- [x] **2. Целостность сборки и границы слоёв:** C++/CMake файлы не затрагиваются (`Регресс: не нужен`); в `.agents/scripts/` используется только стандартная библиотека Python 3.
- [x] **3. Неизменность поведения:** CLI `extract_text.py` не меняется; существующие 6 инвариантов `check_registries.py` и логика `validate_paper_match.py` не тронуты; новые проверки работают как `[WARN]` без `--strict`.
- [x] **4. Предупреждения MSVC и стиль `cpp-style`:** неприменимо (0 C++-файлов).
- [x] **5. Последовательный `ctest`:** неприменимо (0 C++-тестов).
- [x] **6. Подмодули:** `deps/eigen` не затрагивается; `refs/` отслеживается в Git и доступен в worktree.
- [x] **7. Границы решений автора:** сохранены `no-rename`, `AuthorYear` BibKey, 0 правок `validate_paper_match.py`, отсутствие изменений `glossary.md` и `AGENTS.md`.
- [ ] ⚠️ **8. Регрессия инструментов и ложные срабатывания OCR/regex:** новые regex в `extract_text.py`, `extract_structure.py` и `check_note_coverage.py` могут дать ложные `[WARN]` на многостраничных PDF (`Colebrook 1939`, 29 стр.) или на ссылках вида `Eq. (2.1)–(2.5)`. *Мера купирования:* развёртывание диапазонов `(2.1)–(2.5)` и `Fig. 1–4` в `check_note_coverage.py`, калибровка на всех 6 PDF в Шаге 9, сравнение вывода `extract_text.py` против `git show project-setup:.agents/scripts/extract_text.py`.
- [ ] ⚠️ **9. Конфликты с другими задачами:** `TOOL-003` меняет `scientific-style`, `TOOL-004` меняет `validate_paper_match.py`, `FEAT-013` меняет `BeggsBrill_statement.tex`. *Мера купирования:* ни один из этих файлов не входит в список изменяемых файлов `TOOL-005` (0 пересечений).
- [x] **10. Соответствие уровня сборки:** для всех шагов явно задано `Регресс: не нужен` (нет C++/LaTeX правок).

---

## 5. Пошаговый план реализации

### Шаг 1: Расширить OCR-эвристику качества текстового слоя в `.agents/scripts/extract_text.py`

**Цель:** Обеспечить детекцию всех 4 скан/OCR-PDF в `refs/` (включая `Colebrook1939` с `Acrobat Capture` и `Schulkes1999` с битыми inline-формулами) при нуле ложных срабатываний на чистых цифровых PDF.  
**Файлы:** `.agents/scripts/extract_text.py`  
**Охват / Место / Label:** строки 108–125 функции `write_extracted`

**Контекст:**
На `project-setup` функция `write_extracted` выдаёт предупреждение только при `"paper capture" in raw_info.lower()` или `isolated_eq_count >= 5`. По результатам `baseline_scan.py` это пропускает `Colebrook 1939` (`Creator: Acrobat Capture 3.0`, `trail_eq_no_op=3`) и `Schulkes 1999` (`ocr_noise_lines=29`, `trail_eq_no_op=1`). Новые пороги (`"acrobat capture"`, `trail_eq_no_op >= 2`, `ocr_noise_lines >= 5`) проверены на всех 6 PDF: ловят 4/4 OCR-PDF и дают 0 ложных срабатываний на `Gumenyuk2024_PVT` и `Haaland1983`.
- Первоисточник / Эталон: `vault/issues/tool-005/probes/baseline_scan.py`, `vault/issues/tool-005/00-draft.md`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5 (Инструменты), Режим 2.
- Связи: `extract_text.py` вызывается в `review-paper/SKILL.md`, `review-paper/references/checklists.md`, `review-after/SKILL.md`. CLI-интерфейс и формат `meta.txt` сохраняются полностью.

**Что сделать:**
1. Вынести функцию `detect_ocr_warnings(pages_content: list[str], raw_info: str) -> list[str]` (для удобного юнит-тестирования и регрессионного сравнения).
2. Сохранить старую проверку `"paper capture"` и `isolated_eq_count >= 5`, добавив `"acrobat capture"`, подсчёт строк с концевым номером формулы `(N.M)` без математических операторов (`trail_eq_no_op >= 2`) и подсчёт строк с OCR-артефактами (`ocr_noise_lines >= 5`, шаблон `(?:[A-Za-z]\(|[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00-\x08\x0b\x0c\x0e-\x1f])`).
3. Сохранить обратную совместимость строки `warnings:` в `meta.txt` и вывода `print(f"ВНИМАНИЕ: ...")`.

**Изменения:**
Было:
```python
    # Эвристическая проверка на пропуски выключных формул в OCR-слое
    eq_pattern = re.compile(r"^\s*\([0-9]+(\.[0-9]+[a-z]?|[a-z])?\)\s*$")
    isolated_eq_count = sum(
        1
        for page_str in pages_content
        for line in page_str.splitlines()
        if eq_pattern.match(line)
    )

    warnings = []
    if "paper capture" in raw_info.lower():
        warnings.append("PDF обработан Adobe Acrobat Paper Capture")
    if isolated_eq_count >= 5:
        warnings.append(f"обнаружено изолированных номеров формул: {isolated_eq_count} (вероятны пропуски выключных уравнений в текстовом слое)")
```
Стало:
```python
def detect_ocr_warnings(pages_content: list[str], raw_info: str) -> list[str]:
    """Эвристическая проверка качества текстового слоя PDF и пропусков формул."""
    eq_isolated_re = re.compile(r"^\s*\([0-9]+(\.[0-9]+[a-z]?|[a-z])?\)\s*$")
    eq_trail_re = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
    ocr_noise_re = re.compile(r"(?:[A-Za-z]\(|[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00-\x08\x0b\x0c\x0e-\x1f])")

    isolated_eq_count = 0
    trail_eq_no_op = 0
    ocr_noise_lines = 0

    for page_str in pages_content:
        for line in page_str.splitlines():
            if eq_isolated_re.match(line):
                isolated_eq_count += 1
            elif eq_trail_re.search(line.rstrip()):
                stripped = line.strip()
                if len(stripped) < 120 and not any(op in stripped for op in ("=", "+", "-", "−")):
                    trail_eq_no_op += 1
            if ocr_noise_re.search(line):
                ocr_noise_lines += 1

    warnings: list[str] = []
    info_low = raw_info.lower()
    if "paper capture" in info_low:
        warnings.append("PDF обработан Adobe Acrobat Paper Capture")
    elif "acrobat capture" in info_low:
        warnings.append("PDF обработан Acrobat Capture (возможны искажения формул в OCR-слое)")
    if isolated_eq_count >= 5:
        warnings.append(
            f"обнаружено изолированных номеров формул: {isolated_eq_count} "
            "(вероятны пропуски выключных уравнений в текстовом слое)"
        )
    if trail_eq_no_op >= 2:
        warnings.append(
            f"обнаружены строки с номерами формул без операторов: {trail_eq_no_op} "
            "(вероятны частично битые inline/выключные формулы)"
        )
    if ocr_noise_lines >= 5:
        warnings.append(
            f"обнаружены строки с OCR-артефактами: {ocr_noise_lines} "
            "(обязательна визуальная сверка по page_image)"
        )
    return warnings
```
*(Примечание для исполнителя: функцию `detect_ocr_warnings` разместить перед `write_extracted` на уровне модуля, а внутри `write_extracted` заменить старый блок на `warnings = detect_ocr_warnings(pages_content, raw_info)`.)*

**Проверка после шага:**
- Профильная проверка: `python -m py_compile .agents/scripts/extract_text.py` → `rc=0`; запуск на `refs/schulkes1999.pdf` и `refs/Combined Multilayer.pdf` в `_work/tool005_extract_check/` с последующим удалением → для `schulkes1999.pdf` печатается `ВНИМАНИЕ:` и в `meta.txt` появляется `warnings: ...`, для `Combined Multilayer.pdf` строка `warnings:` отсутствует.
- Регресс: `не нужен` – C++/LaTeX не затрагиваются.
- Инструменты: сравнить вывод `extract_text.py` с `git show project-setup:.agents/scripts/extract_text.py` на `Combined Multilayer.pdf` и `schulkes1999.pdf` (текстовый слой `text.txt` побайтно совпадает, отличается только наличие `warnings:` на `schulkes1999.pdf`).

**Подводные камни:** п. 8 (ложные срабатывания regex на чистых PDF – проверено в `baseline_scan.py`, допроверено в Шаге 9 на всех 6 PDF).  
**Зависимости:** Требует: –. Блокирует: Шаг 9.  
**Оценка:** ~45 строк, ~10 минут.

---

### Шаг 2: Создать детерминированный прединдексатор структуры PDF `.agents/scripts/extract_structure.py`

**Цель:** Извлекать из `full text/<Имя заметки>/{text.txt,meta.txt}` карту разделов, формул, таблиц, рисунков, приложений, списка литературы и перечень `suspect_pages` для прицельного чтения `page_image` до написания заметки.  
**Файлы:** `.agents/scripts/extract_structure.py` (новый)  
**Охват / Место / Label:** новый CLI-скрипт (`--full-text-dir`, опционально `--out-json`, `--out-md`)

**Контекст:**
Сейчас агент вручную ищет по `text.txt`, какие формулы, таблицы, рисунки и приложения есть в статье, из-за чего элементы теряются молча, а для длинных статей (как `Colebrook 1939`, 29 стр.) непонятно, какие страницы смотреть через `page_image`. Прединдексатор на чистом stdlib Python создаёт два файла прямо в каталоге `full text/<Имя заметки>/` (либо в заданный путь для тестов в `_work/`): `structure.json` (для `check_note_coverage.py`) и компактный `inventory.md` (для чтения агентом перед написанием заметки).
- Первоисточник / Эталон: `vault/issues/tool-005/00-draft.md`, GitHub `#114`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5, Режим 2.
- Связи: выход `structure.json` потребляет `check_note_coverage.py` (Шаг 3); вызов добавляется в `review-paper` (Шаг 4–5) и `review-after` (Шаг 7–8).

**Что сделать:**
1. Создать `.agents/scripts/extract_structure.py` со схемой `structure.json`:
   - `schema_version: 1`, `note_dir`, `total_pages`, `source_file`;
   - `sections`: список `{title, page}`;
   - `equations`: список `{id, page, context}`;
   - `tables`: список `{id, page, caption}`;
   - `figures`: список `{id, page, caption}`;
   - `has_appendix`, `appendix_pages`, `has_nomenclature`, `nomenclature_pages`;
   - `references_pages`, `references_count_est`;
   - `suspect_pages`: отсортированный список `{page, reasons}` (причины: `equation`, `table`, `figure`, `appendix`, `ocr_noise`, `pdf_ocr_warning`).
2. Записать компактный человекочитаемый `inventory.md` со сводкой и списком `suspect_pages`.
3. Поддержать флаги `--full-text-dir` (обязательный), `--out-dir` (опционально, по умолчанию `--full-text-dir`), `--no-write` (только печать сводки в stdout).

**Изменения:**
Новый файл: `.agents/scripts/extract_structure.py`
Стало:
```python
# -*- coding: utf-8 -*-
"""Детерминированная прединдексация структуры первоисточника по text.txt и meta.txt."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

PAGE_SPLIT_RE = re.compile(r"(?m)^=== стр\. (\d+) ===\s*$")
SECTION_RE = re.compile(
    r"(?m)^\s*(?:(\d+(?:\.\d+){0,2})\.?\s+([A-ZА-Я][^\n]{2,80})|"
    r"(Abstract|Introduction|Theory|Method(?:s|ology)?|Experiment(?:al)?|"
    r"Results(?:\s+and\s+Discussion)?|Discussion|Conclusions?|Summary|"
    r"Nomenclature|List\s+of\s+Symbols|Appendix(?:\s+[A-Z0-9]+)?|"
    r"References|Bibliography|Аннотация|Введение|Метод(?:ика)?|"
    r"Результаты|Обсуждение|Выводы|Заключение|Обозначения|"
    r"Приложение(?:\s+[А-ЯA-Z0-9]+)?|Список\s+литературы|Литература))\s*$"
)
EQ_ISOLATED_RE = re.compile(r"^\s*\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
EQ_TRAIL_RE = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
TABLE_CAP_RE = re.compile(
    r"(?im)^\s*(?:Table|Таблица|Tab\.)\s+([IVXLC]+|\d+)(?:(?:\s*[:.\-\u2013\u2014]\s*|\s+)(.*)|\s*)$"
)
FIG_CAP_RE = re.compile(
    r"(?im)^\s*(?:Fig(?:ure)?\.?|Рис(?:унок)?\.?)\s+(\d+)(?:(?:\s*[:.\-\u2013\u2014]\s*|\s+)(.*)|\s*)$"
)
COL_SPLIT_RE = re.compile(r"\s{4,}")
APPENDIX_HDR_RE = re.compile(r"(?m)^\s*(?:APPENDIX|Appendix|Приложение|ПРИЛОЖЕНИЕ)(?:\s+[A-ZА-Я0-9](?!\w))?(?:\s*[:.\-\u2013\u2014]\s+(?!Eq\.)[^\n]{0,60}|\s+[A-ZА-Я][A-Za-zА-Яа-яЁё]{2,}[^\n.]{0,45})?\s*$")
NOMEN_RE = re.compile(r"(?im)^\s*(?:Nomenclature|List\s+of\s+Symbols|Обозначения|Список\s+обозначений)\b")
REF_HDR_RE = re.compile(r"(?im)^\s*(?:References|Bibliography|Список\s+литературы|Литература)\s*$")
REF_ENTRY_NUM_RE = re.compile(r"(?m)^\s*(?:\[\d+\]|\d+\.)\s+[A-ZА-Я]")
REF_ENTRY_YEAR_RE = re.compile(r"(?m)^\s*[A-ZА-Я][^\n]{2,60}\b(?:18|19|20)\d{2}[a-z]?\b")
OCR_NOISE_RE = re.compile(r"(?:[A-Za-z]\(|[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00-\x08\x0b\x0c\x0e-\x1f])")


def parse_pages(full_text: str) -> list[tuple[int, str]]:
    chunks = PAGE_SPLIT_RE.split(full_text)
    return [(int(chunks[i]), chunks[i + 1]) for i in range(1, len(chunks), 2)]


def parse_meta(meta_text: str) -> dict[str, str]:
    info: dict[str, str] = {}
    for line in meta_text.splitlines():
        if ":" in line:
            k, v = line.split(":", 1)
            key = k.strip().lower()
            if key in {"source_file", "note", "total_pages", "read_pages", "warnings"}:
                info[key] = v.strip()
    return info


def is_valid_eq_id(eq_id: str) -> bool:
    if re.fullmatch(r"(?:18|19|20)\d{2}[a-z]?", eq_id):
        return False
    return True


def build_structure(full_text_dir: Path) -> dict:
    txt_path = full_text_dir / "text.txt"
    meta_path = full_text_dir / "meta.txt"
    if not txt_path.exists():
        raise FileNotFoundError(f"Не найден файл text.txt: {txt_path}")

    full_text = txt_path.read_text(encoding="utf-8-sig", errors="replace")
    meta_text = meta_path.read_text(encoding="utf-8-sig", errors="replace") if meta_path.exists() else ""
    meta = parse_meta(meta_text)
    pages = parse_pages(full_text)
    total_pages = int(meta["total_pages"]) if meta.get("total_pages", "").isdigit() else len(pages)
    has_pdf_ocr_warn = bool(meta.get("warnings")) or (
        "paper capture" in meta_text.lower() or "acrobat capture" in meta_text.lower()
    )

    sections: list[dict] = []
    equations: list[dict] = []
    seen_eq: set[str] = set()
    tables: list[dict] = []
    seen_tab: set[tuple[str, int]] = set()
    figures: list[dict] = []
    seen_fig: set[tuple[str, int]] = set()
    appendix_pages: list[int] = []
    nomenclature_pages: list[int] = []
    references_pages: list[int] = []
    suspect_map: dict[int, set[str]] = {}

    def mark(pno: int, reason: str) -> None:
        suspect_map.setdefault(pno, set()).add(reason)

    in_references = False
    ref_text_chunks: list[str] = []

    for pno, ptxt in pages:
        lines = ptxt.splitlines()
        page_noise = 0
        if NOMEN_RE.search(ptxt):
            nomenclature_pages.append(pno)

        for line in lines:
            stripped = line.strip()
            if not stripped:
                continue
            if OCR_NOISE_RE.search(line):
                page_noise += 1

            segments = [seg.strip() for seg in COL_SPLIT_RE.split(line) if seg.strip()]
            for seg in segments:
                if REF_HDR_RE.match(seg) and pno >= max(1, total_pages // 2):
                    references_pages.append(pno)
                    in_references = True
                if APPENDIX_HDR_RE.match(seg):
                    appendix_pages.append(pno)
                    mark(pno, "appendix")
                if NOMEN_RE.match(seg):
                    nomenclature_pages.append(pno)

                m_tab = TABLE_CAP_RE.match(seg)
                if m_tab:
                    tid = m_tab.group(1).upper() if m_tab.group(1).isalpha() else m_tab.group(1)
                    if (tid, pno) not in seen_tab:
                        seen_tab.add((tid, pno))
                        tables.append({"id": tid, "page": pno, "caption": (m_tab.group(2) or "").strip()[:100]})
                    mark(pno, "table")

                m_fig = FIG_CAP_RE.match(seg)
                if m_fig:
                    fid = m_fig.group(1)
                    if (fid, pno) not in seen_fig:
                        seen_fig.add((fid, pno))
                        figures.append({"id": fid, "page": pno, "caption": (m_fig.group(2) or "").strip()[:100]})
                    mark(pno, "figure")

            m_sec = SECTION_RE.match(line)
            if m_sec and len(stripped) <= 90:
                title = stripped
                sections.append({"title": title, "page": pno})

            m_iso = EQ_ISOLATED_RE.match(line)
            if m_iso and is_valid_eq_id(m_iso.group(1)):
                eq_id = m_iso.group(1)
                if eq_id not in seen_eq:
                    seen_eq.add(eq_id)
                    equations.append({"id": eq_id, "page": pno, "context": "(изолированный номер)"})
                mark(pno, "equation")
                continue

            m_tr = EQ_TRAIL_RE.search(stripped)
            if m_tr and is_valid_eq_id(m_tr.group(1)) and not in_references:
                eq_id = m_tr.group(1)
                if any(op in stripped for op in ("=", "≈", "≤", "≥", "∝", "→")) or len(stripped) < 90:
                    if len(stripped) >= len(eq_id) + 5:
                        if eq_id not in seen_eq:
                            seen_eq.add(eq_id)
                            equations.append({"id": eq_id, "page": pno, "context": stripped[:100]})
                        mark(pno, "equation")

        if in_references:
            ref_text_chunks.append(ptxt)

        if page_noise >= 2:
            mark(pno, "ocr_noise")

    if has_pdf_ocr_warn:
        for pno, _ in pages:
            if pno in suspect_map or total_pages <= 15:
                mark(pno, "pdf_ocr_warning")

    ref_blob = "\n".join(
        seg.strip()
        for chunk in ref_text_chunks
        for ln in chunk.splitlines()
        for seg in COL_SPLIT_RE.split(ln)
        if seg.strip()
    )
    if ref_blob:
        num_hits = len(REF_ENTRY_NUM_RE.findall(ref_blob))
        yr_hits = len(REF_ENTRY_YEAR_RE.findall(ref_blob))
        references_count_est = num_hits if num_hits >= 3 else yr_hits
    else:
        references_count_est = 0

    suspect_pages = [
        {"page": pno, "reasons": sorted(reasons)}
        for pno, reasons in sorted(suspect_map.items())
    ]

    return {
        "schema_version": 1,
        "note_dir": full_text_dir.name,
        "source_file": meta.get("source_file", ""),
        "total_pages": total_pages,
        "parsed_pages": len(pages),
        "sections": sections,
        "equations": equations,
        "tables": tables,
        "figures": figures,
        "has_appendix": bool(appendix_pages),
        "appendix_pages": sorted(set(appendix_pages)),
        "has_nomenclature": bool(nomenclature_pages),
        "nomenclature_pages": sorted(set(nomenclature_pages)),
        "references_pages": sorted(set(references_pages)),
        "references_count_est": references_count_est,
        "suspect_pages": suspect_pages,
    }


def render_inventory_md(data: dict) -> str:
    lines = [
        f"# Инвентаризация первоисточника: {data['note_dir']}",
        "",
        f"- **Файл:** `{data['source_file'] or 'не указан'}`",
        f"- **Страниц:** {data['total_pages']} (распарсено {data['parsed_pages']})",
        f"- **Разделов найдено:** {len(data['sections'])}",
        f"- **Уравнений найдено:** {len(data['equations'])}",
        f"- **Таблиц найдено:** {len(data['tables'])} (уникальных: {len({t['id'] for t in data['tables']})})",
        f"- **Рисунков найдено:** {len(data['figures'])} (уникальных: {len({f['id'] for f in data['figures']})})",
        f"- **Приложение (Appendix):** {'да (стр. ' + ', '.join(map(str, data['appendix_pages'])) + ')' if data['has_appendix'] else 'нет'}",
        f"- **Обозначения (Nomenclature):** {'да (стр. ' + ', '.join(map(str, data['nomenclature_pages'])) + ')' if data['has_nomenclature'] else 'нет'}",
        f"- **Оценка числа ссылок в References:** {data['references_count_est']}",
        "",
        "## Страницы для обязательного визуального чтения (`suspect_pages`)",
    ]
    if data["suspect_pages"]:
        for item in data["suspect_pages"]:
            lines.append(f"- стр. {item['page']}: {', '.join(item['reasons'])}")
    else:
        lines.append("- не выявлены (для документов <= 15 стр. всё равно читать все страницы `page_image`)")

    if data["equations"]:
        lines.extend(["", "## Уравнения", "| ID | Стр. | Контекст |", "|---|---:|---|"])
        for eq in data["equations"]:
            ctx = eq["context"].replace("|", "\\|")
            lines.append(f"| ({eq['id']}) | {eq['page']} | `{ctx}` |")

    if data["tables"]:
        lines.extend(["", "## Таблицы", "| ID | Стр. | Подпись |", "|---|---:|---|"])
        for t in data["tables"]:
            cap = t["caption"].replace("|", "\\|")
            lines.append(f"| Table {t['id']} | {t['page']} | {cap} |")

    if data["figures"]:
        lines.extend(["", "## Рисунки", "| ID | Стр. | Подпись |", "|---|---:|---|"])
        for f in data["figures"]:
            cap = f["caption"].replace("|", "\\|")
            lines.append(f"| Fig. {f['id']} | {f['page']} | {cap} |")

    if data["sections"]:
        lines.extend(["", "## Заголовки разделов"])
        for sec in data["sections"]:
            lines.append(f"- стр. {sec['page']}: {sec['title']}")

    return "\n".join(lines) + "\n"


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Построение structure.json и inventory.md по text.txt/meta.txt.")
    p.add_argument("--full-text-dir", required=True, type=Path, help="Каталог full text/<Имя заметки>")
    p.add_argument("--out-dir", type=Path, default=None, help="Куда писать structure.json/inventory.md")
    p.add_argument("--no-write", action="store_true", help="Не записывать файлы, только вывести сводку")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    data = build_structure(args.full_text_dir)
    if not args.no_write:
        out_dir = args.out_dir or args.full_text_dir
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / "structure.json").write_text(
            json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        (out_dir / "inventory.md").write_text(render_inventory_md(data), encoding="utf-8")
        print(
            f"OK: structure.json и inventory.md записаны в {out_dir.as_posix()} "
            f"(eq={len(data['equations'])}, tab={len({t['id'] for t in data['tables']})}, "
            f"fig={len({f['id'] for f in data['figures']})}, suspect={len(data['suspect_pages'])})"
        )
    else:
        print(render_inventory_md(data))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
```

**Проверка после шага:**
- Профильная проверка: `python -m py_compile .agents/scripts/extract_structure.py` → `rc=0`; тестовый прогон с `--out-dir "_work/tool005_struct_schulkes"` на `vault/knowledge/literature/full text/Schulkes Rinde Utvik 1999 – pipe flow with radial inflow` (после проверки удалить `_work/tool005_struct_schulkes`) → созданы `structure.json` и `inventory.md`, `has_appendix: true`, `appendix_pages: [6]`, `suspect_pages` непустой.
- Регресс: `не нужен` – C++/LaTeX не затрагиваются.
- Инструменты: убедиться, что `text.txt` и `meta.txt` не модифицируются.

**Подводные камни:** п. 8 (в многостраничных OCR-PDF годы `(1939)` могут совпасть с `EQ_TRAIL_RE` – отсечено `is_valid_eq_id`; в `References` номера уравнений отсечены флагом `in_references`).  
**Зависимости:** Требует: –. Блокирует: Шаг 3, Шаг 9.  
**Оценка:** ~250 строк, ~15 минут.

---

### Шаг 3: Создать детерминированный аудитор покрытия `.agents/scripts/check_note_coverage.py`

**Цель:** Выполнять 8 детерминированных проверок полноты, подлинности ссылок, чистоты оценок, единичности глагола, глоссария и проектных пересечений без изменения `.agents/scripts/validate_paper_match.py`.  
**Файлы:** `.agents/scripts/check_note_coverage.py` (новый)  
**Охват / Место / Label:** новый CLI-скрипт (`--note`, `--all`, `--strict`, `--project-scan`, `--json`)

**Контекст:**
Существующие `check_registries.py` и `validate_paper_match.py` проверяют структурные инварианты и наличие упомянутых номеров уравнений, но не видят: пропущенных в заметке `Eq.`/`Table`/`Fig.`/`Appendix`/`Nomenclature`, фантомных `Table`/`Fig.`, расхождения `read:` vs `total_pages`, чисел рядом с `Fig. N` без пометки визуальной оценки, хвалебных/безчисловых клише, двойного глагола в `Направление N:`, отсутствия `bibkey` в `glossary.md` (для EN-заметок) и упоминаний работы в `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/{math,physics-to-code}/*.md`, `vault/issues/*/00-draft.md`.
- Первоисточник / Эталон: GitHub `#114`, `vault/issues/tool-005/00-draft.md`, `baseline_scan.py` (подтверждена плоская таблица `glossary.md`).
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5, Режим 2.
- Связи: переиспользует `build_structure` из `extract_structure.py` (если `structure.json` ещё не записан рядом с `text.txt`, строит структуру в памяти без мутации `full text/`!).

**Что сделать:**
1. Создать `.agents/scripts/check_note_coverage.py` с 8 проверками:
   - `[UNCOVERED_EQ]`, `[UNCOVERED_TABLE]`, `[UNCOVERED_FIG]`, `[UNCOVERED_APPENDIX]`, `[UNCOVERED_NOMENCLATURE]` (PDF → заметка, с развёртыванием диапазонов `(2.1)–(2.5)`, `Table 1–3`, `Fig. 1–4`);
   - `[PHANTOM_TABLE]`, `[PHANTOM_FIG]` (заметка → PDF: ссылка на несуществующий номер таблицы/рисунка);
   - `[REF_COUNT_GAP]` (оценка `references_count_est` из PDF vs сумма `wiki-links` в `References`/`Ссылается на` + строк в `Excluded references`/`Исключённые ссылки`);
   - `[READ_PAGES_MISMATCH]` (`read: 1–M` vs `total_pages`);
   - `[FIG_NUMBER_UNMARKED]` (число с единицами рядом с `Fig. N` / `рис. N` без пометки визуальной оценки) и `[FLUFF_PHRASE]` (хвалебные или безчисловые формулировки);
   - `[DOUBLE_VERB_ANCHOR]` (более одного глагола из `{подтверждает, уточняет, ставит под вопрос}` в одной строке `Направление N:` / `Приоритет N:` / `Положение N:`);
   - `[GLOSSARY_MISSING]` / `[BIBKEY_MISSING_IN_BIB]` (для EN-заметок проверяет `bibkey` в `biblio/external.bib` и раздельный подсчёт `terms` vs `collocations` в `vault/knowledge/glossary.md`);
   - `--project-scan`: детерминированный поиск `bibkey`, DOI и `фамилия + год` в `reports/**/*.tex`, `plans-2027/**/*.tex`, `vault/knowledge/math/*.md`, `vault/knowledge/physics-to-code/*.md`, `vault/issues/*/00-draft.md`.
2. Без `--strict` все находки печатаются как `[WARN]` с кодом возврата `0` (обратная совместимость для всех 6 исторических заметок); с `--strict` ошибки покрытия, фантомных ссылок, `DOUBLE_VERB_ANCHOR` и `READ_PAGES_MISMATCH` возвращают `1`.

**Изменения:**
Новый файл: `.agents/scripts/check_note_coverage.py`
Стало:
```python
# -*- coding: utf-8 -*-
"""Детерминированный аудит полноты, ссылок, стиля и проектных пересечений заметок литературы."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from extract_structure import build_structure  # noqa: E402

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

FM_RE = re.compile(r"\A---\s*\n(.*?)\n---\s*\n", re.DOTALL)
EXCLUDED_NOTES = {"index-literature.md", "cited-references.md"}

RANGE_NUM_RE = re.compile(r"\b(\d+)\s*[–\-]\s*(\d+)\b")
EQ_RANGE_RE = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?)\)\s*[–\-]\s*\(([A-Z]?\d+(?:\.\d+)?)\)")
EQ_REF_RE = re.compile(
    r"(?:Eqs?\.?|Equations?|уравнени[еяй]|формул[аые])\s*\(?([A-Z]?\d+(?:\.\d+)?[a-z]?)\)?|"
    r"\(([A-Z]?\d+\.\d+[a-z]?)\)",
    re.IGNORECASE,
)
TAB_REF_RE = re.compile(r"\b(?:Tables?|Tab\.?|Табл(?:иц[аыеу])?\.?)\s+([IVXLC]+|\d+)\b", re.IGNORECASE)
FIG_REF_RE = re.compile(r"\b(?:Figs?\.?|Figures?|Рис(?:унок|унке|унка)?\.?)\s+(\d+)\b", re.IGNORECASE)
APPENDIX_MENTION_RE = re.compile(r"\b(?:Appendix|Приложение|приложени[иея])\b", re.IGNORECASE)
NOMEN_MENTION_RE = re.compile(r"\b(?:Nomenclature|List\s+of\s+Symbols|Обозначени[яй]|Notation\s+conflicts)\b", re.IGNORECASE)

READ_RE = re.compile(r"(\d+)\s*[–\-]\s*(\d+)")
ANCHOR_LINE_RE = re.compile(r"(?im)^.*?\b(?:Направление|Приоритет|Положение)\s+\d+.*$")
VERBS = ("подтверждает", "уточняет", "ставит под вопрос")

FIG_VAL_LINE_RE = re.compile(
    r"(?i)(?:Fig(?:ure)?\.?|рис\.?)\s*\d+[^\n.]{0,60}(?:≈|~|\b\d+(?:\.\d+)?\s*(?:%|m|mm|cm|Pa|bar|MPa|K|s|hr|м|мм|Па|бар|МПа|К|с|ч)\b)"
)
VISUAL_TAG_RE = re.compile(
    r"(?i)(?:visual\s+estimate|read\s+from\s+(?:fig|plot|graph)|оценено\s+по\s+рис|снято\s+с\s+график|оценка\s+по\s+рис|по\s+графику)"
)
FLUFF_RE = re.compile(
    r"(?i)\b(?:отличная\s+статья|блестящ\w+|превосходн\w+|весьма\s+важн\w+|"
    r"excellent\s+paper|remarkably|comprehensive\s+and\s+rigorous|groundbreaking)\b"
)
GOOD_AGREE_RE = re.compile(r"(?i)\b(?:good\s+agreement|хорошее\s+согласование|отлично\s+согласуется)\b")
NUMBER_RE = re.compile(r"\d+(?:\.\d+)?\s*%|\±|\b(?:RMSE|MAE|AAD|R\^2|error|погрешност)", re.IGNORECASE)

REF_SEC_RE = re.compile(r"(?ms)^##\s+(?:References|Ссылается на)\s*\n(.*?)(?=^##\s|\Z)")
EXCL_SEC_RE = re.compile(r"(?ms)^##\s+(?:Excluded\s+references|Исключённые\s+ссылки)\s*\n(.*?)(?=^##\s|\Z)")
WIKILINK_RE = re.compile(r"\[\[([^\]]+)\]\]")
COLLOC_MARKER_RE = re.compile(r"(?i)(?:оборот|collocation)")

STRICT_CODES = {
    "UNCOVERED_EQ",
    "UNCOVERED_TABLE",
    "UNCOVERED_FIG",
    "UNCOVERED_APPENDIX",
    "UNCOVERED_NOMENCLATURE",
    "PHANTOM_TABLE",
    "PHANTOM_FIG",
    "READ_PAGES_MISMATCH",
    "DOUBLE_VERB_ANCHOR",
}


def find_repo_root(start: Path) -> Path:
    cur = start.resolve()
    for p in (cur, *cur.parents):
        if (p / "vault" / "knowledge" / "literature").exists() and (p / "biblio" / "external.bib").exists():
            return p
    raise FileNotFoundError("Не найден корень репозитория (vault/knowledge/literature и biblio/external.bib)")


def parse_frontmatter(raw: str) -> tuple[dict[str, str], str]:
    m = FM_RE.match(raw)
    if not m:
        return {}, raw
    fm: dict[str, str] = {}
    for line in m.group(1).splitlines():
        if ":" in line and not line.lstrip().startswith("#"):
            k, v = line.split(":", 1)
            fm[k.strip().lower()] = v.strip().strip('"').strip("'")
    return fm, raw[m.end():]


def is_russian_note(body: str) -> bool:
    return bool(re.search(r"(?m)^##\s+(?:Задача|Метод|Результаты|Замечания)\s*$", body))


def collect_eq_mentions(body: str) -> set[str]:
    found: set[str] = set()
    for m in EQ_RANGE_RE.finditer(body):
        a, b = m.group(1), m.group(2)
        if "." in a and "." in b and a.split(".")[0] == b.split(".")[0]:
            prefix = a.split(".")[0]
            try:
                lo, hi = int(a.split(".")[1]), int(b.split(".")[1])
                if 0 <= hi - lo <= 50:
                    for k in range(lo, hi + 1):
                        found.add(f"{prefix}.{k}")
                    continue
            except ValueError:
                pass
        elif a.isdigit() and b.isdigit():
            lo, hi = int(a), int(b)
            if 0 <= hi - lo <= 50:
                for k in range(lo, hi + 1):
                    found.add(str(k))
                continue
        found.add(a)
        found.add(b)
    for m in EQ_REF_RE.finditer(body):
        val = m.group(1) or m.group(2)
        if val:
            found.add(val)
    # Разбор LaTeX \tag{...}, включая диапазоны вроде \tag{2.3–2.4} и \tag{A.2–A.3}
    for m in re.finditer(r"\\tag\{([^}]+)\}", body):
        raw_tag = m.group(1).strip()
        mr = re.fullmatch(
            r"([A-Z]\.\d+|[A-Z]?\d+(?:\.\d+)?)\s*[–\-]\s*([A-Z]\.\d+|[A-Z]?\d+(?:\.\d+)?)",
            raw_tag,
        )
        if mr:
            a, b = mr.group(1), mr.group(2)
            if "." in a and "." in b and a.split(".")[0] == b.split(".")[0]:
                prefix = a.split(".")[0]
                try:
                    lo, hi = int(a.split(".")[1]), int(b.split(".")[1])
                    if 0 <= hi - lo <= 50:
                        for k in range(lo, hi + 1):
                            found.add(f"{prefix}.{k}")
                        continue
                except ValueError:
                    pass
            elif a.isdigit() and b.isdigit():
                lo, hi = int(a), int(b)
                if 0 <= hi - lo <= 50:
                    for k in range(lo, hi + 1):
                        found.add(str(k))
                    continue
            found.add(a)
            found.add(b)
        else:
            for part in re.split(r"[,;\s]+", raw_tag):
                if part:
                    found.add(part)
    # Также учитывать явное перечисление номеров в блоке ## Coverage / ## Verification Pages
    for m in re.finditer(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)", body):
        found.add(m.group(1))
    return found


def collect_numbered_mentions(body: str, pattern: re.Pattern[str], label_re: str) -> set[str]:
    found = {m.group(1).upper() if m.group(1).isalpha() else m.group(1) for m in pattern.finditer(body)}
    for m in re.finditer(rf"(?i){label_re}\s+(\d+)\s*[–\-]\s*(\d+)", body):
        lo, hi = int(m.group(1)), int(m.group(2))
        if 0 <= hi - lo <= 50:
            for k in range(lo, hi + 1):
                found.add(str(k))
    return found


def check_glossary(gloss_path: Path, bibkey: str) -> tuple[int, int]:
    if not gloss_path.exists() or not bibkey:
        return 0, 0
    text = gloss_path.read_text(encoding="utf-8-sig", errors="replace")
    terms = 0
    collocs = 0
    in_colloc_sec = False
    for line in text.splitlines():
        if line.startswith("## "):
            in_colloc_sec = bool(COLLOC_MARKER_RE.search(line))
            continue
        if line.startswith("|") and re.search(rf"\b{re.escape(bibkey)}\b", line):
            cols = line.split("|")
            desc = cols[5] if len(cols) > 5 else line
            if in_colloc_sec or COLLOC_MARKER_RE.search(desc):
                collocs += 1
            else:
                terms += 1
    return terms, collocs


def scan_project_hits(root: Path, bibkey: str, doi: str, surname: str, year: str) -> list[dict]:
    patterns: list[str] = []
    if bibkey:
        patterns.append(re.escape(bibkey))
    if doi:
        patterns.append(re.escape(doi))
    if surname and year:
        patterns.append(rf"{re.escape(surname)}[^\n]{{0,30}}\b{re.escape(year)}\b")
    if not patterns:
        return []
    combo = re.compile("|".join(patterns), re.IGNORECASE)

    candidates: list[Path] = []
    for glob_pat in (
        "reports/**/*.tex",
        "plans-2027/**/*.tex",
        "vault/knowledge/math/*.md",
        "vault/knowledge/physics-to-code/*.md",
        "vault/issues/*/00-draft.md",
    ):
        candidates.extend(sorted(root.glob(glob_pat)))

    hits: list[dict] = []
    for path in candidates:
        try:
            text = path.read_text(encoding="utf-8-sig", errors="replace")
        except OSError:
            continue
        matched_lines = [
            idx + 1 for idx, line in enumerate(text.splitlines()) if combo.search(line)
        ]
        if matched_lines:
            hits.append(
                {"file": path.relative_to(root).as_posix(), "lines": matched_lines[:15]}
            )
    return hits


def find_bibkey_in_bib(bib_path: Path, fm: dict[str, str]) -> str:
    if not bib_path.exists():
        return fm.get("bibkey", "")
    bib_text = bib_path.read_text(encoding="utf-8-sig", errors="replace")
    if fm.get("bibkey"):
        key = fm["bibkey"]
        return key if re.search(rf"(?m)^@\w+\{{{re.escape(key)},", bib_text) else ""
    doi = fm.get("doi", "").lower()
    if doi:
        for block in re.split(r"(?m)(?=^@\w+\{)", bib_text):
            if doi in block.lower():
                m = re.match(r"^@\w+\{([^,\s]+),", block)
                if m:
                    return m.group(1)
    author = fm.get("author", "")
    year = fm.get("year", "")
    tokens = re.findall(r"[A-Za-z]{3,}", author)
    if tokens and year:
        for m in re.finditer(r"(?m)^@\w+\{([^,\s]+),", bib_text):
            k = m.group(1)
            kl = k.lower()
            if year in k and any(tok.lower() in kl for tok in tokens):
                return k
    return ""


def audit_note(root: Path, note_path: Path, strict: bool, project_scan: bool) -> dict:
    note_name = note_path.stem
    raw = note_path.read_text(encoding="utf-8-sig", errors="replace")
    fm, body = parse_frontmatter(raw)
    ru_note = is_russian_note(body)
    ft_dir = root / "vault" / "knowledge" / "literature" / "full text" / note_name
    bib_path = root / "biblio" / "external.bib"
    gloss_path = root / "vault" / "knowledge" / "glossary.md"

    findings: list[dict] = []

    def add(code: str, msg: str) -> None:
        level = "ERROR" if (strict and code in STRICT_CODES) else "WARN"
        findings.append({"code": code, "level": level, "message": msg})

    if not (ft_dir / "text.txt").exists():
        add("MISSING_FULL_TEXT", f"Нет каталога full text/{note_name}/text.txt")
        struct = None
    else:
        struct_path = ft_dir / "structure.json"
        if struct_path.exists():
            struct = json.loads(struct_path.read_text(encoding="utf-8-sig"))
        else:
            struct = build_structure(ft_dir)

    # 1. Обратная полнота PDF -> заметка и 2. Фантомные ссылки заметка -> PDF
    if struct is not None:
        eq_in_note = collect_eq_mentions(body)
        missing_eqs = [
            f"({e['id']})(p{e['page']})" for e in struct["equations"] if e["id"] not in eq_in_note
        ]
        if missing_eqs:
            add("UNCOVERED_EQ", f"Уравнения из PDF не упомянуты в заметке: {', '.join(missing_eqs[:15])}")

        tab_pdf = {str(t["id"]) for t in struct["tables"]}
        tab_note = collect_numbered_mentions(body, TAB_REF_RE, r"(?:Tables?|Tab\.?|Табл(?:иц[аыеу])?\.?)")
        missing_tabs = sorted(tab_pdf - tab_note)
        phantom_tabs = sorted(tab_note - tab_pdf)
        if missing_tabs:
            add("UNCOVERED_TABLE", f"Таблицы из PDF не упомянуты в заметке: {', '.join(missing_tabs)}")
        if phantom_tabs:
            add("PHANTOM_TABLE", f"В заметке указаны таблицы, отсутствующие в PDF: {', '.join(phantom_tabs)}")

        fig_pdf = {str(f["id"]) for f in struct["figures"]}
        fig_note = collect_numbered_mentions(body, FIG_REF_RE, r"(?:Figs?\.?|Figures?|Рис(?:унок|унке|унка)?\.?)")
        missing_figs = sorted(fig_pdf - fig_note)
        phantom_figs = sorted(fig_note - fig_pdf)
        if missing_figs:
            add("UNCOVERED_FIG", f"Рисунки из PDF не упомянуты в заметке: {', '.join(missing_figs)}")
        if phantom_figs:
            add("PHANTOM_FIG", f"В заметке указаны рисунки, отсутствующие в PDF: {', '.join(phantom_figs)}")

        if struct["has_appendix"] and not APPENDIX_MENTION_RE.search(body):
            add("UNCOVERED_APPENDIX", f"В PDF есть Appendix (стр. {struct['appendix_pages']}), в заметке он не упомянут")
        if struct["has_nomenclature"] and not NOMEN_MENTION_RE.search(body):
            add("UNCOVERED_NOMENCLATURE", f"В PDF есть Nomenclature (стр. {struct['nomenclature_pages']}), в заметке он не упомянут")

        # 3. Учёт списка литературы
        m_ref = REF_SEC_RE.search(body)
        ref_links = len(WIKILINK_RE.findall(m_ref.group(1))) if m_ref else 0
        m_excl = EXCL_SEC_RE.search(body)
        excl_rows = (
            sum(1 for ln in m_excl.group(1).splitlines() if ln.strip().startswith(("-", "|")) and not ln.strip().startswith("|---"))
            if m_excl
            else 0
        )
        ref_est = struct["references_count_est"]
        if ref_est >= 5 and (ref_links + excl_rows) < max(1, int(ref_est * 0.5)):
            add(
                "REF_COUNT_GAP",
                f"В PDF ~{ref_est} ссылок, в заметке учтено {ref_links} wiki-ссылок + {excl_rows} исключений",
            )

        # 4. read: vs total_pages
        read_val = fm.get("read", "")
        m_read = READ_RE.search(read_val)
        if m_read:
            end_read = int(m_read.group(2))
            if end_read < struct["total_pages"]:
                add("READ_PAGES_MISMATCH", f"read: '{read_val}' покрывает {end_read} из {struct['total_pages']} стр.")
        elif read_val == "":
            add("READ_PAGES_MISMATCH", f"Отсутствует поле read: (в PDF {struct['total_pages']} стр.)")

    # 5. Чистота оценок и стиля
    for idx, line in enumerate(body.splitlines(), start=1):
        if FIG_VAL_LINE_RE.search(line) and not VISUAL_TAG_RE.search(line):
            add("FIG_NUMBER_UNMARKED", f"L{idx}: число рядом с Fig./рис. без пометки визуальной оценки")
        if FLUFF_RE.search(line):
            add("FLUFF_PHRASE", f"L{idx}: обнаружена оценочная/хвалебная формулировка")
        if GOOD_AGREE_RE.search(line) and not NUMBER_RE.search(line):
            add("FLUFF_PHRASE", f"L{idx}: фраза о хорошем согласовании без численной метрики рядом")

    # 6. Единичность глагола в строке привязки
    for m_anc in ANCHOR_LINE_RE.finditer(body):
        line_low = m_anc.group(0).lower()
        hits = [v for v in VERBS if v in line_low]
        if len(hits) > 1:
            add("DOUBLE_VERB_ANCHOR", f"В строке привязки найдено несколько глаголов ({', '.join(hits)})")

    # 7. bibkey и глоссарий
    bibkey = find_bibkey_in_bib(bib_path, fm)
    if fm.get("bibkey") and not bibkey:
        add("BIBKEY_MISSING_IN_BIB", f"bibkey '{fm['bibkey']}' из frontmatter не найден в biblio/external.bib")
    gloss_terms, gloss_collocs = check_glossary(gloss_path, bibkey)
    if not ru_note and bibkey and gloss_terms + gloss_collocs == 0:
        add("GLOSSARY_MISSING", f"Ключ '{bibkey}' отсутствует в vault/knowledge/glossary.md")

    # 8. Опциональные новые поля frontmatter (предупреждение без ошибки)
    for opt in ("bibkey", "source_type", "depth", "val_ready"):
        if opt not in fm:
            findings.append({"code": "MISSING_OPT_FM", "level": "INFO", "message": f"Не задано опциональное поле '{opt}'"})

    proj_hits: list[dict] = []
    if project_scan:
        surname_m = re.findall(r"[A-Za-zА-Яа-яЁё]+", fm.get("author", ""))
        surname = surname_m[0] if surname_m else ""
        proj_hits = scan_project_hits(root, bibkey, fm.get("doi", ""), surname, fm.get("year", ""))

    return {
        "note": note_name,
        "bibkey": bibkey,
        "glossary": {"terms": gloss_terms, "collocations": gloss_collocs},
        "findings": findings,
        "errors": sum(1 for f in findings if f["level"] == "ERROR"),
        "warnings": sum(1 for f in findings if f["level"] == "WARN"),
        "project_hits": proj_hits,
    }


def collect_target_notes(root: Path, note_arg: str, check_all: bool) -> list[Path]:
    lit_dir = root / "vault" / "knowledge" / "literature"
    if note_arg:
        clean = note_arg.removesuffix(".md")
        p = Path(clean)
        if not p.is_absolute():
            p = lit_dir / f"{clean}.md"
        if not p.exists():
            raise FileNotFoundError(f"Заметка не найдена: {p}")
        return [p]
    if check_all or not note_arg:
        index_text = (lit_dir / "index-literature.md").read_text(encoding="utf-8-sig", errors="replace")
        names = []
        for m in re.finditer(r"\[\[([^\|\]]+?)(?:\|[^\]]+)?\]\]", index_text):
            nm = m.group(1).strip()
            if nm not in names and f"{nm}.md" not in EXCLUDED_NOTES:
                names.append(nm)
        return [lit_dir / f"{nm}.md" for nm in names if (lit_dir / f"{nm}.md").exists()]
    return []


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Аудит полноты, ссылок, чистоты оценок и проектных пересечений.")
    p.add_argument("--note", default="", help="Имя расширенной заметки (без .md)")
    p.add_argument("--all", action="store_true", help="Проверить все расширенные заметки из index-literature.md")
    p.add_argument("--strict", action="store_true", help="Возвращать код 1 при структурных нарушениях")
    p.add_argument("--project-scan", action="store_true", help="Искать упоминания в reports/, plans-2027/, math/, 00-draft.md")
    p.add_argument("--json", action="store_true", help="Вывод отчёта в JSON")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    root = find_repo_root(Path.cwd())
    notes = collect_target_notes(root, args.note, args.all)
    results = [audit_note(root, n, args.strict, args.project_scan) for n in notes]

    if args.json:
        print(json.dumps(results, ensure_ascii=False, indent=2))
    else:
        for res in results:
            print(
                f"\n=== {res['note']} (bibkey={res['bibkey'] or 'N/A'}, "
                f"glossary={res['glossary']['terms']}t/{res['glossary']['collocations']}c) ==="
            )
            for f in res["findings"]:
                if f["level"] == "INFO":
                    continue
                print(f"  [{f['level']}] [{f['code']}] {f['message']}")
            if args.project_scan and res["project_hits"]:
                print("  Проектные упоминания:")
                for h in res["project_hits"]:
                    print(f"    - {h['file']}: L{', L'.join(map(str, h['lines']))}")
            if res["errors"] == 0 and res["warnings"] == 0:
                print("  OK: замечаний нет")

    total_errors = sum(r["errors"] for r in results)
    total_warnings = sum(r["warnings"] for r in results)
    if not args.json:
        print(f"\nИТОГО: заметок={len(results)}, ошибок={total_errors}, предупреждений={total_warnings}")
    return 1 if (args.strict and total_errors > 0) else 0


if __name__ == "__main__":
    raise SystemExit(main())
```

**Проверка после шага:**
- Профильная проверка: `python -m py_compile .agents/scripts/check_note_coverage.py` → `rc=0`; запуск `python .agents/scripts/check_note_coverage.py --all` (без `--strict`) → `rc=0` на всех 6 заметках; запуск `python .agents/scripts/check_note_coverage.py --note "Schulkes Rinde Utvik 1999 – pipe flow with radial inflow" --project-scan` → находит `reports/BeggsBrill/BeggsBrill_statement.tex` и/или `vault/issues/feat-013/00-draft.md`.
- Регресс: `не нужен` – C++/LaTeX не затрагиваются.
- Инструменты: `validate_paper_match.py` не изменён.

**Подводные камни:** п. 8 (на исторических заметках могут быть `[WARN]` по `UNCOVERED_EQ`/`FIG_NUMBER_UNMARKED` – допустимо без `--strict`, главное 0 `[ERROR]` и `rc=0`; в Шаге 9 проверить и откалибровать при необходимости).  
**Зависимости:** Требует: Шаг 2. Блокирует: Шаг 9.  
**Оценка:** ~310 строк, ~20 минут.

---

### Шаг 4: Обновить `.agents/skills/review-paper/SKILL.md` (P0 + P1)

**Цель:** Встроить обязательное чтение `page_image` по `suspect_pages`, прединдексацию `extract_structure.py`, запуск `check_note_coverage.py`, модульные профили `source_type`, чистку доменных остатков, порог `< 6` с логом исключений и раздельную квоту глоссария.  
**Файлы:** `.agents/skills/review-paper/SKILL.md`  
**Охват / Место / Label:** Фаза 1 (L50–66), Фаза 4 (L103–122), Фаза 5 (L125–131), Фаза 6 (L133–146), Фаза 8 (L169–175), Фаза 9 (L177–188)

**Контекст:**
Текущий `review-paper/SKILL.md` не требует `page_image`, не вызывает `extract_structure.py` / `check_note_coverage.py`, не содержит профилей типов источников, содержит фразу `по кинетике, свойствам, пористости` (L138), не задаёт порог `< 6` для автосоздания кратких заметок и смешивает квоту терминов и оборотов (L178).
- Первоисточник / Эталон: GitHub `#114`, `vault/issues/tool-005/00-draft.md`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5.

**Что сделать:**
1. В Фазе 1 добавить обязательный запуск `extract_structure.py` после `extract_text.py` и правило чтения `page_image` (`MediaResolution: "high"`): все страницы при $N \le 15$, минимум `suspect_pages` при $N > 15$, с оговоркой, что отсутствие предупреждения `extract_text.py` не гарантирует целостность inline-формул.
2. В Фазе 4 добавить ссылку на профили `source_type` (`experiment`, `correlation`, `analytical`, `numerical`, `inproceedings`, `report`/`spec`, плюс `review`, `book`/`thesis`) и новые обязательные элементы (`## Coverage`, карточки формул, эпистемическая маркировка чисел, два списка допущений, внутренняя согласованность, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, единичный глагол в `Направление N:`).
3. В Фазе 5 расширить поиск проектных пересечений с `vault/knowledge/literature/` на `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/math/*.md`, `vault/knowledge/physics-to-code/*.md`, `vault/issues/*/00-draft.md` (через `check_note_coverage.py --project-scan`).
4. В Фазе 6 заменить `по кинетике, свойствам, пористости` на профиль пласта/скважины, унифицировать порог `< 6` кратких заметок с `review-after` и обязать вести лог исключённых ссылок (`## Excluded references` / `## Исключённые ссылки`).
5. В Фазе 8 добавить запуск `check_note_coverage.py --note "<Имя заметки>" --project-scan`.
6. В Фазе 9 разделить квоту для `glossary.md`: минимум 3 термина + 1–2 устойчивых оборота (`collocations`, если они присутствуют в статье).

**Изменения:**
Было (Фаза 1, п. 3–4):
```markdown
3. **Извлечение текста и метаданных на диск:**
   Извлечение текста с разделителями `=== стр. N ===` и генерация `meta.txt` (с очисткой `\x00`) производятся в одну команду скриптом:
   ```powershell
   python .agents/scripts/extract_text.py --pdf "refs/<файл>.pdf" --out-dir "vault/knowledge/literature/full text/<Имя заметки>" --note "vault/knowledge/literature/<Имя заметки>.md"
   ```
   Скрипт автоматически валидирует непустоту текстового слоя (защита от сканов без OCR), сохраняет структуру страниц и формирует канонический `meta.txt`.
4. **Сбор полных выходных данных:**
```
Стало:
```markdown
3. **Извлечение текста, метаданных и карты структуры на диск:**
   Извлечение текста с разделителями `=== стр. N ===`, генерация `meta.txt` (с очисткой `\x00`) и детерминированная инвентаризация разделов, формул, таблиц, рисунков, `Appendix`, оценки числа ссылок и `suspect_pages` выполняются двумя командами:
   ```powershell
   python .agents/scripts/extract_text.py --pdf "refs/<файл>.pdf" --out-dir "vault/knowledge/literature/full text/<Имя заметки>" --note "vault/knowledge/literature/<Имя заметки>.md"
   python .agents/scripts/extract_structure.py --full-text-dir "vault/knowledge/literature/full text/<Имя заметки>"
   ```
   `extract_text.py` проверяет непустоту текстового слоя и OCR-эвристики; отсутствие предупреждения в `meta.txt` **не гарантирует** целостность inline-формул.
4. **Обязательное визуальное чтение `page_image` (`MediaResolution: "high"`):**
   - Для публикаций объёмом $N \le 15$ стр. визуально просмотреть **все страницы** через `read_file` с `ContentLayers: ["page_image"]` и `MediaResolution: "high"`.
   - Для публикаций объёмом $N > 15$ стр. обязательно просмотреть минимум все страницы из списка `suspect_pages` (`inventory.md` / `structure.json`): страницы с формулами, таблицами, графиками, `Appendix` и признаками OCR-искажений.
   - Сверять знаки, коэффициенты, степени, индексы, подписи графиков и таблицы строго по изображению страницы, а не по сырому OCR-слою.
5. **Сбор полных выходных данных:**
```

*(Дополнительно в этом же шаге выполнить 4 локальные правки в Фазах 4–9:)*
Было (Фаза 4, п. 3, `Задача` – `Значение для проекта` и `Замечания`):
```markdown
   - **Задача (`## Задача` / `## Problem`):** геометрия, уравнения процессов переноса, граничные и начальные условия.
     - **Для экспериментальных и расчётно-серийных работ (обязательно):**
       1. *Фиксированные условия отдельного опыта/прогона:* геометрия, граничные условия, ориентация, свойства рабочей среды, методика измерений.
       2. *Межопытное варьирование параметров:* систематический разбор варьируемых величин и безразмерных критериев между сериями.
   - **Метод (`## Метод` / `## Method`):** подход к решению, ключевые формулы с точными номерами из первоисточника.
   - **Результаты (`## Результаты` / `## Results`):** конкретные количественные данные, диапазоны условий, экспериментальные кривые, сопоставление с моделями.
   - **Параметры модели (`## Параметры модели` / `## Model Parameters`):** таблица параметров с сопоставлением с нашей нотацией. Если физических констант нет – секция удаляется.
   - **Замечания (`## Замечания` / `## Remarks`):** критический анализ ограничений, допущений модели, масштабируемости. Без комплиментов и похвалы.
     - **Для работ по устойчивости, корреляциям и экспериментам (обязательно):**
       1. *Физическая природа смены режима / течения:* механизм наблюдаемого перехода между режимами и границами применимости корреляции.
       2. *Проверка артефактов модельной редукции и граничных условий:* влияние упрощения размерности, линеаризации или игнорирования физических эффектов.
   - **Значение для проекта (`## Значение для проекта` / `## Relevance to Project`):** связь с моделями (`LowCompressible`, `GasProducer`), задачами `plans-2027/`, польза для валидации (кейсы `VAL`), обязательная каноническая строка привязки к направлениям проекта (`Направление N (LC/GP/plans-2027): подтверждает / уточняет / ставит под вопрос – ...`) **строго на русском языке** даже в англоязычных карточках.
```
Стало:
```markdown
   - **Frontmatter (модульное ядро + опциональные поля):** кроме библиографических полей, для новых расширенных заметок задаются `bibkey` (строго `AuthorYear` или `AuthorYear_Keyword`), `source_type` (строка или список из `experiment`, `correlation`, `analytical`, `numerical`, `inproceedings`, `report`, `spec`, `review`, `book`, `thesis`), `depth: full | targeted | survey-map` и `val_ready: yes | partial | no`. Обязательные требования каждого `source_type` приведены в [references/checklists.md](./references/checklists.md) §2.1.
   - **Задача (`## Задача` / `## Problem`):** геометрия, определяющие уравнения, граничные и начальные условия, плюс два отдельных списка допущений: *явно заявленные авторами* и *неявные/неуказанные* (изотермичность, постоянные $\rho, \mu$, отсутствие проскальзывания, стационарность и др.). Для экспериментальных и расчётно-серийных работ обязательно разделять фиксированные условия опыта и межопытное варьирование параметров.
   - **Метод (`## Метод` / `## Method`):** подход к решению и **карточки ключевых формул** (точный номер и страница PDF, смысл символов, размерность/единицы, допущения вывода и область применимости, пределы/сингулярности).
   - **Результаты (`## Результаты` / `## Results`):** количественные данные, диапазоны условий, сопоставление с моделями/опытами. Каждое ключевое число сопровождается **эпистемической меткой**: `из текста/таблицы` (точное значение), `оценено по рис. N` / `visual estimate from Fig. N`, `пересчитано` (derived) или `неясно/противоречие`.
   - **Параметры модели (`## Параметры модели` / `## Model Parameters`):** таблица параметров с сопоставлением с нотацией проекта и подразделом `Notation and normalization conflicts` (явное перечисление коллизий с `glossary.md` и `models-and-notation.md`, например $\lambda$, $\Phi$, $f_D$ vs $f_F$).
   - **Замечания (`## Замечания` / `## Remarks`):** критический анализ ограничений без комплиментов и похвалы; обязательные подблоки: (1) проверка внутренней согласованности (размерности, знаки, ГУ, сверка «текст ↔ таблица ↔ график ↔ подпись», опечатки первоисточника); (2) `Missing data / reproducibility for VAL-*` (несообщённые свойства флюида, $P/T$, сырые табличные точки, погрешности, число прогонов); (3) физическая природа смены режимов и артефакты редукции.
   - **Матрица покрытия (`## Покрытие` / `## Coverage`):** компактная таблица `Sections / Eqs. / Tables / Figs. / Appendix / Nomenclature / References` по `inventory.md` со статусами `разобрано / кратко упомянуто / пропущено (причина)`.
   - **Значение для проекта (`## Значение для проекта` / `## Relevance to Project`):** связь с `LowCompressible`, `GasProducer`, `plans-2027/`, `VAL-*` и каноническая строка привязки со **строго одним глаголом** (`подтверждает` либо `уточняет` либо `ставит под вопрос`, без двойных связок) **строго на русском языке** даже в англоязычных карточках.
```

Было (Фаза 5, п. 2):
```markdown
2. **Секция «Цитируется в» / «Cited in» (автоматическая взаимность):** проверить существующие заметки vault. Если они упоминают данную работу, добавить обратные wiki-ссылки.
```
Стало:
```markdown
2. **Секция «Цитируется в» / «Cited in» (автоматическая взаимность) и проектный поиск:** проверить существующие заметки vault, а также выполнить детерминированный поиск упоминаний по `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/math/*.md`, `vault/knowledge/physics-to-code/*.md` и `vault/issues/*/00-draft.md` командой `python .agents/scripts/check_note_coverage.py --note "<Имя заметки>" --project-scan`. Внешние документы и теоретические заметки фиксируются в `## См. также` / `## See also`, а активные черновики при вердикте `ставит под вопрос` отражаются в стоп-точке `review-after`.
```

Было (Фаза 6, п. 2–3):
```markdown
   - **Категория B (экспериментальные):** фактические данные по кинетике, свойствам, пористости (потенциальные VAL-кейсы).
   - **Категория C (обзорные/справочные):** фундаментальные обзоры, свойства веществ и сред.
   *(Исключить чисто технические ссылки и работы без содержательного контекста).*
3. Для отобранных работ, **если заметки на них ещё нет в `vault/knowledge/literature/`**:
   - Создать краткую заметку по шаблону [references/templates.md](./references/templates.md) §2 (на языке цитируемой работы: русские $\to$ §2.1, иностранные $\to$ §2.2).
   - Аннотация формулируется строго по контексту упоминания в разбираемой статье (домысливать запрещено).
   - Добавить строку в алфавитный индекс `vault/knowledge/literature/cited-references.md` по шаблону §3.2 (описание темы всегда на русском языке!).
```
Стало:
```markdown
   - **Категория B (экспериментальные):** фактические данные по фильтрации, многофазному течению в стволе, свойствам флюидов и пород, теплопереносу и режимам скважин (потенциальные VAL-кейсы).
   - **Категория C (обзорные/справочные):** фундаментальные обзоры, монографии, корреляции и базы свойств флюидов/пород.
   *(Исключить чисто технические ссылки и работы без содержательного контекста; каждую сознательно пропущенную значимую ссылку зафиксировать в секции `## Исключённые ссылки` / `## Excluded references` с причиной: `passing mention` / `tool/standard` / `companion thesis` / `no context`).*
3. **Порог автоматического заведения кратких заметок (`< 6`, унифицирован с `review-after`):**
   - Если новых кандидатов (A/B/C), отсутствующих в `vault/knowledge/literature/`, строго **менее 6** ($N < 6$), создать краткие заметки по шаблону [references/templates.md](./references/templates.md) §2 (на языке цитируемой работы, строго из контекста цитирования) и внести их в `vault/knowledge/literature/cited-references.md` по §3.2 (описание на русском языке).
   - Если кандидатов $\ge 6$, **не** создавать их молча – вывести таблицу кандидатов на подтверждение пользователю в итоговом отчёте / стоп-точке `review-after`.
```

Было (Фаза 8, п. 5):
```markdown
5. Запустить обязательную пару аппаратных валидаторов (6 инвариантов реестров, включая скан `U+2014` по всему `vault/` и проверку ссылок в `knowledge/math`, `knowledge/physics-to-code`, `atlas` через `passport.json`, плюс PDF-First сверка):
   ```powershell
   python .agents/scripts/check_registries.py --note "<Имя заметки>"
   python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
   ```
   При коде возврата `1` устранить все выявленные ошибки до завершения обзора.
```
Стало:
```markdown
5. Запустить обязательную тройку аппаратных валидаторов (6 инвариантов реестров, PDF-First сверка и аудит полноты/покрытия):
   ```powershell
   python .agents/scripts/check_registries.py --note "<Имя заметки>"
   python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
   python .agents/scripts/check_note_coverage.py --note "<Имя заметки>" --project-scan
   ```
   При коде возврата `1` устранить все выявленные ошибки до завершения обзора; предупреждения `[WARN]` от `check_note_coverage.py` разобрать и либо закрыть, либо зафиксировать как открытые вопросы для `/review-after`.
```

Было (Фаза 9, п. 1):
```markdown
1. **Обязательное извлечение (минимум 3–5 позиций для англоязычных статей):** при анализе англоязычного первоисточника зафиксировать ключевые термины предметной области и устойчивые академические обороты (`collocations`), важные для написания рукописей на английском языке.
```
Стало:
```markdown
1. **Раздельная квота извлечения (для англоязычных статей):** зафиксировать минимум **3 термина** предметной области и дополнительно **1–2 устойчивых академических оборота (`collocations`)**, если они встречаются в тексте статьи (в столбце `Пояснение` для оборотов ставить пометку `устойчивый оборот` / `collocation`, чтобы `check_note_coverage.py` считал их отдельно).
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/review-paper/SKILL.md" -Pattern "кинет|U\+2014"` → проверка отсутствия `кинет` и реального символа `U+2014`; проверка наличия `extract_structure.py`, `check_note_coverage.py`, `suspect_pages`, `source_type`, `< 6`.
- Регресс: `не нужен` – правка Markdown-инструкции.

**Подводные камни:** п. 8 (сохранить единый `BibKey` `AuthorYear` / `AuthorYear_Keyword` и нумерацию фаз `review-paper`).  
**Зависимости:** Требует: Шаги 2, 3. Блокирует: Шаг 9.  
**Оценка:** ~55 строк правок, ~10 минут.

---

### Шаг 5: Обновить `.agents/skills/review-paper/references/checklists.md` (P0 + P1)

**Цель:** Добавить справочник профилей `source_type` (6 базовых + 2 кратких), матрицу `## Coverage`, правила карточек формул, эпистемических меток, двух списков допущений, внутренней согласованности, `Missing data for VAL-*`, `Notation conflicts` и команды `extract_structure.py` / `check_note_coverage.py`.  
**Файлы:** `.agents/skills/review-paper/references/checklists.md`  
**Охват / Место / Label:** §2 (добавить §2.1 с таблицей профилей `source_type`), §3 (чек-лист полноты), §5 (команды скриптов), §6 (раздельная квота глоссария)

**Контекст:**
Сейчас `checklists.md` содержит только общий чеклист без специализации по жанру источника, без обязательной проверки `page_image` и без команд новых скриптов.
- Первоисточник / Эталон: GitHub `#114`, `vault/issues/tool-005/00-draft.md`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5.

**Что сделать:**
1. Добавить подраздел `## 2.1. Модульные профили типов источников (source_type)` со всеми 6 базовыми профилями (`experiment`, `correlation`, `analytical`, `numerical`, `inproceedings`, `report`/`spec`) и краткими правилами для `review`, `book`/`thesis`.
2. Обновить таблицу §3: добавить строки `Полнота покрытия (## Coverage)`, `Эпистемические метки чисел`, `Карточки ключевых формул`, `Допущения (явные и неявные)`, `Внутренняя согласованность и VAL-*`, `Конфликты нотации`, `Единичный глагол привязки` и `Исключённые ссылки`.
3. В §5 добавить команды `extract_structure.py` и `check_note_coverage.py --note ... --project-scan`.
4. В §6 явно зафиксировать раздельную квоту: минимум 3 термина + 1–2 `collocations` с маркером `устойчивый оборот` в столбце `Пояснение`.

**Изменения:**
Было (конец §2, строка 35):
```markdown
| **Глоссарий** | `vault/knowledge/glossary.md` | Проверка устоявшихся терминов и выявление новых англоязычных оборотов. |

---

## 3. Канонический чеклист полноты заметки
```
Стало:
```markdown
| **Глоссарий** | `vault/knowledge/glossary.md` | Проверка устоявшихся терминов и выявление новых англоязычных оборотов. |

---

## 2.1. Модульные профили типов источников (`source_type`)

К единому ядру заметки подключается вкладыш по полю `source_type` (допускается список, например `[experiment, correlation]`):

| `source_type` | Что обязательно извлечь сверх базового ядра |
|---|---|
| `experiment` | Схема стенда, геометрия/шероховатость/перфорация, фиксированные условия опыта vs матрица варьирования, приборы и протокол контроля, погрешности ($\pm\delta$) и повторяемость, рабочие флюиды и **несообщённые** свойства ($T, P, \rho, \mu, \sigma$), доступность сырых точек vs только графики |
| `correlation` | Точная явная/неявная форма со всеми константами и единицами (field vs SI), база калибровки и границы ($\mathrm{Re}, \varepsilon/D, \theta, P, T$), метрики точности (bias/RMSE/AAD/max) и train/test, асимптотики ($\mathrm{Re}\to 0,\infty$, $\theta=0,\pm 90^\circ$), монотонность и гладкость (для Ньютона в `GasProducer`) |
| `analytical` | Исходные PDE/ODE и безразмерные группы ($\epsilon \ll 1$), цепочка допущений (**какие слагаемые отброшены** и когда они возвращаются), промежуточные и итоговые формулы, сингулярности/ветвления/обращение (Лаплас, Стеффест), предельные переходы для `VAL-*` |
| `numerical` | Замкнутая система и законы замыкания (EOS, источники), тип/разрешение/сгущение сетки, порядок дискретизации по $x, t$ и upwind/implicit/splitting, линейный/нелинейный решатель (допуск Ньютона, якобиан, релаксация, шаг по времени), сходимость по сетке/времени, ошибки балансов массы и энергии, сравнение с эталоном |
| `inproceedings` | Статус рецензирования (SPE/OTC/EAGE), проверка более поздней журнальной версии (`companion paper`), контроль field units и усечённых приложений |
| `report` / `spec` | Статус (черновик, стандарт, ТЗ, мануал симулятора), версия/дата/организация, что зафиксировано как контракт без вывода, расхождения с публикациями; явная пометка, что внутренний отчёт **не** является независимым эталоном `VAL-*` без внешней сверки |
| `review` *(кратко)* | Не пересказывать как одну модель: матрица сравнения методов/корреляций (диапазоны, ошибки, плюсы/минусы, выбор авторов), открытые проблемы и шорт-лист первоисточников для отдельного `/review-paper` |
| `book` / `thesis` *(кратко)* | Дерево глав и согласованный срез (`read:`), локальная таблица обозначений (символы меняются между главами), проверка дублирующей журнальной статьи того же автора (пример `Su 1996`) |

---

## 3. Канонический чеклист полноты заметки
```

*(Также в §3 добавить строки после `Frontmatter` / `Замечания`, в §5 добавить `extract_structure.py` и `check_note_coverage.py`, в §6 уточнить раздельную квоту:)*
Было (§3, строки 49–53):
```markdown
| **Метод** | Описан математический/численный аппарат, приведены конкретные ключевые формулы с номерами из статьи. |
| **Результаты** | Приведены числовые диапазоны условий, параметров, сопоставление расчёта с экспериментом (без пустых фраз «были получены результаты»). |
| **Параметры модели** | При наличии числовых характеристик заполнена таблица соответствия нотаций. Если статья сугубо качественная – секция обоснованно опущена. |
| **Замечания** | Дан глубокий критический анализ: границы применимости, допущения модели, размерность, учет сжимаемости/неоднородности. Без панегириков. |
| **Значение для проекта** | Чётко названы разделы/модули и задачи. Поставлены wiki-ссылки на релевантные наработки и направления проекта. |
```
Стало:
```markdown
| **Метод и карточки формул** | Описан аппарат; для каждой ключевой формулы указаны номер и страница, смысл символов, размерность/единицы, допущения и диапазон, пределы/сингулярности. |
| **Результаты и метки чисел** | Приведены числовые диапазоны и сопоставления; каждое число имеет эпистемическую метку (`из текста/таблицы`, `оценено по рис. N`, `пересчитано`, `неясно/противоречие`). |
| **Параметры модели и нотация** | Таблица соответствия нотаций + блок `Notation and normalization conflicts` (коллизии с `glossary.md` и `models-and-notation.md`). |
| **Замечания и `VAL-*`** | Критический анализ без хвалебных фраз; два списка допущений (явные vs неявные); внутренняя согласованность («текст ↔ таблица ↔ график ↔ подпись», размерности, знаки, опечатки); `Missing data / reproducibility for VAL-*`. |
| **Покрытие (`## Coverage`)** | Матрица `Sections / Eqs. / Tables / Figs. / Appendix / Nomenclature / References` по `inventory.md` со статусами `разобрано / кратко упомянуто / пропущено (причина)`. |
| **Исключённые ссылки** | Сознательно пропущенные источники перечислены в `## Исключённые ссылки` / `## Excluded references` с причиной (`passing mention`, `tool/standard`, `companion thesis`, `no context`). |
| **Значение для проекта** | Чётко названы разделы/модули и задачи; в строке `Направление N:` ровно **один** глагол (`подтверждает` / `уточняет` / `ставит под вопрос`). |
```

Было (§5, строки 78–83):
```powershell
python .agents/scripts/extract_text.py --pdf "refs/<файл>.pdf" --out-dir "vault/knowledge/literature/full text/<Имя заметки>" --note "vault/knowledge/literature/<Имя заметки>.md"
python .agents/scripts/check_registries.py --note "<Имя заметки>"
python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
python .agents/scripts/verify_bib.py biblio/external.bib --keys <BibKey>
```
Стало:
```powershell
python .agents/scripts/extract_text.py --pdf "refs/<файл>.pdf" --out-dir "vault/knowledge/literature/full text/<Имя заметки>" --note "vault/knowledge/literature/<Имя заметки>.md"
python .agents/scripts/extract_structure.py --full-text-dir "vault/knowledge/literature/full text/<Имя заметки>"
python .agents/scripts/check_registries.py --note "<Имя заметки>"
python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
python .agents/scripts/check_note_coverage.py --note "<Имя заметки>" --project-scan
python .agents/scripts/verify_bib.py biblio/external.bib --keys <BibKey>
```

Было (§6, строки 111–123):
```markdown
1. **Термины (физика, механика, математика):**
   - Понятие на русском языке (как принято в русскоязычной литературе).
   - Английский термин (в точности как употреблен в статье).
   - Синонимы, признанные нежелательными или устаревшими (если обсуждается в статье).
   - Пояснение: `<AuthorYear> с. <N>; предложено`.
2. **Устойчивые научные обороты (collocations):**
   - Типовые фразы («in the limit of…», «up to terms of order…», «taking into account…»).
   - Избегать буквализмов и русизмов (запрет предлогов перед which: `with which`, `in which`).
   - Пояснение: `<AuthorYear> с. <N>; предложено`.
```
Стало:
```markdown
1. **Термины (физика, механика, математика; минимум 3 для англоязычной статьи):**
   - Понятие на русском языке (как принято в русскоязычной литературе).
   - Английский термин (в точности как употреблен в статье).
   - Синонимы, признанные нежелательными или устаревшими (если обсуждается в статье).
   - Пояснение: `<AuthorYear> с. <N>; предложено`.
2. **Устойчивые научные обороты (collocations; дополнительно 1–2 при наличии в статье):**
   - Типовые фразы («in the limit of…», «up to terms of order…», «taking into account…»).
   - Избегать буквализмов и русизмов (запрет предлогов перед which: `with which`, `in which`).
   - Пояснение: `<AuthorYear> с. <N>; устойчивый оборот; предложено`.
```

**Проверка после шага:**
- Профильная проверка: проверить наличие `source_type`, `extract_structure.py`, `check_note_coverage.py`, `## Coverage`, `устойчивый оборот` и отсутствие `U+2014`.
- Регресс: `не нужен`.

**Подводные камни:** п. 8 (согласованность терминов с `check_note_coverage.py`: маркер `устойчивый оборот` распознаётся `COLLOC_MARKER_RE`).  
**Зависимости:** Требует: Шаг 4. Блокирует: Шаг 9.  
**Оценка:** ~50 строк правок, ~10 минут.

---

### Шаг 6: Обновить модульные шаблоны в `.agents/skills/review-paper/references/templates.md`

**Цель:** Синхронизировать RU/EN шаблоны расширенных заметок с новыми опциональными полями frontmatter, `## Coverage`, карточками формул, эпистемическими метками, двумя списками допущений, внутренней согласованностью, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, логом исключённых ссылок и BibTeX-типами `@inproceedings` / `@techreport`.  
**Файлы:** `.agents/skills/review-paper/references/templates.md`  
**Охват / Место / Label:** §1.1 (RU), §1.2 (EN), §4 (добавить §4.5 `@inproceedings` и §4.6 `@techreport`), §5.2 (`устойчивый оборот`)

**Контекст:**
Текущие шаблоны в `templates.md` не содержат полей `bibkey`, `source_type`, `depth`, `val_ready`, секции `## Coverage` / `## Покрытие` (при том, что в `Beggs Brill 1973` уже есть `## Verification Pages`), лога исключённых ссылок и шаблонов BibTeX `@techreport` / `@inproceedings` (при том, что `Gumenyuk2024_PVT` уже оформлен как `@techreport`).
- Первоисточник / Эталон: GitHub `#114`, `biblio/external.bib`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5.

**Что сделать:**
1. В §1.1 (RU) и §1.2 (EN) добавить поля frontmatter `bibkey`, `source_type`, `depth`, `val_ready` (с пометкой, что для старых заметок они опциональны без `--strict`).
2. В §1.1 и §1.2 уточнить подблоки внутри `Задача`/`Problem` (явные и неявные допущения), `Метод`/`Method` (карточка ключевой формулы), `Результаты`/`Results` (эпистемические метки), `Параметры модели`/`Model Parameters` (конфликты нотации), `Замечания`/`Remarks` (внутренняя согласованность и `Missing data / reproducibility for VAL-*`), добавить `## Покрытие` / `## Coverage`, `## Исключённые ссылки` / `## Excluded references` и пометку про строго один глагол в `Направление N:`.
3. В §4 добавить шаблоны `@inproceedings` (§4.5) и `@techreport` (§4.6).
4. В §5.2 добавить маркер `устойчивый оборот` в `Пояснение`.

**Изменения:**
Было (§1.1 frontmatter):
```markdown
status: расширенная
chapters: [N, M]
read: 1–N из N
---
```
Стало:
```markdown
bibkey: AuthorYear
source_type: experiment
depth: full
val_ready: partial
status: расширенная
chapters: [N, M]
read: 1–N из N
---
```

Было (§1.1, `## Задача` – `## Значение для проекта`):
```markdown
## Задача

Постановка задачи, геометрия области/канала, физические допущения, граничные и начальные условия, система уравнений. Для экспериментальных работ – свойства рабочих сред и матрица опытов.

## Метод

Подход к решению (аналитический, численный, асимптотический), ключевые уравнения с номерами из первоисточника, алгоритм идентификации параметров.

## Результаты

Количественные данные, диапазоны условий и параметров, сопоставление с эталонами/экспериментом, ключевые зависимости и графики первоисточника.

## Параметры модели

(Заполнить таблицу при наличии числовых данных или безразмерных групп. Если статья сугубо качественная и числовых наборов нет – удалить секцию).

| Параметр | Обозначение в статье | Значение | Единицы | Наше обозначение | Примечание |
|---|---|---|---|---|---|
| | | | | | |

## Замечания

Критический анализ: область применимости, допущения, тонкости масштабирования, несоответствия другим работам, физические ограничения.

## Значение для проекта
```
Стало:
```markdown
## Задача

Постановка задачи, геометрия области/канала, граничные и начальные условия, система уравнений. (Добавить пункты профильного вкладыша `source_type` из `checklists.md` §2.1).

- **Явные допущения (заявлены авторами):** …
- **Неявные допущения (не оговорены в тексте):** …

## Метод

Подход к решению (аналитический, численный, асимптотический), алгоритм идентификации параметров. Для каждой ключевой формулы заполнить карточку:

| № (стр.) | Смысл символов | Размерность / единицы | Допущения и диапазон | Пределы / сингулярности |
|---|---|---|---|---|
| (N) (с. M) | … | … | … | … |

## Результаты

Количественные данные, диапазоны условий и параметров, сопоставление с эталонами/экспериментом. Каждое ключевое число помечать: `[из текста/таблицы]`, `[оценено по рис. N]`, `[пересчитано]` или `[неясно/противоречие]`.

## Параметры модели

(Заполнить таблицу при наличии числовых данных или безразмерных групп. Если статья сугубо качественная и числовых наборов нет – удалить секцию).

| Параметр | Обозначение в статье | Значение | Единицы | Наше обозначение | Примечание |
|---|---|---|---|---|---|
| | | | | | |

- **Конфликты нотации и нормировки (`Notation conflicts`):** (перечислить коллизии с `glossary.md` и `models-and-notation.md` или `–`).

## Замечания

Критический анализ: область применимости, тонкости масштабирования, несоответствия другим работам, физические ограничения. Без хвалебных оценок.

- **Внутренняя согласованность:** проверка размерностей, знаков, граничных условий, сверка «текст ↔ таблица ↔ график ↔ подпись», найденные опечатки первоисточника.
- **Недостающие данные для воспроизведения (`Missing data / reproducibility for VAL-*`):** (свойства флюида, $P/T$, сырые табличные точки, погрешности, число прогонов).

## Покрытие

| Элемент | Диапазон / список в PDF | Статус (`разобрано / кратко / пропущено`) | Причина / примечание |
|---|---|---|---|
| Разделы | | | |
| Уравнения | | | |
| Таблицы | | | |
| Рисунки | | | |
| Приложения (`Appendix`) | | | |
| Обозначения (`Nomenclature`) | | | |
| Список литературы | | | |

## Значение для проекта
```

*(Аналогично обновить §1.1 перед `## См. также`, добавив `## Исключённые ссылки`, и §1.2 (EN) с английскими заголовками `## Coverage`, `## Excluded references`, `bibkey`/`source_type`/`depth`/`val_ready` и строкой `Notation conflicts` / `Missing data / reproducibility for VAL-*`.)*

Было (§1.2 frontmatter и `## Relevance to Project`):
```markdown
status: расширенная
chapters: [N, M]
read: 1–N of N
---
```
Стало:
```markdown
bibkey: AuthorYear
source_type: experiment
depth: full
val_ready: partial
status: расширенная
chapters: [N, M]
read: 1–N of N
---
```

Было (§1.2, `## Problem` – `## Relevance to Project`):
```markdown
## Problem

Mathematical and physical formulation, governing equations of fluid flow and heat transfer, wellbore/reservoir assumptions, boundary and initial conditions.

## Method

Solution approach (analytical, numerical, asymptotic limit), key equations with exact equation numbers from the original paper, optimization or fitting algorithms.

## Results

Quantitative findings, operating conditions, dimensionless parameter ranges, comparison with benchmark models or experiments.

## Model Parameters

(Fill in if the paper reports experimental or fitted parameters. Remove this section if the paper is purely qualitative without specific numerical parameter sets).

| Parameter | Symbol in paper | Value | Units | Project notation | Note |
|---|---|---|---|---|---|
| | | | | | |

## Remarks

Critical analysis: model limitations, validity range, structural assumptions, consistency with physical and mathematical constraints.

## Relevance to Project

Direct significance for project modules, tasks, and validation. Identification of usable experimental data, benchmarks for model validation, links to project notes (`vault/00-home/текущие приоритеты.md`, `vault/atlas/`, `.agents/project/models-and-notation.md`).

- **Relation to Project Priority/Task N:** Направление N: подтверждает / уточняет / ставит под вопрос – <конкретный физический механизм, экспериментальные точки или уравнения с опорой на данные статьи>. *(Обязательное правило: формулировка привязки оформляется строго на русском языке).*
```
Стало:
```markdown
## Problem

Mathematical and physical formulation, governing equations of fluid flow and heat transfer, boundary and initial conditions. (Add required items from the `source_type` profile in `checklists.md` §2.1).

- **Explicit assumptions (stated by authors):** …
- **Implicit assumptions (unstated):** …

## Method

Solution approach (analytical, numerical, asymptotic limit), optimization or fitting algorithms. Key equation cards:

| Eq. (p.) | Symbol meaning | Dimensions / units | Assumptions and valid range | Limits / singularities |
|---|---|---|---|---|
| (N) (p. M) | … | … | … | … |

## Results

Quantitative findings, operating conditions, dimensionless parameter ranges, comparison with benchmark models or experiments. Tag key numbers as `[reported]`, `[visual estimate from Fig. N]`, `[derived]`, or `[unverified/ambiguous]`.

## Model Parameters

(Fill in if the paper reports experimental or fitted parameters. Remove this section if the paper is purely qualitative without specific numerical parameter sets).

| Parameter | Symbol in paper | Value | Units | Project notation | Note |
|---|---|---|---|---|---|
| | | | | | |

- **Notation and normalization conflicts:** (list collisions with `glossary.md` and `models-and-notation.md`, or `–`).

## Remarks

Critical analysis: model limitations, validity range, consistency with physical and mathematical constraints. No praise.

- **Internal consistency and anomalies:** dimensional, sign, and BC checks; text ↔ table ↔ plot ↔ caption reconciliation; source errata.
- **Missing data / reproducibility for VAL-*:** (unstated fluid properties, $P/T$, raw data tables, measurement uncertainty, run counts).

## Coverage

| Element | Range / list in PDF | Status (`covered / summarized / skipped`) | Reason / note |
|---|---|---|---|
| Sections | | | |
| Equations | | | |
| Tables | | | |
| Figures | | | |
| Appendix | | | |
| Nomenclature | | | |
| References | | | |

## Excluded references

- Author Year – reason (`passing mention` / `tool/standard` / `companion thesis` / `no context`).

## Relevance to Project

Direct significance for project modules, tasks, and validation. Identification of usable experimental data, benchmarks for model validation, links to project notes (`vault/00-home/текущие приоритеты.md`, `vault/atlas/`, `.agents/project/models-and-notation.md`).

- **Relation to Project Priority/Task N:** Направление N: <ровно один глагол: подтверждает | уточняет | ставит под вопрос> – <конкретный физический механизм, экспериментальные точки или уравнения с опорой на данные статьи>. *(Обязательное правило: строго на русском языке и строго один глагол).*
```

*(Также в §1.1 перед `## См. также` добавить блок `## Исключённые ссылки`:)*
Было (§1.1, конец `## Ссылается на`):
```markdown
## Ссылается на

- [[ссылка на другую работу из vault]]

## См. также
```
Стало:
```markdown
## Ссылается на

- [[ссылка на другую работу из vault]]

## Исключённые ссылки

- Автор Год – причина (`passing mention` / `tool/standard` / `companion thesis` / `no context`).

## См. также
```

*(В §4 после §4.4 `@phdthesis` добавить:)*
Было:
```markdown
### 4.4. Диссертация (`@phdthesis`)
```bibtex
@phdthesis{AuthorYear,
  author    = {Author, First},
  title     = {{Title of Thesis}},
  school    = {University or Academic Institution},
  year      = {YYYY},
  address   = {City}
}
```

---

## 5. Шаблоны пополнения глоссария (`vault/knowledge/glossary.md`)
```
Стало:
```markdown
### 4.4. Диссертация (`@phdthesis`)
```bibtex
@phdthesis{AuthorYear,
  author    = {Author, First},
  title     = {{Title of Thesis}},
  school    = {University or Academic Institution},
  year      = {YYYY},
  address   = {City}
}
```

### 4.5. Конференционный доклад (`@inproceedings`)
```bibtex
@inproceedings{AuthorYear,
  author    = {Author, First and Author, Second},
  title     = {{Title of the Conference Paper}},
  booktitle = {{Proceedings / Conference Name}},
  year      = {YYYY},
  pages     = {firstpage--lastpage},
  doi       = {10.xxxx/xxxxx}
}
```

### 4.6. Технический отчёт / спецификация (`@techreport`)
```bibtex
@techreport{AuthorYear_Tag,
  author      = {Author, First},
  title       = {{Title of the Technical Report}},
  institution = {Organization Name},
  year        = {YYYY},
  number      = {report number (if any)}
}
```

---

## 5. Шаблоны пополнения глоссария (`vault/knowledge/glossary.md`)
```

Было (§5.2):
```markdown
| <смысл на русском> | <английский оборот из статьи> | <калька/нежелательный оборот> | | <BibKey> с. <стр. PDF>; предложено |
```
Стало:
```markdown
| <смысл на русском> | <английский оборот из статьи> | <калька/нежелательный оборот> | | <BibKey> с. <стр. PDF>; устойчивый оборот; предложено |
```

**Проверка после шага:**
- Профильная проверка: убедиться в отсутствии `U+2014`, наличии `## Coverage`, `## Покрытие`, `## Excluded references`, `## Исключённые ссылки`, `@inproceedings`, `@techreport`, `устойчивый оборот`.
- Регресс: `не нужен`.

**Подводные камни:** п. 8 (сохранить обратную совместимость заголовков для `check_registries.py`: обязательные секции `Problem`, `Method`, `Results`, `Remarks`, `Relevance to Project` и их русские аналоги не переименовываются!).  
**Зависимости:** Требует: Шаг 5. Блокирует: Шаг 9.  
**Оценка:** ~90 строк правок, ~15 минут.

---

### Шаг 7: Обновить `.agents/skills/review-after/SKILL.md` (P0 + P1)

**Цель:** Закрыть ложный автокоммит в Фазе 9 жёсткими содержательными триггерами стоп-точки, добавить проверку `extract_structure.py` + `check_note_coverage.py`, сверку «текст ↔ таблица ↔ график ↔ подпись», проверку активных `00-draft.md`/`math/`/`reports/*.tex` в Фазе 6, раздельную квоту в Фазе 7 и вычистить все 5 чужих доменных остатков.  
**Файлы:** `.agents/skills/review-after/SKILL.md`  
**Охват / Место / Label:** Императив 8 (L35–37), Фаза 1 п. 6 (L62), Фаза 2 п. 1 (L70–77), Фаза 3 п. 3 (L99), Фаза 4 (L109–114), Фаза 5 п. 3 (L121), Фаза 6 (L125–134), Фаза 7 (L136–142), Фаза 8 п. 5 (L160), Фаза 9 п. 1 (L166), Фаза 10 п. 5 (L181–186)

**Контекст:**
На прогоне `schulkes1999.pdf` команда `/review-after` выполнила автокоммит `82c4a46`, несмотря на вердикт `ставит под вопрос` к `reports/BeggsBrill/BeggsBrill_statement.tex` (L490), расхождение `0.15 m` vs `0.16 m` и конфликты обозначений $\lambda, \Phi$. Плюс в файле сохранились 5 чужих формулировок (`кинетических констант`, `изотермы`, `кинетические таблицы`, `compressible porous bed model`).
- Первоисточник / Эталон: GitHub `#114`, `vault/issues/tool-005/00-draft.md`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5.

**Что сделать:**
1. В Императиве 8 и Фазе 9 п. 1 прописать 4 жёстких триггера **запрета пропуска стоп-точки и автокоммита** (даже если `< 6` новых кратких заметок).
2. Вычистить все 5 чужих терминов (L62, L99, L113, L121, L160), заменив их на понятия гидродинамики/теплопереноса пласта и скважины.
3. В Фазе 2 п. 1 и Фазе 10 п. 5 добавить `extract_structure.py` (если нет `structure.json`) и `check_note_coverage.py --note "<Имя заметки>" --project-scan`.
4. В Фазе 4 добавить обязательную сверку «текст ↔ таблица ↔ график ↔ подпись», проверку `## Coverage`, эпистемических меток и `Missing data / reproducibility for VAL-*`.
5. В Фазе 6 добавить проверку соответствующих черновиков `vault/issues/<id>/00-draft.md`, заметок `vault/knowledge/math/` и `reports/*.tex` при вердикте `ставит под вопрос` / критичном `уточняет`.
6. В Фазе 7 разделить квоту глоссария: минимум 3 термина + 1–2 `collocations` (с маркером `устойчивый оборот`).

**Изменения:**
Было (L35–36):
```markdown
8. **Автоматический точечный коммит при отсутствии открытых вопросов:**
   - Если открытых вопросов, предложений на согласование или концептуальных противоречий нет (все секции заметки выверены, привязка к приоритетам зафиксирована, перекрёстные связи нормализованы, число новых кратких заметок $< 6$ создано автоматически), команда `/review-after` завершается **автоматическим коммитом** подготовленных изменений в репозиторий (`vault: аудит и углубление обзора <Имя заметки>`) со **строго точечным перечислением** изменённых файлов в `git add`.
```
Стало:
```markdown
8. **Автоматический точечный коммит (строго при отсутствии открытых вопросов и триггеров блокировки):**
   - Автокоммит допустим **только** если число новых кратких заметок $< 6$, все секции выверены, `check_note_coverage.py` не выявил `[ERROR]`, и **не сработал ни один** из 5 стоп-триггеров Фазы 9 (`ставит под вопрос`, внутренние противоречия для `VAL-*`/кода, конфликт терминов/обозначений с `glossary.md`/`models-and-notation.md`, `[ERROR]`/непокрытые `suspect_pages`/OCR-ошибки, либо `>= 6` заметок / неподтверждённые предложения). При любом срабатывании агент обязан остановиться в стоп-точке.
```

Было (L62):
```markdown
6. **Параметры модели (`Model Parameters`):** при наличии экспериментальных или кинетических констант – наличие таблицы соответствия нотаций со стандартом проекта.
```
Стало:
```markdown
6. **Параметры модели (`Model Parameters`):** при наличии экспериментальных, фильтрационных, теплофизических или корреляционных констант – наличие таблицы соответствия нотаций со стандартом проекта и блока `Notation conflicts`.
```

Было (L70–77):
```markdown
1. **Автоматическая проверка скриптами:**
   Выполнить аппаратную валидацию 6 инвариантов реестров (`passport.json`: `check_em_dash_scope: "vault"`, `theory_dirs: ["knowledge/science", "knowledge/math", "knowledge/physics-to-code", "atlas"]`) и PDF-First сверку:
   ```powershell
   python .agents/scripts/check_registries.py --note "<Имя заметки>"
   python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
   ```
```
Стало:
```markdown
1. **Автоматическая проверка скриптами:**
   Выполнить аппаратную валидацию 6 инвариантов реестров, PDF-First сверку и детерминированный аудит полноты/покрытия (при отсутствии `structure.json` предварительно запустить `extract_structure.py`):
   ```powershell
   python .agents/scripts/extract_structure.py --full-text-dir "vault/knowledge/literature/full text/<Имя заметки>"
   python .agents/scripts/check_registries.py --note "<Имя заметки>"
   python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
   python .agents/scripts/check_note_coverage.py --note "<Имя заметки>" --project-scan
   ```
```

Было (L99):
```markdown
   - **Категория B (Экспериментальные):** фактические данные, характеристики среды, кинетика, изотермы (кейсы VAL).
```
Стало:
```markdown
   - **Категория B (Экспериментальные):** фактические данные по фильтрации, многофазному течению в стволе, свойствам флюидов/пород, теплопереносу и режимам скважин (кейсы VAL).
```

Было (L111–113):
```markdown
1. Сопоставить текст заметки с эвристиками поверхностного чтения ([references/checklists.md](./references/checklists.md) §2).
2. Если каталог `vault/knowledge/literature/full text/<Заметка>/` отсутствует (заметка старого формата), запланировать первичное извлечение полного текста через `python .agents/scripts/extract_text.py` из `refs/`.
3. Если выявлены неразобранные секции (уравнения в Appendix, кинетические таблицы, графики сопоставления с моделями), выписать номера страниц статьи по маркерам `=== стр. N ===` и предложить точечное дочтение.
```
Стало:
```markdown
1. Сопоставить текст заметки с эвристиками поверхностного чтения ([references/checklists.md](./references/checklists.md) §2), `inventory.md` и отчётом `check_note_coverage.py` (проверить `## Coverage`, эпистемические метки чисел, два списка допущений и `Missing data / reproducibility for VAL-*`).
2. Если каталог `vault/knowledge/literature/full text/<Заметка>/` отсутствует (заметка старого формата), запланировать первичное извлечение полного текста через `extract_text.py` и `extract_structure.py`.
3. Выполнить перекрёстную сверку **«текст ↔ таблица ↔ график ↔ подпись»** (по `page_image` для `suspect_pages`). Если выявлены неразобранные секции (уравнения в `Appendix`, таблицы параметров/режимов, графики сопоставления с моделями) или расхождения внутри источника, выписать номера страниц и вынести их в стоп-точку.
```

Было (L121):
```markdown
3. Проверить отсутствие противоречий в выводах (оценка применимости моделей, кинетические константы) и дублирования без перекрёстных ссылок. При обнаружении параллельных/альтернативных подходов без взаимного цитирования запланировать их связку через блок `## See also` / `## См. также`.
```
Стало:
```markdown
3. Проверить отсутствие противоречий в выводах (оценка применимости моделей, корреляционные коэффициенты, знаки и нормировка) и дублирования без перекрёстных ссылок. При обнаружении параллельных/альтернативных подходов без взаимного цитирования запланировать их связку через блок `## See also` / `## См. также`.
```

Было (L127–133):
```markdown
2. **Связь с приоритетами проекта:**
   - Сверить с `vault/00-home/текущие приоритеты.md` (или матрицей приоритетов).
   - При наличии содержательной связи сформировать строку по каноническому шаблону:
     `Направление/Положение N: подтверждает / уточняет / ставит под вопрос – <конкретный физический механизм с опорой на данные статьи>`
   - Строка формулируется строго на русском языке для добавления в секцию значения для проекта.
```
Стало:
```markdown
2. **Связь с приоритетами проекта и активными задачами:**
   - Сверить с `vault/00-home/текущие приоритеты.md` и списком проектных совпадений `check_note_coverage.py --project-scan`.
   - При наличии содержательной связи сформировать строку по каноническому шаблону со **строго одним глаголом** (`подтверждает` либо `уточняет` либо `ставит под вопрос`):
     `Направление N: <один глагол> – <конкретный физический механизм с опорой на данные статьи>`
   - Строка формулируется строго на русском языке.
   - При вердикте `ставит под вопрос` (или критичном `уточняет` для конкретной `FEAT-*`/`VAL-*`) **обязательно** проверить соответствующий черновик `vault/issues/<id>/00-draft.md`, заметку в `vault/knowledge/math/` и целевой `reports/*.tex`, вынеся в стоп-точку предложение об обновлении задачи или регистрации `RES-*`.
```

Было (L138):
```markdown
1. Проверить по `vault/knowledge/glossary.md`, оставил ли разбор данной статьи записи со ссылкой `<BibKey> с. <N>`. Если для англоязычной статьи записи отсутствуют – **автоматически добрать минимум 3–5 базовых терминов и/или академических оборотов (`collocations`)** из `full text/<Заметка>/text.txt` и внести их со статусом `предложено` (не блокируя стоп-точку).
```
Стало:
```markdown
1. Проверить по выводу `check_note_coverage.py` и `vault/knowledge/glossary.md`, оставил ли разбор данной статьи записи со ссылкой `<BibKey> с. <N>`. Если для англоязычной статьи записей недостаточно – **автоматически добрать минимум 3 термина и 1–2 устойчивых академических оборота (`collocations`, с пометкой `устойчивый оборот` в столбце `Пояснение`)** из `full text/<Заметка>/text.txt` со статусом `предложено` (не блокируя стоп-точку).
```

Было (L160):
```markdown
   5. `vault/knowledge/glossary.md`: добавить термин «compressible porous bed model» со статусом `предложено`.
```
Стало:
```markdown
   5. `vault/knowledge/glossary.md`: добавить термин «radial inflow friction factor» со статусом `предложено`.
```

Было (L166):
```markdown
1. **Условие пропуска стоп-точки и автоматический коммит:** если все содержательные разделы заметки уже выверены, привязка к приоритетам проекта зафиксирована, термины/связи не требуют правок, а число новых кратких заметок составило $< 6$ (они заведены автоматически в Фазе 3), агент **пропускает стоп-точку**, переходит к Фазе 10, автоматически выполняет коммит изменений базы знаний и выводит итоговый отчёт.
```
Стало:
```markdown
1. **Условие пропуска стоп-точки и жёсткие стоп-триггеры (запрет автокоммита):**
   Агент **обязан остановиться в стоп-точке** (и **не** делать автокоммит), даже если все секции заполнены и число новых кратких заметок $< 6$, при срабатывании **любого** из условий:
   - (1) в заметке присутствует привязка `ставит под вопрос` к активной задаче, черновику `00-draft.md` или постановке `reports/*.tex`;
   - (2) выявлены внутренние численные, знаковые, размерные или таблично-графические противоречия первоисточника, влияющие на `VAL-*` или код;
   - (3) выявлен конфликт терминов или обозначений (например, $\lambda$, $\Phi$, $f_D$ vs $f_F$) с `glossary.md` или `models-and-notation.md`;
   - (4) имеются `[ERROR]` от `check_note_coverage.py` или несверенные `suspect_pages` / OCR-расхождения;
   - (5) число новых кратких заметок $\ge 6$ либо есть неподтверждённые предложения по `See also` / `00-draft.md` / `RES-*`.
   Только если ни один из пунктов (1)–(5) не сработал, агент пропускает стоп-точку, переходит к Фазе 10 и выполняет автоматический точечный коммит.
```

Было (L181–186):
```markdown
   - Повторно запустить оба валидатора и убедиться в коде возврата `0`:
     ```powershell
     python .agents/scripts/check_registries.py --note "<Имя заметки>"
     python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
     ```
```
Стало:
```markdown
   - Повторно запустить все три валидатора и убедиться в коде возврата `0`:
     ```powershell
     python .agents/scripts/check_registries.py --note "<Имя заметки>"
     python .agents/scripts/validate_paper_match.py --note "<Имя заметки>"
     python .agents/scripts/check_note_coverage.py --note "<Имя заметки>" --project-scan
     ```
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/review-after/SKILL.md" -Pattern "кинет|изотерм|porous bed"` → 0 совпадений; отсутствие `U+2014`.
- Регресс: `не нужен`.

**Подводные камни:** п. 8 (проверить, что в `review-after` нет внутренних противоречий между Императивом 8 и Фазой 9 п. 1).  
**Зависимости:** Требует: Шаги 2, 3, 6. Блокирует: Шаг 9.  
**Оценка:** ~70 строк правок, ~12 минут.

---

### Шаг 8: Обновить `.agents/skills/review-after/references/checklists.md` (P0 + P1)

**Цель:** Вычистить `D_{eff}`/`k_f`/`долю свободной фракции`, устранить противоречие `BibKey` (`smith2020` → `AuthorYear`), синхронизировать матрицу аудита с `## Coverage`, `source_type`, эпистемическими метками, двумя списками допущений, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, триггерами стоп-точки и командами новых скриптов.  
**Файлы:** `.agents/skills/review-after/references/checklists.md`  
**Охват / Место / Label:** §1 (таблица 9 секций + `## Coverage`), §2 (L32 и новые эвристики), §3 (единичный глагол), §4 п. 2 (L70 `BibKey`), §6 (команды валидации)

**Контекст:**
Файл содержит два подтверждённых дефекта (`L32`: остатки диффузии/массоотдачи `D_{eff}`, `k_f`, `долю свободной фракции`; `L70`: `smith2020`, противоречащий `review-paper/SKILL.md:152` и `biblio/external.bib`) и не отражает новые проверки `TOOL-005`.
- Первоисточник / Эталон: GitHub `#114`, `biblio/external.bib`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5.

**Что сделать:**
1. В §1 дополнить критерии строк `Метод`, `Результаты`, `Параметры модели`, `Замечания`, `Значение для проекта` и добавить строку `Покрытие (## Coverage) и исключённые ссылки`.
2. В §2 заменить п. 4 (`D_{eff}`, `k_f`, `долю свободной фракции`) на пропуск фильтрационных/теплофизических/корреляционных параметров и добавить п. 6–8 (сверка «текст ↔ таблица ↔ график ↔ подпись», отсутствие эпистемических меток чисел, отсутствие `Missing data for VAL-*` и `Notation conflicts`).
3. В §3 явно указать «строго один глагол» в шаблоне привязки.
4. В §4 п. 2 исправить `smith2020` на `AuthorYear` / `AuthorYear_Keyword` (с указанием поля `bibkey:` во frontmatter).
5. В §6 добавить `extract_structure.py` и `check_note_coverage.py`.

**Изменения:**
Было (§1, строки `Метод` – `Значение для проекта`):
```markdown
| **Метод (`Method`)** | Математический или численный аппарат: тип аналитического решения или численной схемы, обезразмеривание, номера ключевых формул. | Общие слова: «решено численно», «использован метод конечных разностей» без указания шагов, сетки, схемы аппроксимации или аналитического вида решения. | Выписать ключевые уравнения и соотношения с точными номерами из статьи (`eq. N`). |
| **Результаты (`Results`)** | Количественные данные: диапазоны управляющих и безразмерных параметров, критические пороги, сопоставление расчёта с экспериментом. | Фразы «получены кривые», «исследовано влияние параметра» без указания конкретных чисел, диапазонов и погрешности. | Извлечь из таблиц и подписей к графикам точные числовые диапазоны параметров и физические выводы. |
| **Параметры модели (`Model Parameters`)** | Таблица параметров: физический смысл, оригинальное обозначение в статье, сопоставление с нотацией проекта, численные значения и единицы измерения СИ. | Таблица отсутствует при наличии в статье численных коэффициентов, свойств среды или безразмерных групп; параметры не приведены к единицам СИ. | Составить таблицу сопоставления нотации статьи со стандартом проекта (`.agents/project/models-and-notation.md`, `vault/atlas/`). |
| **Замечания (`Remarks`)** | Глубокий критический анализ: границы применимости, размерность, асимптотические допущения, роль граничных условий. | Панегирики («отличная статья», «авторы блестяще показали»); пересказ выводов авторов без критической оценки применимости к условиям проекта. | Указать конкретные физические и математические ограничения относительно постановки проекта. |
| **Значение для проекта (`Relevance`)** | Чёткая привязка к разделам и приоритетам проекта, польза для валидационных кейсов (VAL) и сравнения моделей. | Формальная отписка («полезна для проекта»); отсутствие привязки к приоритетам и моделям. | Добавить обоснование связи с задачами/разделами и строку связки с приоритетами проекта строго по каноническому шаблону (§3). |
```
Стало:
```markdown
| **Метод (`Method`)** | Аппарат, обезразмеривание, карточки ключевых формул (номер/стр., символы, размерность/единицы, допущения, пределы/сингулярности), профиль `source_type`. | Общие слова без номеров уравнений, допущений вывода и диапазона применимости; пропущены шаги/сетка/допуск Ньютона для `numerical`. | Заполнить карточки ключевых формул и профильные пункты `source_type` (`review-paper/references/checklists.md` §2.1). |
| **Результаты (`Results`)** | Количественные данные, диапазоны, погрешности; **эпистемические метки** (`reported`, `visual estimate`, `derived`, `unverified`). | Фразы «получены кривые» / «good agreement» без чисел рядом; значения с графиков выдаются за точные табличные. | Проставить метки происхождения, извлечь точные диапазоны и проверить по `page_image`. |
| **Параметры модели (`Model Parameters`)** | Таблица параметров (символ статьи, значение, единицы, наша нотация) + блок `Notation and normalization conflicts`. | Таблица пуста при наличии коэффициентов; не отражены коллизии обозначений ($\lambda$, $\Phi$, $f_D$ vs $f_F$). | Сопоставить со стандартом `.agents/project/models-and-notation.md` и `glossary.md`; вынести коллизии в стоп-точку. |
| **Замечания (`Remarks`)** | Критический анализ без хвалебных фраз; два списка допущений (явные vs неявные); внутренняя согласованность («текст ↔ таблица ↔ график ↔ подпись», опечатки); `Missing data / reproducibility for VAL-*`. | Панегирики; не разведены явные/неявные допущения; не указаны несообщённые свойства флюида/$P$/$T$/сырые точки. | Заполнить оба списка допущений, проверку согласованности и блок `Missing data for VAL-*`; при противоречиях остановить автокоммит. |
| **Покрытие (`## Coverage`) и исключения** | Матрица `Sections / Eqs. / Tables / Figs. / Appendix / Nomenclature / References` + секция `## Excluded references` / `## Исключённые ссылки`. | Разделы/таблицы/рисунки/приложения пропущены без причины; большой разрыв по числу ссылок. | Сверить с `inventory.md` и `check_note_coverage.py`, дозаполнить матрицу и лог исключений. |
| **Значение для проекта (`Relevance`)** | Привязка к модулям, `VAL-*` и приоритетам со **строго одним глаголом** (`подтверждает` / `уточняет` / `ставит под вопрос`). | Формальная отписка; двойной глагол (`уточняет – ставит под вопрос`); при `ставит под вопрос` не проверены `00-draft.md`/`reports/*.tex`. | Исправить на один глагол; при `ставит под вопрос` проверить проектные совпадения и остановить автокоммит. |
```

Было (§2, L32):
```markdown
4. **Пропуск кинетических констант:** авторы приводят измеренные коэффициенты внутренней диффузии $D_{eff}$, коэффициенты массоотдачи $k_f$ или долю свободной фракции, но таблица «Параметры модели» пуста.
5. **Поверхностная критика:** секция «Замечания» состоит из 1–2 общих предложений без анализа ограничений гидродинамики и переноса.
```
Стало:
```markdown
4. **Пропуск ключевых параметров и констант:** в статье приведены корреляционные коэффициенты, параметры шероховатости/перфорации, свойства флюида/пород или настройки численной схемы, но таблица «Параметры модели» пуста.
5. **Поверхностная критика:** секция «Замечания» состоит из 1–2 общих предложений без анализа ограничений гидродинамики, теплопереноса и редукции модели.
6. **Нет сверки «текст ↔ таблица ↔ график ↔ подпись»:** в таблице, тексте и подписях к графикам фигурируют разные диаметры, длины, диапазоны или усечённые области, не зафиксированные в `Remarks`.
7. **Немаркированные визуальные оценки и `Missing data for VAL-*`:** числа сняты с графиков без пометки `visual estimate`, либо не отмечено, каких данных ($T, \rho, \mu$, сырые точки, $\pm\delta$) не хватает для независимого пересчёта.
8. **Конфликты нотации:** символы статьи ($\lambda, \Phi, f_D/f_F$) конфликтуют с `glossary.md` или `models-and-notation.md`, но не вынесены в `Notation conflicts`.
```

Было (§3, шаблон строки):
```markdown
### Канонический шаблон формулировки (строго на русском языке):
```markdown
Направление/Положение N: подтверждает / уточняет / ставит под вопрос – <конкретный физический механизм, экспериментальные точки или уравнения с опорой на данные статьи>
```
```
Стало:
```markdown
### Канонический шаблон формулировки (строго на русском языке, ровно один глагол):
```markdown
Направление N: <подтверждает | уточняет | ставит под вопрос> – <конкретный физический механизм, экспериментальные точки или уравнения с опорой на данные статьи>
```
```

Было (§4, п. 2, L70):
```markdown
   - Ключ цитирования (BibKey) в `.bib` строго совпадает с именем заметки (транслитерация в ASCII, без пробелов, например `smith2020`).
```
Стало:
```markdown
   - Ключ цитирования (BibKey) в `.bib` имеет канонический формат `AuthorYear` или `AuthorYear_Keyword` (PascalCase ASCII, например `Schulkes1999`, `Gumenyuk2024_PVT`) и дублируется в опциональном поле `bibkey:` frontmatter новых заметок.
```

Было (§6):
```powershell
python .agents/scripts/check_registries.py [--note "<Имя заметки>"] [--strict]
python .agents/scripts/validate_paper_match.py [--note "<Имя заметки>" | --all [--strict]]
python .agents/scripts/verify_bib.py biblio/external.bib --keys <BibKey>
```
Стало:
```powershell
python .agents/scripts/extract_structure.py --full-text-dir "vault/knowledge/literature/full text/<Имя заметки>"
python .agents/scripts/check_registries.py [--note "<Имя заметки>"] [--strict]
python .agents/scripts/validate_paper_match.py [--note "<Имя заметки>" | --all [--strict]]
python .agents/scripts/check_note_coverage.py [--note "<Имя заметки>" | --all] [--strict] [--project-scan]
python .agents/scripts/verify_bib.py biblio/external.bib --keys <BibKey>
```

**Проверка после шага:**
- Профильная проверка: `Select-String -Path ".agents/skills/review-after/references/checklists.md" -Pattern "D_\{eff\}|k_f|свободной фракции|smith2020"` → 0 совпадений; отсутствие `U+2014`.
- Регресс: `не нужен`.

**Подводные камни:** п. 8 (согласованность всех формулировок с `review-paper/SKILL.md` и `templates.md`).  
**Зависимости:** Требует: Шаг 7. Блокирует: Шаг 9.  
**Оценка:** ~55 строк правок, ~10 минут.

---

### Шаг 9: Регрессионный и сценарный прогон всех новых проверок и навыков

**Цель:** Доказать на изолированных фикстурах и на всех 6 реальных PDF/заметках в `refs/`, что скрипты работают без ошибок и ложных `[FAIL]`, чужих доменных терминов и `U+2014` нет, а обновлённый `review-after` останавливается на сценарии `Schulkes1999`.  
**Файлы:** `vault/issues/tool-005/probes/test_review_tools.py` (новый)  
**Охват / Место / Label:** автономный проверочный скрипт в `probes/` (временные файлы – в `_work/tool005_tests/` с удалением в `finally`)

**Контекст:**
Согласно `type-debt.md` Подтип 5 требуется живой запуск, регрессия `extract_text.py` против `git show project-setup:.agents/scripts/extract_text.py` и проверка всех краевых случаев (пропуск `Appendix`, `Table`, `Fig.`, фантомная `Table 99`, двойной глагол, немаркированное число у `Fig. N`, хвалебное клише, отсутствие `bibkey` в `glossary.md`).
- Первоисточник / Эталон: GitHub `#114`, `vault/issues/tool-005/00-draft.md`.
- Подтип / Режим: `DEBT`/`TOOL` Подтип 5, Режим 2.

**Что сделать:**
1. Создать `vault/issues/tool-005/probes/test_review_tools.py` и запустить его:
   - тест `detect_ocr_warnings`: ловит 4/4 OCR-PDF (`BeggsBrill1973`, `Colebrook1939`, `ColebrookWhite1937`, `Schulkes1999`), 0 предупреждений на `Gumenyuk2024_PVT` и `Haaland1983`;
   - тест `extract_structure.py`: на `Schulkes1999` находит `has_appendix=True` (стр. 6), `tables`, `figures`, непустой `suspect_pages`;
   - тест `check_note_coverage.py` на синтетической заметке во временном `_work/tool005_tests/`: подтверждает детекцию `UNCOVERED_APPENDIX`, `UNCOVERED_TABLE`, `UNCOVERED_FIG`, `PHANTOM_TABLE`, `DOUBLE_VERB_ANCHOR`, `FIG_NUMBER_UNMARKED`, `FLUFF_PHRASE`, `GLOSSARY_MISSING`, `READ_PAGES_MISMATCH`;
   - тест обратной совместимости: `check_note_coverage.py --all` (без `--strict`), `check_registries.py`, `validate_paper_match.py --all` возвращают `rc=0` на всех 6 реальных заметках;
   - проверка гигиены 5 обновлённых Markdown-файлов навыков: 0 вхождений `U+2014`, 0 совпадений по `D_{eff}|k_f|изотерм|кинетич|свободной фракц|porous bed|smith2020`.
2. Выполнить регрессию `extract_text.py` против `<base>` (`git show project-setup:.agents/scripts/extract_text.py`) на `refs/Combined Multilayer.pdf` и `refs/schulkes1999.pdf` (временные файлы в `_work/` удалить).
3. Провести мысленный прогон обновлённого `review-after` на сценарии `Schulkes Rinde Utvik 1999` и зафиксировать в отчёте срабатывание 3 стоп-триггеров (`ставит под вопрос`, противоречие `0.15 m` vs `0.16 m` / `8.33 m`, конфликты нотации $\lambda, \Phi$) → Фаза 9 **останавливается** и **не** выполняет автокоммит.

**Изменения:**
Новый файл: `vault/issues/tool-005/probes/test_review_tools.py`
Стало:
```python
# -*- coding: utf-8 -*-
"""Автономный регрессионный тест скриптов и навыков TOOL-005."""
from __future__ import annotations

import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = Path(__file__).resolve().parents[4]
SCRIPTS_DIR = ROOT / ".agents" / "scripts"
sys.path.insert(0, str(SCRIPTS_DIR))

from extract_text import detect_ocr_warnings  # noqa: E402
from extract_structure import build_structure  # noqa: E402
from check_note_coverage import audit_note  # noqa: E402

SKILL_FILES = [
    ROOT / ".agents/skills/review-paper/SKILL.md",
    ROOT / ".agents/skills/review-paper/references/checklists.md",
    ROOT / ".agents/skills/review-paper/references/templates.md",
    ROOT / ".agents/skills/review-after/SKILL.md",
    ROOT / ".agents/skills/review-after/references/checklists.md",
]
FORBIDDEN_RE = re.compile(r"(?:D_\{eff\}|\bk_f\b|изотерм(?:а|ы|е|у|ой|ами|ах)?\b|кинет|свободной\s+фракц|porous\s+bed|smith2020)", re.IGNORECASE)


def test_ocr_detection() -> None:
    ft = ROOT / "vault/knowledge/literature/full text"
    expected_warn = {
        "Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления": True,
        "Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws": True,
        "Colebrook White 1937 – experiments with fluid-friction in roughened pipes": True,
        "Schulkes Rinde Utvik 1999 – pipe flow with radial inflow": True,
        "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах": False,
        "Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow": False,
    }
    for name, should_warn in expected_warn.items():
        d = ft / name
        meta = (d / "meta.txt").read_text(encoding="utf-8-sig")
        raw_info = meta.split("pdfinfo:", 1)[1] if "pdfinfo:" in meta else meta
        text = (d / "text.txt").read_text(encoding="utf-8-sig")
        pages = re.split(r"(?m)^=== стр\. \d+ ===\s*$", text)[1:]
        warns = detect_ocr_warnings(pages, raw_info)
        assert bool(warns) == should_warn, f"OCR mismatch for {name}: got {warns}"
    print("[PASS] test_ocr_detection (4/4 OCR flagged, 2/2 clean silent)")


def test_structure_schulkes() -> None:
    d = ROOT / "vault/knowledge/literature/full text/Schulkes Rinde Utvik 1999 – pipe flow with radial inflow"
    s = build_structure(d)
    assert s["has_appendix"] is True and s["appendix_pages"] == [6], f"Appendix mismatch: {s['appendix_pages']}"
    assert {"1", "2", "3"} <= {t["id"] for t in s["tables"]}, f"Tables miss: {s['tables']}"
    assert {"1", "2", "3", "4", "5"} <= {f["id"] for f in s["figures"]}, f"Figures miss: {s['figures']}"
    assert 5 in s["references_pages"] and s["references_count_est"] >= 5, f"Refs miss: {s['references_pages']} / {s['references_count_est']}"
    assert len(s["suspect_pages"]) >= 3, f"Too few suspect_pages: {s['suspect_pages']}"
    print(f"[PASS] test_structure_schulkes (eq={len(s['equations'])}, tab={len(s['tables'])}, fig={len(s['figures'])}, suspect={len(s['suspect_pages'])})")


def test_synthetic_coverage_defects() -> None:
    tmp_root = ROOT / "_work" / "tool005_synthetic"
    try:
        shutil.rmtree(tmp_root, ignore_errors=True)
        lit = tmp_root / "vault/knowledge/literature"
        ft = lit / "full text/Dummy 2025 – test"
        ft.mkdir(parents=True)
        (tmp_root / "biblio").mkdir(parents=True)
        (tmp_root / "vault/knowledge").mkdir(parents=True, exist_ok=True)
        (tmp_root / "biblio/external.bib").write_text("@article{Dummy2025,\n  author={Dummy},\n  year={2025}\n}\n", encoding="utf-8")
        (tmp_root / "vault/knowledge/glossary.md").write_text("# Glossary\n", encoding="utf-8")
        (ft / "meta.txt").write_text("total_pages: 5\n", encoding="utf-8")
        (ft / "text.txt").write_text(
            "=== стр. 1 ===\n1. Introduction\n=== стр. 2 ===\nTable 1 Data summary\nFig. 2 Curve\nFig. 3 Plot\n"
            "x = y + 1 (1.1)\n=== стр. 5 ===\nAppendix A Derivation\n",
            encoding="utf-8",
        )
        note = lit / "Dummy 2025 – test.md"
        note.write_text(
            "---\nbibkey: Dummy2025\nauthor: Dummy A.\nyear: 2025\ntitle: Test\nread: 1–3 of 5\n---\n\n"
            "## Problem\nTest\n## Method\nTest\n## Results\nAs shown in Fig. 2 the value is 12.5 m.\n"
            "See Table 99 for reference. Excellent paper with good agreement.\n"
            "## Remarks\nNone\n## Relevance to Project\n"
            "- Направление 1: уточняет – ставит под вопрос – тест.\n",
            encoding="utf-8",
        )
        res = audit_note(tmp_root, note, strict=True, project_scan=False)
        codes = {f["code"] for f in res["findings"]}
        expected = {
            "UNCOVERED_EQ",
            "UNCOVERED_TABLE",
            "UNCOVERED_FIG",
            "UNCOVERED_APPENDIX",
            "PHANTOM_TABLE",
            "READ_PAGES_MISMATCH",
            "FIG_NUMBER_UNMARKED",
            "FLUFF_PHRASE",
            "DOUBLE_VERB_ANCHOR",
            "GLOSSARY_MISSING",
        }
        missing = expected - codes
        assert not missing, f"Missed defect codes: {missing}; got {codes}"
        assert res["errors"] >= 6, f"Expected strict errors, got {res['errors']}"
        print(f"[PASS] test_synthetic_coverage_defects (caught all {len(expected)} codes)")
    finally:
        shutil.rmtree(tmp_root, ignore_errors=True)


def test_skill_files_hygiene() -> None:
    for p in SKILL_FILES:
        txt = p.read_text(encoding="utf-8-sig")
        assert "\u2014" not in txt, f"Found U+2014 in {p}"
        m = FORBIDDEN_RE.search(txt)
        assert not m, f"Found stale term '{m.group(0)}' in {p}"
    print("[PASS] test_skill_files_hygiene (0 U+2014, 0 stale domain terms)")


def test_existing_notes_backward_compat() -> None:
    for cmd in (
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py")],
        [sys.executable, str(SCRIPTS_DIR / "validate_paper_match.py"), "--all"],
        [sys.executable, str(SCRIPTS_DIR / "check_note_coverage.py"), "--all"],
    ):
        proc = subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, encoding="utf-8", errors="replace")
        assert proc.returncode == 0, f"Command failed ({proc.returncode}): {cmd}\n{proc.stdout}\n{proc.stderr}"
    print("[PASS] test_existing_notes_backward_compat (all 3 validators rc=0)")


def test_py_compile() -> None:
    targets = [
        SCRIPTS_DIR / "extract_text.py",
        SCRIPTS_DIR / "extract_structure.py",
        SCRIPTS_DIR / "check_note_coverage.py",
    ]
    proc = subprocess.run([sys.executable, "-m", "py_compile", *map(str, targets)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stderr
    print("[PASS] test_py_compile")


def main() -> int:
    test_py_compile()
    test_ocr_detection()
    test_structure_schulkes()
    test_synthetic_coverage_defects()
    test_skill_files_hygiene()
    test_existing_notes_backward_compat()
    print("\nALL TOOL-005 CHECKS PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
```

**Проверка после шага:**
- Профильная проверка: `python vault/issues/tool-005/probes/test_review_tools.py` → `ALL TOOL-005 CHECKS PASSED`, `rc=0`.
- Регресс: `не нужен` – C++/LaTeX не затрагиваются.
- Инструменты: выполнить сравнение `extract_text.py` с `git show project-setup:.agents/scripts/extract_text.py` во временном каталоге `_work/` и удалить временные файлы; убедиться, что `git status` не содержит `validate_paper_match.py`, `AGENTS.md`, `glossary.md` или C++-файлов.

**Подводные камни:** п. 8 (удаление `_work/tool005_synthetic` гарантировано `finally`).  
**Зависимости:** Требует: Шаги 1–8. Блокирует: –.  
**Оценка:** ~130 строк, ~10 минут.

---

## 6. Стратегия проверки и Критерии завершения

| Проверка | Как | Ожидание | Предотвращает |
|---|---|---|---|
| Компиляция Python | `python -m py_compile .agents/scripts/{extract_text,extract_structure,check_note_coverage}.py` | `rc=0` | Синтаксические ошибки |
| Калибровка OCR-эвристики | `test_ocr_detection()` в `test_review_tools.py` | 4/4 OCR-PDF с предупреждением, 2/2 чистых без | Пропуск битых формул и спам |
| Прединдексатор на `Schulkes1999` | `test_structure_schulkes()` | `has_appendix=True`, `appendix_pages=[6]`, `suspect_pages >= 3` | Молчаливый пропуск `Appendix`/графиков |
| Синтетический стресс-тест | `test_synthetic_coverage_defects()` | Пойманы все 10 кодов дефектов (`UNCOVERED_*`, `PHANTOM_TABLE`, `DOUBLE_VERB_ANCHOR`, `FIG_NUMBER_UNMARKED`, `FLUFF_PHRASE`, `GLOSSARY_MISSING`, `READ_PAGES_MISMATCH`) | Неработающие regex в `check_note_coverage.py` |
| Обратная совместимость | `check_registries.py`, `validate_paper_match.py --all`, `check_note_coverage.py --all` (без `--strict`) | Все 3 возвращают `rc=0` (`[WARN]` на 3 старых OCR-сканах `BeggsBrill1973`, `Colebrook1939`, `ColebrookWhite1937` ожидаемы до пересмотра `DEBT-014`) | Регрессию на 6 исторических заметках |
| Регрессия `extract_text.py` | Сравнение `text.txt` против `git show project-setup:.agents/scripts/extract_text.py` на `Combined Multilayer.pdf` и `schulkes1999.pdf` | Побайтно совпадающий `text.txt`, новое `warnings:` только на `schulkes1999.pdf` | Поломку извлечения текста |
| Гигиена навыков | `test_skill_files_hygiene()` | 0 символов `U+2014`, 0 чужих доменных остатков и `smith2020` | Типографический и терминологический дрейф |
| Сценарий стоп-точки `review-after` | Мысленный прогон на `Schulkes Rinde Utvik 1999` | Срабатывают триггеры (1), (2), (3) → Фаза 9 останавливается без автокоммита | Повторение инцидента `82c4a46` |
| Изоляция от `TOOL-004` | `git diff --name-only project-setup` | `validate_paper_match.py` отсутствует в списке изменённых файлов | Конфликт мержа с `TOOL-004` |

**Definition of Done (`DEBT`/`TOOL` Режим 2):**
- Все 9 шагов выполнены в `.worktrees/tool-005` на ветке `tool/tool-005/review-skills-depth-coverage`.
- `python vault/issues/tool-005/probes/test_review_tools.py` возвращает `rc=0` (`ALL TOOL-005 CHECKS PASSED`).
- Регрессионное сравнение `extract_text.py` с `project-setup` пройдено, временные файлы в `_work/` удалены.
- `validate_paper_match.py`, `AGENTS.md`, `vault/knowledge/glossary.md`, `CHANGELOG.md` и `vault/00-home/текущие приоритеты.md` не модифицированы.
- В плане нет непройденных решений автора; пройдено минимум 2 раунда `plan-auditor`.

---

## 7. Обнаруженные сопутствующие проблемы

1. **`glossary.md` не имеет отдельных секций `## Термины` и `## Устойчивые обороты`** (общая 5-колоночная таблица перед `## Расхождения`). В `TOOL-005` решено не ломать структуру глоссария и различать обороты по маркеру `устойчивый оборот` / `collocation` в столбце `Пояснение`.
2. **`Gumenyuk 2024`** (`Combined Multilayer.pdf`) сохраняет ожидаемый исторический дефект проверки автора в `validate_paper_match.py --all` – уже зарегистрировано как `TOOL-004`.
3. **В `refs/incoming/` находится `Уоллис - одномерные двухфазные течения.djvu`** – политика «только чтение текстового слоя, без OCR DjVu» сохраняется.

---

## 8. Верификация плана (3 раунда самоконтроля)

- **Раунд 1 (Полнота):** все требования из `00-draft.md`, GitHub `#114` и обсуждения (P0/P1/P2, 6+2 профилей `source_type`, чистка домена, унификация `BibKey`, `## Coverage`, карточки формул, эпистемические метки, 2 списка допущений, внутренняя согласованность, `Missing data for VAL-*`, `Notation conflicts`, лог исключений, стоп-точка, `extract_structure.py`, `check_note_coverage.py`, `test_review_tools.py`) распределены по 9 шагам ($\le 15$). Все ⚠️ закрыты мерами купирования. Граф зависимостей ацикличен (`{1, 2→3→4→5→6→7→8} → 9`).
- **Раунд 2 (Корректность и целостность структуры):** все номера строк (`review-paper/SKILL.md:138`, `review-after/SKILL.md:62,99,113,121,160`, `review-after/references/checklists.md:32,70`, `extract_text.py:108-125`), все 6 `BibKey` в `biblio/external.bib`, заголовки `glossary.md`, размеры `AGENTS.md` и все baseline-числа сняты живыми командами (`baseline_scan.py`). Все блоки «Было» дословно совпадают с файлами на диске; новые Python-скрипты выписаны целиком без заглушек. Тире исключительно `–` (U+2013). Проверка `check_plan_integrity.py` выполняется сразу после сохранения файла.
- **Раунд 3 (Автономность):** каждый шаг выполним в чистом worktree `.worktrees/tool-005` без контекста диалога; все пути относительны к корню репозитория; команды и ожидания проверок точны; добавлена секция «Как начать работу по этому плану».

---

## Как начать работу по этому плану

1. Прочитай этот план целиком, `vault/issues/tool-005/00-draft.md` и `vault/issues/tool-005/01-issue-body.md`.
2. Каталог `refs/` отслеживается в Git и доступен в изолированном worktree; временные прогоны складывай только в `<W>\_work\` с последующим удалением.
3. Ветку `tool/tool-005/review-skills-depth-coverage` и изолированный worktree `<W>` = `d:\Lessons\Grants\2025\GPN\Injector\.worktrees\tool-005` создаёт `/implement TOOL-005` от `project-setup` (вручную ветку не создавать; все пути редактирования и запуска – строго внутри `<W>`). Сборка C++ и подмодуль `deps/eigen` для этой задачи не требуются (`Регресс: не нужен`).
4. Сними стартовый baseline в `<W>`:
   `python vault/issues/tool-005/probes/baseline_scan.py`
   `python .agents/scripts/check_registries.py`
   `python .agents/scripts/validate_paper_match.py --all`
5. Выполняй шаги последовательно от Шага 1 до Шага 9 внутри `<W>`, делая явные `git add --` только по изменённым файлам. Не модифицируй `validate_paper_match.py`, `AGENTS.md`, `glossary.md`, `CHANGELOG.md` и `текущие приоритеты.md`.
