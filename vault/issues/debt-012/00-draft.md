---
tags: [черновик, план, DEBT, BeggsBrill, literature, biblio, friction-factor]
date: 2026-12-21
status: черновик
source: сессия 2026-12-21
branch: debt/debt-012/friction-factor-literature-bib
base: project-setup
priority: P2
labels: [debt, docs]
related: [DEBT-010, FEAT-011]
---

# Черновик DEBT-012: Доведение библиографии и заметок по источникам коэффициента трения (`refs/incoming/` → `refs/`, `biblio/external.bib`)

## Метаданные задачи
- **Канонический заголовок:** `DEBT-012: Доведение библиографии и заметок по источникам коэффициента трения`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-012/friction-factor-literature-bib`
- **Метки GitHub:** `[debt, docs]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при разборе раздела 3.5 `reports/BeggsBrill/BeggsBrill_statement.tex` (формула Колбрука–Уайта, явные аппроксимации и ссылки на первоисточники коэффициента трения Дарси) выполнена сверка `refs/incoming/`, `refs/`, `vault/knowledge/literature/` и `biblio/external.bib`. Обнаружено незавершённое состояние части источников по коэффициенту трения: `Colebrook1939` уже перенесён в `refs/` и внесён в `biblio/external.bib` и `index-literature.md`; `Haaland1983` уже внесён в `biblio/external.bib` и `index-literature.md`, но его PDF всё ещё лежит в `refs/incoming/`; `Swamee, Jain (1976)` и `Colebrook, White (1937)` присутствуют только в `cited-references.md` (без записей в `external.bib` и с PDF в `refs/incoming/`); а `zeghadnia2019.pdf`, `offor2016.pdf` и `nikuradse1933.pdf` остаются неразобранными в `refs/incoming/`.
- **Входит в задачу (In-scope):**
  - перенести `refs/incoming/haaland1983.pdf` в `refs/` (после проверки целостности через `/review-after` / `validate_paper_match.py`); при необходимости дополнить запись `Haaland1983` в `biblio/external.bib` (например, DOI, если подтверждён в PDF);
  - решить, какие из оставшихся PDF коэффициента трения в `refs/incoming/` (`zeghadnia2019.pdf`, `swamee1976.pdf`, `colebrook1937.pdf`, `offor2016.pdf`, `nikuradse1933.pdf`) нужны для ссылок в `BeggsBrill_statement.tex` и `plans-2027/`, и для выбранных оформить разбор через `/review-paper` + `/review-after` (с переносом PDF в `refs/`, записями в `biblio/external.bib` и обновлением `index-literature.md` / `cited-references.md`);
  - при добавлении библиографических ключей проверить прохождение `.agents/scripts/check_registries.py` и `.agents/scripts/validate_paper_match.py`.
