---
author: "Colebrook, C. F. and White, C. M."
year: 1937
title: "Experiments with Fluid Friction in Roughened Pipes"
journal: "Proceedings of the Royal Society of London. Series A, Mathematical and Physical Sciences"
volume: "161"
issue: "906"
pages: "367–381"
doi: "10.1098/rspa.1937.0150"
tags: [literature, pipe-flow, friction-factor, roughness, turbulence, experiment]
date: 2026-12-21
status: расширенная
chapters: [5, 1]
read: 1–16 of 16
source: "refs/colebrook1937.pdf"
---

# Colebrook White 1937 – experiments with fluid-friction in roughened pipes

**Colebrook, C. F., and White, C. M.** Experiments with Fluid Friction in Roughened Pipes. *Proceedings of the Royal Society of London. Series A, Mathematical and Physical Sciences*, 1937, Vol. 161, No. 906, pp. 367–381 (communicated by G. I. Taylor, F.R.S.; received 15 February 1937). DOI: 10.1098/rspa.1937.0150.

This experimental study measures air-flow friction factors in circular pipes lined with systematic mixtures of two sand-grain sizes and demonstrates that non-uniform roughness produces a gradual, monotonic transition between smooth and fully rough turbulent laws, bridging the gap between Nikuradse's uniform sand data and commercial pipes.

## Problem

The study investigates steady, fully developed turbulent incompressible flow of air in a circular pipe of diameter $d$, mean velocity $U$, density $\rho$, dynamic viscosity $\mu$, and wall shear stress $\tau_0$. The Darcy resistance coefficient $\lambda = 8\tau_0 / (\rho U^2)$ enters the head-loss equation (p. 367):

$$
h = \lambda \frac{l U^2}{2 g d}, \qquad V_* = \sqrt{\frac{\tau_0}{\rho}}.
$$

- **Physical question:** Nikuradse (1933) observed for uniform, closely packed sand grains of diameter $k$ a relatively abrupt, non-monotonic transition spanning $4 < \rho V_* k / \mu < 60$ between the hydraulically smooth law and the fully rough square law. Commercial pipes (e.g., Heywood 1924 galvanized iron, Freeman 5 in. wrought iron in Mills 1923) exhibit a far more gradual transition (Figs. 1–2, pp. 370–371). The authors test whether size non-uniformity and spacing of roughness protuberances account for this gradual transition without invoking wall waviness.
- **Fixed conditions of each experimental run (pp. 371–372, Fig. 3):**
  - *Geometry:* A single longitudinally split pipe of nominal internal diameter $d = 5.35\text{ cm}$ and length approximately $6\text{ m}$, aligned on a stiff joist and sealed airtight with metal straps and adhesive tape. Gauge length $50 d$ separated from ends by $50 d$ upstream (inlet side) and $12 d$ downstream (plus a $15 d$ section connecting to the fan). A diffusing baffle was fitted near the inlet to promote fully developed velocity profiles.
  - *Working fluid and metering:* Air drawn by a fan through a paraffin-wax inlet nozzle of "V.D.I. Normalduse" upstream profile, calibrated *in situ* against the smooth pipe (Surface 0) assuming Eq. (2); calibration scatter indicates accuracy within roughly $1\%$ (Fig. 4, p. 372).
  - *Pressure measurement:* Four interconnected pressure taps at each end section of the gauge length; tap-to-tap checks showed individual hole errors were negligible.
  - *Roughness mounting:* Sand grains fixed to the inner wall with bituminous paint or Chatterton's compound.
- **Between-run parameter variations (pp. 372–373, Fig. 5, Table I):**
  - Two sand-grain sizes were combined in six configurations using fine grains ($0.035\text{ cm}$ diameter, laid uniformly and touching) and isolated large grains ($0.35\text{ cm}$ diameter, $10\times$ larger):
    - *Series 1 (increasing large-grain area on uniform fine sand):* Surface 0 (smooth), I (uniform fine sand, $0.035\text{ cm}$), II (fine sand + large grains on $2\%$ of area in text p. 373 / $2\tfrac{1}{2}\%$ in Table I p. 376), III (fine sand + large grains on $5\%$ of area).
    - *Series 2 (fixed large-grain area of $5\%$, varying fine-sand coverage):* Surface V ($95\%$ smooth area, $80\%$ smooth perimeter, $5\%$ large grains; Fig. 8, p. 375), IV ($48\%$ smooth, $47\%$ fine sand, $5\%$ large grains), III ($0\%$ smooth, $95\%$ fine sand, $5\%$ large grains).
  - Reynolds number $\rho U d / \mu$ varied roughly from $3.36 \times 10^3$ to $1.36 \times 10^5$ (Table II, pp. 377–378; over 200 total test points recorded, p. 381).
  - *Auxiliary settling experiment (p. 371):* Sand grains of varying sizes were dropped in still water to test the eddy-shedding threshold of individual grains.

