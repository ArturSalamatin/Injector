---
tags: [черновик, план, FEAT, BeggsBrill, wellbore, inclined-holdup]
date: 2026-12-19
status: черновик
source: сессия 2026-12-19
branch: feat/feat-009/beggs-brill-inclined-holdup
base: project-setup
priority: P2
labels: [feature, code, tests]
related: [FEAT-007, FEAT-008, FEAT-010, FEAT-011, FEAT-012, VAL-002, RES-002]
---

# Черновик FEAT-009: Функция вычисления объёмной доли нефти $H_o(\theta_{\mathrm{flow}})$ при произвольном угле потока по корреляции Беггса–Брилла

## Метаданные задачи
- **Канонический заголовок:** `FEAT-009: Функция вычисления объёмной доли нефти H_o(theta_flow) при произвольном угле потока по корреляции Беггса–Брилла`
- **Приоритет:** `P2`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `feat/feat-009/beggs-brill-inclined-holdup`
- **Метки GitHub:** `[feature, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** вслед за регистрацией задач на функцию определения режима `FEAT-007` ($\mathcal R(\lambda, N_{\mathrm{FR}}) \in \{\mathrm{I}, \mathrm{II}, \mathrm{III}\}$) и горизонтальную объёмную долю `FEAT-008` ($H_o(0) \in [\lambda, 1]$) пользователь поручил завести задачу на реализацию вычисления $H_o(\theta_{\mathrm{flow}})$ при произвольном угле потока $\theta_{\mathrm{flow}} \in [-\pi/2, \pi/2]$, включая вспомогательные функции $g(\theta_{\mathrm{flow}})$, $\Psi(\theta_{\mathrm{flow}})$, $C_+$, $C_-$ и $C$.
- **Входит в задачу (In-scope):**
  - header-only C++20 реализация в `Injector/` под `namespace GPN` чистых функций:
    - угловой функции $g(\theta_{\mathrm{flow}}) = \sin(1.8\,\theta_{\mathrm{flow}}) - \frac{1}{3}\sin^3(1.8\,\theta_{\mathrm{flow}})$;
    - коэффициента восходящего наклона $C_+(\lambda, N_{\mathrm{FR}}, N_{ov}, \mathcal R)$ по `\eqref{eq:bb_C_plus}`;
    - коэффициента нисходящего наклона $C_-(\lambda, N_{\mathrm{FR}}, N_{ov})$ по `\eqref{eq:bb_C_minus}`;
    - селектора коэффициента $C(\theta_{\mathrm{flow}}, \lambda, N_{\mathrm{FR}}, N_{ov}, \mathcal R)$ по знаку $\theta_{\mathrm{flow}}$;
    - поправочного множителя $\Psi(\theta_{\mathrm{flow}}, C) = 1 + C\,g(\theta_{\mathrm{flow}})$;
    - итоговой функции $H_o(\theta_{\mathrm{flow}})$ с опорой на `FEAT-007` и `FEAT-008`, однофазными пределами ($\lambda = 0 \to 0$, $\lambda = 1 \to 1$) и ограничением $0 \leq H_o(\theta_{\mathrm{flow}}) \leq 1$;
  - при необходимости вспомогательная функция вычисления скоростного числа нефти $N_{ov}$ (и связи через число диаметра $N_D$ по `\eqref{eq:bb_Nov_ND}`);
  - модульные тесты Catch2 в `tests/`: проверка нечётности, нулей и экстремумов $g$, асимметрии $\Psi$ и излома производной в нуле, всех ветвей $C_+$, формулы $C_-$, скачков на $L_1$ и $L_2$, нулей и смены знака $C_+$ и $C_-$, вертикальных и слабо наклонных добывающих скважин ($\theta_z \in [0,\,\pi/6]$), однофазных пределов, ограничения $0 \leq H_o(\theta_{\mathrm{flow}}) \leq 1$ и невалидных входов.
- **Не входит (Out-of-scope):**
  - реализация $\mathcal R(\lambda, N_{\mathrm{FR}})$ и границ $L_1, L_2$ (`FEAT-007`);
  - реализация $H_o(0)$ с ограничениями $\lambda \leq H_o(0) \leq 1$ (`FEAT-008`);
  - коэффициент двухфазного трения $f_{tp}$ (подраздел 3.5) и уравнение градиента давления (подраздел 3.3);
  - сглаживание разрывов на границах $L_1$ и $L_2$ и излома производной $\Psi$ при $\theta_{\mathrm{flow}} = 0$;
  - интеграция в существующие однофазные симуляторы `LowCompressible` и `GasProducer`.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-010`
  - `Зависит от:` `FEAT-007`, `FEAT-008`

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **Постановка в LaTeX:** `reports/BeggsBrill/BeggsBrill_statement.tex`:
  - определение угла потока (`\label{eq:bb_flow_angle}`, строка 1018): $\theta_{\mathrm{flow}} = -\,\mathrm{sgn}(v_m)\,\theta$ (в радианах: $+\pi/2$ для вертикальной добычи, $-\pi/2$ для вертикального нагнетания, $0$ для горизонтального участка);
  - безразмерные группы (`\label{eq:bb_dimensionless_numbers}`, строка 1140): $N_{\mathrm{FR}} = v_m^2/(gD)$, $N_{ov} = |v_{so}|(\rho_o/(g\sigma))^{1/4}$;
  - функция режима (`\label{eq:bb_flow_regimes}`, строка 1168) и горизонтальная доля нефти (`\label{eq:bb_Ho0_piecewise}`, строка 1217);
  - поправка наклона (`\label{eq:bb_inclination_holdup}`, строка 1265):
    $$H_o(\theta_{\mathrm{flow}}) = H_o(0)\,\Psi(\theta_{\mathrm{flow}}), \qquad \Psi(\theta_{\mathrm{flow}}) = 1 + C\,g(\theta_{\mathrm{flow}}), \qquad g(\theta_{\mathrm{flow}}) = \sin\psi - \frac{1}{3}\sin^3\psi, \qquad \psi = 1.8\,\theta_{\mathrm{flow}};$$
  - коэффициент восходящего наклона (`\label{eq:bb_C_plus}`, строка 1312, $\theta_{\mathrm{flow}} > 0$):
    $$C_+ = (1-\lambda) \begin{cases} \ln\!\left(\dfrac{0.011\,N_{ov}^{3.539}}{\lambda^{3.768}\,N_{\mathrm{FR}}^{1.614}}\right), & \mathcal R(\lambda, N_{\mathrm{FR}}) = \mathrm{I}, \\[10pt] \ln\!\left(\dfrac{2.96\,\lambda^{0.305}\,N_{\mathrm{FR}}^{0.0978}}{N_{ov}^{0.4473}}\right), & \mathcal R(\lambda, N_{\mathrm{FR}}) = \mathrm{II}, \\[8pt] 0, & \mathcal R(\lambda, N_{\mathrm{FR}}) = \mathrm{III}; \end{cases}$$
  - коэффициент нисходящего наклона (`\label{eq:bb_C_minus}`, строка 1328, $\theta_{\mathrm{flow}} < 0$):
    $$C_- = (1-\lambda)\ln\!\left(\frac{4.7\,N_{ov}^{0.1244}}{\lambda^{0.3692}\,N_{\mathrm{FR}}^{0.5056}}\right);$$
  - итоговое физическое ограничение (строка 1336): $0 \leq H_o(\theta_{\mathrm{flow}}) \leq 1$;
  - связь скоростного числа и числа диаметра (`\label{eq:bb_Nov_ND}`, строка 1382): $N_{ov} = \lambda\,N_{\mathrm{FR}}^{1/2}\,N_D^{1/2}$, $N_D = D(\rho_o g/\sigma)^{1/2}$;
  - связанные рисунки: `fig:bb_inclination_correction` (строка 1305, `figures/inclination_correction.tex`), `fig:bb_slope_coefficients` (строка 1364, `figures/slope_coefficients.tex`), `fig:bb_vertical_well_holdup` (строка 1428, `figures/vertical_well_holdup.tex`), `fig:bb_vertical_holdup_contours` (строка 1462, `figures/vertical_holdup_contours.tex`).
