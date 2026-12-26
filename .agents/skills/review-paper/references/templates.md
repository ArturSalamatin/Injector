# Шаблоны артефактов обзора литературы (review-paper)

Ядро общих шаблонов для навыка `review-paper`. Языковые и фасетные шаблоны заметок вынесены в отдельные файлы для экономии контекста:
- Русскоязычные расширенные и краткие заметки (§1.1, §2.1): [templates-ru.md](./templates-ru.md)
- Англоязычные расширенные и краткие заметки (§1.2, §2.2): [templates-en.md](./templates-en.md)
- Условные фасетные подблоки (`review`, `monograph`/`chapter`, `preprint`, `method`, `analytical`, `theorem`, `numerical`, `experimental`, `biomechanical`): [templates-facets.md](./templates-facets.md)

---

## 3. Шаблоны строк реестров литературы

### 3.1. Строка для `vault/knowledge/literature/index-literature.md`
Добавляется в соответствующий тематический раздел (`1–N`). Описание строго на русском языке:
```markdown
| [[Автор Год – краткая тема\|Автор Год]] | расширенная | <краткое описание вклада и применимости на русском> |
```
*(Для `Author Year` используйте соответствующую английскую метку имени файла; `\|` обязателен внутри Markdown-таблицы.)*

### 3.2. Строка для `vault/knowledge/literature/cited-references.md`
Добавляется в алфавитном порядке; тема строго на русском языке. При `title_verified: false` (например, сокращённые ссылки APS/RMP без заглавия) перед темой ставится префикс `[без заглавия]`:
```markdown
| [[Автор Год – краткая тема\|Автор Год]] | ГГГГ | <краткая тема на русском> | [[Источник-цитирования]] |
| [[Author Year – short topic\|Author Year]] | YYYY | [без заглавия] <краткая тема на русском> | [[Citing-Source]] |
```

---

## 4. Шаблоны BibTeX (`biblio/external.bib`)

Ключ строго ASCII (`AuthorYear` или `AuthorYear_Tag` при коллизии), заглавие обязательно в двойных фигурных скобках `{{...}}` для сохранения регистра.

### 4.1. Статья в журнале (`@article`)
```bibtex
@article{AuthorYear,
  author  = {Author, First and Coauthor, Second},
  title   = {{Full Title of the Paper}},
  journal = {Journal Name},
  year    = {YYYY},
  volume  = {N},
  number  = {M},
  pages   = {firstpage--lastpage},
  doi     = {10.xxxx/xxxxx}
}
```

### 4.2. Монография / Книга (`@book`)
```bibtex
@book{AuthorYear,
  author    = {Author, First},
  title     = {{Title of the Book}},
  publisher = {Publisher Name},
  year      = {YYYY},
  address   = {City},
  isbn      = {978-x-xxx-xxxxx-x}
}
```

### 4.3. Глава в сборнике / книге (`@incollection`)
```bibtex
@incollection{AuthorYear,
  author    = {Author, First},
  title     = {{Title of the Chapter}},
  booktitle = {{Title of the Book}},
  editor    = {Editor, First},
  publisher = {Publisher Name},
  year      = {YYYY},
  pages     = {firstpage--lastpage},
  doi       = {10.xxxx/xxxxx}
}
```

### 4.4. Диссертация (`@phdthesis`)
```bibtex
@phdthesis{AuthorYear,
  author  = {Author, First},
  title   = {{Title of Thesis}},
  school  = {University or Academic Institution},
  year    = {YYYY},
  address = {City}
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

Записывается `extract_text.py` (кодировка UTF-8, LF):
```text
source_file: <путь к PDF от корня репозитория>
note: <путь к заметке>
total_pages: <N>
read_pages: <1-N или диапазон>
page_offset: <число; journal_page = pdf_page + page_offset>
two_column: <true|false>
long_doc_flag: <true|false; true при total_pages > 20>
glyph_issues_pages: <список страниц с проблемными глифами или none>
cmap_math_pages: <список страниц с CMap/XPP мат. шрифтами или none>
eq_verify_pages: <список страниц с подозрительными формулами или none>
warnings: <реальные OCR-предупреждения или отсутствует>
pdfinfo:
...
# Необязательные справочные поля (дописываются вручную вне ключа warnings:; сохраняются extract_text.py):
# ocr_layer: <ручная пометка о состоянии OCR-слоя>
# doc_type: review
# study_mode: [analytical, numerical]
```
*(Только ключ `warnings:` активирует `is_ocr_meta()` в `validate_paper_match.py`; `cmap_math_pages:` не запускает массовый рендер PNG.)*
