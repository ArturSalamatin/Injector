---
author: "Haaland, S. E."
year: 1983
title: "Simple and Explicit Formulas for the Friction Factor in Turbulent Pipe Flow"
journal: "Journal of Fluids Engineering"
volume: "105"
pages: "89–90"
tags: [literature, pipe-flow, friction-factor, roughness, turbulence, natural-gas]
date: 2026-12-21
status: расширенная
chapters: [5, 1]
read: 1–2 of 2
source: "refs/haaland1983.pdf"
---

# Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow

**Haaland, S. E.** Simple and Explicit Formulas for the Friction Factor in Turbulent Pipe Flow. *Journal of Fluids Engineering* (*Transactions of the ASME*), March 1983, Vol. 105, pp. 89–90. (Manuscript received by the Fluids Engineering Division, September 2, 1981.)

This two-page technical note proposes simple explicit approximations for the Darcy friction factor in turbulent pipe flow that recover the smooth-pipe and fully rough asymptotic limits, match the implicit Colebrook–White equation within $\pm 1.5\%$ over $4 \cdot 10^3 \le \mathrm{Re} \le 10^8$ and $0 \le K/D \le 5 \cdot 10^{-2}$, and generalize to sharper transitions observed in very smooth natural gas pipelines.

## Problem

For pressure-drop calculations in turbulent pipe flow, the Darcy friction factor $f$ is required as a function of the Reynolds number $\mathrm{Re}$ and the relative roughness $K/D$, where $K$ is the equivalent sand roughness ("sandroughness" in the original text) and $D$ is the internal pipe diameter (p. 89).

The reference correlations treated as standard are Prandtl's smooth-pipe law, von Karman's fully rough law, and the Colebrook–White universal equation (p. 89):

$$
\frac{1}{\sqrt{f}} = 2 \log \left(\frac{\mathrm{Re}\sqrt{f}}{2.51}\right), \tag{1}
$$

$$
\frac{1}{\sqrt{f}} = 2 \log \left(\frac{3.7D}{K}\right), \tag{2}
$$

$$
\frac{1}{\sqrt{f}} = -2 \log \left(\frac{2.51}{\mathrm{Re}\sqrt{f}} + \frac{K}{3.7D}\right), \tag{3}
$$

where all logarithms labeled $\log$ are base-10 logarithms. Introducing the transition parameter $t = 0.11\,\mathrm{Re}\sqrt{f}\,K/D$, Eq. (3) reduces to Eq. (1) for $t \ll 1$ and to Eq. (2) for $t \gg 1$ (citing Colebrook [1]).

