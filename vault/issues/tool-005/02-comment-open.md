### Контекст при открытии

- **GitHub Issue:** [#114](https://github.com/ArturSalamatin/Injector/issues/114)
- **Базовая ветка (`base`):** `project-setup`
- **Планируемая ветка задачи:** `tool/tool-005/review-skills-depth-coverage` (будет создана `/implement` в `.worktrees/tool-005` от `project-setup`)
- **Текущее состояние основного каталога:** коммит `82c4a46` на ветке `project-setup`
- **Затронутая область:** `.agents/`, `.agents/skills/review-paper/{SKILL.md,references/checklists.md,references/templates.md}`, `.agents/skills/review-after/{SKILL.md,references/checklists.md}`, `.agents/scripts/{extract_text,check_registries,validate_paper_match}.py`
- **Приоритет:** `P1`
- **Суть:** усилить навыки `review-paper` и `review-after` и валидаторы литературы (слои P0/P1/P2), чтобы исключить пропуск битых inline-формул при чтении PDF, потери данных для `VAL-*`, двойных глаголов привязки и преждевременный автокоммит при критичных находках.
- **Рекомендуемый вариант:** Вариант 1 (полный охват P0 + P1 + P2)
- **Оценка сложности:** средняя
