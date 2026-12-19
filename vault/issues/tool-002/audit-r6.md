# Отчёт аудита плана: TOOL-002 (Раунд 6)

- **Файл плана:** `vault/plans/tool-002 architecture-map-planning-integration.md`
- **Тип задачи:** `TOOL`, подтип: `Подтип 5 (Инструменты), Режим 3`
- **Количество шагов:** `9`
- **Раунд:** `6` (фокус: `контрольная верификация и инфраструктура`)

---

## Сводка раунда

- 🔴 Критические: `1`
- 🟡 Существенные: `1`
- 🔵 Мелкие: `1`
- Автофикс: `3`
- Требует решения автора: `0` (из них блокирующих: `0`)

---

## Находки

- 🔴 **[Измерение 4B/6, шаг 9]** Скрипт финальной верификации Шага 9 (`$badTraces`) в PowerShell 5.1 ложно падает с `Foreign traces remain!` даже на чистом результате плана
  > `$badTraces = Select-String -Path $targets -Pattern "1\.1\.9|плёнк|Bi_m|Draft/|выводые|защит|диссертац|автореферат|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|manuscripts|checklist:|text-check\.py|biblio/\*\.py|текста работы|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП"`
  **Суть:** Живой прогон полного скрипта Шага 9 в симуляции всех 54 блоков (`_work/2026-12-16_tool002_sim` из `probe_tool-002_audit_r6.py`) завершился исключением `Foreign traces remain! (EXIT: 1)` по двум причинам: (1) без `-CaseSensitive` командлет `Select-String` в PowerShell 5.1 регистронезависим, из-за чего подстрока `CPR` срабатывает внутри `Hydrostati[cPr]essure` в создаваемой `.agents/project/architecture-map.md:64` и обновляемой `vault/atlas/Архитектура проекта – модульная FVM-библиотека на C++20.md:53`; (2) `manuscripts` срабатывает на легитимной неизменяемой строке `AGENTS.md:131` (`For \`reports/*.tex\`, \`plans-2027/*.tex\`, \`.docx\` reports, and journal manuscripts (\`Submissions/\`):`).
  **Риск:** При выполнении Шага 9 в чистом worktree финальная проверка прервётся ошибкой `Foreign traces remain!` и заблокирует завершение реализации `/implement`.
  **Правка плана:** Шаг 9 (`L2388`) – в команду `Select-String` добавлен флаг `-CaseSensitive` и фильтр `| Where-Object { $_.Line -notmatch 'journal manuscripts' }`; повторный живой прогон скрипта Шага 9 целиком подтвердил `EXIT: 0`, `FOREIGN_TRACES: 0`, `EM_DASH: 0`, `Checked map paths: 78, Missing: 0`, `ROADMAP_IDS: OK`.

- 🟡 **[Измерение 4B, шаг 7]** Команда `Профильная проверка` Шага 7 даёт ложное срабатывание на слове `предположения` в `type-res.md:15`
  > `- Профильная проверка: \`Select-String -Path ".agents/skills/plan-task/references/type-bug.md",".agents/skills/plan-task/references/type-val.md",".agents/skills/plan-task/references/type-res.md" -Pattern "1\.1\.9|плёнк|Bi_m|выводые|защит|положен|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП|\u2014"\` -> ожидается \`0\` совпадений.`
  **Суть:** Подстрока `положен` совпадает со словом `предположения` в обновлённой строке `type-res.md:15` (`теоретического предположения`), возвращая 1 срабатывание вместо обещанных `0` совпадений.
  **Риск:** Исполнитель получит ложное несоответствие ожидания при проверке после Шага 7.
  **Правка плана:** Шаг 7 (`L2171`) – добавлен флаг `-CaseSensitive` и шаблон `положен` заменён на `\bположени` (не срабатывает на `предположения`, отлавливает `положениях`/`положений`); повторный прогон в `probe_tool-002_audit_r6.py` вернул пустой вывод (`0` совпадений).

