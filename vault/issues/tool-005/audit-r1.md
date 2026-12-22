# Отчёт аудита плана: TOOL-005 (Раунд 1)

- **Файл плана:** `vault/plans/tool-005 review-skills-depth-coverage.md`
- **Тип задачи:** `TOOL`, подтип: `Подтип 5 (Инструменты), Режим 2`
- **Количество шагов:** `9`
- **Раунд:** `1` (фокус: `предметная суть`)

---

## Сводка раунда

- 🔴 Критические: `3`
- 🟡 Существенные: `3`
- 🔵 Мелкие: `2`
- Автофикс: `8`
- Требует решения автора: `0` (из них блокирующих: `0`)

---

## Находки

- 🔴 **[Измерение 4, шаг 9]** Тест `test_synthetic_coverage_defects()` гарантированно падает с `AssertionError: Missed defect codes: {'UNCOVERED_FIG'}`
  > `"=== стр. 1 ===\n1. Introduction\n=== стр. 2 ===\nTable 1 Data summary\nFig. 2 Curve\n"`
  **Суть:** В синтетическом `text.txt` присутствует только `Fig. 2`, которая одновременно упомянута в заметке (`As shown in Fig. 2 the value is 12.5 m.`) для проверки `FIG_NUMBER_UNMARKED`. Живой прогон симуляции кода из плана подтвердил падение `AssertionError: Missed defect codes: {'UNCOVERED_FIG'}`.
  **Риск:** Финальный шаг приёмки (`test_review_tools.py`) завершится с ненулевым кодом возврата.
  **Правка плана:** «Стало» шага 9 – в синтетический `text.txt` добавлена строка `Fig. 3 Plot\n`; повторная симуляция вернула `[PASS] test_synthetic_coverage_defects (caught all 10 codes)`.

- 🔴 **[Измерение 3, шаги 2 и 3]** Двухколоночная вёрстка `pdftotext -layout` ломает якоря `^` в `extract_structure.py` и вызывает ложные `PHANTOM_TABLE`/`PHANTOM_FIG`, пропуск `References` и ложные `appendix_pages`
  > `TABLE_CAP_RE = re.compile(r"(?im)^\s*(?:Table|...)")`, `FIG_CAP_RE = re.compile(r"(?im)^\s*(?:Fig...|...)")`, `REF_HDR_RE = re.compile(r"(?im)^\s*(?:References|...)\s*$")`, `APPENDIX_RE = re.compile(r"(?im)\b(?:Appendix|Приложение)\b")`
  **Суть:** В `Schulkes1999/text.txt` подписи правой колонки не стоят в начале строки (`L154: ... Table 1 Dista`, `L245: ... Fig. 3 A plot`, `L352: ... Table 3 Geome`, `L450: ... References`), аналогично в `BeggsBrill1973` (`L121: ... Fig. 1.`, `L292: ... Fig. 2-`, `L712: References    dZ...`) и `Haaland1983` (`L89: ... References`). Кроме того, `APPENDIX_RE` без привязки к заголовку срабатывал на прозаические ссылки (`in the appendix shows` на стр. 3–4 в `Schulkes1999`, `Appendix. Eq. 1 reduces` на стр. 2 в `BeggsBrill1973`, стр. 1 и 23 в `Colebrook1939`). Из-за этого на `Schulkes1999` терялись `Table 1/3`, `Fig. 3` и `References`, возникали ложные `[PHANTOM_TABLE] 1, 3` и `[PHANTOM_FIG] 3` (которые при `--strict` дают `[ERROR]`).
  **Риск:** Массовые ложные срабатывания `PHANTOM_TABLE`/`PHANTOM_FIG`, молчаливое отключение проверки `REF_COUNT_GAP` (`ref_est=0` на 5/6 PDF) и зашумление `suspect_pages`.
  **Правка плана:** «Стало» шага 2 – добавлено разбиение строк `pdftotext -layout` на колоночные сегменты по `COL_SPLIT_RE = re.compile(r"\s{4,}")` (сохраняет `Fig. 1   Comparison...` в `Haaland1983` и разделяет все межколоночные пробелы) и заменён `APPENDIX_RE` на строгий `APPENDIX_HDR_RE` (убирает прозаические вхождения, но сохраняет `APPENDIX`, `Appendix A Derivation`, `Приложение А – Вывод`). Повторная симуляция дала на `Schulkes1999`: `tabs=['1','2','3']`, `figs=['1','2','3','4','5']`, `app=[6]`, `ref_p=[5]`, `ref_est=13` (`OK: замечаний нет`); на `BeggsBrill1973`: `app=[10]`, `ref_p=[10]`, `ref_est=15`; на `Colebrook1939`: `app=[]`; на `Haaland1983`: `figs=['1']`, `ref_p=[2]`, `ref_est=5`.

