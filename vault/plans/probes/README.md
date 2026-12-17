# Проверочные скрипты-пробы планов (Injector)

Каноническое расположение всех новых проб при планировании (`plan-task`) и аудите (`audit-plan`): `vault/issues/<id-lowercase>/probes/` (формат имени: `probe_<id-lowercase>_step<M>_<кратко>.py`; подробности – в `.agents/skills/plan-task/references/common.md` §5.1 и `.agents/skills/audit-plan/references/checklists.md` §3). Каталог `vault/plans/probes/` оставлен для архивной совместимости.

## Правила проб
1. Автономность: скрипт содержит явные `assert` или печатает однозначный вердикт проверки, UTF-8 без BOM.
2. Изоляция: пробы не засоряют C++-код `Injector/` и сохраняются в базе знаний как доказательство проверки.
