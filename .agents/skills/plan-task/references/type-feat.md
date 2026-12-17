# Профильный модуль `FEAT`: планирование нового содержания

Данный модуль применяется при планировании задач `FEAT-*` (новый функционал ядра `Injector/`, новые физические модели `LowCompressible`/`GasProducer`, контроли скважин, термодинамика, интерфейсы `Wrapper`/`GasWrapper` и новые разделы `plans-2027/`). Для исследовательских прототипов до оформления фичи используется тип `RES` ([type-res.md](./type-res.md)). Работает совместно с [common.md](./common.md).

---

## 1. Главный императив: Физико-математическая обоснованность и совместимость

**Новый функционал не проектируется без математической постановки и проверки обратной совместимости.** Любое расширение опирается на первоисточник:
- статья или монография (`d:\Lessons\Grants\2025\GPN\Injector\refs\`, заметка `[[<AuthorYear>]]`);
- карта архитектуры и физические постановки (`.agents/project/architecture-map.md`, `.agents/project/models-and-notation.md`, `reports/*.tex`, `vault/atlas/`, `vault/knowledge/math/`, `vault/knowledge/physics-to-code/`);
- стандарт C++20 `.agents/skills/cpp-style/SKILL.md`, действующие интерфейсы `Injector/` (`namespace GPN`), `LowCompressible/`, `GasProducer/` и тесты `tests/`.

Адаптация заключается в согласовании языка, нотации, ссылок и восстановлении промежуточных математических шагов, строго следующих из формул источника. Если для какого-либо фрагмента источник отсутствует, план обязан прямо заявить об этом и пометить блок/строку как **«материал от автора»** с запросом к пользователю.

---

## 2. Специфика Фаз 1–2 для `FEAT`

### 2.1. Фаза 1: Исследование источников, ограничений и связей
1. **Карточка и приоритеты:** прочитать `vault/roadmap/планируемые фичи.md` (**Суть**, **Физика**, **Зависимости**, **Контроль**, **Тесты**) и `vault/00-home/текущие приоритеты.md`.
2. **Базовая ветка:** по умолчанию базовой веткой `<base>` является текущая активная ветка в корневом каталоге (`git branch --show-current`).
3. **Математическая модель и литература:** сверить уравнения, знаки, единицы измерения и допущения с `.agents/project/models-and-notation.md`, `vault/atlas/` и `vault/knowledge/math/` / `literature/` (термогидродинамика пласта и ствола, закон Дарси, МКО на сопряжённой сетке, эффект Джоуля–Томсона $\varepsilon_I$, адиабатический нагрев $\eta_S$, формула Адамова, ЗКЦ).
4. **Архитектурный гейт и Backward Compatibility:** по `.agents/project/architecture-map.md` явно зафиксировать: (а) какую базовую абстракцию/шаблон/концепт расширяет задача (`SomeWell`, `SomeFluidField`, `CollectorDataFactory`, `AbstractRefinerRadial`, `BCFunctorBase` и т.д.); (б) какие конкретные реализации взяты за образец; (в) какие фабрики и обёртки (`*SolverFactory`, `Wrapper`, `GasWrapper`, включая границы DLL/PIMPL и `LowCompressible/separators.json`, `GasProducer/separators.json`) обновляются без копипаста и без включения `tests/includes/`; (г) соблюдение `cpp-style` (`cptr<const T>`, `std::conditional_t`, без `dynamic_cast`, `const_cast`, `using namespace` в `.hpp`) и обратную совместимость JSON/CSV при выключенной новой опции (для 8 крупных `.hpp` из `AGENTS.md` – поиск символа и чтение срезами $\le 100$ строк).
5. **Снимаемые ограничения:** зафиксировать, какие старые допущения или обходные пути снимаются новой фичей (например, поддержка новых режимов скважины, учёт сжимаемости/трения).
6. **Тестовое покрытие и `test_data`:** запланировать unit- и интеграционные тесты Catch2 в `tests/*_test.cpp` (с `#pragma region`); при добавлении новых JSON/CSV-сценариев в `tests/test_data/` явно запланировать обновление `tests/CMakeLists.txt` (`POST_BUILD` копирование в `$<TARGET_FILE_DIR:...>` обязательно, т.к. `WORKING_DIRECTORY` тестов указывает туда, а `copy_shared_test_data` копирует только в `${PROJECT_BINARY_DIR}`) и переконфигурацию `build_tests`. При правке `Wrapper.*` / `GasWrapper.*` запланировать smoke-прогон CLI (`LowCompressible.exe` / `GasProducer.exe`).

### 2.2. Фаза 2: Таблица спецификации компонентов (Таблица 2.2) и варианты
Таблица 2.2 – ядро аналитической фазы плана `FEAT`:

| # | Компонент / Уравнение / Метод | Источник (`[[<AuthorYear>]]` / заметка) | Файл в `Injector/` | Инварианты и допуски | Проверка |
|---|---|---|---|---|---|
| 1 | Производная Якоби и $\varepsilon_I, \eta_S$ | `gp-formulation-notes`, `models-and-notation.md` | `GasPhaseProperties.hpp` | $T\alpha_T=1 \Rightarrow \varepsilon_I=0$, $1+\rho c_p\varepsilon_I = \rho c_p\eta_S$ | `thermodynamic_parameters_test` |
| 2 | Консервативный поток и ЗКЦ | `vault/knowledge/physics-to-code/` | `Model/Well/*.hpp`, `Model/Well/GasWell/*.hpp`, `Solver/FullImplicit/*.hpp`, `Solver/SplittingMethod/*.hpp` | баланс массы/тепла, WFP включает `CrossFlow` | `cross_flow_test`, `GasFlow_test` |

**Строгие правила Таблицы 2.2:**
1. У каждого математического решения указан первоисточник или обоснованный расчёт.
2. Поведение по умолчанию (backward compatibility) зафиксировано явно.
3. Для каждой C++-строки Таблицы 2.2 указана расширяемая абстракция из `.agents/project/architecture-map.md` и заимствуемый образец реализации (а также ограничения против legacy-костылей из §4 карты).
4. Обозначения в коде и заметках согласованы с `vault/atlas/` и `vault/knowledge/glossary.md`.
5. Включены граничные и вырожденные случаи ($Q_s = 0$, $w_i < 0$, нулевая проницаемость слоёв, идеальный газ).

*Выбор варианта:* минимум 2 варианта реализации сравниваются по критериям `FEAT`: физико-математическая корректность, обратная совместимость, встраивание в существующую архитектуру (`architecture-map.md`, `cpp-style`: статический полиморфизм, концепты, владение без копипаста) и производительность.

---

## 3. Пайплайны 3 подтипов `FEAT` и комбинированных задач (Фаза 3)

*(Если задача комбинированная и в одном плане последовательно затрагивает математическую постановку `reports/*.tex` / `plans-2027/*.tex`, ядро `Injector/`, тесты `tests/` и глоссарий `vault/`, каждый шаг применяет профильные проверки своего слоя: `reports/*.tex` – 2 прохода `xelatex` из каталога файла + `text_check.py`/`check_tex.py`, `plans-2027/*.tex` – `plans-2027/build.ps1 -Documents main,work-plan,details` + `text_check.py`/`check_tex.py`, C++ – `check_cpp_style.py --diff --repo "<W>"` + сборки/тесты в `Release` и `Debug`.)*

### Подтип 1: Новый численный метод / солвер / граничное условие
1. Baseline сборки (`cmake --build` в `Release`/`Debug`, `build_tests`) и всех тестов `ctest` (`Release` и `Debug`), проверка подмодуля `deps/eigen`.
2. Реализация шаблонного ядра в `Injector/` и опций JSON-конфигурации (с сохранением поведения по умолчанию).
3. Unit-тесты Catch2 (`tests/*_test.cpp`, `#pragma region`, при новых `test_data/` – `POST_BUILD` в `tests/CMakeLists.txt`) на простых/вырожденных сетках (1×1, однослойная задача).
4. Сравнение скорости сходимости (итерации Ньютона) и невязок с базовой версией.
5. Проверка: `python .agents/scripts/check_cpp_style.py --diff --repo "<W>" --base <base>`, сборка `Release`, `Debug` и `build_tests` (без новых предупреждений MSVC), последовательный `ctest` в `Release` и `Debug`, сборка `docs` при изменении Doxygen.

### Подтип 2: Новая физическая модель / контроль скважины
1. Baseline и заполнение Таблицы 2.2.
2. Постановка задачи (допущения, уравнения, единицы СИ/промысловые, граничные условия на `West/East/South/North`, согласованные `\label` без сдвига существующих).
3. Реализация в `Injector/` и при необходимости обновление `Wrapper.*` / `GasWrapper.*` и JSON-парсеров (плюс smoke-прогон CLI в `<W>\_work\`).
4. Предельные переходы (вырождение в `LowCompressible` / `PointGas` / идеальный газ) и интегральный баланс массы/тепла.
5. **Снятие ранее объявленных ограничений:** обновление тестов и заметок, опиравшихся на старое ограничение.
6. Проверка: `python .agents/scripts/check_cpp_style.py --diff --repo "<W>" --base <base>`, сборка `Release`, `Debug` и `build_tests`, последовательный `ctest` в `Release` и `Debug`, сборка `docs` при правке Doxygen, обновление `vault/atlas/`, `.agents/project/architecture-map.md` (если добавлена новая абстракция/реализация), `vault/knowledge/math/`, `vault/knowledge/glossary.md` и `reports/*.tex` / `plans-2027/*.tex` (с `text_check.py`/`check_tex.py` и `2x xelatex` для `reports/` или `plans-2027/build.ps1 -Documents main,work-plan,details` для `plans-2027/`).

### Подтип 3: Инфраструктура симулятора (CLI, JSON/CSV форматы, примеры)
1. Анализ требований к формату входа/вывода (`LowCompressible/main.cpp`, `GasProducer/gas_main.cpp`, `LowCompressible/separators.json`, `GasProducer/separators.json`, `tests/test_data/*.json`).
2. Реализация с сохранением обратной совместимости существующих сценариев и границ DLL.
3. Добавление тестов в `tests/` и при необходимости обновление `tests/CMakeLists.txt` (`POST_BUILD` в `$<TARGET_FILE_DIR:...>` + `copy_shared_test_data`), а также smoke-прогон `LowCompressible.exe` / `GasProducer.exe` в `<W>\_work\`.
4. Проверка: `python .agents/scripts/check_cpp_style.py --diff --repo "<W>" --base <base>`, сборка `Release`, `Debug` и `build_tests`, последовательный `ctest` в `Release` и `Debug`.

---

## 4. Профильные слоты и Чеклист 15 подводных камней `FEAT`

### Профильные слоты:
- Во frontmatter плана: `sources: [<AuthorYear>, ...]`; в шапке: `## 2. Спецификация компонентов и Таблица 2.2`.
- В каждом шаге (`common.md` §2): поле `**Охват / Место:**` (`Injector/...`, `LowCompressible/...`, `GasProducer/...`, класс/метод), в контексте – **Строки Таблицы 2.2: №…**; при создании нового заголовка/теста вместо `Было:` указывается `Новый файл: <путь>`.

### Чеклист 15 подводных камней `FEAT` (разметка ✅ / ⚠️ / ❌):
- [ ] **1. Источник:** математическая постановка и формулы сверены с литературой, `reports/*.tex` или выведены строго.
- [ ] **2. Обратная совместимость:** при выключенной новой опции все существующие тесты дают идентичный результат.
- [ ] **3. Вырожденные случаи:** обработаны $Q_s = 0$ (остановка), $w_i < 0$, идеальный газ ($T\alpha_T=1$), непроницаемые слои.
- [ ] **4. Баланс массы и энергии:** проверено сохранение массы и тепла на всех шагах по времени (включая `1` в $1 + \rho c_p\varepsilon_I$).
- [ ] **5. Единицы измерения:** проверены коэффициенты перевода единиц (`K/Pa` vs `K/bar`, атм vs Па, $(P_s, T_s)$ пользователя).
- [ ] **6. Подмодуль `deps/eigen`:** учтена header-only структура без copy-aliasing `Eigen::ArrayXXd` и работа `--reference` в worktree.
- [ ] **7. Снимаемые ограничения:** все обходные пути старого ограничения запланированы к обновлению.
- [ ] **8. Предупреждения MSVC и стиль C++20 (`cpp-style`):** пройдён `check_cpp_style.py --diff` (0 `[ERROR]`), соблюдена `architecture-map.md`, нет новых предупреждений компилятора, нет `dynamic_cast`, `const_cast`, `using namespace` в `.hpp` и `1ull` с `Eigen::Index`, move default / copy delete соблюдены.
- [ ] **9. OpenMP / потокобезопасность:** нет гонок данных при параллельной сборке, `std::conditional_t` чист от побочных эффектов.
- [ ] **10. Тесты Catch2:** новые тесты добавлены в `tests/*_test.cpp` с `#pragma region` и зарегистрированы в `tests/CMakeLists.txt`.
- [ ] **11. Последовательный `ctest`:** в командах проверки не используется `ctest -j`.
- [ ] **12. Производительность:** нет деградации времени выполнения на ключевых сценариях `GasFlow_test` / `HeatFlow_test`.
- [ ] **13. Артефакты прогонов:** выходные CSV/JSON/PDF не попадают в git (`_work/`, `.gitignore`).
- [ ] **14. Связь с ветками:** нет конфликтующих веток по тем же файлам `Injector/`.
- [ ] **15. Документация Vault и Doxygen:** запланировано обновление `vault/atlas/`, `vault/knowledge/` и Doxygen-комментариев.

---

## 5. Критерии завершения (`DoD`) и итоговый отчёт для `FEAT`

**DoD:** реализованы все компоненты Таблицы 2.2; обратная совместимость подтверждена; добавлены тесты Catch2 (с `POST_BUILD` для новых `test_data/`); пройден `python .agents/scripts/check_cpp_style.py --diff --repo "<W>" --base <base>`; сборки `Release`, `Debug` и `build_tests` (`Release` и `Debug`) без новых предупреждений MSVC; последовательный `ctest` (`Release` и `Debug`) зелёный (и выполнен smoke-прогон CLI при правке обёрток); при правке `.tex` пройдены `text_check.py`/`check_tex.py` и чистая сборка (`2x xelatex` для `reports/`, `plans-2027/build.ps1 -Documents main,work-plan,details` для `plans-2027/`); при правке Doxygen проверена сборка `docs`; обновлены `CHANGELOG.md`, `vault/atlas/`, `vault/roadmap/планируемые фичи.md`, `текущие приоритеты.md` и GitHub Issue.  
**В итоговом отчёте (`SKILL.md`) дополнительно указать:** подтип `FEAT`, список первоисточников, добавленные тесты и классы/методы.