- **Сверка с первоисточником:** `refs/Beggs Brill 1973 – A Study of Two-Phase Flow in Inclined Pipes.pdf` (стр. 611–613, Eq. (11), (22)–(25), Table 1). Прямая проверка извлечённого текста (`vault/knowledge/literature/full text/Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления/text.txt`, строка 444) подтвердила: в оригинальной статье указаны только ограничения $H_L(0) \geq \lambda$ и $0 \leq H_L(\theta) \leq 1$, явное условие $C \geq 0$ в статье **отсутствует**.
- **Проверенные численные значения из расчётов Python в сессии:**
  - **Функция $g(\theta_{\mathrm{flow}})$:**
    - $g(0) = 0$;
    - $g(\pm 5\pi/18) = \pm 2/3 \approx \pm 0.66667$ (экстремумы);
    - $g(\pm \pi/2) = \pm 0.29918$;
    - для слабо наклонных добывающих скважин ($\theta_z = \pi/2 - \theta_{\mathrm{flow}}$): $\theta_z = 0 \Rightarrow g = 0.29918$, $\theta_z = \pi/18 \Rightarrow g = 0.52009$, $\theta_z = \pi/12 \Rightarrow g = 0.58926$, $\theta_z = \pi/9 \Rightarrow g = 0.63251$, $\theta_z = \pi/6 \Rightarrow g = 0.66431$.
  - **Коэффициенты $C_+$ и $C_-$ при $N_{ov} = 10$ (контрольные точки рис. 6):**
    - $\lambda = 0.15$ ($L_1 = 2.50344$, $L_2 = 182.5883$): $C_+(L_1^-) = +7.9103$, $C_+(L_1^+) = -0.3686$, $C_+(L_2^-) = -0.0120$; $C_-(0.3) = +2.6717$, $C_-(1000) = -0.8144$, нуль $C_- = 0$ при $N_{\mathrm{FR}} = 150.31$.
    - $\lambda = 0.30$ ($L_1 = 0.46870$, $L_2 = 97.5284$): $C_+(L_1^-) = +6.5790$, $C_+(L_1^+) = -0.2703$, $C_+(L_2^-) = +0.0952$; $C_-(0.3) = +2.0211$, $C_-(1000) = -0.8498$, нуль $C_- = 0$ при $N_{\mathrm{FR}} = 90.61$; нуль $C_+^{\mathrm{II}} = 0$ при $N_{\mathrm{FR}} = 24.285$.
    - $\lambda = 0.60$ ($L_1 = 0.05939$, $L_2 = 20.4054$): $C_+(L_1^-) = +4.0484$, $C_+(L_1^+) = -0.1507$, $C_+(L_2^-) = +0.0778$; $C_-(0.3) = +1.0525$, $C_-(1000) = -0.5880$, нуль $C_- = 0$ при $N_{\mathrm{FR}} = 54.62$; нуль $C_+^{\mathrm{II}} = 0$ при $N_{\mathrm{FR}} = 2.796$.
  - **Согласованные значения $H_o(\theta_{\mathrm{flow}})$ при $N_D = 40$ ($N_{ov} = \lambda\sqrt{N_{\mathrm{FR}} N_D}$, контрольные точки рис. 7–8):**
    - $\theta_z = 0$ ($\theta_{\mathrm{flow}} = \pi/2$), $\lambda = 0.10, N_{\mathrm{FR}} = 1.0$ ($\mathrm{I}$): $H_o = 0.5411$; при $\theta_z = \pi/9$: $0.7863$; при $\theta_z = \pi/6$: $0.8096$.
    - $\theta_z = 0$, $\lambda = 0.40, N_{\mathrm{FR}} = 1.0$ ($\mathrm{II}$): $H_o = 0.5538$; при $\theta_z = \pi/9$: $0.5942$; при $\theta_z = \pi/6$: $0.5981$.
    - $\theta_z = 0$, $\lambda = 0.20, N_{\mathrm{FR}} = 10.0$ ($\mathrm{II}$): $H_o = 0.3596$; при $\theta_z = \pi/9$: $0.3778$; при $\theta_z = \pi/6$: $0.3796$.
    - $\theta_z \in [0,\,\pi/6]$, $\lambda = 0.40, N_{\mathrm{FR}} = 100.0$ ($\mathrm{III}$): $H_o = 0.4718$ (не зависит от $\theta_z$).
    - $\theta_z = 0$, $N_{\mathrm{FR}} = 1.0$ на $L_1$ ($\lambda = 0.22342$): левый предел $0.7340$, правый $0.4206$; при $\theta_z = \pi/12$: $0.9861$ и $0.4610$; при $\theta_z = \pi/6$: $1.0000$ (верхнее ограничение от $\lambda \approx 0.1876$) и $0.4715$.
    - Для вертикальной добывающей скважины ($\theta_z = 0$, $N_D = 40$) без учёта ограничений диапазон в окне $\lambda \in [10^{-3}, 1], N_{\mathrm{FR}} \in [0.01, 1000]$: в $\mathrm{I}$ – $[0.0516, 1.4014]$ (срабатывает верхнее ограничение $H_o = 1$, например при $N_{\mathrm{FR}} = 0.01$ от $\lambda \approx 0.2403$), в $\mathrm{II}$ – $[0.0976, 0.9151]$, в $\mathrm{III}$ – $[0.0125, 0.9929]$.
    - С учётом ограничений $H_o(0) \in [\lambda, 1]$ и $H_o(\pi/2) \in [0, 1]$ на рис. 8 (`fig:bb_vertical_holdup_contours`, `reports/BeggsBrill/figures/vertical_holdup_contours.tex`): граница площадки насыщения $H_o(\pi/2) = 1$ в $\mathrm{I}$ идёт от $(0.23806,\,0.01)$ до $L_1$ при $(0.42064,\,0.18019)$; изломы изолиний на $H_o(0) = \lambda$ зафиксированы при $(0.60000,\,93.3983)$ и $(0.80000,\,12.9902)$ в $\mathrm{III}$ и при $(0.76658,\,0.0749)$ в $\mathrm{II}$.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
