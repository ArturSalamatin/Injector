---
tags: [session, vault-setup]
date: 2026-04-22
---

# 2026-04-22 — Создание Obsidian vault

## Задача

Проанализировать проект `InjectorGPN` и создать Obsidian knowledge vault в `vault/`.

## Что сделано

- Полная разведка кодовой базы (75 `.hpp` файлов, 30+ тестов, CMake, JSON-конфиги)
- Создана структура папок vault
- Написаны 20 заметок по архитектуре, паттернам, решениям, интеграциям, отладке

## Ключевые открытия

1. Проект — чисто шаблонная header-only библиотека (Injector/). Только GasWrapper.cpp и Wrapper.cpp — точки инстанциирования.
2. Центральный паттерн: `Factory → cptr<const T>`. Нет `dynamic_cast`, нет виртуальных функций, только шаблоны.
3. JT-эффект выбирается через `std::conditional_t<is_same_v<Fluid_t, PointGas>, EmptyJT, FullJT>` на этапе компиляции.
4. Два незавершённых дела из памяти: отладка расхождения P у GP vs LC, и корректное (не баг) расхождение расходов.

## Структура vault

```
vault/
├── 00-home/       index.md, текущие приоритеты.md
├── atlas/         5 заметок (архитектура, стек, структура, решатели, модель, сетки)
├── knowledge/
│   ├── integrations/  3 заметки (GasWrapper, Wrapper, JSON-конфиг)
│   ├── decisions/     3 заметки (FullImplicit vs ADI, lagged convection, header-only)
│   ├── debugging/     2 заметки (давление GP/LC, расходы GP/LC)
│   ├── patterns/      6 заметок (фабрики, cptr, специализации, conditional_t, JT, скважина, тесты)
│   └── business/      1 заметка (продукт)
├── sessions/      эта заметка
└── inbox/         (пусто)
```
