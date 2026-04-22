# InjectorGPN

**Библиотека для моделирования нестационарной фильтрации флюидов в пласте и скважине с учётом теплообмена.**

## Статус

[![GitHub release](https://img.shields.io/github/release/ArturSalamatin/Injector.svg)](https://github.com/ArturSalamatin/Injector/releases/latest)
[![CI Status](https://github.com/ArturSalamatin/Injector/actions/workflows/ci.yml/badge.svg)](https://github.com/ArturSalamatin/Injector/actions)
[![codecov](https://codecov.io/gh/ArturSalamatin/Injector/branch/main/graph/badge.svg)](https://codecov.io/gh/ArturSalamatin/Injector)
[![last-commit](https://img.shields.io/github/last-commit/ArturSalamatin/Injector)](https://github.com/ArturSalamatin/Injector/commits/master)

---

## Возможности

- Моделирование фильтрации **сжимаемого газа** и **слабосжимаемой жидкости** в цилиндрической системе координат
- Решение уравнений **давления и температуры** полунеявным методом
- Учёт эффекта **Джоуля–Томсона** при дросселировании газа
- Гибкие режимы управления скважиной: по распределению дебита по пластам, общему дебиту (на устье и забое), давлению (на устье и на забое)
- Параметрические граничные условия температуры (I и II рода): разные варианты для добычи из пласта и закачки в пласт
- Фабричный паттерн для расширяемой конфигурации расчётных схем
- Полное покрытие модульными тестами (Catch2)

---

## Физическая модель

### Фильтрация

Задача решается в осесимметричной постановке (цилиндрическая система координат *r*–*z*). Уравнение неразрывности с законом Дарси:

```
∂(ρφ)/∂t + div(ρu) = 0,   u = -(k/μ) ∇P
```

Для **сжимаемого газа** (модуль `GasProducer`) уравнение состояния задается через z-фактор реального газа. Для **слабосжимаемой жидкости** (модуль `LowCompressible`) используется линеаризованная модель сжимаемости. Лог сжимаемости среды по глубине задается отдельно пользователем.

### Теплоперенос

Уравнение теплопереноса с конвекцией, теплопроводностью, эффектом Джоуля–Томсона и даибатическим эффектом:

```
ρcₚ ∂T/∂t + ρcₚ u·∇T = div(λ ∇T) + α_JT u·∇P + \eta ∂P/∂t
```

Коэффициент Джоуля–Томсона `α_JT` вычисляется через `JT_FieldFactory`.

### Граничные условия температуры

| Граница      | Тип                                  |
|--------------|--------------------------------------|
| West (r=0)   | II рода (симметрия решения)             |
| East (r=Rₑ)  | I рода (геотермический градиент) или II рода (закачка в пласт)              |
| South (z=0)  | Температура подошвы                  |
| North (z=H)  | Поток × T_inlet (закачка в НКТ)              |

### Численная схема

Дискретизация — метод конечных объёмов на структурированной сетке. **Полностью неявная схема** (`FullImplicitSolver`) обеспечивает безусловную устойчивость по времени. **Температура** расчитвается за одну итерацию сносом коэффициентов на предыдущий временной слой. **Давление** расчитывается по методу Ньютона.

---

## Требования

| Инструмент | Назначение |
|---|---|
| Git | клонирование репозитория |
| CMake ≥ 3.14 | система сборки |
| Visual Studio 2022 с компонентом C++ | компилятор MSVC |
| Eigen 3.x | линейная алгебра (включён в `deps/`) |
| nlohmann/json 3.12.0 | JSON (загружается через FetchContent) |
| OpenMP | опционально, параллелизм |
| [Doxygen](https://www.doxygen.nl/download.html) | генерация документации |
| [MiKTeX](https://miktex.org/download) | компиляция PDF (LuaLaTeX) |

> **Важно:** при установке Doxygen и MiKTeX добавьте их в `PATH`.
> Скрипты сборки документации ищут инструменты через `PATH`;
> если не найдут — используют пути установки по умолчанию на машине разработчика.

---

## Начало работы

### 1. Клонирование

```bash
git clone <url-репозитория> InjectorGPN
cd InjectorGPN
git submodule update --init
```

Команда `git submodule update --init` скачивает CSS-тему Doxygen Awesome,
используемую для HTML-документации.

### 2. Конфигурация и сборка

```bash
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build
```

### 3. Запуск тестов

```bash
ctest --test-dir build
```

---

## Документация

Перед генерацией документации необходимо выполнить конфигурацию CMake (шаг 2) —
она создаёт файлы конфигурации Doxygen в папке `build/.doxygen/`.

### HTML

```powershell
powershell -ExecutionPolicy Bypass -File .doxygen/build_docs_html.ps1
```

Открыть в браузере: `docs/index.html`

### PDF

```powershell
powershell -ExecutionPolicy Bypass -File .doxygen/build_docs.ps1
```

Открыть: `docs/InjectorGPN_docs.pdf`

---

## Структура проекта

```
Injector/
├── Injector/                  # Ядро библиотеки (пространство имён GPN)
│   ├── Grids/                 # 1D/2D сетки, to_linear(row,col)
│   ├── Model/
│   │   ├── Collector/         # Коллекторы (газ/жидкость)
│   │   ├── Heat/              # TemperatureField, HeatSolver, JT
│   │   ├── Hydrodynamic/      # Сжимаемые/несжимаемые флюиды
│   │   ├── Phases/            # Свойства флюидов, EOS
│   │   └── Well/              # Модель скважины, режимы управления
│   ├── Solver/
│   │   ├── FullImplicit/      # Полностью неявный решатель P+T
│   │   └── SplittingMethod/   # Расщепление по координатам
│   ├── Properties/            # FlowField, FaceProperties, JT_FieldFactory, Logs
│   └── History/               # Временная сетка, режимы, история решения
├── GasProducer/               # Приложение: добыча/закачка газа
├── LowCompressible/           # Приложение: закачка слабосжимаемой жидкости
├── tests/                     # Модульные тесты (Catch2)
├── plots/                     # Визуализация результатов (Python)
└── deps/eigen/                # Eigen3
```
