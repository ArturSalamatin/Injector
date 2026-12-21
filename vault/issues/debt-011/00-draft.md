---
tags: [черновик, план, DEBT, BeggsBrill, latex, hygiene]
date: 2026-12-21
status: черновик
source: сессия 2026-12-21
branch: debt/debt-011/bb-latex-hygiene
base: project-setup
priority: P2
labels: [debt, docs]
related: []
---

# Черновик DEBT-011: Гигиена LaTeX и финальная пунктуация формул в `BeggsBrill_statement.tex` и `pipe_geometry.tex`

## Метаданные задачи
- **Канонический заголовок:** `DEBT-011: Гигиена LaTeX и финальная пунктуация формул в BeggsBrill_statement.tex и pipe_geometry.tex`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-011/bb-latex-hygiene`
- **Метки GitHub:** `[debt, docs]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при проверке раздела 3.4 `reports/BeggsBrill/BeggsBrill_statement.tex` штатный чекер `python .agents/scripts/check_tex.py reports/BeggsBrill/BeggsBrill_statement.tex` вернул код `1` со списком уже существовавших замечаний в разделах 1–2 и в `reports/BeggsBrill/figures/pipe_geometry.tex`, которые не относились к текущим правкам раздела 3.4.
- **Входит в задачу (In-scope):**
  - расставить недостающую финальную пунктуацию в 8 выносных формулах разделов 1–2 (и вручную проверить 2 спорные формулы на строках 125–130 и 1472–1476);
  - удалить (или перевести в компактный вид по правилам `check_tex.py`) 13 строчных комментариев в `reports/BeggsBrill/figures/pipe_geometry.tex`;
  - проверить/обработать 17 неиспользуемых меток `\label` (оставить нужные с политикой исключения или убрать лишние / сослаться на них).
- **Не входит (Out-of-scope):**
  - изменение математического содержания и выкладок `BeggsBrill_statement.tex`;
  - правки раздела 3.5 (`DEBT-010`) и C++-кода.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` –
  - `Зависит от:` –

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
Прямой вывод `python .agents/scripts/check_tex.py reports/BeggsBrill/BeggsBrill_statement.tex` (код возврата `1`, `документов: 1, проверено файлов: 9, меток: 103`):
- **8 выносных формул без знака препинания (ПРОБЛЕМЫ):**
  - `BeggsBrill_statement.tex:66–73` (перед «Первый интеграл справа описывает...»);
  - `BeggsBrill_statement.tex:153–159` (перед «В `\eqref{eq:momentum_cauchy}` силы на единицу объём...»);
  - `BeggsBrill_statement.tex:185–196` (перед «Левая часть описывает накопление импульса внутри...»);
  - `BeggsBrill_statement.tex:238–245` (перед «Эквивалентность `\eqref{eq:momentum_conservative}` у...»);
  - `BeggsBrill_statement.tex:474–486` (перед «Слева в `\eqref{eq:pipe_momentum_integral}` стоят на...»);
  - `BeggsBrill_statement.tex:580–593` (перед «Продольные нормальные напряжения и действие боково...»);
  - `BeggsBrill_statement.tex:666–678` (перед «Производные в `\eqref{eq:pipe_momentum_mixture_cons...`»);
  - `BeggsBrill_statement.tex:702–717` (перед «Исчезновение явных производных плотности и площади...»).
- **2 выносные формулы к ручной проверке:**
  - `BeggsBrill_statement.tex:125–130` (перед «задаёт ускорение частицы...»);
  - `BeggsBrill_statement.tex:1472–1476` (`eq:bb_reynolds_noslip`, перед «непрерывно переходит в однофазные числа Рейнольдса...»).
- **13 закомментированных строк в `reports/BeggsBrill/figures/pipe_geometry.tex`:** строки 27, 41, 51, 63, 69, 81, 86, 94, 102, 111, 120, 129, 136.
- **17 объявленных, но неиспользуемых меток:**
  - уравнения: `eq:momentum_flux_tensor`, `eq:momentum_forms_identity`, `eq:pipe_lateral_integrand_split`, `eq:pipe_mass_integral`, `eq:pipe_wall_pressure_shear`;
  - разделы/подразделы: `sec:beggs_brill_closure`, `sec:momentum_general`, `ssec:bb_assumptions`, `ssec:bb_friction_limits`, `ssec:bb_holdup`, `ssec:bb_lateral_inflow`, `ssec:bb_local_losses`, `ssec:bb_pressure_gradient`, `ssec:momentum_control`, `ssec:momentum_material`, `ssec:pipe_control_balance`, `ssec:pipe_mixture_velocity`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
1. Стоит ли удалять структурные метки `\label{sec:...}` / `\label{ssec:...}` (они полезны для будущих перекрёстных ссылок) или пересмотреть правило в `check_tex.py`.
2. Нужны ли поясняющие комментарии в `figures/pipe_geometry.tex` для сопровождения рисунка (удалять при подаче в редакцию vs оставить как рабочий документ).

### 1.3. Точные фрагменты кода
*(перечень строк выносных формул и комментариев приведён в подразделе 1.1)*

### 1.4. Минимальная команда воспроизведения
```powershell
python .agents/scripts/check_tex.py reports/BeggsBrill/BeggsBrill_statement.tex
```

### 1.5. Почему не поймали существующие проверки
Напротив, замечания пойманы штатным `check_tex.py`, но относились к ранее существовавшему тексту вне раздела 3.4 и были отложены в отдельную задачу.

### 1.6. Краевые условия / режимы
Не применимо (форматирование LaTeX и комментарии TikZ).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Исправить пунктуацию и комментарии без удаления полезных меток разделов** | Точечно закрыть 8+2 формулы и решить судьбу 13 комментариев и 5 меток уравнений | Не ломает будущие ссылки на разделы, убирает реальные дефекты набора | Предварительный (на согласование в `/plan-task`) |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Сборка `pdflatex -shell-escape` (2 прохода) с `rc=0`, без предупреждений и `Overfull`; прогон `text_check.py` и `check_tex.py`.

## 3. Архитектура выбранного решения
Точечные правки в `reports/BeggsBrill/BeggsBrill_statement.tex` и `reports/BeggsBrill/figures/pipe_geometry.tex` (без изменения смысла формул).

## 4. Подводные камни, пограничные случаи и проверки для плана
- При правке `pipe_geometry.tex` пересобрать кэш `figures/cache/pipe_geometry.*` через `pdflatex -shell-escape`.
- Не менять формулы с `\boxed{...}` без проверки позиции точки (внутри или снаружи рамки).
