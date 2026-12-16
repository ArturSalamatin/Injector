### Контекст при открытии

- **GitHub Issue:** [#113](https://github.com/ArturSalamatin/Injector/issues/113)
- **Планируемая ветка задачи:** `tool/tool-002/architecture-map-planning-integration` (будет создана `/implement` в `.worktrees/tool-002` от базовой ветки `project-setup`)
- **Текущее состояние основного каталога:** коммит `2cef1db` на ветке `project-setup`
- **Затронутая область:** `.agents/`, `AGENTS.md`, `vault/atlas/`, файлы `.agents/project/architecture-map.md`, `.agents/skills/plan-task/`, `.agents/skills/audit-plan/`
- **Приоритет:** `P1`
- **Суть:** создать машинно-ориентированную карту C++20-архитектуры `.agents/project/architecture-map.md`, актуализировать `vault/atlas/`, интегрировать карту и `cpp-style` в `plan-task`/`audit-plan` и вычистить чужие предметные следы из справочников планирования.
- **Рекомендуемый вариант:** Вариант 1 (принят автором: отдельный справочник `.agents/project/architecture-map.md` + ссылка из `AGENTS.md` + интеграция в `plan-task`/`audit-plan` + обновление `vault/atlas/`)
- **Оценка сложности:** средняя
