---
tags: [черновик, TOOL, cpp-style, clang-format, implement]
date: 2026-12-15
status: реализован
source: сессия 2026-12-15
branch: tool/tool-001/cpp-style-skill
labels: [tool]
---

# Черновик TOOL-001: Навык cpp-style, актуализация .clang-format и интеграция в implement

## Имя ветки Git
`tool/tool-001/cpp-style-skill`

## Метки GitHub (Labels)
`[tool]`

## Канонический заголовок задачи
`TOOL-001: Создание навыка cpp-style, актуализация .clang-format и интеграция в implement`

## 1. Контекст и проверенные факты
- Проведён аудит стиля C++20 и CMake проекта (подробности в `vault/reviews/2026-12-15_cpp-style-audit.md`).
- Текущий `.clang-format` содержал правила `Google` (`BreakBeforeBraces: Attach`, `NamespaceIndentation: None`, `IncludeBlocks: Regroup`), не соответствующие фактическому стилю автора (`Allman`, `NamespaceIndentation: All`, `PointerAlignment: Left`).
- В `.agents/skills/implement/` отсутствовала обязательная привязка к стандарту C++-кодирования и diff-only форматированию.

## 2. Суть и архитектура решения
- Создан навык `.agents/skills/cpp-style/SKILL.md` с прогрессивным раскрытием (6 углублённых справочников в `references/` с примерами «Было $\to$ Стало», концептами `IGrid2D`/`INonlinearTerm`/`IJTComponent`, матрицей владения, геометрией Eigen и шаблоном Catch2-теста).
- Создан статический анализатор `.agents/scripts/check_cpp_style.py` с поддержкой `--diff` (проверка только изменённых строк) и аудита полных файлов.
- Обновлён `.clang-format` под канонический стиль (`Allman`, `NamespaceIndentation: All`, `PointerAlignment: Left`, `ReferenceAlignment: Pointer`, `IncludeBlocks: Preserve`, `SortIncludes: Never`).
- Обновлены `.agents/skills/implement/SKILL.md` и `references/checklists.md`: подключение `cpp-style`, прогон `check_cpp_style.py --diff`, diff-only применение `clang-format`, оформление попутных идей рефакторинга через `draft` без раздувания diff.

## 3. Критерии готовности (DoD)
- [x] `clang-format --dump-config` валидирует `.clang-format` без ошибок.
- [x] Созданы `SKILL.md`, 6 справочников `references/` и `.agents/scripts/check_cpp_style.py` (протестирован на `--diff` и реальных файлах).
- [x] Интегрировано в `implement` и зафиксировано в `CHANGELOG.md`.
