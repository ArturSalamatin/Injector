---
author: "Beggs H. D., Brill J. P."
year: 1973
title: "A Study of Two-Phase Flow in Inclined Pipes"
journal: "Journal of Petroleum Technology"
pages: "607–617"
doi: "10.2118/4007-PA"
tags: [literature, двухфазное-течение, трубопроводы]
date: 2026-11-30
status: расширенная
topic: "5. Многофазное течение в стволе скважины и трубопроводах"
read: 1–11 of 11
source: "refs/Beggs Brill 1973 – A Study of Two-Phase Flow in Inclined Pipes.pdf"
---

# Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления

**Beggs H. D., Brill J. P.** A Study of Two-Phase Flow in Inclined Pipes. *Journal of Petroleum Technology*, May 1973, 607–617. SPE 4007. DOI: 10.2118/4007-PA.

Empirical correlations for liquid holdup and two-phase friction factor in inclined pipes at all angles from $-90^\circ$ to $+90^\circ$, derived from 584 air–water experiments.

## Problem

The authors investigated the effect of pipe inclination angle on liquid holdup and pressure gradient during concurrent gas–liquid two-phase flow. The method targets pipelines with uphill and downhill segments as well as inclined/directional wells.

- **Stationary conditions within individual runs:** smooth transparent pipes of length 90 ft (~27.4 m), internal diameters 1 in. and 1.5 in. (25.4 and 38.1 mm), air–water working fluids, steady-state flow established prior to pressure-drop and trapped-volume measurements (holdup measurements repeated at least ten times and averaged).
- **Between-run parameter variations (584 runs):** mean absolute pressure varied from 35 to 95 psia; inclination angle $\theta$ from horizontal varied from $-90^\circ$ to $+90^\circ$; gas and liquid flow rates varied across segregated, intermittent, and distributed horizontal flow patterns.

## Method

Liquid holdup $H_L = V_L/V$ differs from the no-slip input liquid fraction $\lambda = q_L/(q_L + q_g)$ (at local conditions) because of phase slippage. Mixture density in the hydrostatic term uses actual holdup: $\rho_{tp} = \rho_L H_L + \rho_g(1 - H_L)$.

Writing Eq. (1) in SI units with coordinate $s$ along the flow direction and angle $\theta$ measured from horizontal ($\theta > 0$ for uphill flow):

$$
\boxed{-\frac{dp}{ds}=
\frac{\rho_{tp}g\sin\theta+f_{tp}\rho_{ns}v_m^2/(2d)}
{1-\rho_{tp}v_m v_{sg}/p}},
$$

where $d$ is pipe diameter, $p$ is absolute pressure, $v_m = (q_L + q_g)/A_p$ is mixture superficial velocity, $v_{sg} = q_g/A_p$ is superficial gas velocity, $A_p$ is pipe cross-sectional area, $\rho_{ns} = \rho_L\lambda + \rho_g(1-\lambda)$ is no-slip density, and $f_{tp}$ is the Darcy friction factor. The unit conversion factor $g_c$ present in the original paper is omitted in SI form. A positive numerator indicates pressure drop along $s$ when the denominator is positive; downhill gravity is negative and can exceed friction in magnitude. The denominator accounts for acceleration due to gas expansion.

First, the horizontal flow pattern group (segregated, intermittent, or distributed) is selected using $\lambda$ and Froude number (Fig. 4, selection map Fig. 6, boundaries Eqs. (9)–(10)). This horizontal classification selects the correlation formula rather than describing actual inclined flow structure.

Dimensionless parameters from Table 1:

$$
N_{FR}=\frac{v_m^2}{gd},\qquad
N_{Lv}=v_{sL}\left(\frac{\rho_L}{g\sigma}\right)^{1/4},
\qquad v_{sL}=\frac{q_L}{A_p},
$$

where $\sigma$ is liquid surface tension. Horizontal holdup in Eqs. (19)–(21) follows $H_L(0) = a\lambda^b/N_{FR}^c$:

| Horizontal flow group | $a$ | $b$ | $c$ |
|---|---|---|---|
| Segregated | 0.98 | 0.4846 | 0.0868 |
| Intermittent | 0.845 | 0.5351 | 0.0173 |
| Distributed | 1.065 | 0.5824 | 0.0609 |

For uphill flow, the inclination correction coefficient in Eqs. (22)–(24) is:

$$
C_+=(1-\lambda)
\begin{cases}
\displaystyle\ln\!\left(\frac{0.011N_{Lv}^{3.539}}
{\lambda^{3.768}N_{FR}^{1.614}}\right),&\text{segregated},\\
\displaystyle\ln\!\left(\frac{2.96\lambda^{0.305}N_{FR}^{0.0978}}
{N_{Lv}^{0.4473}}\right),&\text{intermittent},\\
0,&\text{distributed}.
\end{cases}
$$