- 🔵 **[Измерение 4B/6, шаг 9]** При запуске скрипта Шага 9 из временного `.ps1`-файла в PowerShell 5.1 без UTF-8 BOM кириллические байты (в частности `ё` в `плёнк`) вызывают `ParserError`. **Правка плана:** Шаг 9 (`L2423`, `Подводные камни:`) – добавлено указание сохранять временный `.ps1` в UTF-8 с BOM (`utf-8-sig`) либо выполнять команды напрямую в терминале.

---

## Результаты живого прогона

- **Сборка и тесты:** *не требуется (Режим 3 `TOOL` – изменяются только `.md` файлы в `.agents/`, `AGENTS.md` и `vault/atlas/`, C++-код, `CMakeLists.txt` и `tests/` не затрагиваются)*
- **Текстовые и скриптовые проверки (`check_plan_integrity.py` / `py_compile` / `check_cpp_style.py` / дубли ID / baseline):**
  - `check_plan_integrity.py` до и после автофикса: `PASS (lines=2473, h1=1, start=1, steps=9, rc=0)`; `check_plan_integrity.py --test-suite`: `6/6 PASS`;
  - `python -m py_compile` на `.agents/scripts/*.py` и `check_plan_integrity.py`: `rc=0`;
  - `python .agents/scripts/check_cpp_style.py --diff`: `0 ERROR, 0 WARN (rc=0)`;
  - контрольная сверка ключевых C++-символов (`Defines.h`, `Grids1D.hpp`, `History.hpp`, `PhaseProperties.hpp`, `CrossFlow.hpp`, `CompressibleGasSolverFactory.hpp`, `EquationView.hpp`, `Solver.hpp`, `TemperatureField.hpp`, `HeatSolver.hpp`, `SomeFluidField.hpp`, `WellBottomHolePressureControl.hpp`, `WellSurfacePressureControl.hpp`, `32` файла `tests/*_test.cpp`): `100%` совпадение с картой архитектуры и `vault/atlas/`.
- **Пробы (`vault/issues/tool-002/probes/probe_tool-002_audit_r6.py`):** выполнена полная материализация всех `54` блоков плана (`1` новый файл + `53` блока `Было:`/`Стало:`) в изолированной симуляции `_work/2026-12-16_tool002_sim` (удалена по завершении пробы) и **живой запуск** скриптов проверки Шагов 1–9 в PowerShell 5.1:
  - Шаг 9 целиком (`AS-IS` из обновлённого плана): `EXIT: 0`, `AGENTS.md bytes: 17941 (limit <= 24000)`, `FOREIGN_TRACES: 0`, `EM_DASH: 0`, `Checked map paths: 78, Missing: 0`, `ROADMAP_IDS: OK`;
  - Шаги 1, 2, 4, 5, 6, 7, 8: все проверки `rc=0`, положительные пороги соблюдены (`Step5_pos=11 >= 6`, `Step6_pos=13 >= 8`, `Step8_pos=12 >= 7`), все негативные фильтры вернули `0` совпадений;
  - сквозной расширенный скан по всем изменённым файлам `.agents/skills/`: `0` остаточных диссертационных/инородных следов.
- **Блоки «Было»:** проверено `53` блока (+ `1` новый файл), совпадение: `100%`.
- **Контроль Git-базы:** ветка `project-setup`, `git rev-list --left-right --count project-setup...HEAD` = `0 0`.

---

## Требует решения от пользователя

Все выявленные проблемы исправлены автоматически.

---

## Вердикт

- **Вердикт:** `⚠️ Условно готов`
- **Следующий раунд:** `нужен`
- **Обоснование:** В Раунде 6 живым прогоном финального скрипта Шага 9 на полной симуляции плана выявлен и исправлен автофиксом `1` критический 🔴 дефект (ложное срабатывание регистронезависимого `CPR` внутри `HydrostaticPressure` и `manuscripts` в `AGENTS.md:131`, приводившее к `EXIT: 1`), `1` существенный 🟡 дефект фильтра Шага 7 (`положен` $\to$ `\bположени`) и `1` мелкое 🔵 уточнение по UTF-8 BOM для `.ps1`. Согласно регламенту `audit-plan` (`checklists.md` §1 п.1), внесённый автофикс критического замечания должен быть перепроверен на следующем раунде.
