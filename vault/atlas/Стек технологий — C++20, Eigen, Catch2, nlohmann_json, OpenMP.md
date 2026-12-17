---
tags: [atlas, stack, dependencies]
date: 2026-04-22
updated: 2026-12-16
---

# Стек технологий – C++20, Eigen, Catch2, nlohmann_json, OpenMP

## Основные зависимости

| Библиотека | Версия | Источник | Назначение |
|---|---|---|---|
| **Eigen** | 3.x | `deps/eigen/` (git submodule) | Линейная алгебра, `ArrayXX`, `SparseMatrix`, `SparseLU` |
| **nlohmann_json** | v3.12.0 | FetchContent | Разбор JSON-конфигураций (`gas_launch.json` и др.) |
| **Catch2** | v3.6.0 | `cmake/Catch2.cmake` | Модульные и интеграционные тесты (`32` файла `*_test.cpp`) |
| **OpenMP** | системный | optional | Параллельные циклы |
| **Doxygen** | системный | optional | Генерация HTML/PDF (тема `.doxygen/awesome-css`) |

## Стандарт C++ и стиль

- **C++20** (задан в корневом `CMakeLists.txt`), стиль кода и шаблонов – `.agents/skills/cpp-style/SKILL.md` и `.clang-format` (статический контроль: `python .agents/scripts/check_cpp_style.py --diff`).
- Компилятор: MSVC (Visual Studio 17 2022) с флагом `/bigobj` на целевых DLL (`LowCompressibleGPN`, `GasProducerGPN`).
- Для изолированных worktree подмодуль `deps/eigen` инициализируется с `--reference <REPO_ROOT>\.git\modules\deps\eigen`.

## Eigen в проекте (`Injector/Grids/Defines.h`)

```cpp
using GridNodeValues2D    = Eigen::ArrayXX<RealType>;        // nz × nr, поля давления и температуры
using MeshNodesContainer  = Eigen::ArrayX<RealType>;         // вектор-столбец по Z
using MeshNodesContainerT = Eigen::Array<RealType, 1, -1>;    // вектор-строка по R
using LogValuesContainer  = MeshNodesContainer;               // значения каротажа по Z
using FaceValuesContainer = GridNodeValues2D;                 // значения на гранях
// Решение СЛАУ:
Eigen::SparseLU<Eigen::SparseMatrix<RealType>> solver;
```

## CMake-организация

```text
cmake/
├── Catch2.cmake      – скачивание и подключение Catch2 v3.6.0
├── JSON_lib.cmake    – FetchContent для nlohmann_json
└── AddTest.cmake     – макрос add_catch2_test(name)
```

Сборочные цели:
- `LowCompressibleGPN` (DLL) + `LowCompressible` (EXE)
- `GasProducerGPN` (DLL) + `GasProducer` (EXE)
- `docs`, `docs-html`, `all-artifacts` (Doxygen)

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Заголовочная библиотека — только hpp без cpp]]
