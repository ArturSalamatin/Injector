## Описание

После развёртывания навыка `cpp-style` и статического чекера `.agents/scripts/check_cpp_style.py` (`TOOL-001`) аудит проектной документации и навыков планирования выявил три системных пробела:
1. В репозитории отсутствует исчерпывающая машинно-ориентированная карта C++20-архитектуры (`абстрактный шаблон / базовый класс / интерфейс / тег` $\leftrightarrow$ `конкретные реализации` $\leftrightarrow$ `контракт (методы, using, концепты)` $\leftrightarrow$ `точки сборки в фабриках и обёртках`). Раздел 4 `.agents/project/models-and-notation.md` содержит лишь 7-строчную таблицу соответствия, а заметки `vault/atlas/` датированы `2026-04-22`, носят обзорный характер и не раскрывают контракты расширения.
2. Навыки `plan-task` и `audit-plan` не интегрированы ни с картой архитектуры, ни со стандартом `cpp-style` / `check_cpp_style.py` – при планировании новых задач по C++ отсутствует обязательный гейт проверки встраивания в существующие абстракции и соответствия правилам стиля.
3. В справочниках `.agents/skills/plan-task/references/` сохранились рудименты из другого проекта («специальность 1.1.9», «плёнки», `Bi_m`, `Draft/`, «положениях на защиту», опечатка `выводые` и др.).

## Границы задачи

- **Входит (In-scope):**
  1. Создание единого справочника `.agents/project/architecture-map.md` по прямому чтению актуальных заголовков `Injector/`, `LowCompressible/`, `GasProducer/` (слои сборки, сводная матрица абстракций/реализаций/контрактов по 7 доменам, рецепты расширения и перечень открытых архитектурных долгов `BUG-002`, `DEBT-002`–`DEBT-007`).
  2. Актуализация обзорных заметок `vault/atlas/` с приведением в соответствие текущему коду и перекрёстной привязкой к `.agents/project/architecture-map.md`.
  3. Интеграция `architecture-map.md` и `cpp-style` (`check_cpp_style.py --diff`) в `plan-task` (`SKILL.md`, `references/common.md`, `type-feat.md`, `type-debt.md`, `type-bug.md`, `type-res.md`, `type-val.md`), `audit-plan` (`SKILL.md`, `references/dimensions.md`, `references/checklists.md`), `.agents/agents/plan-auditor/agent.md` (при необходимости) и компактная ссылка в `AGENTS.md` (с сохранением размера $\le 24\,000$ байт; сейчас `17 744` байт).
  4. Полная вычистка чужих предметных следов и опечаток в `plan-task/references/` (и проверка `audit-plan/`).
- **Не входит (Out-of-scope):**
  - Изменение C++-кода ядра `Injector/`, `LowCompressible/`, `GasProducer/`, `InjectorUser/` и тестов `tests/` (рефакторинг кода вынесен в `BUG-002` и `DEBT-002`–`DEBT-007`).
  - Изменение `scientific-style` или LaTeX-документов `reports/`, `plans-2027/`.

## Затрагиваемая инфраструктура

| Компонент | Путь | Текущее состояние / сбой | Целевое состояние |
|---|---|---|---|
| Карта архитектуры агента | `.agents/project/architecture-map.md` | Файл отсутствует; в `.agents/project/models-and-notation.md` (`58` строк) есть только 7-строчная таблица | Полный контрактный справочник по всем 7 доменам `Injector/` + рецепты расширения + список долгов |
| Корневой контракт | `AGENTS.md` (`17 744` Б) | Нет ссылки на `architecture-map.md` | Компактная ссылка в `Key Architectural Invariants` / `When Uncertain` при размере $\le 24\,000$ Б |
| Атлас базы знаний | `vault/atlas/*.md` (`6` файлов от `2026-04-22`) | Обзорные заметки без точных контрактов `BCFunctorBase`, `EmptyJT`, `EquationView`, `NonlinearTemporalTerm` и связки `Wrapper`/`GasWrapper` | Актуализированы по коду и связаны с `.agents/project/architecture-map.md` |
| Навык `plan-task` | `.agents/skills/plan-task/SKILL.md`, `references/common.md`, `type-*.md` | Нет привязки к `architecture-map.md` и `cpp-style` / `check_cpp_style.py`; подтверждены чужие следы в `common.md:80`, `type-bug.md:9,21,37,43,47,54,102,106,118`, `type-debt.md:11`, `type-val.md:103` | Встроены гейт архитектурного проектирования и `cpp-style`; все чужие следы и опечатки удалены, пределы `type-bug.md` заменены на пределы `InjectorGPN` |
| Навык `audit-plan` | `.agents/skills/audit-plan/SKILL.md`, `references/dimensions.md`, `checklists.md` | В Измерениях 0/1B/2 и живом прогоне нет проверки встраивания по `architecture-map.md` и соответствия `cpp-style` | Добавлена проверка контрактов расширения, инвариантов `cpp-style` и запуска `check_cpp_style.py` |
| Агент-аудитор | `.agents/agents/plan-auditor/agent.md` | Проверить при планировании необходимость ссылки на `architecture-map.md` и `cpp-style` | Синхронизирован с обновлёнными правилами `audit-plan` (при необходимости) |

*Уточнение пути по проверке диска:* упомянутый в `00-draft.md` заголовок `CompressibleGasSolverFactory.hpp` фактически расположен по пути `Injector/Model/ReservoirProduction/CompressibleGasSolverFactory.hpp` (а не в `Injector/Model/Hydrodynamic/Compressible/Gas/`). Перечень недочитанных `.hpp` из `§1.2` `00-draft.md` подлежит обязательному чтению на этапах `/plan-task` и `/implement`.

## Согласованность с контуром проекта