1. **Политика по отрицательным $C_+$ и $C_-$ (ключевой вопрос!):**
   - Исходная статья Beggs и Brill (1973, стр. 613) не содержит ограничения $C \geq 0$ (в тексте раздела 3.4 его тоже нет), однако в последующих инженерных реализациях (например, Beggs & Brill 1973 с поправкой / учебники Brill & Mukherjee) отрицательное $C$ часто обрезают нулём (`C = std::max(0.0, C)`), чтобы на подъёме наклон не уменьшал $H_o$, а на спуске не увеличивал $H_o$.
   - На `/plan-task` утвердить: строго следовать текущей постановке `BeggsBrill_statement.tex` (без усечения $C \geq 0$) или ввести ограничение $C \geq 0$ (синхронно обновив раздел 3.4 и рис. 6–8).
2. **Единица угла $\theta_{\mathrm{flow}}$ в C++ API:** радианы – уже зафиксировано в `BeggsBrill_statement.tex` (`eq:bb_flow_angle`, `eq:bb_inclination_holdup`, рис. 5, 7, 8) и согласовано с `std::sin`; зенитный угол обозначается $\theta_z = \pi/2 - \theta_{\mathrm{flow}}$.
3. **Поведение при $\theta_{\mathrm{flow}} = 0$:** функция $g(0) = 0 \Rightarrow \Psi(0) = 1$ независимо от $C$, поэтому при $\theta_{\mathrm{flow}} = 0$ можно возвращать $H_o(0)$ напрямую (и избегать вызова `C_+`/`C_-` с возможным `log(0)` при $N_{ov} = 0$). В функции `C(theta_flow, ...)` решить, что возвращать при `theta_flow == 0.0` (обычно `0.0`).
4. **Размещение в `Injector/`:** объединить в одном заголовке с `FEAT-007` и `FEAT-008` (например, `Injector/Model/Well/BeggsBrill.hpp`) или разделить.
5. **Численная форма вычисления логарифмов в $C_+$ и $C_-$:** сравнить прямую запись `std::log(0.011 * std::pow(n_ov, 3.539) / ...)` и логарифмическую форму `std::log(0.011) + 3.539*std::log(n_ov) - 3.768*std::log(lambda) - 1.614*std::log(n_fr)`, которая существенно устойчивее к переполнению/исчезновению порядка (`overflow`/`underflow`) при малых/больших аргументах.
6. **Ограничение $H_o(\theta_{\mathrm{flow}}) \geq 0$ и `std::clamp`:** проверить, может ли $1 + C\,g(\theta_{\mathrm{flow}})$ стать отрицательным (например, на спуске $\theta_{\mathrm{flow}} = -5\pi/18$ при $C_- > 1.5$), что даёт $H_o < 0$ и обрезается нижней границей $0$.
7. **Связь `C` с `lambda` и `N_FR` при $N_{ov} = 0$ (однофазный газ):** при $\lambda = 0$ должно возвращаться `0.0` до вычисления `std::log(n_ov)` и `std::log(lambda)`.