## Method

All logarithms written $\log$ in the paper are base-10 logarithms ($\log_{10}$).

The smooth-pipe Kármán–Prandtl law is written in terms of $\lambda$ (p. 367):

$$
\frac{1}{\sqrt{\lambda}} = 2 \log \left(\frac{\rho U d}{\mu}\sqrt{\lambda}\right) - 0.8, \tag{1}
$$

and rewritten using $\rho V_* d / \mu$ (pp. 367, 373):

$$
\frac{\tau_0}{\rho U^2} = \frac{1}{8}\left(2 \log 1.13 \frac{\rho V_* d}{\mu}\right)^{-2}. \tag{2}
$$

For fully rough flow ($\rho V_* k / \mu > 60$), Nikuradse's square law holds (p. 368):

$$
\frac{\tau_0}{\rho U^2} = \frac{1}{8}\left(2 \log \frac{3.7 d}{k}\right)^{-2}. \tag{3}
$$

Both limiting laws generalize to (p. 368):

$$
\frac{\tau_0}{\rho U^2} = \frac{1}{8}\left(2 \log \frac{0.113 d}{y_1}\right)^{-2}, \tag{4}
$$

obtained by integrating the logarithmic velocity gradient (p. 368, unnumbered):

$$
\frac{du}{dy} = \frac{2.5}{y}\sqrt{\frac{\tau_0}{\rho}},
$$

from $y = y_1$ ($u = 0$) to $y = 0.225 r$ ($u = U$), where $r = d/2$ (so $0.225 r \approx 0.113 d$; footnote $\dagger$, p. 368). The asymptotic wall shifts consistent with Nikuradse's resistance results are $y_1 = k/33$ (fully rough, p. 368) and $y_1 = 0.1\,\mu / (\rho V_*)$ (smooth, p. 369; footnote notes slight difference from velocity-profile values within experimental uncertainty).

In the transition region, the authors express $y_1$ as $\rho V_* y_1 / \mu = \phi_1(\rho V_* k / \mu)$ to separate $y_1$ and $k$, and quote Prandtl's alternative form (p. 369):

$$
\sqrt{\frac{\rho U^2}{8\tau_0}} - 2 \log \frac{r}{k} = \phi\left(\frac{\rho V_* k}{\mu}\right), \tag{4a}
$$

which by Eq. (4) implies $y_1 / k = \phi_2(\rho V_* k / \mu)$.

For experimental evaluation (pp. 375–378):
- Equivalent sand grain sizes $k_s$ are determined from the high-speed square-law plateau ($\rho V_* k / \mu > 150$) by inverting Eq. (3) with $k$ replaced by $k_s$.
- Transition curves are collapsed onto deviation coordinates $2\log(3.7 d / k_s) - 1/\sqrt{\lambda}$ versus $\log(\rho V_* k_s / \mu)$ (Fig. 10, p. 379; smooth law becomes a sloping line, rough law becomes the horizontal line at $0$).
- To examine the onset of transition, the same deviation is plotted against $\log(\rho V_* k_m / \mu)$, where $k_m$ is the diameter of the largest grains (Fig. 11, p. 380).
- In the auxiliary settling test, drag stress was estimated as half the effective weight of a grain divided by $\pi k^2 / 4$.

## Results

