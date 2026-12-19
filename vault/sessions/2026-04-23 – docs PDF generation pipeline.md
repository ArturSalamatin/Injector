---
tags: [session, docs, doxygen, latex, cmake]
date: 2026-04-23
---

# 2026-04-23 – Настройка генерации PDF документации

## Задача

Настроить таргет `docs` в CMake так, чтобы:
1. PDF копировался в `build/bin/InjectorGPN_docs.pdf`
2. Документ содержал только главу "Class Documentation" (как в старом `build_docs.ps1`)
3. Устранить все Doxygen warnings и LaTeX errors

## Результат

Таргет `docs` полностью настроен. Финальный коммит на ветке `doc/97/pdf-documentation-file`: `7bb6a553`

PDF: `build/bin/InjectorGPN_docs.pdf` – 3.36 МБ, только Class Documentation.

## Что сделано

### CMakeLists.txt
- Добавлен таргет `docs` с вызовом Doxygen + PowerShell-скрипта `patch_and_compile.ps1`
- Добавлен третий прогон `pdflatex` через cmake-скрипт (для корректных ссылок)
- Итоговая схема: Doxygen → ps1-патч → pdflatex ×3 → copy to `bin/`

### `.doxygen/patch_and_compile.ps1`
Воспроизводит логику `build_docs.ps1`:
1. Патчит `refman.tex` – оставляет только `\chapter{Class Documentation}`
2. Стрипает `\doxysubsection{Detailed Description}`, `{Constructor}`, `{Member}` из `class_*.tex` / `struct_*.tex`
3. Удаляет устаревшие diagram PDF
4. Запускает `pdflatex` ×3
5. Копирует `refman.pdf` → `build/bin/InjectorGPN_docs.pdf`

### `.doxygen/Doxyfile.in`
- Убран UTF-8 BOM (вызывал `ignoring unknown character 'я'`)
- `FILE_PATTERNS` сокращён до `*.h *.hpp`
- Многострочный блок паттернов заменён одной строкой

### `.doxygen/latex_header.tex`
- Добавлены `\usepackage[T2A]{fontenc}`, `\usepackage[english,russian]{babel}`, `\usepackage{lmodern}`
- Добавлен `\usepackage{newunicodechar}` с маппингом греческих букв и мат. символов (`α β γ ζ λ μ π ρ φ Δ Φ ∂ ∈ − ≤ ≥ ₀ ₁ ₂`) на LaTeX-команды

### Исправленные Doxygen warnings
- `\ref` → полные имена с namespace (`GPN::Hydrodynamic::SomeFluidField` и т.д.) или `\c` для namespace/members
- `@param` с безымянными параметрами → убраны `@param`, текст перенесён в `@details`
- Файлы: `CompressibleFluid.hpp`, `CompressibleRatesFactory.hpp`, `CompressibleGasFluid.hpp`, `CompressibleGasRatesFactory.hpp`, `CompressibleGasSolver.hpp`, `IncompressibleRatesFactory.hpp`, `SomeRatesFactory.hpp`, `CompressibleFluidSolverFactory.hpp`, `CompressibleGasSolverFactory.hpp`, `SolverUtils.hpp`, `IncompressibleFluid.hpp`, `ZeroRatesFactory.hpp`, `WellRateControlSolver.hpp`, `Defines.h`, `BoundaryConditions.hpp`

## Оставшиеся warnings (не критичные)

- `LaTeX warning: Label 'doc-constructors' multiply defined` – стандартная особенность Doxygen, не влияет на PDF

## Инцидент: удаление CMakeLists.txt

`sed -i` на Git Bash с путём `D:/...` удалил `CMakeLists.txt`. Восстановлен через `git restore`. Впредь использовать PowerShell для операций с файлами на Windows.