- **Не входит (Out-of-scope):**
  - правки остальных несвязанных файлов в `refs/incoming/` (`goldstein2006.pdf`, `schulkes1999.pdf`, `Shagapov - two phases.pdf`, `Азиз...`, `Кондратьев...`, `Рамазанов...`, `Уоллис...`, `Хайруллин...`);
  - вставка текста/формул в раздел 3.5 `BeggsBrill_statement.tex` (это `DEBT-010`);
  - C++-реализация расчёта `f_ns` и `f_tp` (`FEAT-011`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` – *(мягко поддерживает цитирование в `DEBT-010`)*
  - `Зависит от:` –
  - `Связано:` `DEBT-010`, `FEAT-011`

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Текущее состояние `refs/`:**
  - `refs/Beggs Brill 1973 – A Study of Two-Phase Flow in Inclined Pipes.pdf` (795 711 байт);
  - `refs/colebrook1939.pdf` (1 260 276 байт) – формула Колбрука–Уайта на журн. стр. 140 (PDF стр. 8), ур. `(12)`: $\frac{1}{\sqrt{\lambda}} = -2\log_{10}\!\left(\frac{k}{3.7d} + \frac{2.51}{R\sqrt{\lambda}}\right)$;
  - `refs/Combined Multilayer.pdf` (296 892 байт).
- **Текущее состояние `biblio/external.bib` (41 строка, 4 записи):**
  - `BeggsBrill1973`;
  - `Gumenyuk2024_PVT`;
  - `Colebrook1939` (стр. 133–156, `doi = {10.1680/ijoti.1939.13150}`);
  - `Haaland1983` (том 105, стр. 89–90, поле `doi` не заполнено).
- **Текущее состояние `vault/knowledge/literature/index-literature.md` (строки 48–50):**
  - расширенные заметки уже созданы для `Beggs Brill 1973`, `Colebrook 1939` и `Haaland 1983`.
- **Текущее состояние `vault/knowledge/literature/cited-references.md` (выборочно по трению):**
  - краткие заметки есть для `Barr, 1981` (стр. 13), `Colebrook, White, 1937` (стр. 15–16, две работы), `Haaland, 1981` (стр. 20), `Moody, 1947` (стр. 23), `Swamee, Jain, 1976` (стр. 31) и др.
- **Проверенные PDF по коэффициенту трения, всё ещё лежащие в `refs/incoming/`:**
  - `refs/incoming/haaland1983.pdf` (182 960 байт, 2 стр.) – стр. 1, ур. `(3)` (Колбрук–Уайт) и ур. `(5)` (явная аппроксимация Хааланда); расширенная заметка и запись в `external.bib` уже есть, PDF не перенесён в `refs/`;
  - `refs/incoming/zeghadnia2019.pdf` (914 987 байт, 10 стр.) – обзор 33 явных аппроксимаций Колбрука–Уайта; журн. стр. 244 (PDF стр. 2), ур. `(6)` (Колбрук–Уайт); стр. 245 (PDF стр. 3), ур. `(11)`–`(22)` (Eck, Swamee–Jain, Jain, Churchill, Chen, Shacham, Round, Barr, Zigrang–Sylvester, Haaland, Serghides);
  - `refs/incoming/swamee1976.pdf` (1 489 431 байт, 8 стр.) – журн. стр. 658 (PDF стр. 2), ур. `(4)` (альтернативная запись Колбрука–Уайта **с типографской опечаткой набора**: в числителе дроби $\frac{\varepsilon + 9.35D}{\varepsilon\,\mathbf{R}\sqrt{f}}$ пропущен множитель $\mathbf{R}\sqrt{f}$ при $\varepsilon$); есть только краткая заметка в `cited-references.md`, записи в `external.bib` нет;
  - `refs/incoming/offor2016.pdf` (1 770 415 байт, 9 стр.) – стр. 1, ур. `(1)` (Колбрук с константой `3.71` вместо `3.7`); заметки и записи в `external.bib` нет;
  - `refs/incoming/colebrook1937.pdf` (841 068 байт, 16 стр.) – эксперименты Colebrook и White (1937); есть только краткая заметка в `cited-references.md`, записи в `external.bib` нет;
  - `refs/incoming/nikuradse1933.pdf` (35 645 027 байт) – не открывался в сессии.
- **Текущее состояние `reports/BeggsBrill/BeggsBrill_statement.tex`:**
  - команд `\cite` и блока библиографии (`thebibliography` / `\bibliography`) в файле сейчас нет (проверено `Select-String`).

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
1. Какие именно источники из `zeghadnia2019.pdf`, `swamee1976.pdf`, `colebrook1937.pdf`, `offor2016.pdf`, `nikuradse1933.pdf` реально нужны для расширенного обзора в `vault/knowledge/literature/` и добавления в `biblio/external.bib`, а какие достаточно оставить в `refs/incoming/` или перенести без полного обзора.
2. Подключать ли `biblio/external.bib` напрямую в `reports/BeggsBrill/BeggsBrill_statement.tex` (вместе с переходом на `\cite{BeggsBrill1973}`, `\cite{Colebrook1939}`, `\cite{Haaland1983}`) или делать это в рамках `DEBT-010`.
3. Проверить содержимое `refs/incoming/haaland1983.pdf` и `vault/knowledge/literature/Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow.md`: почему PDF остался в `refs/incoming/`, хотя заметка и запись в `external.bib` уже существуют (вероятно, остался шаг переноса `/review-after` или дубликат).
4. Не проверялось, есть ли DOI на `haaland1983.pdf` (ASME Journal of Fluids Engineering, 1983, 105(1), 89–90).
5. Не проверялось содержимое `refs/incoming/nikuradse1933.pdf` (35.6 МБ, скорее всего скан).

### 1.3. Точные фрагменты кода
*(не применимо – документационно-библиографическая задача)*

### 1.4. Минимальная команда воспроизведения
```powershell
python .agents/scripts/check_registries.py; python .agents/scripts/validate_paper_match.py
```

### 1.5. Почему не поймали существующие проверки
Не применимо: в текущей сессии проверки реестров литературы не запускались; расхождение выявлено вручную при сверке `refs/incoming/`, `refs/`, `biblio/external.bib` и `vault/knowledge/literature/`.

### 1.6. Краевые условия / режимы
- Опечатка набора в оригинале `swamee1976.pdf` (ур. (4), стр. 658) – не переписывать в заметку или `.tex` без явного комментария.
- Отличие константы `3.71` в `offor2016.pdf` (ур. (1)) от `3.7` в `colebrook1939.pdf` (ур. (12)).
- `nikuradse1933.pdf` имеет размер 35.6 МБ – учитывать при извлечении текста/OCR.
- Не переименовывать PDF в `refs/incoming/` без запроса автора (правило `AGENTS.md`: переносит `/review-after`).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Привести в порядок только релевантные источники коэффициента трения** | Перенести `haaland1983.pdf` в `refs/`, проверить/дополнить `biblio/external.bib` (`Haaland1983`, по решению автора – `zeghadnia2019`, `swamee1976`, `colebrook1937`, `offor2016`, `nikuradse1933`) через `/review-paper` / `/review-after` и прогнать `check_registries.py` + `validate_paper_match.py` | Минимальный объём без лишних обзоров нерелевантных статей в `refs/incoming/` | Предварительный (на согласование в `/plan-task`) |
| **2. Разобрать всю папку `refs/incoming/` целиком** | Включает книги и статьи по пластовому моделированию и теплообмену (`Азиз`, `Уоллис`, `Рамазанов`, `Хайруллин`, `Кондратьев`, `Shagapov`, `goldstein2006`, `schulkes1999`) | Выходит далеко за границы раздела 3.5 | Отклонён (вне области задачи) |

### Отброшенные гипотезы и тупиковые пути
- В ходе сессии было ошибочное промежуточное утверждение, что `Colebrook1939` и `Haaland1983` отсутствуют в `biblio/external.bib` (из-за устаревшего результата поиска до перезапуска сервера). Прямое чтение `biblio/external.bib` подтвердило наличие обеих записей; объём `DEBT-012` скорректирован по фактическому состоянию диска.

### Ограничения и критерии приёмки от автора
- Соблюдать протокол литературы из `AGENTS.md` (`.agents/skills/review-paper`, `.agents/skills/review-after`, разделение `index-literature.md` и `cited-references.md`, гейты `check_registries.py` и `validate_paper_match.py`).
- Не переименовывать PDF вручную (только перенос `refs/incoming/` → `refs/`).

## 3. Архитектура выбранного решения
Ориентировочный порядок шагов (уточняется в `/plan-task`):
1. Запустить `check_registries.py` и `validate_paper_match.py` для базовой диагностики.
2. Сверить и перенести `refs/incoming/haaland1983.pdf` → `refs/haaland1983.pdf`, проверить полноту записи `Haaland1983` в `biblio/external.bib` (и при необходимости DOI).
3. По выбору автора оформить обзоры/записи для нужных источников из `zeghadnia2019.pdf`, `swamee1976.pdf`, `colebrook1937.pdf`, `offor2016.pdf`, `nikuradse1933.pdf` (расширенные – в `index-literature.md`, краткие – в `cited-references.md`, библиография – в `biblio/external.bib`).
4. Повторно прогнать `check_registries.py` и `validate_paper_match.py`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- Проверить, не сломают ли переносы PDF относительные пути внутри существующих заметок `Colebrook 1939`, `Haaland 1983` и `Beggs Brill 1973`.
- Учесть, что `refs/` и `refs/incoming/` могут содержать пользовательскую схему именования файлов (`colebrook1939.pdf` лежит в `refs/` без переименования в `Автор Год – название.pdf`).
- Не заносить опечатку из `swamee1976.pdf` (ур. (4), стр. 658) в заметки или отчёты как верную формулу.
