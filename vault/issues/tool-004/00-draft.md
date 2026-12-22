---
tags: [черновик, план, TOOL, validate_paper_match, литература]
date: 2026-12-21
status: черновик
source: сессия 2026-12-21 (/review-after Gumenyuk 2024)
branch: tool/tool-004/validate-paper-match-pdf-meta
base: project-setup
priority: P2
labels: [tool, tools]
related: [RES-003]
---

# Черновик TOOL-004: Учёт метаданных PDF (`meta.txt`) при сверке автора в `validate_paper_match.py`

## Метаданные задачи
- **Канонический заголовок:** `TOOL-004: Учёт метаданных PDF (meta.txt) при сверке автора в validate_paper_match.py`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `tool/tool-004/validate-paper-match-pdf-meta`
- **Метки GitHub:** `[tool, tools]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при разборе внутреннего методического документа заказчика `refs/Combined Multilayer.pdf` ([[Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах]]) скрипт `.agents/scripts/validate_paper_match.py` вернул код `1` с ошибкой `[FATAL HALLUCINATION_DETECTED]: First author surname (gumenyuk) not found in extracted PDF text`, хотя строка `'author': 'Yuliya Gumenyuk'` присутствует в метаданных PDF (и в `meta.txt`).
- **Входит в задачу (In-scope):** добавить резервную проверку фамилии первого автора по полю `author` из `meta.txt` (или метаданных PDF) при её отсутствии в теле `text.txt`, с явным предупреждением `[WARN_AUTHOR_IN_META_ONLY]` вместо фатальной ошибки; добавить модульный тест / проверку на `Gumenyuk 2024`.
- **Не входит (Out-of-scope):** изменение `text.txt` или ослабление проверки подлинности для обычных журнальных статей, где автор должен присутствовать на титульной странице.

## 1. Факты из сессии
- Команда воспроизведения:
  ```powershell
  python .agents/scripts/validate_paper_match.py --note "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"
  ```
- Фактический вывод: `EXIT=1`, `[FAIL] [FATAL HALLUCINATION_DETECTED]: First author surname (gumenyuk) not found in extracted PDF text`.
- В `vault/knowledge/literature/full text/Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах/meta.txt` метаданные PDF содержат `author: 'Yuliya Gumenyuk'`.

**GitHub issue:** [#116](https://github.com/ArturSalamatin/Injector/issues/116)
