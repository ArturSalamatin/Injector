---
author: "Colebrook, Cyril Frank"
year: 1939
title: "Turbulent Flow in Pipes, with particular reference to the Transition Region between the Smooth and Rough Pipe Laws"
journal: "Journal of the Institution of Civil Engineers"
volume: "11"
issue: "4"
pages: "133–156"
doi: "10.1680/ijoti.1939.13150"
tags: [literature, pipe-flow, friction-factor, roughness, turbulence]
date: 2026-12-21
status: расширенная
chapters: [5, 1]
read: 1–29 of 29
source: "refs/colebrook1939.pdf"
---

# Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws

**Colebrook, Cyril Frank.** Turbulent Flow in Pipes, with particular reference to the Transition Region between the Smooth and Rough Pipe Laws. *Journal of the Institution of Civil Engineers*, 1939, Vol. 11, No. 4, pp. 133–156 (Paper No. 5204; plus 5 unnumbered folded design tables II–VI at PDF pp. 25–29). DOI: 10.1680/ijoti.1939.13150.

This paper derives the composite implicit friction-factor law for turbulent flow in the transition region between hydraulically smooth and fully rough pipes by superposing the effective wall-shift lengths of both asymptotic regimes, and calibrates equivalent sand roughness values for commercial iron and smooth pipes.

## Problem

The study addresses steady, fully developed turbulent incompressible flow in circular pipes of internal diameter $d$, mean velocity $U$, fluid density $\rho$, dynamic viscosity $\mu$ (kinematic viscosity $\nu = \mu/\rho$), and wall shear stress $\tau$. Head loss $h$ over pipe length $l$ follows the Darcy–Weisbach relation (p. 133, unnumbered):

$$
h = \frac{\lambda l U^2}{2 g d}, \qquad R = \frac{\rho U d}{\mu},
$$

where $\lambda$ is the Darcy resistance coefficient, $g$ is gravitational acceleration, and $R$ is the Reynolds number.

- **Physical question:** Nikuradse's experiments with uniform, closely packed sand grains exhibit a sharp, non-monotonic transition from hydraulically smooth flow ($\rho V_* k / \mu < 3$) to fully rough square-law flow ($\rho V_* k / \mu > 60$), where $V_* = \sqrt{\tau/\rho}$ is the shear velocity (p. 135). Commercial pipes carry non-uniform roughness whose working range lies mostly inside the transition region, extending over roughly ten times the range of $\rho V_* k / \mu$ seen for uniform sand (p. 136).
- **Experimental datasets compiled and analyzed (pp. 143–153):**
  - *Smooth commercial pipes (p. 143, Fig. 2, Table I):* Stanton and Pannell (1915, NPL) 0.5-in. drawn-brass pipe; 16 centrifugally spun concrete-lined cast-iron pipes and 6 spun bitumastic-lined pipes ($d = 4$–$60$ in., including low-scatter laboratory tests by M. L. Enger at 4, 6, and 8 in.); Stour Supply (Danbury to Herongate main, B. W. Bryan) with 192 lobster-back bends of radius $3\frac{1}{2} d$ totaling $2{,}987^\circ$ (bend-loss allowance $20\,U^2/(2g)$); and the 216-in. concrete Ontario tunnel (carborundum-rubbed surface formed against oiled steel; corrected from an arithmetic error in Scobey's Bulletin No. 852).
  - *New galvanized-iron pipes (Figs. 3–4, pp. 146–149):* F. Heywood tests on 2-in. and 4-in. pipes at $U = 0.5$–$21$ ft/s; Saph and Schoder tests on 0.35, 0.49, 0.63, 0.85, and 1.04-in. pipes (Pipe XVIII, 0.85 in., excluded from the mean $k$ because a slight silt-like deposit reduced its effective roughness).
  - *Tar-coated (asphalted) cast-iron pipes (Figs. 5–6, pp. 148–150):* J. Freeman and H. Mills (Lawrence, MA) on 4, 8, and 12-in. pipes; NEWWA Committee (1935) 6-in. pipe over a 15:1 velocity range; Manchester Thirlmere siphons (44 in.); Sudbury conduit (48 in.); and Fitzgerald's 61-in. siphon.
  - *Wrought-iron pipes (Figs. 7–8, pp. 150–152):* J. R. Freeman's ordinary lap-welded pipes ($d = 1/2, 2, 8$ in. among others); J. B. Francis and H. Smith, Jr. data (smoother than Freeman's); and Scobey (1930) pipes Nos. 302, 304, and 310 (asphalted wrought iron, roughly 5% higher capacity than uncoated).