Because $f$ appears on both sides of the transcendental Eqs. (1) and (3), direct evaluation requires either iteration or reading a chart (Moody's diagram). Existing explicit approximations are criticized as either simple but inaccurate or accurate but overly complicated. The note seeks explicit formulas that are both simple and accurate across turbulent pipe flow, and adaptable to the sharper smooth-to-rough transition reported for natural gas pipelines.

## Method

1. **Smooth-pipe explicit baseline (p. 89).** Starting from the explicit smooth-pipe approximation attributed to Colebrook [1]:

$$
\frac{1}{\sqrt{f}} = 1.8 \log (\mathrm{Re}/6.9), \tag{4}
$$

Haaland argues that Eq. (4) is preferable to the more complex correlation of Techo et al. [2], because Eq. (1) itself is empirical and not accurate to $0.1\%$.

2. **Universal explicit formula (p. 89).** Combining Eq. (4) with the fully rough limit Eq. (2) via the exponent $10/9 \approx 1.11$ yields:

$$
\frac{1}{\sqrt{f}} = -1.8 \log \left[\frac{6.9}{\mathrm{Re}} + \left(\frac{K}{3.7D}\right)^{1.11}\right]. \tag{5}
$$

As $K/D \to 0$, Eq. (5) reduces to Eq. (4); as $\mathrm{Re} \to \infty$, since $1.8 \times (10/9) = 2$, Eq. (5) recovers the von Karman relation Eq. (2).

3. **Benchmarking against Moody and an alternative combination (p. 89).** Accuracy of Eq. (5) is evaluated numerically against the implicit Colebrook–White Eq. (3) and against Moody's [3] explicit equation:

$$
f = 0.0055 \left[1 + \left(2 \cdot 10^4 \frac{K}{D} + \frac{10^6}{\mathrm{Re}}\right)^{1/3}\right], \tag{6}
$$

over a grid of points in the domain $R$:

$$
R = \left\{(\mathrm{Re}, K/D) : 4 \cdot 10^3 \le \mathrm{Re} \le 10^8,\quad 0 \le K/D \le 5 \cdot 10^{-2}\right\}.
$$

An alternative combination of Eqs. (4) and (2) is also tested and rejected:

$$
\frac{1}{\sqrt{f}} = -2 \log \left[\left(\frac{6.9}{\mathrm{Re}}\right)^{0.9} + \frac{K}{3.7D}\right]. \tag{7}
$$

The note also compares Eq. (7) against Swamee and Jain [4] (same structure with $6.97$ instead of $6.9$) and comments qualitatively on the more complex explicit formula of Barr [5].

4. **Generalized formula for abrupt transitions (p. 90).** Experiments in very smooth pipes (natural gas pipelines, Smith et al. [6]) exhibit a transition from smooth to rough flow that is much more abrupt than Eq. (3). Uhl et al. [7] (American Gas Association) found that taking the larger of $f$ from Eq. (1) and Eq. (2) matches gas-pipeline data better than Eq. (3). To capture adjustable transition sharpness, Haaland introduces a parameter $n$:

$$
\frac{1}{\sqrt{f}} = -\frac{1.8}{n} \log \left[\left(\frac{6.9}{\mathrm{Re}}\right)^n + \left(\frac{K}{3.75D}\right)^{1.11n}\right]. \tag{8}
$$

Increasing $n$ sharpens the transition toward the piecewise maximum of Eqs. (4) and (2) (completely abrupt transition as $n \to \infty$). Further details on natural gas pipelines are deferred to Uhl et al. [7] and Haaland's companion report [8].

## Results

- **Smooth-pipe Eq. (4) vs. Prandtl Eq. (1) (p. 89):** Agrees within $1\%$ over $5 \cdot 10^3 \le \mathrm{Re} \le 5 \cdot 10^7$; the discrepancy at $\mathrm{Re} = 10^8$ is $1.3\%$.
- **Universal Eq. (5) vs. Colebrook–White Eq. (3) (p. 89):** Over $R = [4 \cdot 10^3 \le \mathrm{Re} \le 10^8,\ 0 \le K/D \le 5 \cdot 10^{-2}]$, Eq. (5) differs from Eq. (3) by less than $\pm 1.5\%$.
- **Moody Eq. (6) vs. Colebrook–White Eq. (3) (p. 89):** Over the same range $R$, Moody's formula differs from Eq. (3) between about $-16\%$ and $+13\%$.
- **Alternative Eq. (7) vs. Colebrook–White Eq. (3) (p. 89):** Maximum discrepancy over $R$ is nearly $3\%$, roughly twice that of Eq. (5), so Eq. (7) is discarded.
- **Swamee–Jain [4] critique (p. 89):** Haaland refutes the claim that Swamee and Jain's formula stays within $\pm 1\%$; at $\mathrm{Re} = 5000$ and $K/D = 0.01$, the difference relative to Eq. (3) is $2.8\%$.
- **Barr [5] comparison (pp. 89–90):** Stated to be more than twice as accurate as Eq. (5) against Eq. (3), but considerably more complicated. Haaland emphasizes that Eq. (3) itself can deviate by $3\text{–}5\%$ or more from experimental data.
- **Abrupt transition for gas pipelines (Fig. 1, p. 90):** For $K/D = 10^{-4}$ across $\mathrm{Re} \in [2 \cdot 10^5,\, 10^7]$ ($f \in [0.012,\, 0.016]$), plotting Eq. (5), Eq. (8) with $n = 3$, Eq. (4), and Eq. (2) shows that $n = 3$ lies much closer to the completely abrupt transition (Eq. (4) left of the crossing, Eq. (2) right of it) recommended by the American Gas Association [7].
- **Alternative smooth-pipe constant for very small $K/D$ (p. 90):** If the smooth-pipe factor $2.8$ found by Smith et al. [6] replaces $2.51$ in Eq. (1), the constant $6.9$ should be replaced by $7.7$ in Eqs. (4) and (8).

## Model Parameters

| Parameter | Symbol in paper | Value / Range | Units | Project notation | Note |
|---|---|---|---|---|---|
| Darcy friction factor | $f$ | $0.012\text{–}0.016$ (Fig. 1) | – | $f_D$, $f_{ns}$, $\Lambda$ | Darcy definition (matches laminar $64/\mathrm{Re}$) |
| Reynolds number | $\mathrm{Re}$ | $4 \cdot 10^3\text{–}10^8$ (range $R$) | – | $N_{\mathrm{Re}}$, $N_{\mathrm{Re},ns}$ | Turbulent regime only |
| Relative roughness | $K/D$ | $0\text{–}5 \cdot 10^{-2}$ (range $R$) | – | $\varepsilon/D$ | Equivalent sand roughness / pipe ID |
| Transition parameter | $t$ | $0.11\,\mathrm{Re}\sqrt{f}\,K/D$ | – | – | $t \ll 1$: smooth; $t \gg 1$: rough |
| Smooth-pipe constant | – | $6.9$ ($7.7$ if $2.51 \to 2.8$) | – | – | In Eqs. (4), (5), (7), (8) |
| Rough-pipe constant | – | $3.7$ (Eqs. 2, 3, 5, 7); $3.75$ (Eq. 8) | – | $3.7$ | Minor discrepancy in printed Eq. (8) |
| Power-law exponent | $10/9$ | $1.11$ | – | – | Rounded $10/9$ in Eqs. (5) and (8) |
| Transition sharpness exponent | $n$ | $1$ (Colebrook–White); $3$ (natural gas) | – | – | In Eq. (8) |

## Remarks

1. **Printed constant discrepancy in Eq. (8) ($3.75$ vs. $3.7$).** The text on p. 90 states that setting $n = 1$ in Eq. (8) recovers Eq. (5). However, Eq. (8) is printed with $K/(3.75D)$ rather than $K/(3.7D)$ as used in Eqs. (2), (3), (5), and (7). Substituting $n = 1$ into printed Eq. (8) therefore yields a slightly lower fully rough friction factor than Eq. (5) (for example, at $K/D = 10^{-4}$ and $\mathrm{Re} \to \infty$, replacing $3.7$ by $3.75$ in Eq. (2) shifts $f$ from $0.01198$ to $0.01195$, or $-0.25\%$). Any implementation of Eq. (8) should state explicitly whether $3.7$ or $3.75$ is intended.
2. **Rounding of $10/9$ to $1.11$.** Because $1.8 \times 1.11 = 1.998 \neq 2.0$, Eq. (5) using the rounded exponent $1.11$ does not hit Eq. (2) strictly asymptotically at $\mathrm{Re} \to \infty$ (at $K/D = 10^{-4}$, $f = 0.01200$ versus $0.01198$ from Eq. (2), or $+0.20\%$). Using the exact fraction $10/9$ preserves exact asymptotic equivalence with Eq. (2).
3. **Smooth-pipe constant $6.9$ vs. $7$ in Colebrook (1939).** Haaland attributes Eq. (4) with $6.9$ to Colebrook [1]. In the primary source [[Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws]] (p. 141, smooth-pipe explicit formula 14 in that paper), Colebrook printed $1/\sqrt{\lambda} = 1.8 \log(R/7)$ and reported $\pm 0.5\%$ accuracy over $R = 5 \cdot 10^3\text{–}10^8$ (whereas Haaland reports $1\%$ over $5 \cdot 10^3\text{–}5 \cdot 10^7$ and $1.3\%$ at $10^8$ for $6.9$).
4. **Physical regime of transition sharpness and empirical uncertainty.** The note does not establish a quantitative criterion predicting which commercial pipes follow the gradual Colebrook–White transition ($n = 1$) versus the sharper natural-gas transition ($n = 3$). Because Eq. (5) is fitted to Eq. (3) and not directly to raw experimental points, its actual error against pipe-flow measurements is bounded by Eq. (3)'s own uncertainty (stated as $3\text{–}5\%$ or more).
5. **Unreported evaluation details.** The note does not specify the sampling grid or number of $(\mathrm{Re}, K/D)$ points used to compute the reported $\pm 1.5\%$ bound, nor whether errors are evaluated relative to $f$ or $1/\sqrt{f}$. It covers steady, fully developed turbulent single-phase flow only; laminar flow ($\mathrm{Re} \le 2300$) and the laminar-to-turbulent transition are outside its scope.
6. **Typographical anomaly in citation [6].** Reference 6 prints "U.S. Bureau and Mines Monograph 9" instead of "U.S. Bureau of Mines Monograph 9".

## Relevance to Project

- **Direct link to `BeggsBrill_statement.tex` (`DEBT-010`, `FEAT-011`):** Section 3.5 (`ssec:bb_friction_limits`) uses an explicit smooth-pipe approximation attributed to Beggs and Brill for $N_{\mathrm{Re},ns} > 2300$ (Eq. `eq:bb_friction_noslip`) and states verbally that for rough tubing the turbulent branch is replaced by the Moody chart or the Colebrook–White formula at $N_{\mathrm{Re},ns}$ and $\varepsilon/D$. Haaland Eq. (5) provides a single-evaluation explicit substitute for implicit Colebrook–White Eq. (3) in the Darcy normalization (consistent with laminar $64/N_{\mathrm{Re},ns}$) without Newton/fixed-point iteration, or a high-accuracy initial guess if Eq. (3) is iterated to machine precision.
- **Direct link to `GasProducer` (`AdamovPressureFactory`) and `LowCompressible` (`lc_friction_appendix.tex`):** For single-phase turbulent gas flow in smooth/commercial tubing (where `GasProducer` currently uses a fixed `friction_factor` $\approx 0.015$, already defined in the Darcy–Weisbach normalization per `adamov-formula.md`, so no factor-of-4 Fanning conversion is needed), Haaland Eqs. (5) and (8) ($n = 1$ vs. $n = 3$) quantify the sensitivity of the friction factor to wall roughness and transition sharpness in natural gas pipelines, and provide a direct formula for evaluating Darcy $\Lambda$ in `reports/lc_friction_appendix.tex`.
- **Relation to Project Priorities/Tasks:**
  - Направление 3 (контроли скважин, трение в стволе и формула Адамова, `AdamovPressureFactory`): уточняет – даёт явную расчётную формулу коэффициента трения Дарси Eq. (5) (погрешность $< \pm 1.5\%$ относительно Колбрука–Уайта Eq. (3)) и её обобщение Eq. (8) с $n = 3$ для гладких газопроводов вместо константного `friction_factor` ($f \approx 0.015$).
  - Направление 5 (`plans-2027`, многофазное течение в стволе, `DEBT-010`, `FEAT-011`): уточняет – предлагает явную замену/начальное приближение для неявной формулы Колбрука–Уайта в разделе 3.5 `BeggsBrill_statement.tex` при произвольной шероховатости $\varepsilon/D$ в диапазоне $4 \cdot 10^3 \le N_{\mathrm{Re},ns} \le 10^8$, $0 \le \varepsilon/D \le 5 \cdot 10^{-2}$ в единой нормировке Дарси.

Chapters: 5, 1.

## Cited in

- [[Schulkes Rinde Utvik 1999 – pipe flow with radial inflow]]

## References

- [[Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws]]
- [[Techo Tickner James 1965 – explicit smooth-pipe friction factor equation]]
- [[Moody 1947 – approximate explicit formula for pipe friction factors]]
- [[Swamee Jain 1976 – explicit equations for pipe-flow problems]]
- [[Barr 1981 – solutions of Colebrook-White friction function]]
- [[Smith 1956 – natural gas flow in experimental and transmission pipelines]]
- [[Uhl 1965 – steady flow in gas pipelines]]
- [[Haaland 1981 – friction factor formulas including natural gas pipelines]]

## See also

- [[Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления]]
- [[beggs-brill-statement-notes]]
- [[gp-formulation-notes]]
- [[adamov-formula]]