For all three groups in downhill flow, Eq. (25) applies:

$$
C_-=(1-\lambda)\ln\!\left(
\frac{4.7N_{Lv}^{0.1244}}{\lambda^{0.3692}N_{FR}^{0.5056}}
\right).
$$

Inclined holdup is given by Eq. (11):

$$
\boxed{H_L(\theta)=H_L(0)\left[
1+C\left(\sin(1.8\theta)-\frac{1}{3}\sin^3(1.8\theta)\right)
\right]},
$$

with $C = C_+$ for uphill and $C = C_-$ for downhill flow, subject to $H_L(0) \ge \lambda$ and $0 \le H_L(\theta) \le 1$ (consistent angular units required).

The two-phase friction factor relative to the no-slip factor $f_{ns}$ (smooth Moody chart or Eq. (13)) is given by Eq. (16):

$$
\boxed{\frac{f_{tp}}{f_{ns}}=e^S},\qquad
y=\frac{\lambda}{[H_L(\theta)]^2},\qquad
S=\frac{\ln y}{-0.0523+3.182\ln y-0.8725(\ln y)^2+0.01853(\ln y)^4}.
$$

For $1 < y < 1.2$, the authors replace $S$ with $S = \ln(2.2y - 1.2)$ to avoid the singularity in that interval. The no-slip Reynolds number in Eq. (14) is $N_{Re,ns} = \rho_{ns}v_m d/[\mu_L\lambda + \mu_g(1-\lambda)]$, where $\mu_L, \mu_g$ are phase dynamic viscosities.

Pressure along the pipe is marched over small increments via Eq. (17) or integrated via Eq. (18), evaluating properties at average segment pressure and temperature.

## Results

- Figs. 2–3 show non-monotonic dependence of liquid holdup and normalized inclination factor on pipe angle, with a maximum near $+50^\circ$ and a minimum near $-50^\circ$ from horizontal. Because phase velocities, flow structure, and wall contact change with angle, a pure geometric $\sin\theta$ multiplier on gravity is insufficient. Fig. 5 plots $H_L(0)$ versus $\lambda$ for several Froude numbers.
- Pressure recovery can occur on downhill segments. In pipelines with alternating uphill and downhill sections, hydrostatic contributions generally do not cancel because $H_L$ and $\rho_{tp}$ differ between uphill and downhill flow.
- In Table 2 (all 584 runs), average relative error for liquid holdup was $-0.28\%$ with standard deviation $7.98\%$. For pressure gradient, average relative error was $+1.11\%$ with standard deviation $9.30\%$ ($6.45\%$ uphill, $11.89\%$ downhill). Error is defined as $(\text{calc} - \text{meas})/\text{meas} \times 100\%$. These statistics measure fit to the correlation's own air–water database rather than independent oil/gas field validation.

## Remarks

1. **Experimental scope and transferability:** the database is restricted to air–water mixtures, two small smooth pipe diameters (25.4 and 38.1 mm), and 35–95 psia. The authors explicitly note that validation on other fluids and larger diameters is required; dimensionless form alone does not guarantee extrapolation.
2. **Regime transition discontinuity and model reduction artifacts:** the correlation can produce discontinuous jumps in $H_L$ across horizontal flow-pattern boundaries; the authors suggest introducing a transition zone. Implementations must distinguish original equations from later smoothing modifications.
3. **Thermal balance omitted:** the appendix derives the mechanical energy balance only (Eqs. A-6 to A-11) and provides no energy equation, Joule–Thomson cooling, or solution-gas heat model. Temperature variation along the pipe is handled iteratively from an externally prescribed profile.
4. **Acceleration-term assumptions:** in deriving Eqs. (A-6)–(A-11), variations in gas mass flux, molecular weight, compressibility factor $z$, and temperature in $\partial\rho_g/\partial s$ are neglected relative to pressure change; strong flashing or temperature gradients require separate verification.
5. **Notation conflicts with project conventions:** $H_L$ denotes pipe liquid holdup, $\lambda$ denotes input liquid fraction, $S$ is an auxiliary friction function, and $s$ runs along the pipe axis (distinct from radial reservoir coordinate $r$, positive away from the wellbore).

## Relevance to Project

The correlations apply to separate wellbore/pipeline gas–liquid hydraulics modeling and do not define porous-medium phase mobilities or relative permeabilities. For thermal modeling of multi-layer wells, the paper supplies hydraulic pressure-drop closures, while reservoir and wellbore heat transfer require separate equations (current single-phase formulations: `reports/lc_formulation.tex`, `reports/gp_formulation.tex`, and [[gp-formulation-notes]]). Coupling wellbore and reservoir domains (`plans-2027/02-analysis.tex`, `reports/BeggsBrill/BeggsBrill_statement.tex`) requires consistent coordinate orientation, rates, and boundary pressures. Canonical project terminology is maintained in [[glossary]].

