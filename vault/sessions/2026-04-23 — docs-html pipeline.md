---
tags: [session, docs, doxygen, html, cmake]
date: 2026-04-23
---

# 2026-04-23 — Настройка HTML-документации (docs-html)

## Задача

Настроить таргет `docs-html` в CMake: сборка HTML через Doxygen Awesome + redirect `docs/index.html`.

## Результат

Таргет `docs-html` работает. Последний коммит: `7eefe574` на ветке `doc/97/pdf-documentation-file`.

- HTML: `docs/html/index.html` — 891 файл
- Redirect: `docs/index.html` → `html/index.html`

## Что сделано

### Проблема: exit code -1 от MSBuild

Doxygen 1.16 вызывает `Running plantuml with JAVA` безусловно (даже при `PLANTUML_JAR_PATH =`). Java не установлена — plantuml падал, MSBuild интерпретировал stderr как ошибку и возвращал -1.

**Решение:** Обернуть вызов Doxygen в cmake-скрипт (`run_doxygen_html.cmake`) с `execute_process(...OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _r)` — stderr поглощается, exit code не передаётся в MSBuild.

### Проблема: HAVE_DOT = NO

При `HAVE_DOT = NO` Doxygen 1.16 использует встроенный grapher, который также требует Java. Исправлено на `HAVE_DOT = YES` — Graphviz установлен (`E:\Program Files\Graphviz`).

### Проблема: FILE_PATTERNS в Doxyfile-html.in

Многострочный блок паттернов вызывал предупреждения Doxygen. Заменён на `FILE_PATTERNS = *.h *.hpp` (как в Doxyfile.in).

### Отключённые граф-опции

`COLLABORATION_GRAPH`, `INCLUDE_GRAPH`, `INCLUDED_BY_GRAPH`, `GRAPHICAL_HIERARCHY`, `DIRECTORY_GRAPH` — установлены в `NO` (требовали Java через plantuml).

### Redirect index.html

Воспроизведена логика из `build_docs_html.ps1`: после генерации HTML создаётся `docs/index.html` с `<meta http-equiv="refresh" content="0; url=html/index.html"/>`.

## Схема таргета docs-html

```
cmake -P run_doxygen_html.cmake
  → doxygen Doxyfile-html   (генерирует docs/html/)
  → file(WRITE docs/index.html)  (redirect)
```
