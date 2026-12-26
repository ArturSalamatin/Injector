# Общий каркас планирования, 5 слоёв верификации и шаблоны (`plan-task`)

Данный справочник задаёт общие правила, таблицу рабочих мест и 5 слоёв верификации (синхронизированную с `/implement`), канонический скелет шага и файла плана, регламенты проб и опроса автора, 3 раунда самоконтроля и команды PowerShell.

Все формулы в планах оформляются в LaTeX (`$…$` или `$$…$$`). В текстах используется только среднее тире «–» (U+2013); длинное тире (U+2014) запрещено. Все относительные пути отсчитываются от корня репозитория `d:\Lessons\Grants\2025\GPN\Injector`.

---

## 1. Рабочие места и 5 слоёв верификации

| Слой проекта | Целевые файлы | Команда сборки и профильной проверки | Базовая ветка `<base>` |
|---|---|---|---|
| **1. Ядро и бинарники (C++20)** | `Injector/`, `LowCompressible/`, `GasProducer/`, `CMakeLists.txt`, `LowCompressible/CMakeLists.txt`, `GasProducer/CMakeLists.txt` (конфиги JSON: `LowCompressible/separators.json`, `GasProducer/separators.json`) | Baseline на `<base>`: `python .agents/scripts/check_cpp_style.py <целевые_файлы>`; в worktree `<W>` перед коммитом: `python .agents/scripts/check_cpp_style.py --diff --repo "<W>"`, по всей ветке: `--diff --repo "<W>" --base <base>`; сборка: `cmake -S "<W>" -B "<W>\build" -G "Visual Studio 17 2022" -DFETCHCONTENT_SOURCE_DIR_JSON="<КОРЕНЬ>\build\_deps\json-src"; cmake --build "<W>\build" --config Release; cmake --build "<W>\build" --config Debug` (в корне на `<base>`: `cmake --preset default; cmake --build --preset release; cmake --build --preset debug` без повторного `cmake --preset debug`, т.к. `binaryDir` общий; 0 новых warning MSVC); при правке `Wrapper.*`/`GasWrapper.*`/`main.cpp`/`gas_main.cpp` – smoke-прогон `LowCompressible.exe`/`GasProducer.exe` в `<W>\_work\` (скопировать `*_launch.json`, `separators.json` и `input/*.csv`, запускать из `<W>\_work\` через `"" | <exe>` для закрытия `getchar()`); при правке Doxygen – `cmake --build "<W>\build" --target all-artifacts` | текущая активная ветка |
| **2. Тесты (Catch2 / CTest)** | `tests/*_test.cpp`, `tests/test_data/`, `tests/CMakeLists.txt` | `python .agents/scripts/check_cpp_style.py --diff --repo "<W>"` (и `--base <base>` в финале); `cmake -S "<W>\tests" -B "<W>\build_tests" -G "Visual Studio 17 2022" -DFETCHCONTENT_SOURCE_DIR_CATCH2="<КОРЕНЬ>\build_tests\_deps\catch2-src" -DFETCHCONTENT_SOURCE_DIR_JSON="<КОРЕНЬ>\build\_deps\json-src"`; `cmake --build "<W>\build_tests" --config Release`; `ctest --test-dir "<W>\build_tests" -C Release --output-on-failure` (и `--config Debug` / `-C Debug`, строго последовательно, без `-j`; при добавлении `test_data/` обязателен `POST_BUILD` в `$<TARGET_FILE_DIR:...>`!) | текущая активная ветка |
| **3. Скрипты, пробы и LaTeX** | `vault/issues/<id-lowercase>/probes/*.py`, `reports/*.tex`, `reports/BeggsBrill/*.tex`, `plans-2027/*.tex` | `python -m py_compile <файл.py>`, живой прогон пробы; для `plans-2027/`: `powershell -NoProfile -ExecutionPolicy Bypass -File plans-2027/build.ps1 -Documents main,work-plan,details` + `text_check.py plans-2027/*.tex` + `check_tex.py plans-2027 --allow-unused-labels --allow-uncited-bib`; для `reports/`: 2 прохода `xelatex -interaction=nonstopmode` из каталога `.tex` + `text_check.py <файл.tex>` + `check_tex.py <файл.tex или каталог> --allow-unused-labels --allow-uncited-bib` (и `verify_bib.py biblio/external.bib` только при изменении/использовании `.bib`) | текущая активная ветка |
| **4. База знаний Vault** | `vault/` (`00-home/`, `atlas/`, `knowledge/`, `roadmap/`, `knowledge/glossary.md`) | Проверка целей wiki-ссылок `[[…]]`, проверка дублей ID в `vault/roadmap/*.md` | текущая активная ветка |
| **5. Инструменты и инфраструктура** | `.agents/`, `AGENTS.md` | Живой запуск модифицированного скрипта/хука (`pre_tool_guard.py`, `warn_on_compiler_warnings.py`, `check_cpp_style.py`) и регрессия против `<base>` (`git show <base>:<путь>`) | текущая активная ветка |

*Ограничение worktree:* `refs/` и `plans-2027/*.pdf` отслеживаются в Git и попадают в worktree; неотслеживаемые материалы (`reports/*.docx`, `reports/*.pdf`, `_work/`, условный `.agents/project/passport.local.json`) читаются из основного каталога `d:\Lessons\Grants\2025\GPN\Injector\` и отсутствуют в `.worktrees/<id-lowercase>`. Подмодуль `deps/eigen` обязателен для сборки и инициализируется в worktree с `--reference` (`.doxygen/awesome-css` – только при сборке `docs`).

---

## 2. Канонический скелет шага плана

Каждый шаг плана обязан быть самодостаточным, чтобы исполнитель (`/implement`) в изолированном worktree `<W>` выполнил его без контекста диалога. На файл плана действует свободный бюджет токенов (`Uncapped token budget`): полнота деталей приоритетнее краткости. Запрещены «телеграфные» заглушки в `**Контекст:**`, `**Что сделать:**`, `Стало:` и `**Проверка после шага:**` («обновить по аналогии», «добавить обработку ошибок», «написать тесты», «и т.д.») без перечисления конкретных файлов, функций, сигнатур, условий, формул LaTeX, команд и ожидаемых выводов. Вместо треугольных заполнителей профильных слотов подставляются блоки из выбранного `references/type-*.md`.

```markdown
### Шаг N: <Краткое название шага>

**Цель:** Одно ясное предложение, фиксирующее научный, текстовый или технический результат шага.  
**Файлы:** `<полные относительные пути от корня проекта>`  
**Охват / Место / Label:** `<строки, label eq:/sec:/fig:/tab:, место вставки, точки сценария или элементы инструмента>`

**Контекст:**
Что сейчас на диске, почему требуется изменение (физическое или логическое «ПОЧЕМУ»), каким должно стать целевое состояние, какие граничные условия и ограничения автора действуют на этом шаге.
- Первоисточник / Эталон: `[[<AuthorYear>]]` (формула, с. N) / черновик `00-draft.md` / проба `probes/<скрипт>.py` / `[[заметка]]`.
- [Слот профиля]: <место в 4-звенной цепочке (BUG) | строки Таблицы 2.2 (FEAT) | режим и расчётный параметр (VAL) | подтип и режим (DEBT/TOOL) | гипотезы H0/H1 и конфигурация стенда (RES)>.
- Связи: `\eqref{eq:…}`, приоритеты `[[текущие приоритеты]]`, контракты `.agents/project/architecture-map.md`, нотация `.agents/project/models-and-notation.md` / `vault/atlas/`, стиль `.agents/skills/cpp-style/SKILL.md`.

**Что сделать:**
1. … (конкретные действия, параметры, ветвления, контракты без «по аналогии»)
2. …

**Изменения:** *(включается для всех шагов, изменяющих текст, код, конфигурацию или vault; при создании нового файла вместо «Было» пишется `Новый файл: <путь>`; для исследовательских шагов `RES` вместо дословного текста документа допускается фиксация целевой структуры заметки в `vault/issues/<id-lowercase>/` или `vault/knowledge/` и перечня гипотез/развилок; в VAL шаги 2–4 в `probes/` не правят `.tex`)*
Было:
    <дословный фрагмент с диска или с базовой ветки <base> (2–5+ строк контекста), чтобы edit_file однозначно нашёл Target; либо «Новый файл: <путь>»>
Стало:
    <полный новый фрагмент без сокращений и многоточий: все формулы LaTeX, функции, аргументы и ветвления выписаны целиком; для VAL – трёхветвевое Стало (по исходу сверки); при отсутствии источника – явная пометка «материал от автора»>

*(Для «Переработки раздела» в DEBT сюда включается Таблица «Было – Стало» из `type-debt.md` для доказательства сохранения смысла).*

**Проверка после шага:**
- Профильная проверка: `<точные команды: check_cpp_style.py --diff --repo "<W>" (или целевые пути) / cmake --build / ctest -R <фильтр> / smoke CLI / py_compile / проба / проверка дублей ID + ожидаемый результат>`
- Регресс: `быстрый` | `полный` | `не нужен` – `<явное обоснование выбора>`
- Инструменты / Математика / Vault: `<контракты architecture-map.md / размерности и пределы / сравнение stdout с <base> / цели [[…]]>`

**Подводные камни:** Ссылки на номера пунктов профильного чеклиста из `type-*.md` и конкретная мера купирования.  
**Зависимости:** Требует: шаг M. Блокирует: шаг K.  
**Оценка:** ~N элементов/строк, ~M минут.
```

### Правила поля «Регресс»:
- **`быстрый`** – по умолчанию для локальных правок C++/скриптов без изменения общих заголовков `Injector/` и численных схем (сборка нужного таргета и запуск отфильтрованного Catch2-теста `ctest --test-dir build_tests -C Release -R "<тест>" --output-on-failure`).
- **`полный`** (`cmake --build "<W>\build" --config Release` + `--config Debug` + при изменении `tests/CMakeLists.txt` или `tests/test_data/` переконфигурация `build_tests` с `-DFETCHCONTENT_SOURCE_DIR_CATCH2="<КОРЕНЬ>\build_tests\_deps\catch2-src"` и `-DFETCHCONTENT_SOURCE_DIR_JSON="<КОРЕНЬ>\build\_deps\json-src"` + сборка `build_tests` и полный последовательный `ctest --test-dir "<W>\build_tests"` в `Release` и `Debug` без `-j` + для `Wrapper.*`/`GasWrapper.*` smoke-прогон `LowCompressible.exe`/`GasProducer.exe` из `<W>\_work\` через `"" | <exe>` с копированием входных JSON/CSV) – назначается, если шаг меняет уравнения, дискретизацию, матрицу Якоби, термодинамические коэффициенты (`JT_FieldFactory`), граничные условия скважин, `CMakeLists.txt` или общие структуры `Injector/` (проверка обоих конфигов обязательна для отлова `assert`/`NDEBUG`).
- **`не нужен`** – назначается с явным обоснованием для шагов, меняющих только `vault/` или `.agents/` без затрагивания C++-кода и тестов.

---

## 3. Унифицированный шаблон файла плана (`vault/plans/<id-lowercase> <slug>.md`)

```markdown
---
tags: [план, <BUG|DEBT|TOOL|FEAT|RES|VAL>, <подтип/тема>]
date: YYYY-MM-DD
issue: <ID задачи>
github: <номер issue или null>
branch: <bug|debt|tool|feat|res|val>/<id-lowercase>/<slug>
base: <текущая активная ветка | plan-2027-stage | project-setup>
base_commit: <короткий SHA на <base>, фиксируется один раз>
# Профильные и опциональные поля:
# depends_on: [<ID-зависимости>, ...]   # если есть невлитые задачи из «Зависит от:»
# sources: [<AuthorYear>, ...]           # для FEAT
# tolerance: "<строка допуска>"          # для VAL
# iteration: 1                           # для RES
status: на аудите # при --no-audit: готов к реализации (без аудита); в 'готов к реализации' переводится после финального ✅
---

# План задачи <ID>: <Краткое название>

**Ветка:** `<branch>`  
**Базовая ветка:** `<base>` (`base_commit: <SHA>`)  
**Тип / Подтип:** `<тип и подтип из type-*.md>`  
**Источники / Эталон / Затронутые файлы:** `<по профилю type-*.md>`

---

## 1. Текущее состояние (Baseline) и границы задачи

<Границы `In-scope`/`Out-of-scope` из `00-draft.md` (либо восстановленные на диске для старых задач без черновика); точные числа и цитаты на `<base>`, подтверждённые командами PowerShell или пробами из `probes/extracts/`; снимок лога сборки при изменении текста или файлов сборки; статус верификации гипотез `1.2` из черновика>.

## 2. Профильный анализ

<Для BUG: Доказательство ошибки и Четырёхзвенная цепочка ошибки (§2.2).
Для DEBT/TOOL: Целевое состояние с целевыми числами.
Для FEAT: Таблица 2.2 («Содержание по источнику») с пометками «восстановлен» / «материал от автора».
Для VAL: Метрика, числовой допуск (до расчёта) с физическим обоснованием и таблица сценария.
Для RES: Исследовательский вопрос, гипотезы H0/H1, критерий успеха/провала и конфигурация базового стенда.>

## 3. Варианты реализации, отброшенные пути и ограничения автора

<Минимум 2 варианта, сравнение и обоснование выбора по критериям профильного модуля `type-*.md`; перенесённые из `00-draft.md` отброшенные гипотезы/тупики с причинами отказа и явные ограничения/критерии приёмки от автора>.

## 4. Подводные камни

<Размеченный профильный чеклист из `type-*.md` (12 для BUG, 10 для DEBT/TOOL, 15 для FEAT, 15 для VAL, 8 для RES) со статусами ✅ / ⚠️ / ❌ и мерами купирования>.

## 5. Пошаговый план реализации

<Последовательность шагов по Разделу 2 (не более 15 шагов)>.

## 6. Стратегия проверки и Критерии завершения

<Проверка, Как, Ожидание, Предотвращает + профильный чеклист Definition of Done из `type-*.md`>.

## 7. Обнаруженные сопутствующие проблемы

<Попутные дефекты; блокирующие выносятся в предварительный шаг, остальные регистрируются после плана>.

## 8. Верификация плана (3 раунда самоконтроля)

<Отчёт о прохождении Раунда 1 (Полнота), Раунда 2 (Корректность) и Раунда 3 (Автономность)>.

---

## Как начать работу по этому плану

1. Прочитай этот план целиком и связанные заметки `vault/`. Если во frontmatter указано `depends_on:`, убедись, что блокирующие ветки уже влиты в `<base>`, и при необходимости освежи блоки `Было:` по новому состоянию `<base>`.
2. Учти, что `refs/` и `plans-2027/*.pdf` отслеживаются в Git и попадают в worktree; неотслеживаемые материалы (`reports/*.docx`, `reports/*.pdf`, `_work/`, условный `.agents/project/passport.local.json`) лежат только в основном каталоге `d:\Lessons\Grants\2025\GPN\Injector\`.
3. Ветку `<branch>` и изолированный worktree `<W>` = `d:\Lessons\Grants\2025\GPN\Injector\.worktrees\<id-lowercase>` создаёт `/implement <ID>` от `<base>` (вручную ветку не создавать; все пути редактирования и сборки – строго внутри `<W>`, относительные пути и `<КОРЕНЬ>\build*` не использовать). При создании `<W>` инициализируй подмодуль `deps/eigen` (`git -C "<W>" submodule update --init --reference "d:\Lessons\Grants\2025\GPN\Injector\.git\modules\deps\eigen" deps/eigen`, а `.doxygen/awesome-css` – только при сборке `docs`).
4. Сними стартовый baseline строго в `<W>`:
   - для бинарников (`LowCompressible`, `GasProducer`):
     `cmake -S "<W>" -B "<W>\build" -G "Visual Studio 17 2022" -DFETCHCONTENT_SOURCE_DIR_JSON="d:\Lessons\Grants\2025\GPN\Injector\build\_deps\json-src"; cmake --build "<W>\build" --config Release; cmake --build "<W>\build" --config Debug`
   - для C++-тестов (Слой 2, без сети за счёт локальных кешей Catch2 и nlohmann_json):
     `cmake -S "<W>\tests" -B "<W>\build_tests" -G "Visual Studio 17 2022" -DFETCHCONTENT_SOURCE_DIR_CATCH2="d:\Lessons\Grants\2025\GPN\Injector\build_tests\_deps\catch2-src" -DFETCHCONTENT_SOURCE_DIR_JSON="d:\Lessons\Grants\2025\GPN\Injector\build\_deps\json-src"; cmake --build "<W>\build_tests" --config Release; ctest --test-dir "<W>\build_tests" -C Release --output-on-failure` (а также `--config Debug` / `-C Debug` на финале и при проверке `assert`/`throw`, строго последовательно, без `-j`);
   - для `vault/` и инструментов без сборки C++: контрольный запуск скрипта/пробы и Grep;
   - для `VAL` и `RES`: соблюдай инвариант безопасности – пробы расчёта в `<W>\vault\issues\<id-lowercase>\probes\` вызывают бинарники только из `<W>\build\...\Release\*.exe`, складывают временные выводы в `<W>\_work\` и не ломают продуктивные заголовки `Injector/`.
5. Выполняй шаги последовательно от Шага 1 в `<W>`, коммитя явные списки файлов и отделяя `vault:` от `text:`/`fix:`/`feat:`/`docs:`.
```

---

## 4. Шаблон комментария в GitHub Issue (`03-comment-plan.md`)

Сохраняется в `vault/issues/<id-lowercase>/03-comment-plan.md` и публикуется через `gh issue comment --body-file`:

```markdown
## План задачи <ID> подготовлен

- **Файл плана:** `vault/plans/<id-lowercase> <slug>.md`
- **Тип / Подтип:** <BUG | DEBT | TOOL | FEAT | RES | VAL> (<подтип>)
- **Ветка реализации:** `<branch>` (базовая: `<base>`)
- **Количество шагов:** <N>
- **Ключевые параметры:** <для BUG: затронутые модули/файлы и `\label`; для DEBT/TOOL: охват было → станет; для FEAT: источники и новые символы/`\label`; для VAL: эталон, допуск и число точек сценария>
- **Статус:** на аудите *(при `--no-audit`: готов к реализации (без аудита))*
```

---

## 5. Правила работы с пробами, числами и опросом автора

### 5.1. Правила проб и чисел baseline
- Каждое число в плане (число `% TODO`, вхождений символа, строк таблиц, байтов, страниц, предупреждений лога) должно сопровождаться точной командой или ссылкой на скрипт-пробу в `vault/issues/<id-lowercase>/probes/`.
- Числа baseline **всегда перепроверяются живым запуском команды** на диске (`<base>`), а не копируются из старого описания задачи.
- Длинные списки и выводы команд сохраняются в выписку `vault/issues/<id-lowercase>/probes/extracts/<имя>.md`, а в план помещается только сводка и ссылка на выписку.
- Утверждение о содержимом статьи-источника или кандидате в расхождение формулируется только после просмотра окружающего контекста, а не по изолированной строке Grep.
- Пробы на Python соблюдают `единый формат проб`: `sys.stdout.reconfigure(encoding="utf-8")`, чтение `utf-8-sig`, запись `open(..., "w", encoding="utf-8", newline="\n")` (без `>`, `Out-File` и `Set-Content`), регулярные выражения в файле скрипта (не в heredoc), временные дампы в `_work/YYYY-MM-DD_<name>.<ext>` (с последующим удалением).

### 5.2. Регламент опроса автора при развилках
1. **Малое число вопросов ($\le 8$):** задаются через `ask_question` (до 4 вопросов за вызов, рекомендуемый вариант первым с пометкой `(Recommended)`).
2. **Большое число однотипных развилок ($> 8$):** сводятся в выписку `vault/issues/<id-lowercase>/probes/extracts/<шаг>-recommendations.md` (шаблон в `type-debt.md`); индивидуальные вопросы через `ask_question` задаются только по пунктам, затрагивающим приоритеты проекта, итоговые выводы или опубликованные утверждения, а для остальных задаётся один сводный вопрос о принятии таблицы рекомендаций.
3. **Предварительные решения:** ответы автора с оговорками («скорее всего», «пока оставим так») записываются с пометкой **«предварительное решение автора от YYYY-MM-DD»** и выносятся в Критерии завершения.

---

## 6. Унифицированные 3 раунда самоконтроля (Фаза 4)

Проводится автором плана непосредственно перед сохранением файла (при любых точечных правках плана действует запрет параллельных `edit_file` в один файл – строго 1 вызов на файл за ход):
- **Раунд 1: Полнота.** Все выявленные в Фазе 1 места (звенья цепочки `BUG`, места долга `DEBT`/`TOOL`, строки Таблицы 2.2 и снимаемые ограничения `FEAT`, точки сценария и три исхода `VAL`, гипотезы H0/H1 и итерации `RES`), а также границы `In-scope`/`Out-of-scope`, отброшенные гипотезы и ограничения автора (из `00-draft.md` или восстановленные по диску при отсутствии черновика) распределены и отражены в плане ($\le 15$ шагов); для C++-задач проверено встраивание в существующие абстракции по `.agents/project/architecture-map.md`, учтены границы DLL/`tests/CMakeLists.txt`; все ⚠️ профильного чеклиста (`12`/`10`/`15`/`12`/`8`) закрыты; у каждого шага указаны проверка и `Регресс`; граф зависимостей ацикличен; учтены обязательные места повторов.
- **Раунд 2: Корректность и целостность структуры.** Все файлы, `\label`, ключи `.bib`, заметки `[[<AuthorYear>]]`, гипотезы `1.2` из `00-draft.md` и файлы в `refs/` проверены на диске (`<base>`) (8 крупных заголовков из `AGENTS.md` читались срезами $\le 100$ строк); блоки «Было» дословно совпадают с актуальным содержимым (а для новых файлов указано `Новый файл: <путь>`); C++-блоки «Стало» проверены на соответствие `.agents/skills/cpp-style/SKILL.md` (и предусмотрен прогон `check_cpp_style.py <целевые_файлы>` на baseline + `--diff --repo "<W>"` / `--base <base>` при реализации); формулы в «Стало» выписаны целиком и сверены; числа baseline подтверждены живыми командами/пробами; файл плана проверен командой `python .agents/skills/audit-plan/scripts/check_plan_integrity.py "vault/plans/<id-lowercase> <slug>.md"` (`rc=0`, без дубля frontmatter, заголовка, секции старта и шагов).
- **Раунд 3: Автономность.** Каждый шаг выполним в чистом worktree без контекста диалога и не содержит «телеграфных» заглушек («по аналогии», «добавить тесты/проверки» без спецификации); указаны полные пути от корня, физическое/логическое «ПОЧЕМУ», страницы источников (или контракты `architecture-map.md`), точные команды и ожидания проверок, а также секция «## Как начать работу по этому плану».

---

## 7. Команды проверки уровней (PowerShell на Windows)

### Слой 1 и 2 (C++20 сборка бинарников, тестов Catch2 / CTest и стиль):
```powershell
# Baseline на <base> в корневом каталоге:
python .agents/scripts/check_cpp_style.py <целевые_файлы_или_маска>
cmake --preset default
cmake --build --preset release
cmake --build --preset debug
cmake -B build_tests -S tests -G "Visual Studio 17 2022"
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure
cmake --build build_tests --config Debug
ctest --test-dir build_tests -C Debug --output-on-failure

# Итоговая проверка всей ветки в worktree <W> перед финалом:
python .agents/scripts/check_cpp_style.py --diff --repo "<W>" --base <base>
```

### Слой 3–5 (Python, пробы, LaTeX, Vault и инструменты):
```powershell
python -m py_compile <файл.py>
python vault/issues/<id-lowercase>/probes/<скрипт>.py
python .agents/scripts/text_check.py reports/<файл>.tex
python .agents/scripts/text_check.py plans-2027/*.tex
python .agents/scripts/check_tex.py reports/lc_formulation.tex --allow-unused-labels --allow-uncited-bib
python .agents/scripts/check_tex.py plans-2027 --allow-unused-labels --allow-uncited-bib
powershell -NoProfile -ExecutionPolicy Bypass -File plans-2027/build.ps1 -Documents main,work-plan,details
Select-String -Path "vault/roadmap/*.md" -Pattern '^(?:\|\s*`?|###\s+)(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+' | ForEach-Object { [regex]::Match($_.Line, '(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+').Value } | Group-Object | Where-Object Count -gt 1
python -c "import subprocess, pathlib; data = subprocess.check_output(['git', 'show', '<base>:<путь_к_скрипту>']); pathlib.Path('_work/YYYY-MM-DD_base_script.py').write_bytes(data)"
```
*(Примечание: для записи временных файлов в `_work/` использовать Python без BOM, не `Set-Content -Encoding UTF8` в PowerShell 5.1, который дописывает BOM и может исказить кириллицу через `[Console]::OutputEncoding`; после регрессионного сравнения временные файлы в `_work/` обязательно удаляются).*
