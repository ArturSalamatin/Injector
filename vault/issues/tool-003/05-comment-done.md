## Реализация задачи TOOL-003 завершена

- **Ветка:** `tool/tool-003/scientific-style-marker-rule` (база: `project-setup`, worktree: `.worktrees/tool-003`)
- **Коммит реализации:** `14b1ec4` (`docs: уточнить правило единичных маркеров в scientific-style и review-code`)
- **Изменённые файлы (ровно 3, `3 insertions(+), 3 deletions(-)`):**
  - `.agents/skills/scientific-style/references/scientific-style.md` (строка 51; `57 → 57`, `em_dash=0`, `ends_nl=False`)
  - `.agents/skills/scientific-style/SKILL.md` (строка 80, п. 24; `93 → 93`, `em_dash=0`, `ends_nl=False`, счётчик `28 абзацев, 27 именных правил` сохранён)
  - `.agents/skills/review-code/references/levels.md` (строка 208, п. 7.2.3; `249 → 249`, `em_dash=1` только в штатном примере на строке 48, `L208 em_dash=0`, `ends_nl=True`)
- **Результаты проверок:**
  - Все 3 Python-проверки (строки, токены, типографика U+2014, окончания строк CRLF, валидность ссылки `references/scientific-style.md`) вернули `OK`.
  - Сборка C++ и `ctest` не требуются (Режим 3 – правки только в `.agents/skills/`).
  - `CHANGELOG.md`, `translation-calques.md`, `review-manuscript/references/formatting.md`, `reports/BeggsBrill/figures/*.tex` и `AGENTS.md` не затронуты.
- **Статус:** реализовано, не влито в `project-setup` (ожидает `/merge TOOL-003`).
