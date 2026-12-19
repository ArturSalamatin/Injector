# Отчёт аудита плана: TOOL-002 (Раунд 2)

- **Файл плана:** `vault/plans/tool-002 architecture-map-planning-integration.md`
- **Тип задачи:** `TOOL`, подтип: `Подтип 5 (Инструменты), Режим 3`
- **Количество шагов:** `9`
- **Раунд:** `2` (фокус: `реализуемость`)

---

## Сводка раунда

- 🔴 Критические: `1`
- 🟡 Существенные: `2`
- 🔵 Мелкие: `2`
- Автофикс: `5`
- Требует решения автора: `0` (из них блокирующих: `0`)

---

## Находки

- 🔴 **[Измерение 1A/3, шаги 1, 3]** Инверсия осей (`Z` и `R`) в описании `SplittingMethod::{SplitX, SplitY}` в `.agents/project/architecture-map.md` (Шаг 1) и `vault/atlas/Solvers – FullImplicit и SplittingMethod.md` (Шаг 3)
  > `1D трёхдиагональные матрицы вдоль Z (SplitX) и R (SplitY)` (Шаг 1); `SplitX (BaseSplit): 1D трёхдиагональные СЛАУ вдоль Z (ConvectionX)` / `SplitX.hpp | Расщепление вдоль первой координаты (Z)` / `SplitY.hpp | Расщепление вдоль второй координаты (R)` (Шаг 3)
  **Суть:** По реальному коду `Injector/Solver/SplittingMethod/SplitX.hpp#L3-L6, L33-L36, L53-L55, L75` класс `SplitX` («расщепление по первой координате») строит матрицы **вдоль второй координаты (`R`)** с использованием `face_vals_axes2` и `face_area_axes2` (по одной матрице на строку `Z`), а `SplitY.hpp#L3-L6, L32-L35, L52-L54, L74` строит матрицы **вдоль первой координаты (`Z`)** с использованием `face_vals_axes1` и `face_area_axes1` (по одной матрице на столбец `R`). Это также подтверждено `SplittingMethod/Solver.hpp#L291, L316, L364, L392` (`splitX` использует `get_heat_flow_in_axes2()`, `splitY` – `get_heat_flow_in_axes1()`).
  **Риск:** Ошибка из устаревшей заметки `vault/atlas/` 2026-04-22 закрепилась бы в новом контрактном справочнике `architecture-map.md`, вызвав перепутывание `axes1`/`axes2` при доработке или отладке ADI-решателя.
  **Правка плана:** «Стало» шага 1 и шага 3 – описание `SplitX` (`R`, `face_vals_axes2`, `ConvectionX`) и `SplitY` (`Z`, `face_vals_axes1`, схема `Y → X → X → Y`) исправлено по коду `SplitX.hpp`, `SplitY.hpp` и `SplittingMethod/Solver.hpp`.

- 🟡 **[Измерение 0A/2, шаг 5]** Пропущен чужой след (`biblio/*.py и текста работы`) в `.agents/skills/plan-task/SKILL.md#L99` непосредственно за строкой `L98`, редактируемой на Шаге 5
  > `3. **Малый TOOL/DEBT (Режим 3 из references/type-debt.md):** если задача меняет только .agents/skills/, настройки или vault/ (без .agents/scripts/*.py, хуков, biblio/*.py и текста работы), сохраняется Регресс: не нужен (без сборки LaTeX)...`
  **Суть:** В каталоге `biblio/` на диске содержатся только `author.bib` и `external.bib` (`biblio/*.py` не существует), а в `type-debt.md#L23` Режим 3 уже определён как `(без .py, хуков и C++-кода)`. Шаг 5 редактировал соседнюю строку `L98` в `plan-task/SKILL.md`, но оставлял `L99` без очистки.
  **Риск:** Сохранение несуществующего пути `biblio/*.py` и диссертационной оговорки в основном файле `plan-task/SKILL.md`.
  **Правка плана:** «Стало» шага 5 – блок замены `L98` расширен на `L98-L99`, где `biblio/*.py и текста работы` заменено на `и C++-кода`, а `(без сборки LaTeX)` на `(без сборки C++ / LaTeX)`; шаблон проверки дополнен `biblio/\*\.py|текста работы`.