- 🔴 **[Измерение 3, шаг 3]** `check_note_coverage.py` не разбирает LaTeX `\tag{...}`, теряет `bibkey` у `Gumenyuk 2024` и расходится с формулировкой §1.2 по `Beggs Brill 1973`
  > `def collect_eq_mentions(body: str)` (без разбора `\tag{...}`); `surname = re.findall(r"[A-Za-z]+", author)[0]`; §1.2: «Для русскоязычных заметок (например, `BeggsBrill1973`) отсутствие `<BibKey>` в глоссарии не считается предупреждением.»
  **Суть:** В `Schulkes1999` формулы оформлены через `\tag{2.3–2.4}`, `\tag{4.3–4.4}`, `\tag{A.2–A.3}`, из-за чего `collect_eq_mentions` выдавал ложные `[UNCOVERED_EQ] (2.4)(p2), (4.3)(p3)`. В `Gumenyuk 2024` поле `author: "Гуменюк Ю. (Yuliya Gumenyuk)"` давало первый латинский токен `"Yuliya"` вместо фамилии `Gumenyuk`, поэтому `bibkey` определялся как `N/A`. В `Beggs Brill 1973` заголовки английские (`## Problem`, `## Method`, …; 7317 латинских символов против 1636 кириллических), поэтому `is_russian_note()` возвращает `False` и заметка получает `[WARN] [GLOSSARY_MISSING]`.
  **Риск:** Ложные `[UNCOVERED_EQ]` (в `--strict` – `[ERROR]`) на любой заметке с `\tag{...}`, потеря `bibkey` для смешанных кириллически-латинских полей `author:` и неверное ожидание для `BeggsBrill1973`.
  **Правка плана:** «Стало» шага 3 – добавлен разбор `\tag{...}` (включая диапазоны `2.3–2.4` и `A.2–A.3`) в `collect_eq_mentions` и сопоставление по всем латинским токенам `re.findall(r"[A-Za-z]{3,}", author)` в `find_bibkey_in_bib`; уточнена формулировка в §1.2 для `Beggs Brill 1973`. Повторная симуляция: `Schulkes1999` – `OK: замечаний нет`, `Gumenyuk2024_PVT` – найден (`glossary=6t/0c`, `OK: замечаний нет`).

- 🟡 **[Измерение 4, шаг 9]** `FORBIDDEN_RE` в `test_review_tools.py` содержит `кинетич`, но пропускает словоформу `кинетике` из `review-paper/SKILL.md:138`
  > `FORBIDDEN_RE = re.compile(r"(?:D_\{eff\}|\bk_f\b|изотерм|кинетич|свободной\s+фракц|porous\s+bed|smith2020)", re.IGNORECASE)`
  **Суть:** Проверка в Python показала `FORBIDDEN_RE.search('кинетике') -> False` и `FORBIDDEN_RE.search('кинетика') -> False`.
  **Риск:** Регрессионный тест промолчит, если правка строки 138 `review-paper/SKILL.md` будет пропущена.
  **Правка плана:** «Стало» шага 9 – `кинетич` заменён на `кинет` (согласовано с проверкой Шага 4).

- 🟡 **[Измерение 4, шаг 9]** `test_ocr_detection()` передаёт в `detect_ocr_warnings` весь `meta.txt`, включая старую строку `warnings:`
  > `meta = (d / "meta.txt").read_text(encoding="utf-8-sig")` … `warns = detect_ocr_warnings(pages, meta)`
  **Суть:** В боевом `extract_text.py` в `detect_ocr_warnings` передаётся только вывод `pdfinfo`, а не готовый `meta.txt`. Передача всего файла допускает циклическое срабатывание на старой строке `warnings: PDF обработан Adobe Acrobat Paper Capture` для `BeggsBrill1973` и `ColebrookWhite1937`.
  **Риск:** Ложноположительное прохождение юнит-теста при поломке разбора `Producer:`/`Creator:`.
  **Правка плана:** «Стало» шага 9 – выделяется только срез `meta.split("pdfinfo:", 1)[1]` перед передачей в `detect_ocr_warnings`.

- 🟡 **[Измерение 5B, §1.2]** В §1.2 плана указан `HEAD 82c4a46`, фактический `HEAD` ветки `project-setup` – `f4bcb45`
  > `### 1.2. Подтверждённый живыми командами Baseline на project-setup (HEAD 82c4a46)`
  **Суть:** Коммит `f4bcb45` (`vault: TOOL-005 подготовлен план`) зафиксировал сам файл плана поверх `82c4a46`; `git rev-list --left-right --count project-setup...HEAD` равно `0 0`, а целевые файлы кода и навыков не менялись с `69de27a` (`2026-12-19`). Все 34 блока «Было» совпадают дословно.
  **Риск:** Путаница при сверке базового коммита во время реализации.
  **Правка плана:** §1.2 – уточнена формулировка (`база кода/навыков 82c4a46, коммит плана f4bcb45, последние правки целевых файлов 69de27a`).

- 🔵 **[Измерение 1B, шаг 4]** Вставка пункта `4. **Обязательное визуальное чтение page_image**` в Фазу 1 `review-paper/SKILL.md` создаёт дубль номера `4.` с существующим пунктом `Сбор полных выходных данных`, плюс в Фазе 4 опечатка `с **строго одним глаголом**`. **Правка плана:** в Шаге 4 добавлено примечание о перенумерации `4.` → `5.` и исправлено `с` → `со`.