- **Between-run parameter variations:** Pipe diameter ranged from $0.35$ in. (Saph and Schoder galvanized) to $216$ in. (Ontario concrete tunnel); Reynolds numbers for smooth pipes reached $R = 2.77 \times 10^7$ (Table I, p. 145). For rough pipes, transition behavior was collapsed by plotting $2\log(3.7d/k) - 1/\sqrt{\lambda}$ against $\log(\rho V_* k / \mu)$ (Figs. 1, 4, 6, 8), using the dimensionless decomposition (p. 135):

$$
\frac{\rho V_* k}{\mu} = \sqrt{\frac{\lambda}{8}} \cdot \frac{k}{d} \cdot \frac{U d}{\nu}.
$$

## Method

All logarithms labeled $\log$ in the paper are base-10 logarithms ($\log_{10}$).

Starting from the Prandtl–von Karman velocity-gradient law (p. 138):

$$
\frac{du}{dy} = \sqrt{\frac{\tau}{\rho}}\,\frac{2.5}{y}, \tag{5}
$$

integration yields the logarithmic velocity profile with displacement $y_1$ of the effective hydraulic wall from the actual wall (p. 138):

$$
u = 5.76 \sqrt{\frac{\tau}{\rho}} \log \frac{y}{y_1}. \tag{6}
$$

Evaluating Eq. (6) at the radial position $y = 0.113 d$ where the local velocity equals the mean velocity $U$ (citing Colebrook and White, 1937, *J. Inst. C.E.*, vol. 7, p. 99) gives Eqs. (7)–(8) (also printed as Eq. (1) on p. 135):

$$
U = 5.76 \sqrt{\frac{\tau}{\rho}} \log 0.113 \frac{d}{y_1}, \tag{7}
$$

$$
\frac{1}{\sqrt{\lambda}} = 2 \log 0.113 \frac{d}{y_1}. \tag{8}
$$

Inserting Nikuradse's asymptotic wall shifts $y_1 = k/33$ (fully rough, $\rho V_* k / \mu > 60$) and $y_1 = \mu / (10 \rho V_*)$ (hydraulically smooth, $\rho V_* k_{\max} / \mu < 3$) recovers Eqs. (3) and (2) (pp. 135, 139):

$$
\frac{1}{\sqrt{\lambda}} = 2 \log \frac{R\sqrt{\lambda}}{2.51} = -2 \log \frac{2.51}{R\sqrt{\lambda}}, \tag{2}
$$

$$
\frac{1}{\sqrt{\lambda}} = 2 \log 3.7 \frac{d}{k}. \tag{3}
$$

Following Dr. C. M. White's suggestion (p. 137 footnote 1, p. 154), Colebrook represents $y_1/d$ in the transition region as a function $\phi(k/d,\; \mu/(\rho V_* d))$ (Eqs. (9)–(10), p. 139) and adopts the linear superposition (p. 140):

$$
\frac{y_1}{d} = \alpha \frac{k}{d} + \beta \frac{\mu}{\rho V_* d}, \tag{11}
$$

with Nikuradse's constants $\alpha = 1/33$ and $\beta = 1/10$. Substituting Eq. (11) into Eq. (8) yields the Colebrook–White transition law (printed as Eq. (4) on p. 137 and Eq. (12) on p. 140):