### 1.3. Точные фрагменты кода
*(не применимо – новая функция, существующего кода Beggs–Brill в `Injector/` нет)*

### 1.4. Минимальная команда воспроизведения
*(проверка контрольных точек в Python)*
```powershell
python -c "import math; g=lambda th: math.sin(1.8*th)-(1/3)*math.sin(1.8*th)**3; print('g(50deg)=', g(math.radians(50)), 'g(90deg)=', g(math.radians(90))); print('C-(0.15,0.3,10)=', 0.85*math.log(4.7*10**0.1244/(0.15**0.3692*0.3**0.5056)))"
```
Ожидаемый вывод: `g(50deg)= 0.666666... g(90deg)= 0.2991808...` и `C-(0.15,0.3,10)= 2.67170...`.

### 1.5. Почему не поймали существующие проверки
Не применимо: модуля Беггса–Брилла и соответствующих Catch2-тестов в репозитории ещё нет.

### 1.6. Краевые условия / режимы
- **Угол потока:** $\theta_{\mathrm{flow}} \in [-\pi/2, \pi/2]$; особые точки $0$ (излом производной $\Psi$, $g = 0$), $\pm 5\pi/18$ (экстремумы $g = \pm 2/3$), $\pm \pi/2$ (вертикальные скважины, $g \approx \pm 0.29918$).
- **Отрицательные $C_+$ и $C_-$:** в исходной формуле возможны при малых $N_{ov}$/больших $N_{\mathrm{FR}}$ (см. раздел 1.1).
- **Отрицательный множитель $\Psi$:** на спуске при $C_- > 1.5$ и $\theta_{\mathrm{flow}} = -5\pi/18$ величина $\Psi = 1 - \frac{2}{3} C_- < 0$; нижнее ограничение $H_o(\theta_{\mathrm{flow}}) \geq 0$ обязательно.
- **Превышение единицы:** на подъёме в области $\mathrm{I}$ при малых $N_{\mathrm{FR}}$ величина $H_o(0)\Psi > 1$; верхнее ограничение $H_o(\theta_{\mathrm{flow}}) \leq 1$ обязательно.
- **Однофазные пределы:** $\lambda = 0 \Rightarrow H_o(\theta_{\mathrm{flow}}) = 0$, $\lambda = 1 \Rightarrow H_o(\theta_{\mathrm{flow}}) = 1$ (без вычисления `log(0)`).
- **Выход за область определения:** $|\theta_{\mathrm{flow}}| > \pi/2$, $\lambda \notin [0, 1]$, $N_{\mathrm{FR}} < 0$, $N_{ov} \leq 0$ при $0 < \lambda < 1$, `NaN`/`Inf`.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Декомпозиция на чистые функции `g`, `C_+`, `C_-`, `C`, `Psi`, `H_o(theta_flow)` в `namespace GPN`** | Отдельные header-only функции для каждого уравнения (`eq:bb_inclination_holdup`, `eq:bb_C_plus`, `eq:bb_C_minus`), повторно использующие `FEAT-007` и `FEAT-008`; логарифмическая запись аргументов `C_+`/`C_-` для устойчивости | Прозрачная поэлементная верификация в Catch2 по графикам рис. 5–8; исключено дублирование расчёта режима и $H_o(0)$; согласовано с запросом пользователя | Предварительный (на согласование в `/plan-task`) |
| **2. Единая монолитная функция `H_o(theta_flow)` без выделения `g`, `Psi`, `C`, `C_+`, `C_-`** | Все выражения встроены в одну функцию | Не соответствует явному запросу пользователя («Задача включает вычисление функций Psi, g, C, и видимо C+ и C-») и усложняет юнит-тестирование | Отклонён |