- 🔵 **[Измерение 4, шаг 9]** `test_structure_schulkes()` проверял лишь `has_appendix`, `>= 3` `suspect_pages` и `>= 2` рисунка, не защищая от регрессии двухколоночного парсинга таблиц/рисунков/`References`. **Правка плана:** усилены утверждения в `test_structure_schulkes()` (`appendix_pages == [6]`, `tables` $\supseteq \{1,2,3\}$, `figures` $\supseteq \{1,2,3,4,5\}$, `5 in references_pages`, `references_count_est >= 5`) и добавлено пояснение в §1.2 о причине расхождений в исходном `baseline_scan.py`.

---

## Результаты живого прогона

- **Сборка и тесты (`Release`/`Debug`):** *не требуется (собираемые C++/CMake файлы не затронуты; `Регресс: не нужен`)*
- **Текстовые и скриптовые проверки:**
  - `check_plan_integrity.py "vault/plans/tool-005 review-skills-depth-coverage.md"` → `PASS (lines=2166, h1=1, start=1, steps=9)`, `rc=0` (и до, и после автофиксов);
  - `python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName` → `rc=0`;
  - `check_plan_integrity.py --test-suite` → `8/8 PASS`, `rc=0`;
  - `pytest .agents/skills/issue/tests/test_issue_helper.py -q` → `28 passed, 1 warning`, `rc=0`;
  - `check_registries.py` → `rc=0` (6 заметок, 1 `[WARN_NO_EQ_NUMBERS]` на `Gumenyuk 2024`);
  - `validate_paper_match.py --all` → `rc=0` (5 успешно, 1 исторический дефект `Gumenyuk 2024` / `TOOL-004`, 3 OCR-предупреждения);
  - `vault/issues/tool-005/probes/baseline_scan.py` → `rc=0`, данные совпадают с §1.2;
  - дубли ID в `vault/roadmap/*.md` → `0`;
  - `U+2014` в плане → `0`;
  - `AGENTS.md` размер `17980` Б ($\le 24000$ Б); `refs/` отслеживается в Git (`18` файлов).
- **Пробы / симуляция кода плана (временный `_work/2026-12-22_sim_tool005/`, удалён после прогона):**
  - *До автофиксов:* `py_compile rc=0`; `test_ocr_detection` – `[PASS]`; `test_structure_schulkes` – `[PASS]` (но пропущены `Table 1/3`, `Fig. 3`, `References`); `test_synthetic_coverage_defects` – `[FAIL]` (`Missed {'UNCOVERED_FIG'}`); `check_note_coverage.py --all` – `rc=0`, `11` предупреждений (включая ложные `UNCOVERED_EQ`/`PHANTOM_TABLE`/`PHANTOM_FIG` на `Schulkes1999` и `bibkey=N/A` на `Gumenyuk2024`).
  - *После автофиксов:* `py_compile rc=0`; `test_ocr_detection` – `[PASS] (4/4 OCR flagged, 2/2 clean silent)`; `test_structure_schulkes` – `[PASS] (eq=10, tab=4, fig=5, suspect=5)`; `test_synthetic_coverage_defects` – `[PASS] (caught all 10 codes)`; `check_note_coverage.py --all` – `rc=0`, `0` ошибок, `7` предупреждений (исторические OCR-сканы `BeggsBrill1973`, `Colebrook1939`, `ColebrookWhite1937`); `Schulkes1999`, `Gumenyuk2024_PVT`, `Haaland1983` – `OK: замечаний нет`; `--project-scan` на `Schulkes1999` нашёл `BeggsBrill_statement.tex`, `beggs-brill-statement-notes.md` и `00-draft.md` (`debt-012`, `debt-014`, `feat-013`, `tool-005`).
- **Блоки «Было» / «Новый файл»:** проверено `34` блока «Было» + `3` новых файла (все пути свободны), совпадение: `100%` (`34/34` точных уникальных совпадений).
- **Контроль Git-базы:** ветка `project-setup`, `HEAD = f4bcb45` (`git rev-list --left-right --count project-setup...HEAD` → `0 0`), последние изменения целевых файлов – `69de27a` (`2026-12-19`). Пересечения по файлам с `TOOL-003`, `TOOL-004` и `FEAT-013` отсутствуют.

---

## Требует решения от пользователя

Все выявленные проблемы исправлены автоматически.

*(Замечание для Раунда 2: проверить обратную совместимость `7` оставшихся `[WARN]` без `--strict` на исторических OCR-сканах `BeggsBrill1973`, `Colebrook1939`, `ColebrookWhite1937`, включая отсутствие необходимости править `is_russian_note` для `BeggsBrill1973`.)*

---

## Вердикт

- **Вердикт:** `⚠️ Условно готов`
- **Следующий раунд:** `нужен`
- **Обоснование:** Нерешённых критических дефектов нет, все 8 находок (3 🔴, 3 🟡, 2 🔵) устранены автофиксом и подтверждены повторной живой симуляцией. Согласно регламенту `audit-plan`, при наличии исправленных 🔴 в раунде и для планов, изменяющих `.agents/` (`TOOL`), требуется контрольный Раунд 2 (`next-round: нужен`).
