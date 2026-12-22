---
tags: [черновик, план, DEBT, литература, review-paper, review-after]
date: 2026-12-22
status: черновик
source: сессия 2026-12-22 (после регистрации TOOL-005)
branch: debt/debt-014/review-existing-literature-notes
base: project-setup
priority: P2
labels: [debt, docs]
related: [TOOL-005, TOOL-004, DEBT-012, FEAT-013, RES-003]
---

# Черновик DEBT-014: Пересмотр подробных заметок по уже разобранным статьям после доработки навыков чтения литературы

## Метаданные задачи
- **Канонический заголовок:** `DEBT-014: Пересмотр подробных заметок по уже разобранным статьям после доработки навыков чтения литературы`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-014/review-existing-literature-notes`
- **Метки GitHub:** `[debt, docs]`

## 0. Контекст возникновения и границы задачи
- **Причина постановки задачи:** доработаны (планируется доработать в `TOOL-005`) навыки чтения и аудита литературы `review-paper` и `review-after` – в частности, требования к визуальной сверке `page_image`, матрице покрытия (`Sections / Eqs. / Tables / Figs. / Appendix`), разделению визуально снятых оценок с графиков и табличных данных, блоку недостающих данных для валидации (`Missing data / reproducibility for VAL-*`), проверке конфликтов обозначений и нормировок, связке с `vault/issues/*/00-draft.md` / `reports/*.tex` и пополнению `glossary.md` устойчивыми оборотами (`collocations`). Все ранее составленные расширенные заметки (`status: расширенная`) необходимо повторно пересмотреть по обновлённым навыкам.
- **Входит в задачу (In-scope):** повторный аудит и приведение к обновлённым требованиям `review-paper` / `review-after` всех 6 уже разобранных в проекте расширенных заметок в `vault/knowledge/literature/` (перечень ниже в разделе `1.1`), включая дочтение PDF/`page_image`, обновление `glossary.md` (при необходимости), проверку связей с активными задачами и постановками, а также прогон `check_registries.py` и `validate_paper_match.py`.
- **Не входит (Out-of-scope):**
  - сама доработка навыков `.agents/skills/review-paper/`, `.agents/skills/review-after/` и проверочных скриптов `.agents/scripts/` (это задача `TOOL-005`, плюс `TOOL-004` по проверке автора в `meta.txt`);
  - первичный разбор необработанных файлов в `refs/incoming/` (`goldstein2006.pdf`, `nikuradse1933.pdf`, `offor2016.pdf`, `Shagapov - two phases.pdf`, `swamee1976.pdf`, `zeghadnia2019.pdf`, `Азиз - ...`, `Кондратьев - ...`, `Рамазанов - ...`, `Уоллис - ...`, `Хайруллин - ...` – частично покрывается `DEBT-012`);
  - переименование существующих файлов заметок (строгий запрет по правилам `review-paper` для сохранения wiki-ссылок) и переименование PDF (`no-rename`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `–`
  - `Зависит от:` `TOOL-005` (пересмотр выполняется по правилам обновлённых навыков `review-paper` и `review-after`)

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждённый перечень уже разобранных расширенных работ в проекте (6 шт.)
Проверка выполнена 2026-12-22 по всем файлам `vault/knowledge/literature/*.md` со `status: расширенная`, сверена с `vault/knowledge/literature/index-literature.md` и наличием `full text/<Имя заметки>/meta.txt`:

1. **[[Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления]]**
   - Файл заметки: `vault/knowledge/literature/Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления.md`
   - Первоисточник: `refs/Beggs Brill 1973 – A Study of Two-Phase Flow in Inclined Pipes.pdf` (`read: 1–11 of 11`, `doi: "10.2118/4007-PA"`, `date: 2026-11-30`)
   - Раздел `index-literature.md`: раздел 5 (Многофазное течение в стволе скважины и трубопроводах)
   - Зафиксированное состояние: `meta.txt` содержит предупреждение `PDF обработан Adobe Acrobat Paper Capture`; есть секция `## Verification Pages`, но **отсутствует** секция `## Model Parameters`; в `frontmatter` нет ключа `chapters` (использовался старый формат).

2. **[[Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws]]**
   - Файл заметки: `vault/knowledge/literature/Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws.md`
   - Первоисточник: `refs/colebrook1939.pdf` (`read: 1–29 of 29`, `chapters: [5, 1]`, `doi: "10.1680/ijoti.1939.13150"`, `date: 2026-12-21`)
   - Раздел `index-literature.md`: раздел 5 (и раздел 1)
   - Зафиксированное состояние: `meta_warnings: none`; секции `Problem`, `Method`, `Results`, `Model Parameters`, `Remarks`, `Relevance to Project`, `Cited in`, `References`, `See also`; **отсутствует** матрица покрытия `Verification Pages` / `Coverage`.

3. **[[Colebrook White 1937 – experiments with fluid-friction in roughened pipes]]**
   - Файл заметки: `vault/knowledge/literature/Colebrook White 1937 – experiments with fluid-friction in roughened pipes.md`
   - Первоисточник: `refs/colebrook1937.pdf` (`read: 1–16 of 16`, `chapters: [5, 1]`, `doi: "10.1098/rspa.1937.0150"`, `date: 2026-12-21`)
   - Раздел `index-literature.md`: раздел 5 (и раздел 1)
   - Зафиксированное состояние: `meta.txt` содержит предупреждение `PDF обработан Adobe Acrobat Paper Capture`; **отсутствует** матрица покрытия `Verification Pages` / `Coverage`.

4. **[[Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах]]**
   - Файл заметки: `vault/knowledge/literature/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах.md`
   - Первоисточник: `refs/Combined Multilayer.pdf` (`read: 1–6 из 6`, `doi` отсутствует – внутренний методический документ заказчика, `date: 2026-12-21`)
   - Раздел `index-literature.md`: раздел 4 (Внутренние постановки, отчёты заказчика и методические документы)
   - Зафиксированное состояние: `meta_warnings: none`; есть `## Страницы сверки` и русскоязычный шаблон (`Задача`, `Метод`, `Результаты`, `Параметры модели`, `Замечания`, `Значение для проекта`); в `frontmatter` нет ключа `chapters`. Связана с `TOOL-004` (автор только в `meta.txt`) и `RES-003` (аудит правил смешения).

5. **[[Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow]]**
   - Файл заметки: `vault/knowledge/literature/Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow.md`
   - Первоисточник: `refs/haaland1983.pdf` (`read: 1–2 of 2`, `chapters: [5, 1]`, `doi` отсутствует, `date: 2026-12-21`)
   - Раздел `index-literature.md`: раздел 5 (и раздел 1)
   - Зафиксированное состояние: `meta_warnings: none`; **отсутствует** матрица покрытия `Verification Pages` / `Coverage`.

6. **[[Schulkes Rinde Utvik 1999 – pipe flow with radial inflow]]**
   - Файл заметки: `vault/knowledge/literature/Schulkes Rinde Utvik 1999 – pipe flow with radial inflow.md`
   - Первоисточник: `refs/schulkes1999.pdf` (`read: 1–6 of 6`, `chapters: [5, 1]`, `doi: "10.1115/1.2821989"`, `date: 2026-12-21`)
   - Раздел `index-literature.md`: раздел 5 (и раздел 1)
   - Зафиксированное состояние: `meta_warnings: none` (несмотря на частично битые inline-формулы в `text.txt`, сверенные по `page_image`); **отсутствует** матрица покрытия `Verification Pages` / `Coverage`; в `glossary.md` не добавлены устойчивые обороты (`collocations`); не проверена актуализация черновика `vault/issues/feat-013/00-draft.md` и `vault/knowledge/math/beggs-brill-statement-notes.md` по вердикту «ставит под вопрос» для строки 490 `reports/BeggsBrill/BeggsBrill_statement.tex`; не выделен отдельный подпункт `Missing data / reproducibility for VAL-*` (в частности, не указаны $T$, $\rho$, $\mu$ воды для точного пересчёта $\mathrm{Re}$ и не объяснено усечение `Fig. 4(a)` на $\hat{q}/Q \approx 0.054\text{ м}^{-1}$ при максимуме $0.078\text{ м}^{-1}$ в `Table 2`).

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Точный объём дочтения `page_image` для `colebrook1939.pdf` (29 стр.) и `colebrook1937.pdf` (16 стр.) – уточнять по окончательным правилам `TOOL-005`.
- Нужно ли при пересмотре переводить секции `## Model Parameters` и `## Verification Pages` в единый формат, принятый в `TOOL-005` (и стоит ли добавлять поля `paper_type` / `val_ready` во `frontmatter` всех 6 заметок).
- Согласование границ с `RES-003` (для `Gumenyuk 2024`) и `DEBT-010` / `FEAT-011` / `FEAT-013` (для `Beggs Brill 1973`, `Colebrook 1939`, `Haaland 1983`, `Schulkes Rinde Utvik 1999`), чтобы не дублировать вычисления и правки LaTeX.
- Проверить статус `Beggs Brill 1973`: отсутствие `chapters` в `frontmatter` и несовпадение языка имени файла (рус.) с языком тела заметки (англ.) – имя файла **не менять**, проверить корректность обработки в обновлённом `check_registries.py`.

### 1.3. Точные фрагменты кода
Не применимо (задача касается заметок `vault/knowledge/literature/`).

### 1.4. Минимальная команда воспроизведения
*(проверка текущего состояния всех 6 расширенных заметок)*
```powershell
python .agents/scripts/check_registries.py --strict
python .agents/scripts/validate_paper_match.py --all
```

### 1.5. Почему не поймали существующие проверки
Заметки создавались до доработки навыков `review-paper` и `review-after` (`TOOL-005`): прежние версии навыков и скриптов проверяли базовую структуру секций, инварианты реестров и наличие номеров уравнений, но не требовали матрицы покрытия, визуальной проверки `page_image` без OCR-предупреждения, блока `Missing data / reproducibility for VAL-*`, явной фиксации конфликтов нотации, квоты `collocations` и сверки с активными черновиками `vault/issues/*/00-draft.md`.

### 1.6. Краевые условия / режимы
- **Две заметки с `Paper Capture` OCR (`Beggs Brill 1973`, `Colebrook White 1937`)** и одна с **тихо битым inline-OCR (`Schulkes Rinde Utvik 1999`)** – приоритетная визуальная сверка `page_image` для формул, таблиц и графиков.
- **Одна внутренняя непубликуемая спецификация без DOI (`Gumenyuk 2024`)** – проверять по правилам для методических документов, с учётом `TOOL-004` (`validate_paper_match.py`).
- **Неизменность имён файлов:** ни одна из 6 заметок не переименовывается (сохраняются входящие wiki-ссылки).
- **Единичность коммитов/проходов:** целесообразно пересматривать каждую статью отдельным шагом (`/review-after <Имя заметки>`) с проверкой валидаторов после каждой карточки.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Последовательный пересмотр всех 6 расширенных заметок после `TOOL-005`** | Зарегистрировать `DEBT-014` (зависит от `TOOL-005`); пройти по каждой из 6 заметок обновлённым `/review-after` (с визуальной сверкой `page_image` и дозаполнением новых подпунктов). | Полное единообразие базы знаний и закрытие пробелов `Paper Capture`/inline-OCR; требует 6 последовательных итераций после завершения `TOOL-005`. | **Выбран** (решение автора 2026-12-22) |
| **2. Пересматривать только статьи с `Paper Capture` предупреждением** | Ограничиться `Beggs Brill 1973` и `Colebrook White 1937`. | Меньше объём работы, но пропускает `Schulkes 1999` (тихий битый OCR), `Colebrook 1939`, `Haaland 1983` и `Gumenyuk 2024`. | Отклонён (автор запросил пересмотр уже разобранных работ) |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Зафиксировать в черновике все уже разобранные работы проекта и явную причину пересмотра: **доработаны навыки чтения литературы**.
- Не переименовывать существующие файлы заметок и PDF.
- Для каждой из 6 заметок после пересмотра: пройден `check_registries.py --note "<Имя заметки>"` и `validate_paper_match.py --note "<Имя заметки>"` (с учётом `TOOL-004` для `Gumenyuk 2024`), заполнены новые обязательные разделы/пометки из `TOOL-005`, актуализированы `glossary.md` и ссылки на связанные задачи (`FEAT-*`/`VAL-*`/`RES-*`).

## 3. Архитектура выбранного решения
Последовательный прогон обновлённого `/review-after` (после реализации `TOOL-005`) в приоритетном порядке по риску потери данных:
1. `Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления` (`Paper Capture`, самая ранняя заметка `2026-11-30`, нет `Model Parameters` и `chapters`).
2. `Colebrook White 1937 – experiments with fluid-friction in roughened pipes` (`Paper Capture`, 50 табличных точек и графики).
3. `Schulkes Rinde Utvik 1999 – pipe flow with radial inflow` (тихо битый inline-OCR, открытая привязка к `FEAT-013` / строке 490 `BeggsBrill_statement.tex`).
4. `Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws` (29 стр., большие проектные таблицы).
5. `Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow` (2 стр., быстрая верификация `Fig. 1` и константы `3.75` vs `3.7` в Eq. (8)).
6. `Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах` (внутренний документ без DOI, согласовать с `RES-003` и `TOOL-004`).

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Зависимость от `TOOL-005`:** не начинать реализацию `DEBT-014` до утверждения и мержа `TOOL-005`, иначе придётся пересматривать карточки дважды.
- **Риск дублирования с `RES-003` и `FEAT-013`:** при пересмотре `Gumenyuk 2024` и `Schulkes Rinde Utvik 1999` обновлять саму заметку и лишь фиксировать предложения для `RES-003` / `FEAT-013`, не выполняя переписывание `reports/BeggsBrill/BeggsBrill_statement.tex` в рамках `DEBT-014`.
- **Риск ложного срабатывания на `Gumenyuk 2024`:** до реализации `TOOL-004` команда `validate_paper_match.py` возвращает `FATAL HALLUCINATION_DETECTED` по фамилии автора из-за отсутствия автора в теле `text.txt`.
- **Защита от перерасхода контекста:** для `colebrook1939.pdf` (29 стр.) и `colebrook1937.pdf` (16 стр.) открывать `page_image` строго по целевым страницам с формулами, таблицами и графиками согласно финальному регламенту `TOOL-005`.
- **Сохранение ссылочной целостности:** не менять имена файлов заметок, проверить взаимность `References` ↔ `Cited in` и отсутствие дублей между `index-literature.md` и `cited-references.md`.
