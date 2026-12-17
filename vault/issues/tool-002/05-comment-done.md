## Реализация `TOOL-002` завершена (в ветке `tool/tool-002/architecture-map-planning-integration`)

Все 9 шагов плана `vault/plans/tool-002 architecture-map-planning-integration.md` выполнены и зафиксированы в изолированном worktree `.worktrees/tool-002` (базовая ветка `project-setup`).

### Что сделано

1. **Карта архитектуры C++20 и ссылка в корневом контракте (Шаги 1–2, коммит `177249c`):**
   - Создан файл `.agents/project/architecture-map.md` (163 строки) по реальному состоянию `Injector/` (75 `.hpp` + 2 `.h`), `LowCompressible/` и `GasProducer/`: 7 доменных таблиц контрактов/реализаций, инварианты владения (`cptr<const T>`, `Copy = delete` / `Move = default`, статический полиморфизм без `dynamic_cast`), рецепты расширения (новый контроль скважины, новая ФЕС/модель, учёт сходимости расщепления по `R` в `SplitX` и `Z` в `SplitY`) и реестр legacy-долгов (`BUG-002`, `DEBT-002`–`DEBT-007`).
   - В `AGENTS.md` добавлены ссылки на `.agents/project/architecture-map.md`; итоговый размер `18 144` байт (лимит `<= 24 000`).

2. **Актуализация `vault/atlas/*.md` (Шаги 3–4, коммит `d8f2996`):**
   - Обновлены все 6 заметок атласа (`Архитектура проекта`, `Model`, `Solvers`, `Grids`, `Структура директорий`, `Стек технологий`) по актуальному коду (исправлены уравнение теплопереноса, граничные условия `South`/`North`, `face_area_axes1/2`, `WellBHPControl`, `set_temperature_field`).
   - Длинные тире `\u2014` вне `[[...]]` имён файлов полностью удалены (`0` вхождений).

3. **Интеграция в `plan-task` и очистка чужих следов (Шаги 5–7, коммиты `3f57fda`, `4767eba`, `a0ac620`):**
   - В `.agents/skills/plan-task/` (`SKILL.md`, `references/common.md`, `type-feat.md`, `type-debt.md`, `type-bug.md`, `type-val.md`, `type-res.md`) встроено обязательное чтение `.agents/project/architecture-map.md`, архитектурный гейт от дублирования абстракций, проверка `python .agents/scripts/check_cpp_style.py --diff` и правила `cpp-style`.
   - Вычищены чужие/диссертационные следы (`1.1.9`, `плёнк`, `Bi_m`, `Draft/`, `achievement_fig`, `Figs/src`, `/review-math`, `/review-formal`, `/review-content`, `CPR`, `GMRES`, `BiCGStab`, `IMPES`, `ОФП`, длинные тире).

4. **Интеграция в `audit-plan` (Шаг 8, коммит `2b3b16e`):**
   - В `.agents/skills/audit-plan/` (`SKILL.md`, `references/dimensions.md`, `checklists.md`, `templates.md`) добавлены проверки архитектурного встраивания по `architecture-map.md`, статический контроль C++20 через `check_cpp_style.py` и команды сборки/тестов `Injector`.

### Верификация (Шаг 9)

- `AGENTS.md bytes: 18144 (limit <= 24000)` – PASS.
- `FOREIGN_TRACES: 0` – PASS (сверхчувствительная проверка по всем 19 модифицированным/созданным `.md` файлам).
- `EM_DASH: 0` – PASS (вне допустимых исключений в правилах/антипримерах и `[[...]]` имён файлов).
- `Checked map paths: 78, Missing: 0` – PASS (все пути `.hpp`/`.h`/`.cpp` в `architecture-map.md` подтверждены на диске).
- `ROADMAP_IDS: OK` – PASS (дублей ID в `vault/roadmap/*.md` не обнаружено).
- Регресс C++ (`cmake` / `ctest`): `не нужен` согласно Режиму 3 (`type-debt.md`) – C++-код, `CMakeLists.txt`, `tests/`, `reports/` и `plans-2027/` не изменялись.
- Без правок `CHANGELOG.md` и `vault/00-home/текущие приоритеты.md` (Режим 3 `TOOL`).

Готово к ревью и влитию через `/merge TOOL-002` в базовую ветку `project-setup`.