- 🟡 **[Измерение 0A/2, шаг 7]** Ошибочное исключение `.agents/skills/plan-task/references/type-res.md` в Шаге 7: в файле присутствуют чужие численные/фильтрационные термины и отсутствует интеграция `architecture-map.md`/`cpp-style`
  > `*(В type-res.md в ходе Baseline чужих следов не выявлено – файл оставляется без изменений).*`
  **Суть:** Хотя `00-draft.md` (§0 п.3 и §3 п.4) явно включал `type-res.md` в область `TOOL-002`, на диске в `type-res.md` остались чужие термины: `CPR/GMRES` (`L14`), `предельные случаи ОФП` (`L15`), `BiCGStab vs LGMRES, IMPES vs FIM` (`L16`), а на `L27` и `L39` отсутствуют ссылки на `.agents/project/architecture-map.md` и `.agents/skills/cpp-style/SKILL.md` (`check_cpp_style.py --diff`).
  **Риск:** При планировании исследовательских задач `RES-*` агент будет ориентироваться на решатели и многофазные термины другого проекта вместо `Eigen::SparseLU`, `SimpleIterationSolver`, `FullImplicit::Solver`, `SplittingMethod::Solver` и контрактов `architecture-map.md`.
  **Правка плана:** «Стало» шага 7 (а также шапка, §1 и проверки Шага 7 и Шага 9) – добавлен `Файл 3: .agents/skills/plan-task/references/type-res.md` с заменой чужих терминов на реальные схемы и пределы `InjectorGPN` и встраиванием `architecture-map.md`/`cpp-style`.

- 🔵 **[Измерение 4B, шаг 8]** В `.agents/skills/audit-plan/references/dimensions.md#L130` (в той же секции живого прогона, которую редактирует Шаг 8) осталась устаревшая команда `ctest --test-dir build` вместо `build_tests`. **Правка плана:** «Стало» шага 8 – добавлена замена `dimensions.md#L130` на `cmake --build --preset release` и `cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure`.

- 🔵 **[Измерение 4B, шаг 9]** В проверочном скрипте Шага 9 файл `plan-task/SKILL.md` не входил в `$emDashNonAtlas` (без явного фильтра для служебного маркера `#L120`), а `$mapPaths` проверял только пути с префиксом `Injector/`. **Правка плана:** «Стало» шага 9 – добавлена проверка `.agents/skills/plan-task/SKILL.md` на `\u2014` с исключением строки `L120` и расширен шаблон `$mapPaths` на `(Injector|LowCompressible|GasProducer)/...`.

---

## Результаты живого прогона

- **Сборка и тесты:** *не требуется (Режим 3 `TOOL` – изменяются только `.md` файлы в `.agents/`, `AGENTS.md` и `vault/atlas/`, C++-код и `tests/` не затронуты)*
- **Текстовые проверки (`check_plan_integrity.py` / `py_compile` / `check_cpp_style.py` / дубли ID):** `check_plan_integrity.py` до и после автофикса R2: `PASS (lines=2470, h1=1, start=1, steps=9, rc=0)`; `python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName`: `EXIT=0`; `python .agents/scripts/check_cpp_style.py --help`: `EXIT=0`; дублей ID в `vault/roadmap/*.md`: `0`; размер `AGENTS.md` после симуляции Шага 2: `17 941` Б (LF) / `18 144` Б (CRLF) $\le 24\,000$ Б.
- **Пробы (`vault/issues/tool-002/probes/probe_tool-002_audit_r2.py`):** пройдена полная симуляция пошагового применения всех `53` блоков `Было:`/`Стало:` (`0` ошибок); проверены `174` C++-символа в `Injector/`/`LowCompressible/`/`GasProducer/` (`0` отсутствующих), все `12` ссылок вида `файл#Lстрока` (`0` ошибок), все `[[wikilinks]]` в `vault/atlas/*.md` (`0` битых ссылок) и отсутствие нецелевых чужих следов / `\u2014` во всех целевых файлах после симуляции (`0` неожиданных совпадений, `ASSERT OK`).
- **Блоки «Было»:** проверено `53` блока, совпадение: `100%` (каждый фрагмент уникален на диске и при последовательном применении).
- **Контроль Git-базы:** ветка `project-setup`, `git rev-list --left-right --count project-setup...HEAD` = `0 0`.

---

## Требует решения от пользователя

Все выявленные проблемы исправлены автоматически.

---

## Вердикт

- **Вердикт:** `⚠️ Условно готов`
- **Следующий раунд:** `нужен`
- **Обоснование:** В Раунде 2 выявлено и исправлено автофиксом `1` критическое 🔴 замечание (инверсия осей `SplitX`/`SplitY` в Шагах 1 и 3 относительно кода `SplitX.hpp`/`SplitY.hpp`), а также `2` существенных 🟡 замечания (остаточные следы в `plan-task/SKILL.md#L99` и `type-res.md`). Согласно регламенту `audit-plan` (`checklists.md` §1 п.1: любая находка 🔴 требует перепроверки автофикса на следующем проходе при лимите до 3 раундов), требуется Раунд 3 (фокус: *Инфраструктура*) для контрольной верификации внесённых исправлений.
