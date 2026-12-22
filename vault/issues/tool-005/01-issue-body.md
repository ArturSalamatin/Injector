## Описание
По итогам аудита навыков `review-paper` и `review-after` после разбора `refs/schulkes1999.pdf` (коммит `82c4a46`) и дополнительной проверки справочников (2026-12-22) выявлены системные пробелы в глубине и ширине охвата первоисточников, внутренние противоречия самих навыков и нехватка детерминированной инструментальной проверки в `.agents/scripts/`. Текстовый слой `schulkes1999.pdf` содержит повреждённые inline-формулы и артефакты OCR (`Ap = f            pu ,                       (1.1)`, `Norsl( Hydro ASA`, `8ApJAp,„`, `Ap,      aLf`), при этом `extract_text.py` завершился без единого предупреждения (`meta.txt` не содержит строки `warnings:`). Формулы, оценки по графикам и внутренние расхождения источника (`0.15 m` vs `0.16 m` для Pipe 2, дубль `8.33 m`) были восстановлены только благодаря ручному чтению `page_image` всех 6 страниц, а `review-after` выполнил автокоммит `82c4a46`, несмотря на привязку `ставит под вопрос` к `reports/BeggsBrill/BeggsBrill_statement.tex` (строка 490) и конфликты нотации ($\lambda$, $\Phi$). Кроме того, в справочниках навыков сохранились чужие доменные остатки (адсорбция/химия) и противоречивые требования к формату `BibKey`, а шаблон заметки один на все жанры публикаций.

Задача усиливает три приоритетных слоя: **P0** (обязательный визуальный просмотр `page_image` по `suspect_pages`, матрица `## Coverage`, карточки ключевых формул, эпистемическая маркировка чисел, разделение явных и неявных допущений, внутренняя согласованность, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, жёсткий триггер остановки автокоммита в Фазе 9 `review-after`), **P1** (модульное ядро + профили `source_type` для 6 базовых типов и краткие правила для `review`/`book`/`thesis`, чистка чужих доменных остатков и унификация `BibKey`, расширение поиска ссылок на `reports/`/`plans-2027/`/`math/`/`physics-to-code/`/`00-draft.md`, унификация порога `< 6` кратких заметок и лог исключённых ссылок, раздельная квота терминов и устойчивых оборотов в `glossary.md`) и **P2** (расширенная OCR-эвристика в `extract_text.py` + новые детерминированные скрипты `extract_structure.py` и `check_note_coverage.py` без раздувания `validate_paper_match.py`, что снимает пересечение с `TOOL-004`).

## Границы задачи
- **Входит (In-scope):**
  - обновление `.agents/skills/review-paper/SKILL.md`, `.agents/skills/review-paper/references/checklists.md` и `.agents/skills/review-paper/references/templates.md`;
  - обновление `.agents/skills/review-after/SKILL.md` и `.agents/skills/review-after/references/checklists.md`;
  - вычистка доменных остатков (адсорбция/химия вместо пласта и скважины) и устранение противоречия формата `BibKey`;
  - модульное ядро заметки + профили `source_type` (`experiment`, `correlation`, `analytical`, `numerical`, `inproceedings`, `report`/`spec`, плюс краткие правила для `review`, `book`/`thesis`) и опциональные поля frontmatter `bibkey`, `depth`, `val_ready`;
  - стандарт глубины и ширины пересказа (`## Coverage`, карточки формул, эпистемическая маркировка чисел, два списка допущений, проверка внутренней согласованности, `Missing data / reproducibility for VAL-*`, `Notation conflicts`, лог исключённых ссылок);
  - расширение OCR-эвристики в `.agents/scripts/extract_text.py` и создание детерминированных скриптов `.agents/scripts/extract_structure.py` и `.agents/scripts/check_note_coverage.py` (с `--strict` для обратной совместимости; проверка `Appendix` и единичности глагола выносятся сюда, чтобы минимизировать или исключить правки `validate_paper_match.py`).
- **Не входит (Out-of-scope):**
  - резервная проверка фамилии первого автора по метаданным `meta.txt` в `validate_paper_match.py` (предмет `TOOL-004`);
  - правки конкретной заметки `[[Schulkes Rinde Utvik 1999 – pipe flow with radial inflow]]` или отчёта `reports/BeggsBrill/BeggsBrill_statement.tex` (относятся к `FEAT-013`);
  - пересмотр политики именования PDF (`no-rename`) и базовых 6 инвариантов реестров (`index-literature.md` vs `cited-references.md`, `biblio/external.bib`);
  - автоматический разбор размерностей LaTeX-формул, оцифровка графиков из PDF и профили `standard` / `patent` / `software` / `dataset` (отложены до появления первых реальных источников).