### Отброшенные гипотезы и тупиковые пути
- Привязка к однофазным кодам `LowCompressible` / `GasProducer` отклонена пользователем в сессии.
- Приписывание ограничения $C \geq 0$ оригиналу Beggs и Brill (1973) проверено по первоисточнику (стр. 613) и отброшено (остаётся открытым инженерным вопросом в разделе 1.2).

### Ограничения и критерии приёмки от автора
- Реализация должна включать функции $g$, $\Psi$, $C$, $C_+$, $C_-$ и итоговую $H_o(\theta_{\mathrm{flow}})$ при произвольном угле потока $\theta_{\mathrm{flow}}$.
- Согласованность с формулами `\eqref{eq:bb_inclination_holdup}`, `\eqref{eq:bb_C_plus}`, `\eqref{eq:bb_C_minus}` и ограничением $0 \leq H_o(\theta_{\mathrm{flow}}) \leq 1$ раздела 3.4 `reports/BeggsBrill/BeggsBrill_statement.tex`.
- Опора на `FEAT-007` и `FEAT-008` без дублирования кода.
- Header-only C++20 в `Injector/` под `namespace GPN` по `.agents/skills/cpp-style/SKILL.md`.
- Последовательный прогон `ctest` без `-j`/`--parallel`.

## 3. Архитектура выбранного решения
Предварительный пофайловый состав (уточняется в `/plan-task` после `FEAT-007` и `FEAT-008`):
1. Расширение заголовка Беггса–Брилла в `Injector/Model/Well/` (namespace `GPN`):
   - `beggs_brill_angle_factor_g(double theta_flow_rad)` – вычисление $g(\theta_{\mathrm{flow}}) = \sin(1.8\,\theta_{\mathrm{flow}}) - \frac{1}{3}\sin^3(1.8\,\theta_{\mathrm{flow}})$;
   - `beggs_brill_slope_coeff_up(double lambda, double n_fr, double n_ov, FlowRegime regime)` – $C_+$ (логарифмическая форма для численной устойчивости);
   - `beggs_brill_slope_coeff_down(double lambda, double n_fr, double n_ov)` – $C_-$ (логарифмическая форма);
   - `beggs_brill_slope_coeff(double theta_flow_rad, double lambda, double n_fr, double n_ov, FlowRegime regime)` – выбор $C_+$, $C_-$ или `0.0` по знаку $\theta_{\mathrm{flow}}$;
   - `beggs_brill_inclination_factor_psi(double theta_flow_rad, double c_coeff)` – $\Psi = 1 + C\,g(\theta_{\mathrm{flow}})$;
   - `beggs_brill_oil_holdup(double theta_flow_rad, double lambda, double n_fr, double n_ov)` (и перегрузка с предвычисленным `FlowRegime` / `h_o_0`) – полный расчёт $H_o(\theta_{\mathrm{flow}}) = \mathrm{clamp}(H_o(0)\,\Psi,\,0,\,1)$ с ранними однофазными возвратами `0.0` / `1.0` и `theta_flow == 0`.
