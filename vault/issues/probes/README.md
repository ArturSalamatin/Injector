# Проверочные скрипты-пробы задач (Injector)

Каноническое расположение проб каждой задачи: `vault/issues/<id-lowercase>/probes/` (имя файла: `probe_<id-lowercase>_step<M>_<кратко>.py`; общие правила – в `.agents/skills/plan-task/references/common.md` §5.1 и `.agents/skills/audit-plan/references/checklists.md` §3). Общий каталог `vault/issues/probes/` сохраняется только для архивных материалов.

## Правила проб
1. Автономность: скрипт содержит явные `assert` или однозначный вердикт в `stdout`, UTF-8 без BOM.
2. Чистота: пробы не заменяют C++-тесты в `tests/` и не засоряют продуктивные заголовки `Injector/`.
3. Вывод бинарников и тяжёлые расчётные дампы направляются в `_work/` (в worktree – `<W>\_work\`).