## Затрагиваемая инфраструктура
| Компонент | Путь | Текущее состояние / сбой | Целевое состояние |
|---|---|---|---|
| Навык `review-paper` | `.agents/skills/review-paper/SKILL.md` | Фаза 1 не требует `page_image`; L136 содержит «по кинетике, свойствам, пористости»; L140 без порога `< 6` и без лога исключений; L159 задаёт `AuthorYear`; L178 смешивает квоту терминов и оборотов (`3–5 позиций`) | P0: обязательное чтение `page_image` (`MediaResolution: "high"`) по `suspect_pages` (для $\le 15$ стр. – все страницы). P1: вычистка домена, модульные профили `source_type`, поиск пересечений через `check_note_coverage.py`, порог `< 6` и лог исключений, единый `BibKey`, раздельная квота глоссария |
| Чеклисты `review-paper` | `.agents/skills/review-paper/references/checklists.md` | Нет матрицы `## Coverage`, карточек формул, эпистемических меток, двух списков допущений, внутренней согласованности, `Missing data for VAL-*`, `Notation conflicts`, запрета двойных глаголов | Введены все перечисленные блоки P0, 6+2 профилей `source_type` и требование строго одного глагола в `Направление N:` |
| Шаблоны `review-paper` | `.agents/skills/review-paper/references/templates.md` | Один плоский шаблон на все жанры; нет `## Coverage` (по образцу `## Verification Pages` в `Beggs Brill 1973`, L124), нет `bibkey`, `source_type`, `depth`, `val_ready` | Модульные EN/RU шаблоны с вкладышами `source_type`, опциональными полями frontmatter, `## Coverage`, карточками формул, `Missing data`, `Notation conflicts` и логом исключённых ссылок |
| Навык `review-after` | `.agents/skills/review-after/SKILL.md` | L68/L98/L160 содержат чужие остатки («кинетических констант», «изотермы», `compressible porous bed model`); Фаза 4 без сверки «текст ↔ таблица ↔ график ↔ подпись»; Фаза 6 без `00-draft.md`/`math/`/`reports/`; Фаза 9 (L23–25, L35–36, L166–167) допускает автокоммит при `ставит под вопрос`, расхождениях и конфликтах нотации | P0: запрет пропуска стоп-точки и автокоммита при любом из 3 триггеров (`ставит под вопрос`, внутренние противоречия для `VAL-*`/кода, конфликт с `glossary.md`/`models-and-notation.md`), сверка «текст ↔ таблица ↔ график ↔ подпись». P1: вычистка чужих терминов, проверка `00-draft.md`/`math/`/`reports/*.tex`, раздельная квота в Фазе 7 |
| Чеклисты `review-after` | `.agents/skills/review-after/references/checklists.md` | L39 содержит `D_{eff}`, `k_f`, «долю свободной фракции»; L81 требует `smith2020` (противоречит `review-paper` L159); нет проверок `## Coverage`, `source_type`, эпистемических меток, `VAL-*` и новых триггеров стоп-точки | Вычищен домен, унифицирован `BibKey`, добавлены проверки всех блоков P0/P1 и ссылка на `extract_structure.py` / `check_note_coverage.py` |
| Скрипт извлечения PDF | `.agents/scripts/extract_text.py` (L109–121) | Проверяет только `"paper capture" in raw_info.lower()` и `isolated_eq_count >= 5`; на `schulkes1999.pdf` не выдал предупреждения | Расширенная эвристика качества текстового слоя на частично битые inline-формулы (`(N.M)` без `=`/операторов, разрывы скобок, OCR-артефакты), откалиброванная по всем 6 PDF в `refs/` без спама на чистых векторных файлах |
| Прединдексатор PDF (новый) | `.agents/scripts/extract_structure.py` (или подкоманда `extract_text.py`) | Отсутствует: агент вручную ищет уравнения, таблицы, рисунки и страницы для `page_image` | Строит по `text.txt` и `meta.txt` файлы `structure.json` и `inventory.md`: разделы, все `Eq.`/`Table`/`Fig.`/`Appendix`/`Nomenclature` со страницами и контекстом, число записей в `References` и список `suspect_pages` для обязательного чтения `page_image` |
| Сверка покрытия (новый) | `.agents/scripts/check_note_coverage.py` | Отсутствует: нет проверки обратного покрытия PDF → заметка, фантомных `Table`/`Fig.`, учёта `References`, чистоты оценок/стиля, проектных пересечений | Детерминированные проверки `ERROR`/`WARN` с флагом `--strict`: (1) обратная полнота PDF → заметка, (2) фантомные `Eq.`/`Table`/`Fig.`, (3) баланс `References` vs «ссылки + исключения», (4) `read:` vs `total_pages`, (5) числа у `Fig. N` без пометки визуальной оценки и пустые хвалебные/безчисловые фразы, (6) единичный глагол в `Направление N:`, (7) `bibkey` в `external.bib` и `glossary.md` (`Термины` vs `Устойчивые обороты`), (8) поиск упоминаний в `reports/*.tex`, `plans-2027/*.tex`, `vault/knowledge/{math,physics-to-code}/*.md`, `vault/issues/*/00-draft.md` |
| Валидаторы реестров и PDF | `.agents/scripts/check_registries.py` (L341–395), `.agents/scripts/validate_paper_match.py` (570 строк) | `check_registries.py` проверяет только наличие `Направление N`; `validate_paper_match.py` проверяет только `extract_eq_refs_from_note` (L265) / `UNVERIFIED_EQUATION_REF` (L428) | При вынесении `Appendix`, единичности глагола и `glossary.md` в `check_note_coverage.py` сохраняются минимальные или нулевые правки `validate_paper_match.py` (исключается конфликт с `TOOL-004`) |