$$
\frac{1}{\sqrt{\lambda}} = -2 \log \left(\frac{k}{3.7 d} + \frac{2.51}{R\sqrt{\lambda}}\right). \tag{12}
$$

To plot experimental transition data independently of $d/k$, Eq. (12) is rearranged into Eq. (13) (p. 140):

$$
-\frac{1}{\sqrt{\lambda}} + 2 \log \frac{3.7 d}{k} = 2 \log \left(\frac{3.28}{\rho V_* k / \mu} + 1\right). \tag{13}
$$

Because Eq. (2) is implicit, Colebrook provides an explicit approximation for hydraulically smooth pipes (p. 141):

$$
\frac{1}{\sqrt{\lambda}} = 1.8 \log \frac{R}{7}. \tag{14}
$$

The paper also converts Eqs. (3) and (2) into local exponential laws by logarithmic differentiation (pp. 141–142):

- Rough-pipe form: $1/\sqrt{\lambda} = A (d/k)^n$ with $n = 0.87\sqrt{\lambda}$ (Eqs. (15)–(17)), yielding $i = \bigl(k^{1.74\sqrt{\lambda}} / (2g A^2)\bigr) U^2 / d^{1 + 1.74\sqrt{\lambda}}$, whose sum of indices on $U$ and $d$ exceeds $3$ by $1.74\sqrt{\lambda}$.
- Smooth-pipe form: $1/\sqrt{\lambda} = A R^n$ with $n = \bigl(1 + 1.15/\sqrt{\lambda}\bigr)^{-1}$ (Eqs. (18)–(20)), yielding $i = \bigl(\nu^{2n} / (2g A^2)\bigr) U^{2-2n} / d^{1+2n}$, whose sum of indices equals $3$.

For aging water mains with linear roughness growth $k = k_0 + \alpha T$ over $T$ years (pp. 153–154, citing Colebrook and White, 1937, *J. Inst. C.E.*, vol. 7, p. 99), the paper summarizes:

$$
\frac{Q}{Q_0} = -\frac{1}{p_0} \log \left(\frac{T\alpha}{3.7 d} + 10^{-p_0}\right), \qquad p_0 = \frac{C_0}{2\sqrt{8g}}, \tag{21}
$$

$$
\alpha = \frac{3.7 d}{T} \left(10^{-p} - 10^{-p_0}\right), \qquad p = \frac{C}{2\sqrt{8g}}, \tag{22}
$$

$$
d^{5/2} = 1.2 \frac{Q}{\sqrt{gi}} \left[\log \left(\frac{Q}{\sqrt{gi}} \frac{14}{(\alpha T + k_0)^{5/2}}\right)\right]^{-1}, \tag{23}
$$

$$
2 \log \alpha = 3.8 - \mathrm{pH}, \tag{24}
$$

where $C$ is the Chezy coefficient ($U = C\sqrt{mi}$, $m = d/4$), $i$ is hydraulic gradient, and $\alpha$ in Eq. (24) is in inches per year for asphalted cast-iron pipes.

## Results

- **Smooth pipes (Table I, p. 145; Fig. 2, p. 144):** Experimental data from $R\sqrt{\lambda} \approx 2.5 \times 10^2$ to $2.3 \times 10^6$ follow Eq. (2) closely. Corrected Ontario 216-in. concrete tunnel measurements ($D = 216$ in.):

| $Q$ (cusecs) | $U$ (ft/s) | Head loss per 1,000 ft (ft) | $R$ | $\lambda$ |
|---|---|---|---|---|
| 1,018 | 4 | 0.108 | 5,550,000 | 0.00782 |
| 2,036 | 8 | 0.448 | 11,100,000 | 0.00812 |
| 3,045 | 12 | 0.990 | 16,650,000 | 0.00798 |
| 4,063 | 16 | 1.701 | 22,200,000 | 0.00773 |
| 5,091 | 20 | 2.397 | 27,700,000 | 0.00697 |

