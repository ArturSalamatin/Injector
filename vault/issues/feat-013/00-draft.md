---
tags: [черновик, план, FEAT, BeggsBrill, wellbore, inflow, local-losses]
date: 2026-12-21
status: черновик
source: сессия 2026-12-21
branch: feat/feat-013/bb-inflow-and-local-losses
base: project-setup
priority: P2
labels: [feature, code, tests]
related: [FEAT-012]
---

# Черновик FEAT-013: Учёт бокового притока с разгазированием и местных сопротивлений (разделы 3.6–3.7 Беггса–Брилла)

## Метаданные задачи
- **Канонический заголовок:** `FEAT-013: Учёт бокового притока с разгазированием и местных сопротивлений (разделы 3.6–3.7 Беггса–Брилла)`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `feat/feat-013/bb-inflow-and-local-losses`
- **Метки GitHub:** `[feature, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** при инвентаризации подразделов раздела 3 `reports/BeggsBrill/BeggsBrill_statement.tex` зафиксировано, что после закрытия подразделов 3.2–3.5 (`FEAT-007`–`FEAT-012`) вне бэклога остаются два завершающих блока постановки: боковой приток и разгазирование (подраздел 3.6) и местные сопротивления (подраздел 3.7).
- **Входит в задачу (In-scope):**
  - header-only C++20 реализация в `Injector/` под `namespace GPN`:
    - обобщённое уравнение градиента давления с фазовыми источниками $\mathcal S_{m,o}, \mathcal S_{m,g}, \mathcal S_m$ и интенсивностью разгазирования $\dot m_{og}$ (`eq:bb_pressure_gradient_inflow`);
    - точечное условие скачка давления на ступенчатом изменении диаметра и местных сопротивлениях (`eq:bb_borda_carnot_general`, `eq:bb_local_loss_jump`);
    - эффективный коэффициент трения для периодических препятствий (`eq:bb_effective_friction`) и диагностический критерий значимости местных потерь (`eq:bb_local_loss_ratio`);
  - модульные тесты Catch2 в `tests/` (пределы $\mathcal S_m = 0, \dot m_{og} = 0$ → совпадение с `FEAT-012`, предел несжимаемой нефти $-2v_m\mathcal S_m$, знак скачка при добыче и нагнетании, переход `eq:bb_borda_carnot_general` к Борда–Карно, критерий пренебрежимости местных потерь).
- **Не входит (Out-of-scope):**
  - реализация разделов 3.2–3.5 (`FEAT-007`–`FEAT-012`);
  - конечно-объёмная схема сопряжения с пластами и интеграция в `LowCompressible` / `GasProducer`.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` –
  - `Зависит от:` `FEAT-012`

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Постановка в LaTeX:** `reports/BeggsBrill/BeggsBrill_statement.tex`:
  - подраздел 3.6 `\label{ssec:bb_lateral_inflow}` (строка 1541):
    - покомпонентный баланс масс (`\label{eq:bb_inflow_mass_balances}`, строка 1555):
      $$\frac{dG_o}{d\ell} = \mathcal S_{m,o} - \dot m_{og}, \qquad \frac{dG_g}{d\ell} = \mathcal S_{m,g} + \dot m_{og}, \qquad \frac{dG_m}{d\ell} = \mathcal S_m;$$
    - производная приведённой скорости (`\label{eq:bb_vm_derivative_inflow}`, строка 1581):
      $$\frac{dv_m}{d\ell} \approx \frac{\mathcal S_{m,o} - \dot m_{og}}{\rho_o} + \frac{\mathcal S_{m,g} + \dot m_{og}}{\rho_g} - \frac{v_{sg}}{\bar p}\frac{d\bar p}{d\ell};$$
    - обобщённое уравнение (`\label{eq:bb_pressure_gradient_inflow}`, строка 1593):
      $$\frac{d\bar p}{d\ell} = \frac{\bar\rho g\,\dfrac{dz}{d\ell} - \dfrac{f_{tp}\rho_{ns}}{2D}v_m|v_m| - \bar\rho v_m\left[\dfrac{\mathcal S_{m,o}}{\rho_o} + \dfrac{\mathcal S_{m,g}}{\rho_g} + \dot m_{og}\left(\dfrac{1}{\rho_g} - \dfrac{1}{\rho_o}\right)\right] - \dfrac{\rho_{ns}}{\bar\rho}v_m\mathcal S_m}{1 - \mathrm{Ek}};$$
    - зафиксированы два ограничения применимости (строки 1621–1635): условие нулевого входного импульса выполнено только при притоке ($\mathcal S_m > 0$), при оттоке ($\mathcal S_m < 0$) уходящая масса уносит импульс порядка $v\mathcal S_m$; вдув через перфорацию меняет эффективное трение и усиливает $d\mathcal C/d\ell$.
  - подраздел 3.7 `\label{ssec:bb_local_losses}` (строка 1639):
    - обобщённое соотношение Борда–Карно (`\label{eq:bb_borda_carnot_general}`, строка 1671):
      $$\bar p_{\mathrm{dn}} - \bar p_{\mathrm{up}} = \frac{A_{\mathrm{up}}}{A_{\mathrm{dn}}}\mathcal K_{\mathrm{up}} - \mathcal K_{\mathrm{dn}};$$
    - точечный скачок давления (`\label{eq:bb_local_loss_jump}`, строка 1689):
      $$\bar p(\ell_*^+) - \bar p(\ell_*^-) = \Delta\bar p_{\mathrm{rev}} - \zeta_{\mathrm{loc}}\,\Phi_{\mathrm{loc}}^2\,\frac{\rho_{\mathrm{ref}}}{2}\,v_{m,\mathrm{ref}}|v_{m,\mathrm{ref}}|;$$
    - эффективный коэффициент трения (`\label{eq:bb_effective_friction}`, строка 1714):
      $$f_{\mathrm{eff}} = f_{tp} + \frac{D}{\Delta\ell_{\mathrm{rep}}}\,\zeta_{\mathrm{loc}}\,\Phi_{\mathrm{loc}}^2\,\frac{\rho_{\mathrm{ref}}}{\rho_{ns}};$$
    - критерий значимости местных потерь (`\label{eq:bb_local_loss_ratio}`, строка 1734):
      $$\frac{\Delta p_{\mathrm{loc}}}{\Delta p_f} = \frac{\zeta_{\mathrm{loc}}\,\Phi_{\mathrm{loc}}^2\,D}{f_{tp}\,L}.$$

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
1. Разделять ли эту задачу на две отдельные ветки (3.6 приток/разгазирование и 3.7 местные сопротивления) при переходе к `/plan-task` – по сути эти два блока физически независимы.
2. Какой вид поправки использовать при оттоке ($\mathcal S_m < 0$, нагнетание в пласт) – явную компенсацию $-v\mathcal S_m$ или запрет/предупреждение.
3. Конкретные корреляции для двухфазного множителя местных сопротивлений $\Phi_{\mathrm{loc}}^2$ и коэффициентов $\zeta_{\mathrm{loc}}$ (передавать как внешние параметры).