### Подтверждённые факты и открытые вопросы
- **Подтверждено в репозитории:**
  - `vault/knowledge/literature/full text/Schulkes Rinde Utvik 1999 – pipe flow with radial inflow/meta.txt` не содержит строки `warnings:`.
  - В `text.txt` той же заметки присутствуют артефакты `Norsl( Hydro ASA` (L12), `Ap = f            pu ,                       (1.1)` (L60), `8ApJAp,„` (L474), `Ap,      aLf` (L499).
  - Текущие `check_registries.py` и `validate_paper_match.py` на `Schulkes Rinde Utvik 1999 – pipe flow with radial inflow` возвращают код `0` (проверено 6 расширенных заметок).
  - В `Schulkes Rinde Utvik 1999` (L207) зафиксирован вердикт `ставит под вопрос` к `BeggsBrill_statement.tex` (строка 490); коммит `82c4a46` выполнен автоматически в Фазе 9 `review-after`.
  - В `Beggs Brill 1973` (L124) уже используется секция `## Verification Pages`.
  - В справочниках найдены чужие доменные остатки (`review-after/SKILL.md` L68, L98, L160; `review-after/references/checklists.md` L39; `review-paper/SKILL.md` L136) и противоречие формата `BibKey` (`review-paper/SKILL.md` L159 vs `review-after/references/checklists.md` L81).
- **Открытые вопросы для `/plan-task`:**
  - Порог по числу страниц для обязательного просмотра *всех* `page_image` (предварительно ~15 стр., для более длинных – строго `suspect_pages` из `extract_structure.py`).
  - Канонический формат `BibKey` (`AuthorYear` vs `author2020`, сверить с фактическим `biblio/external.bib`).
  - Отдельный скрипт `extract_structure.py` vs подкоманда `extract_text.py`; точная схема `structure.json` / `inventory.md`.
  - Окончательное распределение проверок между `check_note_coverage.py`, `check_registries.py` и `validate_paper_match.py` (рекомендация: не трогать `validate_paper_match.py`).
  - Ложные срабатывания новой OCR-эвристики и `suspect_pages` на всех 6 PDF в `refs/` (`Beggs Brill 1973 – A Study of Two-Phase Flow in Inclined Pipes.pdf`, `colebrook1937.pdf`, `colebrook1939.pdf`, `Combined Multilayer.pdf`, `haaland1983.pdf`, `schulkes1999.pdf`).
  - Выполнять ли `P0 + P1 + P2` за один проход или в два этапа (сначала навыки/шаблоны, затем скрипты).

## Согласованность с контуром проекта
- Задача относится строго к инфраструктуре ИИ-агента (навыки и валидаторы литературы в `.agents/`), не к расчётным скриптам (`FEAT`/`RES`).
- Не конфликтует с основной цепочкой `draft` → `issue` → `plan-task` → `audit-plan` → `implement` → `merge`; соблюдает правила `AGENTS.md` (среднее тире `–`, терминология `vault/knowledge/glossary.md`, политика `no-rename`, Windows PowerShell 5.1).
- Обязательна обратная совместимость со всеми 6 существующими расширенными заметками в `vault/knowledge/literature/` (новые поля frontmatter и строгие пороги покрытия работают только с `--strict` или как `WARN`).
- Вынесение сверки покрытия в `check_note_coverage.py` позволяет полностью избежать конфликта мержа с `TOOL-004` по файлу `.agents/scripts/validate_paper_match.py`.