- **Accuracy of smooth-pipe and rough-pipe approximations (pp. 141–142):**
  - Explicit Eq. (14) matches Eq. (2) within $\pm 0.5\%$ for $R = 5 \times 10^3$ to $10^8$.
  - Piecewise exponential rough-pipe fits stay within $\pm 2.5\%$ for $d/k = 10$–$40{,}000$: $A = 2.03$, $n = 0.20$ for $d/k = 10$–$200$; and $A = 3.25$, $n = 0.111$ for $d/k = 200$–$40{,}000$.
- **Transition behavior of commercial pipes (Figs. 1, 3–8, pp. 136, 146–151):** All three tested classes (galvanized, tar-coated cast iron, and wrought iron) exhibit gradual monotonic transitions matching the qualitative shape of Eq. (12)–(13) and remaining strictly above Nikuradse's uniform-sand dip across $\log(\rho V_* k / \mu) \approx -0.5$ to $1.5$.
- **Mean equivalent roughness $k$ (p. 153; Fig. 9, p. 152):**

| Pipe class | Mean $k$ (in.) | Mean $k$ (mm, converted) |
|---|---|---|
| Galvanized-iron pipes | 0.006 | 0.152 |
| Asphalted cast-iron pipes | 0.005 | 0.127 |
| Uncoated cast-iron pipes | 0.01 | 0.254 |
| Wrought-iron pipes | 0.0017 | 0.043 |

- **Design Tables II–VI (PDF pp. 25–29; water at $55^\circ\text{F}$, English units):** Tabulated values of Chezy $C$ and discharge factor $AC\sqrt{m}$ (where $Q = (AC\sqrt{m})\sqrt{i}$) for smooth pipes ($D = 1$–$84$ in., $U = 0.5$–$30$ ft/s, Table II), new galvanized iron ($D = 0.5$–$12$ in., Table III), new asphalted cast iron ($D = 3$–$60$ in., Table IV), new wrought iron ($D = 0.5$–$12$ in., Table V), and old pipes ($D = 3$–$84$ in., $k = 0.05$–$3.0$ in., pH $9.5$–$5.8$ at 30 years with $k_0 = 0.005$ in., Table VI).
- **Worked examples in Appendix (pp. 155–156):**
  1. *Problem (1):* new 48-in. asphalted cast-iron pipe at $i = 1/6{,}000$; Table IV gives $AC\sqrt{m} = 1{,}710 \Rightarrow Q = 1{,}710\sqrt{0.0001667} = 22.1$ cusecs.
  2. *Problem (2):* new asphalted cast-iron pipe for $Q = 10$ cusecs at $i = 1/400$; required $AC\sqrt{m} = 200$; Table IV gives $D = 21$ in. with $AC\sqrt{m} = 208 \Rightarrow Q = 208\sqrt{0.0025} = 10.4$ cusecs.
  3. *Problem (3):* asphalted cast-iron pipe for $Q = 36$ cusecs after $T = 30$ years at $i = 1/100$ and $\mathrm{pH} = 7.2$; required $AC\sqrt{m} = 360$; Table VI interpolation gives $D = 33$ in. with $AC\sqrt{m} = 365$.

## Model Parameters

