### Контекст при открытии

- **GitHub Issue:** [#116](https://github.com/ArturSalamatin/Injector/issues/116)
- **Базовая ветка (`base`):** `project-setup`
- **Планируемая ветка задачи:** `tool/tool-004/validate-paper-match-pdf-meta` (будет создана `/implement` в `.worktrees/tool-004` от `project-setup`)
- **Текущее состояние основного каталога:** коммит `f318863` на ветке `project-setup`
- **Затронутая область:** `.agents/`, `.agents/scripts/validate_paper_match.py` (`validate_single_note`, `author_matches`)
- **Приоритет:** `P2`
- **Суть:** добавить резервную проверку фамилии первого автора строго по полю `Author:` в секции `pdfinfo` файла `meta.txt` с предупреждением `[WARN_AUTHOR_IN_META_ONLY]` при отсутствии фамилии в `text.txt`, не ослабляя проверку для обычных статей и исключив ложное совпадение со строкой `note:`.
- **Рекомендуемый вариант:** Вариант 1 (узкий разбор `Author:` из `meta.txt` с предупреждением и модульными тестами)
- **Оценка сложности:** простая