## Варианты решения и ограничения
| Вариант | Суть | Плюсы и минусы | Статус |
|---|---|---|---|
| **1. Полный охват P0 + P1 + P2 (с `extract_structure.py` и `check_note_coverage.py`)** | Модульные профили `source_type`, чистка домена/BibKey, стандарт пересказа P0 и детерминированная связка прединдексатор + проверка покрытия (отдельно от `validate_paper_match.py`) | Закрывает глубину, широту, противоречия навыков и конфликт с `TOOL-004`; требует калибровки regex на 6 PDF и обратной совместимости без `--strict` | **Утверждён пользователем** |
| **2. Только Markdown-навыки без скриптов** | Править только `SKILL.md` и `references/`, не добавляя и не меняя `.agents/scripts/*.py` | Ниже риск регрессии скриптов, но сохраняется молчаливый пропуск битых inline-формул, пропущенных таблиц/графиков и двойных глаголов | Не выбран |
| **3. Оставить без изменений** | Полагаться на ручную внимательность агента | Повторит инциденты прогона `schulkes1999.pdf` (пропуск OCR-дефектов и автокоммит при `ставит под вопрос`) | Отклонён |

- **Отброшенные подходы:** объединение с `TOOL-004` отклонено (разные корни проблем); автоматический разбор размерностей LaTeX, оцифровка графиков и профили `standard`/`patent`/`software`/`dataset` отложены как преждевременные.
- **Ограничения автора:** не ломать существующие 6 расширенных заметок при запуске валидаторов без `--strict`; сохранять политику `no-rename`; чётко разделять слои P0/P1/P2.

## Проверочные пробы и критерии приёмки
- `python -m py_compile .agents/scripts/extract_text.py .agents/scripts/extract_structure.py .agents/scripts/check_note_coverage.py .agents/scripts/check_registries.py` → код `0`.
- Регрессионный прогон `extract_text.py` и `extract_structure.py` (в `_work/`) по всем 6 PDF в `refs/`: предупреждение OCR и `suspect_pages` корректно выделяют проблемные страницы `schulkes1999.pdf` без спама на чистых векторных PDF.
- `python .agents/scripts/check_note_coverage.py` (без `--strict`), `python .agents/scripts/check_registries.py` и `python .agents/scripts/validate_paper_match.py --all` → отсутствие неожиданных `[FAIL]` на всех 6 исторических расширенных заметках.
- Изолированные пробы в `vault/issues/tool-005/probes/`: ловля пропущенного `Appendix`/`Table`/`Fig.`, фантомной ссылки `Table 99`, двойного глагола в `Направление N:`, числа у `Fig. N` без пометки визуальной оценки, хвалебного клише и отсутствующего `bibkey` в `glossary.md`.
- Мысленный прогон обновлённого `review-after` на сценарии `schulkes1999.pdf`: Фаза 9 **останавливается** в интерактивной стоп-точке и **не** выполняет автокоммит.
- Проверка всех обновлённых Markdown-файлов на отсутствие длинного тире `U+2014` и чужих доменных терминов (`D_{eff}`, `k_f`, `изотерм`, `кинетическ`, `porous bed`).

## Укрупнённый план
1. Снять baseline на `refs/*.pdf` (6 PDF), `biblio/external.bib` и 6 существующих расширенных заметках `vault/knowledge/literature/`.
2. Обновить `.agents/skills/review-paper/{SKILL.md,references/checklists.md,references/templates.md}` и `.agents/skills/review-after/{SKILL.md,references/checklists.md}` (пакеты P0 и P1: стандарт пересказа, профили `source_type`, вычистка домена, унификация `BibKey`, стоп-точка).
3. Усилить `.agents/scripts/extract_text.py` и реализовать `.agents/scripts/extract_structure.py` и `.agents/scripts/check_note_coverage.py` (пакет P2, не пересекаясь с зоной `TOOL-004`).
4. Прогнать `py_compile`, калибровку по `refs/*.pdf`, обратную совместимость валидаторов на 6 исторических заметках, пробы в `vault/issues/tool-005/probes/` и сценарий стоп-точки `schulkes1999.pdf`; пройти не менее 2 раундов `plan-auditor` на этапе `/audit-plan`.

## Ветка
`tool/tool-005/review-skills-depth-coverage` (база: `project-setup`)

## Приоритет
`P1`

## Связанные issues и задачи
- Блокирует: `–`
- Зависит от: `–`
- Related: `TOOL-004` (не опубликован на GitHub; при вынесении покрытия в `check_note_coverage.py` пересечение по `validate_paper_match.py` снимается), `FEAT-013` (не опубликован на GitHub; источник прецедента по `schulkes1999.pdf` и `BeggsBrill_statement.tex`)

## Связанные заметки vault
- `vault/issues/tool-005/00-draft.md`
- `vault/knowledge/literature/Schulkes Rinde Utvik 1999 – pipe flow with radial inflow.md`
- `vault/knowledge/literature/Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления.md`
- `vault/knowledge/literature/index-literature.md`
- `vault/knowledge/glossary.md`