| Parameter | Symbol in paper | Value / Range | Units | Project notation | Note |
|---|---|---|---|---|---|
| Darcy friction factor | $\lambda$ | 0.00697–0.00812 (Table I) | – | $f_D$, $f_{ns}$ | Defined via $h = \lambda l U^2 / (2gd)$ (Darcy, not Fanning) |
| Reynolds number | $R$ | $5 \times 10^3$–$10^8$ (Eq. 14) | – | $N_{\mathrm{Re}}$, $N_{\mathrm{Re},ns}$ | $R = \rho U d / \mu$ |
| Roughness height | $k$ | 0.0017–0.01 in. (0.043–0.254 mm; new iron) | in. (m: $4.3\times 10^{-5}$–$2.54\times 10^{-4}$) | $\varepsilon$ | Equivalent uniform sand roughness |
| Roughness Reynolds number | $\rho V_* k / \mu$ | $< 3$ smooth; $> 60$ rough | – | – | $\sqrt{\lambda/8}\,(k/d)\,R$ |
| Wall-shift constants | $\alpha$, $\beta$ | $1/33$, $1/10$ | – | – | Nikuradse values in Eq. (11) |
| Rough-law coefficient | $0.113 \times 33 \approx 3.7$ | $3.7$ | – | $3.7$ | Constant inside Eq. (3) and Eq. (12) |
| Smooth-law coefficient | $\sqrt{8}/(0.113 \times 10) \approx 2.51$ | $2.51$ | – | $2.51$ | Constant inside Eq. (2) and Eq. (12) |
| Graphical shift constant | $3.7 \times 2.51 / \sqrt{8} \approx 3.28$ | $3.28$ | – | – | Constant inside Eq. (13) |
| Roughness growth rate | $\alpha$ | $2\log\alpha = 3.8 - \mathrm{pH}$ | in./year | – | Same symbol $\alpha$ reused in Eqs. (11) and (21)–(24) |
| Water temperature (Tables II–VI) | – | $55$ | $^\circ\text{F}$ | $T$ | Fixed for Chezy tables; Eq. (12) is non-dimensional |

## Remarks