### 1.3. Точные фрагменты кода
*(не применимо – существующего кода подразделов 3.6–3.7 в `Injector/` нет)*

### 1.4. Минимальная команда воспроизведения
*(не применимо – перспективная задача после завершения `FEAT-012`)*

### 1.5. Почему не поймали существующие проверки
Не применимо: соответствующий функционал и Catch2-тесты ещё не созданы.

### 1.6. Краевые условия / режимы
- $\mathcal S_m = 0$, $\dot m_{og} = 0$ (переход к `FEAT-012`); $\mathcal S_m < 0$ (отток в пласт при нагнетании); однофазная несжимаемая нефть ($\rho_o = \bar\rho = \rho_{ns}$, сумма приточных слагаемых $-2v_m\mathcal S_m$); $A_{\mathrm{up}} = A_{\mathrm{dn}}$ ($\Delta\bar p_{\mathrm{rev}} = 0$); смена знака $v_{m,\mathrm{ref}}$ в `eq:bb_local_loss_jump`; $\Delta\ell_{\mathrm{rep}} \le 0$ или $L \le 0$.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Общая задача на 3.6–3.7 (с возможностью дробления в `/plan-task`)** | Функции-расширения поверх `FEAT-012` | Не плодит преждевременных мелких черновиков до реализации ядра 3.2–3.5 | Предварительный |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- Согласованность с формулами `eq:bb_pressure_gradient_inflow`, `eq:bb_borda_carnot_general`–`eq:bb_local_loss_ratio` и ограничениями разделов 3.6–3.7; последовательный `ctest`.

## 3. Архитектура выбранного решения
Уточняется в `/plan-task` после завершения `FEAT-012`: расширение заголовка Беггса–Брилла в `Injector/Model/Well/` (`namespace GPN`) и Catch2-тесты предельных случаев в `tests/`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- При $\mathcal S_m < 0$ не терять слагаемое уноса импульса (см. строки 1621–1626 `BeggsBrill_statement.tex`).
- Проверить знак `v_{m,\mathrm{ref}} |v_{m,\mathrm{ref}}|` в `eq:bb_local_loss_jump` при добыче ($v_m < 0$) и нагнетании ($v_m > 0$).
- Изолированные крупные препятствия нельзя размазывать через `eq:bb_effective_friction`.