- Изменения усиливают сквозную цепочку `draft` $\to$ `issue` $\to$ `plan-task` $\to$ `audit-plan` $\to$ `implement` $\to$ `merge`: на этапе `/plan-task` и `/audit-plan` требования к архитектуре и стилю C++20 становятся согласованными с требованиями `implement` (`cpp-style`, `TOOL-001`).
- Все проверочные команды совместимы с Windows PowerShell 5.1 (`;` вместо `&&`/`||`, `Select-String`, `Get-Item`).
- Затрагиваются только `.md`-документы в `.agents/`, `AGENTS.md` и `vault/atlas/` (без модификации `.agents/scripts/*.py`, `.agents/hooks.json` и C++-кода), что соответствует **Режиму 3** (`type-debt.md`) с обязательным циклом независимого аудита `plan-auditor` не менее **2 раундов** (по `plan-task/SKILL.md#L142` и `audit-plan/references/checklists.md#L17`).

## Варианты решения и ограничения

| Вариант | Суть | Плюсы и минусы | Статус |
|---|---|---|---|
| **1. Отдельный справочник `.agents/project/architecture-map.md` + интеграция в `plan-task`/`audit-plan` + обновление `vault/atlas/`** | Машинно-ориентированная карта рядом с `models-and-notation.md`, краткая ссылка в `AGENTS.md`, встраивание в навыки планирования и аудита, чистка рудиментов | Обслуживает все этапы цикла, не раздувает `AGENTS.md` (лимит `24 000` Б), отделяет архитектуру от синтаксического стиля `cpp-style` | **Выбран автором** (`2026-12-16`) |
| **2. Разместить карту внутри `.agents/skills/cpp-style/references/`** | Справочник внутри стилевого навыка | Хуже обнаруживается при постановке физических/архитектурных задач, дублирует `models-and-notation.md` | Отклонён автором |
| **3. Вписать полную карту модулей прямо в `AGENTS.md`** | Расширение корневого контракта | Раздувает `AGENTS.md` (риск превышения `24 000` Б) и перегружает контекст в не-C++ задачах | Отклонён |

**Отброшенные подходы и ограничения автора:**
- Прямое редактирование `plan-task`/`audit-plan` без отдельного `TOOL`-цикла отклонено пользователем.
- **Правило единого источника без выдумывания:** каждый класс, шаблонный параметр, метод и путь в `architecture-map.md` должен быть подтверждён прямым чтением `.hpp`-файлов (без переноса по памяти из старых заметок `vault/atlas/`).
- **Согласованность с `cpp-style`:** термины и контракты (`cptr<T>`, `EmptyJT`, концепты, `Eigen::Index`) должны строго совпадать со справочниками `.agents/skills/cpp-style/references/`.
- **Типографика и терминология:** строго среднее тире `–` (`U+2013`), ноль символов длинного тире (`U+2014`); термины по `vault/knowledge/glossary.md`.

## Проверочные пробы и критерии приёмки

- Проверка целостности плана: `python .agents/skills/audit-plan/scripts/check_plan_integrity.py` (`rc = 0`), минимум 2 раунда `plan-auditor` до вердикта ✅.
- Контроль размера корневого контракта: `(Get-Item AGENTS.md).Length -le 24000`.
- Поиск длинного тире и остаточных чужих следов в изменённых файлах `.agents/` и `vault/atlas/`: `Select-String` по шаблону `\u2014|1\.1\.9|плёнк|Bi_m|Draft/|выводые|защит|диссертац|автореферат` возвращает `0` совпадений.
- Проверка валидности всех относительных ссылок и wiki-ссылок `[[...]]` в обновлённых `.md`-файлах, а также подтверждение всех путей/символов в `architecture-map.md` прямым чтением `.hpp`.

## Укрупнённый план

1. **Снятие снимка и полное чтение недочитанных заголовков `Injector/`** (список из `§1.2` `00-draft.md`), проверка остаточных чужих следов по всем файлам `plan-task/` и `audit-plan/`.
2. **Создание `.agents/project/architecture-map.md`** (слои сборки, сводная матрица 7 доменов, рецепты расширения, реестр долгов) и добавление ссылки в `AGENTS.md`.
3. **Актуализация `vault/atlas/`** по текущему состоянию C++-заголовков и перекрёстная линковка с `architecture-map.md`.
4. **Интеграция в `plan-task`, `audit-plan` (и `plan-auditor` при необходимости)** + вычистка всех чужих предметных следов и опечаток.
5. **Финальная верификация:** проверка размера `AGENTS.md`, `Select-String` по запрещённым паттернам, проверка всех ссылок и согласованности с `cpp-style`.

## Ветка

`tool/tool-002/architecture-map-planning-integration` (база: `project-setup`)

## Приоритет

`P1`

## Связанные issues и задачи

- Зависит от: `TOOL-001` (реализована в коммитах `faa8bd8`, `9645323`, `e463e2b`, `0ba7b02`).
- Блокирует: `–` (косвенно улучшает планирование и аудит задач `BUG-002`, `DEBT-002`–`DEBT-007` и последующих `FEAT-*`).

## Связанные заметки vault

- Черновик: `vault/issues/tool-002/00-draft.md`
- Реестр: `vault/roadmap/инструменты проекта.md`
- Атлас: `vault/atlas/Архитектура проекта – модульная FVM-библиотека на C++20.md`, `vault/atlas/Model – коллектор, скважина, тепло, гидродинамика, фазы.md`, `vault/atlas/Solvers – FullImplicit и SplittingMethod.md`, `vault/atlas/Grids – 1D и 2D структурированные сетки.md`, `vault/atlas/Структура директорий и ключевые модули.md`
- Архитектура и стиль: `.agents/project/models-and-notation.md`, `.agents/skills/cpp-style/SKILL.md`