1. **Physical mechanism and transition discrepancy:** Colebrook attributes the smooth, monotonic transition of commercial pipes to shielding of smaller protuberances by isolated larger grains (p. 137), whereas Nikuradse's closely packed uniform sand undergoes wake interference and exhibits a non-monotonic dip below the rough-law asymptote (Fig. 1, p. 136). Eq. (12) is therefore a physically motivated interpolation for *non-uniform* commercial roughness rather than a universal law for uniform sand; Colebrook explicitly notes (p. 140) that Eq. (12) slightly overpredicts resistance near $\rho V_* k / \mu = 60$ relative to the pure rough law.
2. **Scatter in fitted $k$ and drafting/typographical anomalies:** Fig. 9 (p. 152) displays roughly a 4- to 10-fold spread in $k$ within each commercial pipe class (e.g., asphalted cast iron from $\sim 0.0015$ to $0.010$ in.), and Colebrook states (p. 145) that very few commercial runs actually reached the fully rough square-law limit, so $k$ depended partly on extrapolating along the pipe-V transition shape; uncoated cast iron ($k = 0.01$ in.) is listed in the summary on p. 153 without a separate panel in Fig. 9. Minor source errata appear on Fig. 9 bottom panel (vertical-axis labels below `0.001` read `0.006` and `0.004` instead of `0.0006` and `0.0004`), in Table VI caption ($V = C\sqrt{mi}$ instead of $U$), and in Scobey's bulletin number (Footnote 1 p. 134 cites "Bulletin No. 150", whereas Footnote 1 p. 152 cites "Tech. Bul. No. 50, Jan. 1930" with spelling "Anagolous").
3. **Model-reduction limits and implicit structure:** Eq. (12) assumes steady, incompressible, fully developed turbulent single-phase flow in straight circular pipes; it does not cover laminar or laminar-to-turbulent transition ($R \lesssim 2300$), nor bends (handled ad hoc via a loss allowance of $20\,U^2/(2g)$ in Bryan's main, p. 143). Because Eq. (12) is implicit in $\lambda$ and the author provides no explicit transition approximation (only smooth-pipe Eq. (14) and water-only Chezy tables at $55^\circ\text{F}$), numerical simulators for oil, gas, and multiphase wellbore flow must solve Eq. (12) iteratively (fixed-point or Newton iteration) or initialize from an explicit approximation.
4. **Symbol reuse and dimensionless consistency:** The paper reuses $\alpha$ for both the rough-law wall-shift constant ($1/33$, Eq. (11)) and the annual roughness growth rate (in./year, Eqs. (21)–(24)), and reuses $\lambda$ for the Darcy friction factor (which equals $\lambda$ in `BeggsBrill_statement.tex` only as the *no-slip liquid holdup* – take care not to conflate symbols). In the paper, Eq. (12) uses exact base-10 logarithm and Darcy scaling ($h = \lambda l U^2/(2gd)$, consistent with laminar $\lambda = 64/R$). Note also that Footnote $\dagger$ on p. 135 drops the asterisk on $V_*$, printing $V = \sqrt{\tau/\rho}$.
5. **No consolidated bibliography:** Literature citations appear inline and in five footnotes only; Nikuradse's sand-roughness paper, Stanton & Pannell (1915), Enger, Bryan, Heywood, Saph & Schoder, Freeman & Mills, Fitzgerald, and Francis & Smith are cited without full bibliographic entries.

## Relevance to Project

- **Direct link to `BeggsBrill_statement.tex` (`DEBT-010`, `FEAT-011`):** Section 3.5 (`ssec:bb_friction_limits`) defines the base single-phase Darcy friction factor $f_{ns}$ (Eq. `eq:bb_friction_noslip`) and states verbally that for rough tubing the turbulent branch is replaced by the Moody chart or the Colebrook–White formula at $N_{\mathrm{Re},ns}$ and $\varepsilon/D$. This paper is the primary source for Eq. (12), confirming exact coefficients ($3.7$, $2.51$, base-10 logarithm) and the Darcy factor definition matching the laminar branch $64/N_{\mathrm{Re},ns}$.
- **Relevance to `GasProducer` (`AdamovPressureFactory`):** The paper provides the classical reference baseline for single-phase turbulent pipe friction coefficient $\lambda$ (note: `GasProducer` currently uses a constant `friction_factor` $f \approx 0.015$, see `gp-formulation-notes.md`), and explicitly notes (p. 155) that Eq. (12) is non-dimensional and applies to gas, air, and other fluids via kinematic viscosity $\nu = \mu/\rho$.
- **Relation to Project Priorities/Tasks:**
  - Направление 3 (контроли скважин, трение в стволе и формула Адамова, `AdamovPressureFactory`): уточняет – даёт безразмерный эталон однофазного коэффициента трения Дарси (Eq. (12)) для газа и жидкости в трубах взамен фиксированного `friction_factor` ($f \approx 0.015$).
  - Направление 5 (`plans-2027`, многофазное течение в стволе, `DEBT-010`, `FEAT-011`): подтверждает точную запись неявной формулы Колбрука–Уайта (Eq. (12): $1/\sqrt{f_{ns}} = -2\log_{10}(\varepsilon/(3.7D) + 2.51/(N_{\mathrm{Re},ns}\sqrt{f_{ns}}))$) в нормировке Дарси и даёт явную гладкую аппроксимацию Eq. (14) ($1/\sqrt{f_{ns}} = 1.8\log_{10}(N_{\mathrm{Re},ns}/7)$ с заявленной погрешностью $\pm 0.5\%$ при $N_{\mathrm{Re}} = 5\times 10^3$–$10^8$) для начального приближения и верификации гладкого предела `BeggsBrill_statement.tex`.

Chapters: 5, 1.

## Cited in

- [[Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow]] (cited as Ref. 1, Eqs. (3) and (4))
- `reports/BeggsBrill/BeggsBrill_statement.tex` (line 1501, Section 3.5) – mentioned verbally as «формулой Колбрука–Уайта» for rough tubing (formal `\cite{Colebrook1939}` pending `DEBT-010`).

## References

- [[Colebrook White 1937 – experiments with fluid-friction in roughened pipes]]
- [[Colebrook White 1937 – reduction of carrying capacity of pipes with age]]
- [[Heywood 1924 – galvanized pipe friction experiments]]
- [[Nikuradse 1933 – uniform sand roughness pipe friction experiments]]
- [[Scobey 1930 – flow of water in riveted steel and analogous pipes]]
- [[NEWWA 1935 – pipe line coefficients]]

## See also

- [[Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления]]
- [[beggs-brill-statement-notes]]
- [[gp-formulation-notes]]
