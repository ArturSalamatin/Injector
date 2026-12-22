## План задачи TOOL-005 подготовлен

- **Файл плана:** `vault/plans/tool-005 review-skills-depth-coverage.md`
- **Тип / Подтип:** TOOL (Подтип 5 – Инструменты, Режим 2: `.agents/scripts/*.py` + `.agents/skills/`)
- **Ветка реализации:** `tool/tool-005/review-skills-depth-coverage` (базовая: `project-setup`)
- **Количество шагов:** 9
- **Ключевые параметры:** OCR-предупреждения на `refs/*.pdf`: `2/4 → 4/4` (`0/2` ложных на чистых PDF); чужие доменные остатки: `7 → 0`; противоречие формата `BibKey`: `1 → 0` (единый `AuthorYear` / `AuthorYear_Keyword`); новые детерминированные скрипты `extract_structure.py` + `check_note_coverage.py` (`0` правок в `validate_paper_match.py`); модульные профили `source_type` (`6 + 2`); 4 жёстких стоп-триггера в Фазе 9 `review-after`; `Регресс: не нужен`
- **Статус:** готов к реализации (ожидает цикла `plan-auditor`, минимум 2 раунда)
