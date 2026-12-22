# Шаблоны артефактов обзора литературы (review-paper)

В этом файле собраны канонические шаблоны заметок, строк реестров, bib-записей и терминов глоссария для навыка `review-paper`.

---

## 1. Шаблоны расширенных заметок

### 1.1. Расширенная заметка на русском языке (для отечественных работ)

Имя файла: `vault/knowledge/literature/Автор Год – краткая тема на русском.md`  
*(В имени файла, заголовке H1, wiki-ссылках и тексте заметки используется исключительно среднее тире «–» (U+2013)).*

```markdown
---
author: Полное имя авторов
year: ГГГГ
title: "Полное название статьи на русском языке"
title_en: "Full English title (если приведено в издании)"
journal: "Название журнала"
volume: "том"
issue: "номер/выпуск"
pages: "страницы от–до"
article: "номер статьи (если вместо страниц)"
doi: "10.xxxx/xxxxx"
tags: [literature, <тематические-теги-через-запятую>]
date: ГГГГ-ММ-ДД
bibkey: AuthorYear
source_type: experiment
depth: full
val_ready: partial
status: расширенная
chapters: [N, M]
read: 1–N из N
---

# Автор Год – краткая тема на русском

**Авторы.** Полное название работы. *Журнал*, Год, Т. N, № M, С. a–b. DOI: 10.xxxx/xxxxx.

Вводное предложение: направленность работы, объект исследования, базовый вывод или цель.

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

Связь с модулями (`LowCompressible`, `GasProducer`, `Injector/`), задачами `plans-2027/` и моделями проекта (`vault/00-home/текущие приоритеты.md`, `.agents/project/models-and-notation.md`, `vault/atlas/`).

Главы: N, M.

## Цитируется в

- [[ссылка на заметку vault]]

## Ссылается на

- [[ссылка на другую работу из vault]]

## Исключённые ссылки

- Автор Год – причина (`passing mention` / `tool/standard` / `companion thesis` / `no context`).

## См. также

- [[родственная работа без прямого цитирования]]
- [[теоретическая заметка vault/knowledge/math/ или physics-to-code/]]
```

---

### 1.2. Expanded Note Template in English (for foreign papers)

File name: `vault/knowledge/literature/Author Year – short topic in English.md`  
*(En-dash "–" (U+2013) is used consistently in the filename, H1 header, wiki-links, and body text).*  
*(Правило Случая 2 – Повышение: если повышается ранее созданная краткая заметка с русским именем файла, имя файла и заголовок H1 сохраняются неизменными, а тело заметки пишется на английском языке).*

```markdown
---
author: Full Author Names
year: YYYY
title: "Full title of the paper in original language"
journal: "Journal Name"
volume: "volume number"
issue: "issue number"
pages: "pages from–to"
article: "article number (if applicable)"
doi: "10.xxxx/xxxxx"
tags: [literature, <thematic-tags>]
date: YYYY-MM-DD
bibkey: AuthorYear
source_type: experiment
depth: full
val_ready: partial
status: расширенная
chapters: [N, M]
read: 1–N of N
---

# Author Year – short topic in English

**Authors.** Full title of the paper. *Journal*, Year, Vol. N, No. M, Pp. a–b. DOI: 10.xxxx/xxxxx.

Introductory sentence: context of the study, experimental or mathematical system, principal conclusion.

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

Chapters: N, M.

## Cited in

- [[link to referencing vault note]]

## References

- [[link to cited vault note]]

## See also

- [[link to related paper without direct citation]]
- [[link to theoretical note from vault/knowledge/math/ or physics-to-code/]]
```

---

## 2. Шаблоны кратких заметок (из контекста цитирования)

### 2.1. Краткая заметка на русском языке (для отечественных цитируемых работ)

Имя файла: `vault/knowledge/literature/Автор Год – краткая тема на русском.md`

```markdown
---
author: Полное имя авторов
year: ГГГГ
title: "Полное название статьи на языке оригинала"
journal: "Название журнала/издания"
tags: [literature, <тематические-теги>]
date: ГГГГ-ММ-ДД
status: краткая (из контекста)
source: контекст цитирования
chapters: [N]
---

# Автор Год – краткая тема на русском

> [!warning] Заметка составлена по контексту цитирования, не по первоисточнику.

**Авторы.** Полное название статьи. *Журнал*, год, том, страницы.

## Аннотация

(2–3 предложения: о чём работа – строго из контекста цитирования разбираемой статьи. Не домысливать).

## Значение для проекта

(1–2 предложения: какую задачу, данные или метод работа даёт для проекта. Указать раздел/направление).

## Цитируется в

- [[ссылка на разбираемую статью]]

## Ссылается на
```

