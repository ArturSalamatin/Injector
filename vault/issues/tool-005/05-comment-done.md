### Реализация завершена (`TOOL-005`)

- **Ветка:** `tool/tool-005/review-skills-depth-coverage` (от `project-setup`, `97a321f`; влитие ожидает `/merge TOOL-005`)
- **Изменённые файлы:**
  - `.agents/scripts/extract_text.py` – выделена `detect_ocr_warnings`, добавлены проверки `"acrobat capture"`, `trail_eq_no_op >= 2` и `ocr_noise_lines >= 5` (`7992423`);
  - `.agents/scripts/extract_structure.py` (новый) – детерминированная прединдексация `text.txt`/`meta.txt` в `structure.json` + `inventory.md` с разбором двухколоночной вёрстки `pdftotext -layout` и списком `suspect_pages` (`7992423`);
  - `.agents/scripts/check_note_coverage.py` (новый) – 8 проверок полноты, фантомных ссылок, учёта `References`, `read:`, немаркированных оценок с графиков, хвалебных клише, двойных глаголов, `bibkey`/`glossary.md` и `--project-scan` без `--strict` с обратной совместимостью (`7992423`);
  - `.agents/skills/review-paper/{SKILL.md,references/checklists.md,references/templates.md}` и `.agents/skills/review-after/{SKILL.md,references/checklists.md}` – модульное ядро + профили `source_type` (`6 + 2`), `## Coverage`, карточки формул, эпистемические метки, 2 списка допущений, внутренняя согласованность, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, `## Excluded references`, 5 жёстких стоп-триггеров в Фазе 9 `review-after`, чистка чужих доменных терминов и унификация `BibKey` (`AuthorYear` / `AuthorYear_Keyword`), `@inproceedings` / `@techreport` (`4816f95`);
  - `vault/issues/tool-005/probes/test_review_tools.py` (новый) – автономный регрессионный тест.
- **Верификация (`Регресс: не нужен`, C++/LaTeX/CMake не затронуты):**
  - `test_review_tools.py`: `ALL TOOL-005 CHECKS PASSED` (`py_compile`, OCR `4/4` flagged и `2/2` clean silent, `Schulkes1999` `eq=10, tab=4, fig=5, suspect=5, appendix=[6]`, все 10 синтетических кодов дефектов, 0 `U+2014` и 0 чужих терминов в 5 файлах навыков, все 3 валидатора `rc=0` на 6 исторических заметках);
  - регрессия `extract_text.py` против `project-setup`: `text_identical=True` для `Combined Multilayer.pdf` и `schulkes1999.pdf`, новое предупреждение `warnings:` только на `schulkes1999.pdf`;
  - мысленный прогон `review-after` на `Schulkes Rinde Utvik 1999`: срабатывают стоп-триггеры (1) `ставит под вопрос`, (2) расхождения `0.15 m` vs `0.16 m` / `8.33 m` и (3) конфликты нотации $\lambda, \Phi$ → Фаза 9 останавливается без автокоммита.
- **Изоляция:** `validate_paper_match.py`, `AGENTS.md`, `glossary.md`, `CHANGELOG.md` и `текущие приоритеты.md` не изменялись (пересечения с `TOOL-004` нет).
