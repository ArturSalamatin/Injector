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

Уравнение теплопереноса с конвекцией, теплопроводностью, эффектом Джоуля–Томсона и адиабатическим эффектом:

```
ρcₚ ∂T/∂t + ρcₚ u·∇T = div(λ ∇T) + α_JT u·∇P + (1+η) ∂P/∂t
```

Коэффициент Джоуля–Томсона `α_JT` вычисляется через `JT_FieldFactory`.

### Граничные условия температуры

| Граница      | Тип                                                                         |
|--------------|-----------------------------------------------------------------------------|
| West (r=0)   | II рода (симметрия решения)                                                 |
| East (r=Rₑ)  | I рода (геотермический градиент) или II рода (закачка в пласт)              |
| South (z=0)  | Температура подошвы                                                         |
| North (z=H)  | Поток × T_inlet (закачка в НКТ)                                             |

### Численная схема

Дискретизация — метод конечных объёмов на структурированной сетке. **Полностью неявная схема** (`FullImplicitSolver`) обеспечивает безусловную устойчивость по времени. **Температура** рассчитывается за одну итерацию сносом коэффициентов на предыдущий временной слой. **Давление** рассчитывается по методу Ньютона.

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

## Быстрый старт

### GasProducer

```cpp
#include <GasProducer/GasWrapper.h>
#include <nlohmann/json.hpp>
#include <fstream>

int main()
{
    std::ifstream f("gas_launch.json");
    nlohmann::json data = nlohmann::json::parse(f);

    GasProducer::Wrapper instance(data);  // конфигурирует сетку, флюид, решатель
    // результаты записываются в файлы (FlowField, Logs)
}
```

### LowCompressible

```cpp
#include <LowCompressible/Wrapper.h>
#include <nlohmann/json.hpp>
#include <fstream>

int main()
{
    std::ifstream f("injector_launch.json");
    nlohmann::json data = nlohmann::json::parse(f);

    Wrapper instance(data);
}
```

Конфигурационный JSON и вспомогательные CSV-таблицы (плотность, вязкость, JT-коэффициент) должны находиться рядом с исполняемым файлом в `build/bin/<Target>/`.

---

## Конфигурация (JSON)

Оба приложения принимают единый JSON-файл конфигурации. Ниже приведена аннотированная структура на примере `gas_launch.json`.

```jsonc
{
  // --- Скважина ---
  // Параметры используются только в GasProducer.
  // Читаются в обоих симуляторах
  "well": {
    "tube_diameter": 0.1,       // внутренний диаметр НКТ, м
    "friction_factor": 0.015,   // коэффициент гидравлического трения
    "rho_m":  1.0,              // средняя плотность флюида в НКТ, кг/м³ — для формулы Адамова
    "p_m": 100                  // среднее давление флюида в НКТ, атм — для формулы Адамова
  },
  // Давление в скважине ниже устья рассчитывается по формуле Адамова с использованием
  // средних характеристик rho_m и p_m; ниже забоя, точки привязкидавления — по гидростатическому закону.

  // --- Флюид ---
  // ВАЖНО: GasProducer и LowCompressible используют разные наборы ключей.
  // Ключи, не относящиеся к текущей конфигурации, могут быть исключены из JSON.
  "fluid": {
    // --- Только GasProducer ---
    // Стандартные условия для вычисления плотности ρ_s.
    // Эта плотность умножается на объемный расход при тех же стандартных условиях
    "standard_temperature":  273,      // К
    "standard_pressure":     1,        // атм
    // Свойства газа задаются таблицами CSV(P, T → значение).
    // Пути указываются относительно расположения исполняемого файла.
    // Задание таблицы z-фактора обязательно в excel-интерфейсе пользователя
    // для вычисления плотности флюида
    "density_path":               "input/density.csv",
    "viscosity_path":             "input/viscosity.csv",
    "specific_heat_capacity_path":"input/specific_heat_capacity.csv",
    // Коэффициент Джоуля–Томсона ε задается таблицей.
    // В excel-интефейсе пользователя вычисляется автоматически 
    // по формуле ε = (Rf·T²)/(p·cₚ) · (∂Z/∂T):
    "joule_thomson_path":         "input/joule_thomson.csv",
    // Адиабатический множитель вычисляется в excel-интерфейсе 
    // по формуле ρcₚηₛ = 1 + ε·ρ·cₚ
    // или задаётся пользователем таблицей:
    "adiabatic_factor_path":      "input/adiabatic_factor.csv",

    // --- Только LowCompressible ---
    // Все свойства — скалярные константы:
    "density":               1000.0,   // кг/м³
    "viscosity":             0.001,    // Па·с
    "specific_heat_capacity":4200.0,   // Дж/(кг·К)
    "joule_thomson":         0.0,      // К/Па
    "adiabatic_factor":      1,

    // --- Оба симулятора ---
    // Задать нулём, чтобы полностью убрать вклад ∂P/∂t в тепловом уравнении
    "adiabatic_weight":      1,
    // Теплопроводность газа — всегда скаляр.
    // Рекомендация для газа: heat_conductivity ≤ λ_rock / 100.
    // Предупреждение для газа выдаётся, если heat_conductivity > λ_rock / 10.
    "heat_conductivity":     0.65     // Вт/(м·К)
  },

  // --- Коллектор (массивы по пластам) ---
  "collector": {
    "thickness":    [...],             // мощности пластов, м
    "is_perforated":[...],             // 1 — перфорирован, 0 — нет (см. ограничение cross_flow ниже)
    "porosity":     [...],             // пористость, безразмерная, [0; 1]
    "permeability": [...],             // проницаемость, м²
    "rate_division_type": "KH",        // "KH" | "explicit"
    "hydrostat":    {"z_ref": 787.5},  // глубина отсчёта давления, м
    "geotherma": {
      "type": "interpolate",           // "const" | "interpolate"
      "interpolate": {
        "z_nodes": [0, 2500],          // глубины, м
        "t_vals":  [273, 273]          // температуры, К
      }
    }
  },

  // --- Расчётная сетка ---
  "grid": {
    "z_minor_step":  20,               // шаг по z, м
    "r_end":         20,               // радиус контура питания, м
    "r_grid_type":   "log",            // "log" | "uniform"
    "r_log_grid": {"r_max_step": 0.5, "q": 1.05}
  },

  // --- Конструкция скважины (НКТ, затруб, обсадная колонна, цемент) ---
  "completion": {
    "tube":   {"inner_radius": [0.031], "radial_thickness": [0.0055],
               "heat_conductivity": [50], "depth_interval": [700]},
    "annulus":{"heat_conductivity": [0.04], "depth_interval": [700]},
    "column": {"inner_radius": [0.0635], "radial_thickness": [0.0095],
               "heat_conductivity": [50],  "depth_interval": [1000]},
    "cement": {"radial_thickness": [0.03], "heat_conductivity": [1.2],
               "depth_interval": [1000]}
  },

  // --- История работы скважины ---
  "history": {
    "t_unit":        "d",              // "d" | "h" | "m" | "s"
    "t_minor_step":  1,
    "history_type":  "dynamic",        // "static" | "dynamic"
    "control_type":  "RFP",            // "RFP" | "bottomhole_pressure"
    "dynamic": {
      "t_major_step":       [1.0, 1.0, 0.3, 15.7],
      "well_rate":          [0.00231, ...],            // м³/с
      "pressure":           [350, ...],                // атм
      "inlet_temperature":  [293, ...]                 // К
    }
  }
}
```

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