2. Модульные тесты Catch2 в `tests/` (рядом с тестами `FEAT-007` и `FEAT-008`):
   - свойства $g(\theta_{\mathrm{flow}})$: нечётность, $g(0)=0$, $g(\pm 5\pi/18) = \pm 2/3$, $g(\pm \pi/2) \approx \pm 0.29918$, значения при $\theta_z = 0, \pi/18, \pi/12, \pi/9, \pi/6$;
   - свойства $\Psi$: $\Psi(0) = 1$, симметрия/асимметрия при $(C_+, C_-) = (0.5, 0.5), (0.9, 0.4), (0, 0.4)$;
   - контрольные значения и скачки $C_+$ на $L_1$, $L_2$ и нули $C_-$ при $N_{ov} = 10$ (раздел 1.1);
   - согласованные точки $H_o(\theta_{\mathrm{flow}})$ при $N_D = 40$ для вертикальной и слабо наклонной добывающей скважины ($\theta_z \in [0,\,\pi/6]$);
   - нисходящий поток с $\Psi < 0$ (проверка нижнего ограничения $H_o \geq 0$) и восходящий с $H_o(0)\Psi > 1$ (проверка верхнего ограничения $H_o \leq 1$);
   - однофазные пределы $\lambda = 0, 1$, горизонтальный предел $\theta_{\mathrm{flow}} = 0$ и обработка невалидных входов (`NaN`/`Inf`, $|\theta_{\mathrm{flow}}| > \pi/2$).
