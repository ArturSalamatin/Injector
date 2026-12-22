### Контекст при открытии

- **GitHub Issue:** [#117](https://github.com/ArturSalamatin/Injector/issues/117)
- **Базовая ветка (`base`):** `project-setup`
- **Планируемая ветка задачи:** `tool/tool-006/subagent-launch-id-gate` (будет создана `/implement` в `.worktrees/tool-006` от `project-setup`)
- **Текущее состояние основного каталога:** коммит `0bd27104` на ветке `project-setup`
- **Затронутая область:** `.agents/`, `.agents/skills/plan-task/SKILL.md` (L150–L178), `.agents/skills/audit-plan/SKILL.md` (L54)
- **Приоритет:** `P1`
- **Суть:** перенос гейта подтверждения запуска субагента (`conversationId`), двухфазного вывода карточки раунда, проверки `check_plan_integrity.py` при `auto-fixed > 0` и обработки ошибки `already exists` от `define_subagent` из прецедента `TOOL-008` в `plan-task` и `audit-plan`
- **Рекомендуемый вариант:** Вариант 1 (адаптированный порт `TOOL-008` с сохранением специфики `Injector`)
- **Оценка сложности:** простая
