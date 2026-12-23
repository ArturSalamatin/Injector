# Доменный чеклист аудита планов: LaTeX-документы и рукописи (`audit-plan`)

Подключается автоматически, если план затрагивает файлы `reports/*.tex`, `plans-2027/*.tex`, `Submissions/<year>/<slug>/` или научные тексты в `vault/knowledge/`.

---

## 1. Типографика, метки и нотация

1. **Тире (строгий инвариант):** в русском и английском тексте используется только среднее тире `–` (U+2013), в LaTeX – `~--`; длинное тире (U+2014) и `~---` запрещены.
2. **Метки уравнений и объектов:** новые метки соответствуют конвенциям проекта (`\label{eq:<unique_name>}`, `sec:`, `fig:`, `tab:`, `th:`). Существующие публичные метки не переименовываются без обновления всех `\ref`/`\eqref` по `reports/`, `plans-2027/` и `Submissions/`.
3. **Глоссарий и нотация:** термины RU/EN сверены с `vault/knowledge/glossary.md` (исключены запрещённые синонимы и кальки из столбца «Не использовать»), обозначения величин (`P`, `T`, `Z(P,T)`, $\varepsilon_I$, $\eta_S$, конвенции RFP/WFP) согласованы с `AGENTS.md` и `.agents/project/models-and-notation.md`.
4. **Синтаксис выключных формул:** перед `\[...\]` / `\begin{equation}` и после них при продолжении предложения нет пустой строки; `\label` строго внутри окружения; десятичный разделитель – точка (запятая – только по прямому требованию журнала); соблюдена финальная пунктуация выносных формул.
5. **Обезличивание и рецензирование:** не вводится искусственное обезличивание авторов (сохраняются реальные авторы, аффилиации и финансирование).

---

## 2. Научная строгость и первоисточники

1. **Опора на литературу (`refs/` и `vault/knowledge/literature/`):** все утверждения о чужих методах, параметрах или практике опираются на проверенную заметку в `vault/knowledge/literature/` или первоисточник в `refs/`; все новые `\cite{...}` в блоках «Стало» сверяются попредложно с расширенными заметками.
2. **Собственные публикации автора (`biblio/author.bib`, `vault/knowledge/science/src_*.md`):** при переносе материала в отчёты или статьи сверяются согласованность обозначений и фактические ссылки.
3. **Разделение чужого и своего:** вклад проекта (`LowCompressible`, `GasProducer`) отделён от обзора литературы явным подлежащим; новизна формулируется в явной рамке сравнения без пустых усилителей (`unique`, `novel`, `first`, «впервые» без рамки).
4. **Переработка текста (`DEBT`):** при перестройке разделов или замене списков на прозу план содержит Таблицу «Было – Стало», подтверждающую сохранение всех тезисов, формул и условий применимости.
5. **Контроль двух раундов:** для планов, меняющих рукописи LaTeX или расчётный код, действует минимум 2 раунда аудита (при 0 🔴 в Раунде 1 ставить `verdict: ⚠️`, `next-round: нужен`).

---

## 3. Команды живого прогона для LaTeX и текстовых планов

```powershell
# Русскоязычные внутренние документы и черновики (reports/*.tex, plans-2027/*.tex, Markdown)
python .agents/scripts/text_check.py <путь_к_файлу>
python .agents/scripts/check_tex.py <путь_к_файлу_или_каталогу> --allow-unused-labels --allow-uncited-bib

# Будущие англоязычные рукописи (Submissions/<year>/<slug>/; создаётся через init_submission.py)
python .agents/scripts/check_en.py <путь_к_рукописи> --glossary vault/knowledge/glossary.md
python .agents/scripts/check_tex.py <путь_к_рукописи>
python .agents/scripts/check_citations.py <путь_к_рукописи> --sync-audit --verify-ledger

# Проверка библиографии и реестров литературы
python .agents/scripts/verify_bib.py biblio/external.bib --dry-run
python .agents/scripts/check_registries.py

# Сборка LaTeX-документов проекта и контроль лога
powershell -NoProfile -ExecutionPolicy Bypass -File plans-2027/build.ps1 -Documents main,work-plan,details
Push-Location reports; xelatex -interaction=nonstopmode gp_formulation.tex; xelatex -interaction=nonstopmode gp_formulation.tex; Pop-Location
# Аналогично для lc_formulation.tex и (из reports/BeggsBrill) BeggsBrill_statement.tex
Select-String -Path reports/gp_formulation.log -Pattern "LaTeX Warning: Reference .* undefined|LaTeX Warning: Citation .* undefined|multiply defined"
```
