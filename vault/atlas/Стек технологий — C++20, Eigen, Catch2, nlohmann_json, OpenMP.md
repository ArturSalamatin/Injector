---
tags: [atlas, stack, dependencies]
date: 2026-04-22
---

# Стек технологий — C++20, Eigen, Catch2, nlohmann_json, OpenMP

## Основные зависимости

| Библиотека | Версия | Источник | Назначение |
|---|---|---|---|
| **Eigen** | 3.x | `deps/eigen/` (git submodule) | Линейная алгебра, матрицы, SparseLU |
| **nlohmann_json** | v3.12.0 | FetchContent | Разбор JSON-конфигураций |
| **Catch2** | актуальный | `cmake/Catch2.cmake` | Тестовый фреймворк |
| **OpenMP** | системный | optional | Параллельные циклы |
| **Doxygen** | системный | optional | Генерация HTML/PDF |

## Стандарт C++

- **C++20** (задан в корневом CMakeLists.txt)
- Компилятор: MSVC с флагом `/bigobj` (из-за раздутия шаблонов)
- CMake: минимум 3.14

## Eigen в проекте

```cpp
using GridNodeValues2D = Eigen::ArrayXXd;   // поля давления, температуры
using LogValuesContainer = Eigen::ArrayX<RealType>;
using FaceValuesContainer = Eigen::Array<RealType, -1, -1>;
using MeshNodesContainer = Eigen::Array<RealType, 1, -1>;
// Решение СЛАУ:
Eigen::SparseLU<Eigen::SparseMatrix<RealType>> solver;
```

## CMake-организация

```
cmake/
├── Catch2.cmake      — скачивание и подключение Catch2
├── JSON_lib.cmake    — FetchContent для nlohmann_json
└── AddTest.cmake     — макрос add_catch2_test(name)
```

Сборочные цели:
- `LowCompressibleGPN` (DLL) + `LowCompressible` (EXE)
- `GasProducerGPN` (DLL) + `GasProducer` (EXE)
- `docs`, `docs-html` (Doxygen)

## Связанные заметки

- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
- [[Заголовочная библиотека — только hpp без cpp]]