- **Auxiliary eddy-shedding check (p. 371):** Sand grains falling in still water exhibited square-law drag only when grain diameter exceeded $0.5\text{ mm}$ at a fall speed of approximately $5\text{ cm/s}$, yielding $\rho V_* k / \mu = 14$ (compared with Nikuradse's interpretation that a few grains shed eddies at $\rho V_* k / \mu = 4$ and roughly half at $\approx 10$, p. 370).
- **Qualitative behavior of friction curves (Figs. 6–7, pp. 373–375):**
  - *Surface I (uniform fine sand):* indistinguishable from smooth near $\mathrm{Re} \approx 6{,}000$; transition to rough law completes at $\mathrm{Re} = 100{,}000$.
  - *Surface II (fine sand + large grains on $\approx 2\%$–$2.5\%$ area):* resistance rises by $\approx 12\%$ at high speeds and by $\approx 20\%$ at $\mathrm{Re} = 10{,}000$ relative to Surface I; transition extends across the entire turbulent range up to $\mathrm{Re} = 100{,}000$.
  - *Series 2 (Surfaces III, IV, V) below $\mathrm{Re} = 20{,}000$:* test points collapse onto a single curve independent of fine-sand coverage (Fig. 7). The Reynolds number at which the fine grains first become detectable is more than three times higher when large grains are present than when absent (shielding effect, p. 375).
  - *Surface V ($95\%$ smooth area, $80\%$ smooth perimeter, $5\%$ large grains):* sole surface showing no rising transition dip; attains constant square-law resistance at high speed ($\lambda = 0.034$, $k_s/k = 0.11$), matching Schlichting's (1936) spaced cup-head rivet experiments (Fig. 9, p. 376). Over much of its transition zone, $\lambda(\mathrm{Re})$ runs nearly parallel to the smooth law (Fig. 7).
- **High-speed equivalent sand roughness (Table I, p. 376; $\rho V_* k / \mu > 150$):**

| Description of surface | $\lambda = 8\tau/(\rho U^2)$ | $k_s$ (cm) | $k_s / k$ |
|---|---|---|---|
| I. Uniform sand $0.035\text{ cm}$ diam. in $2\text{ in.}$ pipe | $0.0369$ | $0.048$ | $1.36$ |
| II. Uniform sand + large $0.35\text{ cm}$ grains ($2\tfrac{1}{2}\%$ area) | $0.0425$ | $0.073$ | – |
| III. Uniform sand + large $0.35\text{ cm}$ grains ($5\%$ area) | $0.047$ | $0.093$ | – |
| IV. $48\%$ smooth, $47\%$ fine grains, $5\%$ large grains | $0.041$ | $0.066$ | – |
| V. $95\%$ smooth, $5\%$ large grains | $0.034$ | $0.038$ | $0.11$ |
| Hamburg sand $k = 0.135\text{ cm}$ (Schlichting) | – | $0.222$ | $1.64$ |
| Cup-head rivets touching, $0.26\text{ cm}$ rad. (Schlichting) | – | $0.365$ | $1.40$ |
| Polished spheres touching, $0.41\text{ cm}$ diam. (Schlichting) | – | $0.257$ | $0.63$ |
| Cup-head rivets, $5$ diam. apart, $0.26\text{ cm}$ rad. (Schlichting) | – | $0.031$ | $0.12$ |

- **Deviation coordinates and transition length (Figs. 10–11, pp. 378–381):**
  - Plotting against $\rho V_* k_s / \mu$ (Fig. 10) yields a systematic family showing progressively shallower transition dips from Surface I to Surface V. Nikuradse's uniform sand curve is noticeably flatter than Surface I. Surface V matches Heywood's (1924) $2\text{ in.}$ galvanized pipe curve across the transition zone.
  - Plotting against $\rho V_* k_m / \mu$ (Fig. 11) collapses the start of transition for all surfaces onto a common origin on the smooth curve at $\rho V_* k_m / \mu \approx 5$, giving a transition range for Surface V between six and seven times longer than that for uniform Surface I (p. 381).
- **Representative experimental data (Table II, pp. 377–378; 10 typical points per surface out of $>200$ total):**

*Roughness I* ($k_s = 0.048\text{ cm}$, $r/k_s = 55$):

| $\rho U d / \mu$ | $\lambda = 8\tau/(\rho U^2)$ | $\log(\rho V_* k_s / \mu)$ | $2\log(3.7d/k_s) - 1/\sqrt{\lambda}$ |
|---|---|---|---|
| $5{,}900$ | $0.0363$ | $0.559$ | $-0.03$ |
| $7{,}510$ | $0.0340$ | $0.650$ | $-0.20$ |
| $10{,}700$ | $0.0316$ | $0.787$ | $-0.41$ |
| $16{,}050$ | $0.0294$ | $0.947$ | $-0.61$ |
| $22{,}800$ | $0.0285$ | $1.093$ | $-0.70$ |
| $36{,}000$ | $0.0303$ | $1.305$ | $-0.53$ |
| $53{,}000$ | $0.0331$ | $1.492$ | $-0.28$ |
| $67{,}700$ | $0.0350$ | $1.610$ | $-0.13$ |
| $91{,}500$ | $0.0369$ | $1.753$ | $0$ |
| $136{,}000$ | $0.0369$ | $1.925$ | $0.02$ |

*Roughness II* ($k_s = 0.073\text{ cm}$, $r/k_s = 36.3$):

| $\rho U d / \mu$ | $\lambda = 8\tau/(\rho U^2)$ | $\log(\rho V_* k_s / \mu)$ | $2\log(3.7d/k_s) - 1/\sqrt{\lambda}$ |
|---|---|---|---|
| $3{,}580$ | $0.0471$ | $0.578$ | $0.25$ |
| $5{,}580$ | $0.0431$ | $0.753$ | $0.05$ |
| $10{,}400$ | $0.0388$ | $1.000$ | $-0.22$ |
| $19{,}000$ | $0.0353$ | $1.241$ | $-0.46$ |
| $26{,}800$ | $0.0344$ | $1.385$ | $-0.54$ |
| $32{,}600$ | $0.0344$ | $1.470$ | $-0.54$ |
| $47{,}100$ | $0.0366$ | $1.642$ | $-0.37$ |
| $68{,}500$ | $0.0395$ | $1.822$ | $-0.17$ |
| $90{,}000$ | $0.0411$ | $1.949$ | $-0.07$ |
| $122{,}000$ | $0.0425$ | $2.088$ | $0$ |

*Roughness III* ($k_s = 0.093\text{ cm}$, $r/k_s = 28.5$):

| $\rho U d / \mu$ | $\lambda = 8\tau/(\rho U^2)$ | $\log(\rho V_* k_s / \mu)$ | $2\log(3.7d/k_s) - 1/\sqrt{\lambda}$ |
|---|---|---|---|
| $3{,}700$ | $0.0534$ | $0.725$ | $0.305$ |
| $5{,}070$ | $0.0513$ | $0.853$ | $0.21$ |
| $7{,}060$ | $0.0475$ | $0.980$ | $0.05$ |
| $11{,}800$ | $0.0431$ | $1.182$ | $-0.19$ |
| $18{,}300$ | $0.0405$ | $1.360$ | $-0.34$ |
| $26{,}700$ | $0.0390$ | $1.515$ | $-0.44$ |
| $40{,}500$ | $0.0397$ | $1.700$ | $-0.39$ |
| $55{,}700$ | $0.0422$ | $1.851$ | $-0.245$ |
| $82{,}600$ | $0.0443$ | $2.033$ | $-0.12$ |
| $127{,}500$ | $0.0462$ | $2.232$ | $-0.02$ |

*Roughness IV* ($k_s = 0.066\text{ cm}$, $r/k_s = 40.3$):

| $\rho U d / \mu$ | $\lambda = 8\tau/(\rho U^2)$ | $\log(\rho V_* k_s / \mu)$ | $2\log(3.7d/k_s) - 1/\sqrt{\lambda}$ |
|---|---|---|---|
| $3{,}360$ | $0.0545$ | $0.538$ | $0.67$ |
| $4{,}880$ | $0.0515$ | $0.688$ | $0.55$ |
| $7{,}700$ | $0.0467$ | $0.864$ | $0.32$ |
| $15{,}650$ | $0.0411$ | $1.145$ | $0.025$ |
| $29{,}600$ | $0.0379$ | $1.403$ | $-0.20$ |
| $41{,}800$ | $0.0373$ | $1.550$ | $-0.23$ |
| $66{,}500$ | $0.0381$ | $1.756$ | $-0.18$ |
| $91{,}200$ | $0.0345$* | $1.902$ | $-0.07$ |
| $110{,}000$ | $0.0402$ | $1.987$ | $-0.04$ |
| $127{,}500$ | $0.0408$ | $2.053$ | $0$ |

*\*Misprint in original Table II (p. 378); see Remarks.*

*Roughness V* ($k_s = 0.038\text{ cm}$, $r/k_s = 69.6$):

| $\rho U d / \mu$ | $\lambda = 8\tau/(\rho U^2)$ | $\log(\rho V_* k_s / \mu)$ | $2\log(3.7d/k_s) - 1/\sqrt{\lambda}$ |
|---|---|---|---|
| $5{,}100$ | $0.0514$ | $0.470$ | $1.01$ |
| $7{,}400$ | $0.0475$ | $0.614$ | $0.83$ |
| $10{,}750$ | $0.0445$ | $0.762$ | $0.69$ |
| $19{,}300$ | $0.0402$ | $0.994$ | $0.42$ |
| $30{,}600$ | $0.0374$ | $1.178$ | $0.25$ |
| $42{,}000$ | $0.0359$ | $1.307$ | $0.14$ |
| $63{,}500$ | $0.0349$ | $1.480$ | $0.06$ |
| $83{,}000$ | $0.0345$ | $1.595$ | $0.04$ |
| $116{,}000$ | $0.0340$ | $1.736$ | $-0.005$ |
| $127{,}200$ | $0.0341$ | $1.775$ | $-0.005$ |

## Model Parameters

| Parameter | Symbol in paper | Value / Range | Units | Project notation | Note |
|---|---|---|---|---|---|
| Pipe internal diameter | $d$ | $5.35$ (nominal; see Remarks) | cm | $D$ | Single split pipe, length $\approx 6\text{ m}$ |
| Darcy friction factor | $\lambda$ | $0.0285$–$0.0545$ (Table II) | – | $f_D$, $f_{ns}$ | Defined as $8\tau_0/(\rho U^2)$ |
| Reynolds number | $\rho U d / \mu$ | $3{,}360$–$136{,}000$ (Table II) | – | $N_{\mathrm{Re}}$, $N_{\mathrm{Re},ns}$ | Air flow |
| Fine sand diameter | $k$ | $0.035$ | cm | $\varepsilon$ | Uniform layer, Surface I |
| Large sand diameter | $k_m$ | $0.35$ | cm | – | $10\times$ fine grain size |
| Equivalent sand size | $k_s$ | $0.038$–$0.093$ | cm | $\varepsilon$ | Surfaces I–V, Table I |
| Roughness Reynolds number | $\rho V_* k / \mu$ | $4$–$60$ (Nikuradse); $>150$ (Table I) | – | – | Smooth $< 4$, fully rough $> 60$ |
| Transition onset (largest grain) | $\rho V_* k_m / \mu$ | $\approx 5$ | – | – | Common origin in Fig. 11 |
| Rough-law wall shift | $y_1 / k$ | $1/33$ | – | – | Yields constant $3.7$ in Eq. (3) |
| Smooth-law wall shift | $\rho V_* y_1 / \mu$ | $0.1$ | – | – | Yields constant $1.13$ in Eq. (2) |

## Remarks

1. **Physical mechanism of transition and shielding:** The authors attribute the gradual transition of non-uniform surfaces to progressive onset of eddy shedding from grains of different sizes (largest grains trigger transition near $\rho V_* k_m / \mu \approx 5$), combined with wake shielding of smaller closely packed grains by isolated large protuberances. Surface V's independence of viscosity over $95\%$ smooth area implies rapid fanwise wake spreading behind isolated grains (p. 375). The authors also show that curves running nearly parallel to the smooth law do not uniquely indicate "wall waviness" (Hopf 1923), because isolated non-uniform roughness reproduces the same behavior.
2. **Model-reduction limits and scope:** The paper provides no closed-form transition equation (the composite formula Eq. (12) is introduced later in Colebrook 1939). All runs use a single pipe diameter ($5.35\text{ cm}$), incompressible air flow, and bimodal sand roughness rather than real commercial deposits or multiphase flow. In addition, the inlet nozzle calibration assumes Eq. (2) holds exactly for Surface 0, introducing a slight systemic coupling to the smooth-pipe baseline ($\approx 1\%$ accuracy stated, p. 372).
3. **Verified source errata (inspected visually against scanned PDF pages):**
   - *Table II, Roughness IV, $\mathrm{Re} = 91{,}200$ (p. 378, PDF p. 13):* prints $\lambda = 0.0345$, which contradicts both the neighboring rows ($0.0381$ at $66{,}500$; $0.0402$ at $110{,}000$) and the reported derived columns ($\log(\rho V_* k_s / \mu) = 1.902$ and deviation $-0.07$). Direct recalculation with $r/k_s = 40.3$ gives $\log = 1.871$ and deviation $-0.435$ for $\lambda = 0.0345$, whereas $\lambda = 0.0397$ reproduces $\log = 1.902$ and deviation $-0.070$ exactly.
   - *p. 378 (PDF p. 13), bottom line:* prints $\rho V_* k_m / \nu = 5$ (kinematic viscosity $\nu$ instead of dynamic viscosity $\mu$); dimensionally the denominator must be $\mu$ (or numerator $V_* k_m$ without $\rho$).
   - *p. 373 text vs Table I (p. 376):* large-grain area coverage for Roughness II is reported as "approximately $2\%$" in the text and "$2\tfrac{1}{2}\%$" in Table I.
   - *Nominal diameter vs Table II $r/k_s$:* Table II ratios ($r/k_s = 55, 36.3, 28.5, 40.3, 69.6$) times $k_s$ imply an effective radius $r \approx 2.64$–$2.66\text{ cm}$ ($d \approx 5.28$–$5.32\text{ cm}$) slightly below the nominal $5.35\text{ cm}$ stated on p. 371. Comparing Table I $k_s$ against Eq. (3) inverted at $d = 5.35\text{ cm}$ gives slightly larger values (e.g., Surface III: $0.0978\text{ cm}$ vs $0.093\text{ cm}$).
   - *Smooth-regime limit discrepancy across papers:* here Nikuradse's smooth upper bound is cited as $\rho V_* k / \mu = 4$ (pp. 367, 368, 370), whereas Colebrook (1939, p. 135) cites $3$.
   - *Table I Surface I ratio:* $0.048 / 0.035 = 1.371$, printed as $1.36$.
   - *OCR note:* Adobe Acrobat Paper Capture omitted unnumbered displayed equations on pp. 368–369 from `text.txt` (verified visually from PDF page images).

## Relevance to Project

- **Experimental foundation for Colebrook (1939) (`DEBT-010`, `DEBT-012`, `FEAT-011`):** This paper provides the physical justification and experimental transition data (especially Surface V, plotted alongside Eq. (12) in Colebrook 1939, Fig. 1) for adopting a monotonic transition friction law in commercial pipes and wellbore tubing (`BeggsBrill_statement.tex`, Section 3.5), rather than Nikuradse's uniform-sand curve.
- **Validation awareness:** Table II supplies 50 tabulated points across five roughness regimes that can be used for qualitative transition checks, keeping in mind the misprinted row in Roughness IV ($\mathrm{Re} = 91{,}200$) and the bimodal sand geometry.
- **Relation to Project Priorities/Tasks:**
  - Направление 5 (`plans-2027`, многофазное течение в стволе, `DEBT-010`, `DEBT-012`, `FEAT-011`): подтверждает – экспериментально обосновывает монотонный характер переходной области сопротивления для неравномерной шероховатости (труба V), который затем положен в основу неявной формулы Колбрука–Уайта в `BeggsBrill_statement.tex` (раздел 3.5), и даёт 50 табличных точек (табл. II, с учётом опечатки $\lambda = 0.0345$ при $\mathrm{Re} = 91\,200$ для Roughness IV).
  - Направление 3 (контроли скважин, трение в стволе и формула Адамова, `AdamovPressureFactory`): уточняет – подчёркивает, что для коммерческих труб с неравномерной шероховатостью рабочий диапазон часто полностью лежит в переходной зоне, а не в чисто квадратичном законе (аргумент против постоянной константы `friction_factor`).

Chapters: 5, 1.

## Cited in

- [[Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws]] (cited as *Proc. Roy. Soc. (A)*, 1937, Vol. 161, pp. 367, 381; Roughness "V" in Fig. 1)

## References

- [[Heywood 1924 – galvanized pipe friction experiments]]
- [[Hopf 1923 – wall waviness and pipe resistance]]
- [[Mills 1923 – flow of water in pipes]]
- [[Nikuradse 1933 – uniform sand roughness pipe friction experiments]]
- [[Prandtl 1933 – turbulent pipe resistance and transition function]]
- [[Schlichting 1936 – spaced roughness resistance experiments]]

## See also

- [[Colebrook White 1937 – reduction of carrying capacity of pipes with age]]
- [[Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow]]
- [[Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления]]
- [[beggs-brill-statement-notes]]
- [[gp-formulation-notes]]