---

### 2.2. Brief Note Template in English (for foreign cited papers)

File name: `vault/knowledge/literature/Author Year – short topic in English.md`

```markdown
---
author: Full Author Names
year: YYYY
title: "Full title of the paper in original language"
journal: "Journal / Book Title"
tags: [literature, <thematic-tags>]
date: YYYY-MM-DD
status: краткая (из контекста)
source: citation context
chapters: [N]
---

# Author Year – short topic in English

> [!warning] Note compiled from citation context, not the original source.

**Authors.** Full title of the paper. *Journal*, year, volume, pages.

## Abstract

(2–3 sentences: what the paper addresses – strictly based on citation context from the reviewed paper. Do not extrapolate).

## Relevance to Project

(1–2 sentences: specific theoretical method, data, or application relevance to the project. Specify target module/chapter).

## Cited in

- [[link to reviewed paper]]

## References
```

---

## 3. Шаблоны строк реестров литературы

### 3.1. Строка для `vault/knowledge/literature/index-literature.md`
Вносится только для заметок со `status: расширенная` в таблицу соответствующего раздела.  
Описание в колонке «Тип, модель и ключевой фокус» всегда ведётся на русском языке.

```markdown
| [[Автор Год – краткая тема]] | <тип: экспериментально-расчётная / теоретическая / обзор>, <краткий метод/модель> | расширенная |
```

### 3.2. Строка для `vault/knowledge/literature/cited-references.md`
Вносится только для заметок со `status: краткая (из контекста)`. В алфавитном порядке по первому автору.

```markdown
| Автор, год | <тема работы на русском языке> | <раздел / направление> | [[Автор Год – краткая тема]] |
```

---

## 4. Шаблоны BibTeX (`biblio/external.bib`)

Формируются только для расширенных заметок (или при повышении краткой). Ключ цитирования – строго в латинице (ASCII) без диакритики.

### 4.1. Статья в журнале (`@article`)
```bibtex
@article{AuthorYear,
  author    = {Author, First and Author, Second},
  title     = {{Full Title of the Article}},
  journal   = {Journal Title},
  year      = {YYYY},
  volume    = {V},
  number    = {N},
  pages     = {firstpage--lastpage},
  doi       = {10.xxxx/xxxxx}
}
```

### 4.2. Монография / Книга (`@book`)
```bibtex
@book{AuthorYear,
  author    = {Author, First and Author, Second},
  title     = {{Full Title of the Book}},
  publisher = {Publisher Name},
  address   = {City},
  year      = {YYYY},
  edition   = {edition number},
  isbn      = {xxx-x-xxxx-xxxx-x}
}
```

### 4.3. Глава в сборнике / книге (`@incollection`)
```bibtex
@incollection{AuthorYear,
  author    = {Author, First},
  title     = {{Title of the Chapter}},
  booktitle = {{Title of the Collection / Book}},
  editor    = {Editor, First and Editor, Second},
  publisher = {Publisher Name},
  address   = {City},
  year      = {YYYY},
  pages     = {firstpage--lastpage},
  doi       = {10.xxxx/xxxxx}
}
```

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

При разборе англоязычных статей термины и устойчивые словосочетания добавляются со статусом `предложено`.

### 5.1. Термин (таблицы разделов «Термины:...»)
```markdown
| <понятие на русском> | <английский термин из статьи> | <синонимы/кальки, которые не использовать> | <обозначение, если есть> | <BibKey> с. <стр. PDF>; предложено |
```

### 5.2. Устойчивый научный оборот (раздел «Устойчивые обороты»)
```markdown
| <смысл на русском> | <английский оборот из статьи> | <калька/нежелательный оборот> | | <BibKey> с. <стр. PDF>; устойчивый оборот; предложено |
```

---

## 6. Метаданные извлечённого текста (`full text/<Имя заметки>/meta.txt`)

```text
source_file: refs/<имя-файла>.pdf
note: vault/knowledge/literature/<Имя заметки>.md
extraction_date: ГГГГ-ММ-ДД
total_pages: N
read_pages: 1–N
pdfinfo:
<вывод команды pdfinfo>
```
