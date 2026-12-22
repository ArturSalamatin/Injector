## План задачи TOOL-004 подготовлен

- **Файл плана:** `vault/plans/tool-004 validate-paper-match-pdf-meta.md`
- **Тип / Подтип:** `TOOL` (Подтип 5 – Инструменты, Режим 2 – `.agents/scripts/*.py`)
- **Ветка реализации:** `tool/tool-004/validate-paper-match-pdf-meta` (базовая: `project-setup`)
- **Количество шагов:** 4
- **Ключевые параметры:** `--note Gumenyuk 2024`: `EXIT=1` → `EXIT=0` (`[WARN_AUTHOR_IN_META_ONLY]`); `--all`: `5 успешно / 1 дефект / 3 предупреждения` → `6 успешно / 0 дефектов / 4 предупреждения`; автотесты `test_validate_paper_match.py`: `0 → 9` функций (`12 passed` в `pytest`); регрессия против `project-setup` (0 отличий на остальных 5 заметках)
- **Статус:** готов к реализации