3. Не затрагиваются `LowCompressible/`, `GasProducer/` и существующие однофазные тесты `tests/`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Путаница радиан и градусов:** формула $\psi = 1.8\,\theta_{\mathrm{flow}}$ безразмерна в обеих мерах, но `std::sin` в `<cmath>` требует радианы; если передать градусы, экстремумы съедут. Обязательно отразить `_rad` в имени параметра / Doxygen-контракте и проверить в тесте $\theta_{\mathrm{flow}} = 5\pi/18$.
- **Устойчивость `std::log` при малых/больших аргументах:** прямая запись $N_{ov}^{3.539} / (\lambda^{3.768} N_{\mathrm{FR}}^{1.614})$ может переполнять `double` или давать `0/0`; логарифмическая сумма `std::log(0.011) + 3.539 * std::log(n_ov) - ...` полностью устраняет эту проблему.
- **Смена знака $C_+$ и $C_-$:** явно решить вопрос $C \geq 0$ на `/plan-task` до написания ожидаемых значений в Catch2-тестах, чтобы тесты проверяли принятый физический контракт, а не случайный артефакт.
- **Обработка `theta_flow == 0.0` и `lambda == 0.0`:** избегать вызовов `std::log(n_ov)` и `std::log(lambda)` на этих ветках.
- **Проверка `std::clamp` на `NaN`:** валидировать конечность всех входов до `std::clamp`.
- **Последовательные тесты:** `cmake --build build_tests --config Release; ctest --test-dir build_tests -C Release --output-on-failure` (без `-j`/`--parallel`).