- **Связь с направлением проекта:** Направление 5: уточняет – задаёт базовую эмпирическую корреляцию объёмной доли жидкости $H_L(\theta)$ и двухфазного коэффициента трения $f_{tp}$ для гидравлического расчёта наклонных участков ствола (`reports/BeggsBrill/BeggsBrill_statement.tex`, `plans-2027/02-analysis.tex`).

## Verification Pages

Journal pagination (first PDF page = p. 607).

| Verified content | Pages |
|---|---|
| Problem, wells and pipelines application | 607–608 |
| Pressure gradient equation, unknown correlations | 608 |
| Fluids, diameters, pressure, run count, angles | 609 |
| Holdup measurement procedure | 610 |
| Non-monotonic angle dependence, normalization | 610–611 |
| Flow patterns, horizontal map, boundary jumps | 611–612 |
| Angle correction, friction factor, limitations | 613–614 |
| Pressure integration along pipe | 614 |
| Error statistics, conclusions | 614–615 |
| Holdup/input fraction definitions, mechanical balance | 615–617 |
| Complete 15-reference bibliography | 616 |

## Cited in

- `plans-2027/01-discussions.tex` – discussion of selecting Beggs–Brill for wellbore hydraulics.
- `plans-2027/02-analysis.tex` – applicability analysis, phased transition to multiphase hydraulics, reference to `BeggsBrill_statement.tex`.
- `plans-2027/05-sources.tex` – bibliographic link to NeqSim (`PipeBeggsAndBrills`) and Beggs & Brill (1973).
- `reports/BeggsBrill/BeggsBrill_statement.tex` – mathematical formulation of the Beggs–Brill model for constant-diameter pipe flow.

References to Beggs–Robinson and Vasquez–Beggs correlations concern different publications.

## References

Numbering matches the paper's reference list. All linked notes were compiled from citation context only.

1. [[Baker 1957 – промысловые данные использованы для расчёта трубопроводов с подъёмами]]
2. [[Beggs 1972 – опыты с наклонными трубами служат основой корреляций 1973 года]]
3. [[Dukler Baker Cleveland Hubbard Wicks 1969 – режимы течения задают группы корреляций доли жидкости]]
4. [[Eaton 1966 – доля жидкости и потери давления исследованы в горизонтальных трубах]]
5. [[Flanigan 1958 – расчёт трубопровода учитывает подъёмы через поправку]]
6. [[Гужов Мамаев Одишария 1967 – доля жидкости связана с числом Фруда и расходным составом]]
7. [[Hagedorn Brown 1965 – градиенты давления измерены в вертикальных трубах]]
8. [[Hughmark 1962 – число Рейнольдса используется при расчёте доли жидкости]]
9. [[Мамаев 1965 – наклон влияет на долю жидкости при нисходящем течении]]
10. [[Нежильский Ходанович 1970 – доля жидкости связана с числом Фруда и расходным составом]]
11. [[Одишария 1966 – наклон учитывается в корреляциях нисходящего течения]]
12. [[Orkiszewski 1967 – перепад давления рассчитан для вертикальных труб]]
13. [[Poettmann Carpenter 1952 – гидростатический вклад рассчитан через расходную плотность]]
14. [[Sevigny 1962 – доля жидкости не измерялась в опытах с наклонными трубами]]
15. [[Singh Griffith 1970 – доля жидкости в модели пробкового течения не зависит от наклона]]

## See also

- [[Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах]] – методический документ заказчика по осреднению PVT и кривых притока многопластовых скважин (использует перепад давления по стволу между пластами и свойства смеси).
- [[Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws]] – базовый однофазный коэффициент трения Дарси в переходной области для шероховатых труб, применяемый вместо гладкой ветви $f_{ns}$ в `BeggsBrill_statement.tex` (раздел 3.5).
- [[Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow]] – явная аппроксимация коэффициента трения Дарси (погрешность $< \pm 1.5\%$ к формуле Колбрука–Уайта) для прямой замены или начального приближения при расчёте $f_{ns}$ в разделе 3.5 `BeggsBrill_statement.tex`.
- [[Schulkes Rinde Utvik 1999 – pipe flow with radial inflow]] – однофазные опыты с радиальным притоком в перфорированной трубе и проволочном фильтре ($\alpha = 26.1 \pm 7.6$, $\lambda \approx 0.2\text{–}0.25$, критерий $L \lesssim 30D$), релевантные разделу 3.6 `BeggsBrill_statement.tex` (`FEAT-013`).
