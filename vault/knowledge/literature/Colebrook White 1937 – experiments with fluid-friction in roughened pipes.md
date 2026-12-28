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
date: 2026-12-24
bibkey: ColebrookWhite1937
source_type: experiment
depth: full
val_ready: partial
status: расширенная
chapters: [5, 1]
read: 1–16 of 16
source: "refs/incoming/colebrook1937.pdf"
---

# Colebrook White 1937 – experiments with fluid-friction in roughened pipes

**Colebrook, C. F., and White, C. M.** Experiments with Fluid Friction in Roughened Pipes. *Proceedings of the Royal Society of London. Series A, Mathematical and Physical Sciences*, 1937, Vol. 161, No. 906, pp. 367–381 (communicated by G. I. Taylor, F.R.S.; received 15 February 1937). DOI: 10.1098/rspa.1937.0150.

This experimental study measures air-flow friction factors in a circular pipe lined with systematic combinations of two sand-grain sizes and demonstrates that non-uniform roughness produces a gradual, monotonic transition between smooth and fully rough turbulent laws, bridging the gap between Nikuradse's uniform sand data and commercial pipes.

## Problem

The study investigates steady, fully developed turbulent incompressible flow of air in a circular pipe of diameter $d$, mean velocity $U$, density $\rho$, dynamic viscosity $\mu$, and wall shear stress $\tau_0$. The Darcy resistance coefficient $\lambda = 8\tau_0 / (\rho U^2)$ enters the head-loss relation (p. 367, PDF p. 2):

$$
h = \lambda \frac{l U^2}{2 g d}, \qquad V_* = \sqrt{\frac{\tau_0}{\rho}}.
$$

- **Physical question:** Nikuradse (1933) observed for uniform, closely packed sand grains of diameter $k$ a relatively abrupt, non-monotonic transition spanning $4 < \rho V_* k / \mu < 60$ between the hydraulically smooth law and the fully rough square law. Commercial pipes (Heywood 1924 galvanized iron; Freeman 5 in. wrought iron in Mills 1923) exhibit a far more gradual transition (Figs. 1–2, pp. 370–371, PDF pp. 5–6). The authors test whether size non-uniformity and spacing of roughness protuberances explain this gradual transition without invoking wall waviness.
- **Fixed conditions of each experimental run (pp. 371–372, PDF pp. 6–7, Fig. 3):**
  - *Geometry:* A single longitudinally split circular pipe of nominal internal diameter $d = 5.35\text{ cm}$ and length approximately $6\text{ m}$, aligned on a stiff joist and sealed airtight with metal straps and adhesive tape. Gauge length $50 d$ separated from ends by $50 d$ upstream (inlet side) and $12 d$ downstream (plus a $15 d$ section connecting to the fan). A diffusing baffle was placed near the inlet to promote fully developed velocity profiles before reaching the gauge length.
  - *Working fluid and metering:* Air drawn by a fan through a paraffin-wax inlet nozzle of "V.D.I. Normalduse" upstream profile, calibrated *in situ* against the smooth pipe (Surface 0) assuming Eq. (2); calibration scatter indicates accuracy "probably correct within 1 %" (Fig. 4, p. 372, PDF p. 7).
  - *Pressure measurement:* Four interconnected pressure holes at each end section of the gauge length; individual hole-to-hole checks indicated negligible error.
  - *Roughness mounting:* Sand grains (Surface I fine sand identified as Aylesford sand in Fig. 9 caption, p. 376, PDF p. 11) fixed to the inner wall with bituminous paint or Chatterton's compound (typical large-grain mounting profile shown in Fig. 5a, p. 373, PDF p. 8).
- **Between-run parameter variations (pp. 372–373, 375–376, PDF pp. 7–8, 10–11, Figs. 5 and 8, Table I):**
  - Two sand-grain sizes were combined in six configurations using fine grains ($0.035\text{ cm}$ diameter, closely packed and touching) and isolated large grains ($0.35\text{ cm}$ diameter, $10\times$ larger, 6 around the circumference in the Fig. 8 cross-section):
    - *Series 1 (increasing large-grain area on uniform fine sand):* Surface 0 (smooth), I (uniform fine sand, $0.035\text{ cm}$), II (fine sand + large grains on $\approx 2\%$ of area in text p. 373 / $2\tfrac{1}{2}\%$ in Table I p. 376), III (fine sand + large grains on $5\%$ of area).
    - *Series 2 (fixed large-grain area of $5\%$, varying fine-sand coverage):* Surface V ($95\%$ smooth area, $80\%$ smooth perimeter, $5\%$ large grains; Fig. 8, p. 375), IV ($48\%$ smooth, $47\%$ fine sand arranged in alternating diamond/chevron patches as drawn in Fig. 5, $5\%$ large grains), III ($0\%$ smooth, $95\%$ fine sand, $5\%$ large grains).
  - Reynolds number $\rho U d / \mu$ varied across $3{,}360$–$136{,}000$ in the tabulated subset (Table II, pp. 377–378, PDF pp. 12–13; over $200$ total test points plotted in diagrams, p. 381, PDF p. 16).
  - *Auxiliary settling experiment (p. 371, PDF p. 6):* Sand grains of varying sizes were dropped in still water to test the eddy-shedding threshold of individual grains.
- **Explicit assumptions (stated by authors):**
  - Air flow obeys incompressible turbulent pipe-flow relations across the test section with constant fluid properties $\rho, \mu$ per run.
  - Surface 0 obeys the Kármán–Prandtl smooth law Eq. (2) exactly for *in situ* calibration of the inlet nozzle (p. 372, PDF p. 7).
  - Fully developed velocity profiles are achieved ahead of the $50d$ gauge length due to the upstream $50d$ section and diffusing baffle (p. 372, PDF p. 7).
  - Logarithmic velocity-defect gradient $du/dy = (2.5/y)\sqrt{\tau_0/\rho}$ integrates to the mean velocity $U$ at $y = 0.225 r$, practically independent of $y_1/r$ when small (p. 368 and footnote $\dagger$, PDF p. 3).
  - High-speed plateau defines equivalent Nikuradse sand size $k_s$ through Eq. (3) (p. 375, PDF p. 10).
- **Implicit assumptions (unstated):**
  - Negligible air compressibility ($\mathrm{Ma} \ll 1$), pressure-tap leakage, and longitudinal seam distortion along the split pipe.
  - Uniform ambient air temperature, barometric pressure, and humidity (no values reported; no Mach number or $\Delta P/P$ reported).
  - Negligible influence of the adhesive/bituminous mounting layer thickness on internal pipe diameter $d$ and grain protrusion height.
  - Exact symmetry and repeatability of hand-placed sand layouts across the $6\text{ m}$ split pipe (no repeat-run scatter or error bars reported).
  - Neglect of end-effect asymmetry across the downstream $12d$ section ahead of the $15d$ fan diffuser.

## Method

All logarithms written $\log$ in the paper are base-10 logarithms ($\log_{10}$).

For experimental evaluation (pp. 375–380, PDF pp. 10–15):
- Equivalent sand grain sizes $k_s$ are determined from the high-speed square-law plateau (Table I heading states $\rho V_* k / \mu > 150$) by inverting Eq. (3) with $k$ replaced by $k_s$.
- Transition curves are collapsed onto deviation coordinates $2\log(3.7 d / k_s) - 1/\sqrt{\lambda}$ versus $\log(\rho V_* k_s / \mu)$ (Fig. 10, p. 379, PDF p. 14; smooth law becomes a sloping line, rough law becomes the horizontal line at $0$).
- To examine the onset of transition, the deviation is recomputed using the maximum grain diameter $k_m$ in **both** axes: $2\log(3.7 d / k_m) - \sqrt{\rho U^2 / (8\tau)}$ versus $\log(\rho V_* k_m / \mu)$ (Fig. 11, p. 380, PDF p. 15).
- In the auxiliary settling test, drag stress was estimated as half the effective weight of a grain divided by $\pi k^2 / 4$ (p. 371, PDF p. 6).

### Key equation cards

| Eq. (p. / PDF p.) | Formula & symbol meaning | Dimensions / units | Assumptions and valid range | Limits / singularities |
|---|---|---|---|---|
| Unnumbered (p. 367 / p. 2) | $h = \lambda \frac{l U^2}{2gd}$, $V_* = \sqrt{\tau_0/\rho}$; $h$ head loss, $l$ length, $\lambda = 8\tau_0/(\rho U^2)$ Darcy factor | $h, l, d$: L; $U, V_*$: L/T; $\lambda$: `–` | Steady fully developed turbulent pipe flow, incompressible | $\lambda \to 0$ unphysical |
| (1) (p. 367 / p. 2) | $\frac{1}{\sqrt{\lambda}} = 2\log\left(\frac{\rho U d}{\mu}\sqrt{\lambda}\right) - 0.8$; Kármán–Prandtl smooth law | All dimensionless ($\mathrm{Re} = \rho U d/\mu$) | Hydraulically smooth ($\rho V_* k/\mu < 4$); constants "2" and "0.8" experimental | Implicit in $\lambda$; valid for turbulent $\mathrm{Re} \gtrsim 3\times 10^3$ |
| (2) (p. 367 / p. 2; rewritten p. 373 / p. 8) | $\frac{\tau_0}{\rho U^2} = \frac{1}{8}\left(2\log 1.13\frac{\rho V_* d}{\mu}\right)^{-2}$ (p. 373 puts $8$ on LHS) | Dimensionless | Smooth law; $\sqrt{8}\cdot 10^{-0.4} \approx 1.126 \approx 1.13$ | Pole when $1.13\,\rho V_* d/\mu = 1$ (outside turbulent regime) |
| (3) (p. 368 / p. 3; p. 375 / p. 10) | $\frac{\tau_0}{\rho U^2} = \frac{1}{8}\left(2\log\frac{3.7 d}{k}\right)^{-2}$ (with $k_s$ on p. 375) | Dimensionless ($d, k, k_s$: L) | Fully rough square law ($\rho V_* k/\mu > 60$ for uniform sand); viscosity independent | Pole at $3.7d/k = 1$; unphysical for $k \gtrsim d$ |
| (4) (p. 368 / p. 3) | $\frac{\tau_0}{\rho U^2} = \frac{1}{8}\left(2\log\frac{0.113 d}{y_1}\right)^{-2}$; generalized wall-shift form | Dimensionless ($d, y_1$: L) | From integrating $du/dy$ with $y_1/r \ll 1$; $0.225 r = 0.1125 d \approx 0.113 d$ | Pole at $y_1 = 0.113 d$ |
| Unnumbered (p. 368 / p. 3) | $\frac{du}{dy} = \frac{2.5}{y}\sqrt{\frac{\tau_0}{\rho}}$ integrated from $y=y_1$ ($u=0$) to $y=0.225 r$ ($u=U$) | $u$: L/T; $y, r$: L | Logarithmic overlap layer; $2.5 \approx 1/\kappa$ ($\kappa \approx 0.40$) | Singular as $y \to 0$ (cut off at $y_1$) |
| Unnumbered (pp. 368–369 / pp. 3–4) | $y_1 = \frac{k}{33}$ (rough); $y_1 = 0.1\frac{\mu}{\rho V_*}$ (smooth); $\frac{\rho V_* y_1}{\mu} = \phi_1\!\left(\frac{\rho V_* k}{\mu}\right)$ | $y_1, k$: L; $\rho V_* y_1/\mu$: `–` | Matches Eq. (3) ($0.1125\times 33 = 3.71$) and Eq. (2) ($0.1125/0.1 = 1.125$) | Differs slightly from velocity-profile intercepts (footnote $\dagger$, p. 369) |
| (4a) (p. 369 / p. 4) | $\sqrt{\frac{\rho U^2}{8\tau_0}} - 2\log\frac{r}{k} = \phi\!\left(\frac{\rho V_* k}{\mu}\right)$, giving $\frac{y_1}{k} = \phi_2\!\left(\frac{\rho V_* k}{\mu}\right)$ | Dimensionless | Prandtl transition form; via Eq. (4), LHS equals $2\log\frac{0.225 k}{y_1}$ | Universal only for geometrically similar roughness |

## Results

- **Auxiliary eddy-shedding check (p. 371, PDF p. 6):** Sand grains falling in still water exhibited square-law drag only for grain diameter $> 0.5\text{ mm}$ at fall speed $\approx 5\text{ cm/s}$, yielding $\rho V_* k / \mu = 14$ `[reported]` (compared with Nikuradse's interpretation that a few grains shed eddies at $\rho V_* k / \mu = 4$ and roughly half at $\approx 10$, p. 370 `[reported]`).
- **Qualitative behavior of friction curves (Figs. 6–7, pp. 373–375, PDF pp. 8–10):**
  - *Surface I (uniform fine sand):* indistinguishable from smooth near $\mathrm{Re} \approx 6{,}000$ `[reported]`; transition dip reaches minimum $\lambda = 0.0285$ at $\mathrm{Re} = 22{,}800$ `[reported, Table II]`; transition to rough law completes at $\mathrm{Re} = 100{,}000$ `[reported]`.
  - *Surface II (fine sand + large grains on $\approx 2\%$–$2.5\%$ area):* resistance rises by $\approx 12\%$ at high speeds and by $\approx 20\%$ at $\mathrm{Re} = 10{,}000$ relative to Surface I `[reported]`; transition extends across the entire turbulent range up to $\mathrm{Re} = 100{,}000$ `[reported]`.
  - *Series 2 (Surfaces III, IV, V) below $\mathrm{Re} = 20{,}000$:* test points collapse onto a single curve independent of fine-sand coverage (Fig. 7) `[reported]`. The onset Reynolds number for fine-grain drag is $> 3\times$ higher when large grains are present than when absent (shielding effect, p. 375 `[reported]`).
  - *Surface V ($95\%$ smooth area, $80\%$ smooth perimeter, $5\%$ large grains):* sole surface showing no rising transition dip; attains constant square-law resistance at high speed ($\lambda = 0.034$, $k_s/k = 0.11$ `[reported, Table I]`), matching Schlichting's (1936) spaced cup-head rivet experiments (Fig. 9, p. 376 `[reported]`). Over much of its transition zone, $\lambda(\mathrm{Re})$ runs nearly parallel to the smooth law (Fig. 7) `[reported]`.
- **Nozzle calibration (Fig. 4, p. 372, PDF p. 7):** Discharge coefficient $U / \sqrt{(2/\rho)(P - P_0)}$ rises monotonically from $\approx 0.94$ at $\mathrm{Re} \approx 5\times 10^3$ to $\approx 0.99$ at $\mathrm{Re} \approx 6\times 10^4$ `[visual estimate from Fig. 4]`, with stated accuracy "probably correct within 1 %" `[reported]`.
- **High-speed equivalent sand roughness (Table I, p. 376, PDF p. 11; heading states $\rho V_* k / \mu > 150$, see Remarks):** All values `[reported]`.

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

- **Deviation coordinates and transition length (Figs. 10–11, pp. 378–381, PDF pp. 13–16):**
  - Plotting against $\rho V_* k_s / \mu$ (Fig. 10) yields a systematic family showing progressively shallower transition dips from Surface I ($\approx -0.70$ `[reported, Table II]`) to Surface V (no dip). Nikuradse's uniform sand curve is noticeably flatter (minimum $\approx -0.42$ `[visual estimate from Fig. 10]`) than Surface I. Surface V matches Heywood's (1924) $2\text{ in.}$ galvanized pipe curve across the transition zone `[reported]`.
  - Plotting $2\log(3.7d/k_m) - \sqrt{\rho U^2/(8\tau)}$ against $\log(\rho V_* k_m / \mu)$ (Fig. 11) collapses the start of transition for all surfaces onto a common origin on the smooth curve at $\rho V_* k_m / \mu \approx 5$ `[reported]`, giving a transition range for Surface V between six and seven times longer than that for uniform Surface I (p. 381 `[reported]`). High-speed plateaus visually read from Fig. 11 lie near $0$ (I), $-1.65$ (III), $-1.85$ (II), $-1.95$ (IV), and $-2.40$ (V) `[visual estimate from Fig. 11]`; both axes imply a larger plotting parameter $k_m \approx 0.62\text{ cm}$ for Surfaces II–V than the stated $0.35\text{ cm}$ (see Remarks).
- **Representative experimental data (Table II, pp. 377–378, PDF pp. 12–13; 10 typical points per surface out of $>200$ total):** All values `[reported]` unless noted.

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

*\*`[unverified/ambiguous]` Misprint in original Table II (p. 378, PDF p. 13); recalculation yields $\lambda \approx 0.0397$ `[derived]`; see Remarks.*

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
| Reynolds number | $\rho U d / \mu$ (also $R$, $\mathrm{Re}$) | $3{,}360$–$136{,}000$ (Table II) | – | $N_{\mathrm{Re}}$, $N_{\mathrm{Re},ns}$ | Air flow |
| Fine sand diameter | $k$ | $0.035$ | cm | $\varepsilon$ | Uniform layer, Surface I (Aylesford sand) |
| Large sand diameter | $k_m$ | $0.35$ | cm | – | $10\times$ fine grain size |
| Equivalent sand size | $k_s$ | $0.038$–$0.093$ | cm | $\varepsilon$ | Surfaces I–V, Table I |
| Roughness Reynolds number | $\rho V_* k / \mu$ | $4$–$60$ (Nikuradse); $>150$ (Table I) | – | – | Smooth $< 4$, fully rough $> 60$ |
| Transition onset (largest grain) | $\rho V_* k_m / \mu$ | $\approx 5$ | – | – | Common origin in Fig. 11 |
| Rough-law wall shift | $y_1 / k$ | $1/33$ | – | – | Yields constant $3.71 \approx 3.7$ in Eq. (3) |
| Smooth-law wall shift | $\rho V_* y_1 / \mu$ | $0.1$ | – | – | Yields constant $1.125 \approx 1.13$ in Eq. (2) |

- **Notation and normalization conflicts:**
  - $\lambda$: denotes Darcy friction factor ($8\tau_0/(\rho U^2)$) here, whereas in `BeggsBrill_statement.tex` and `glossary.md` $\lambda$ is reserved for `no-slip liquid holdup` (расходная доля жидкости), and in `Schulkes1999` $\lambda$ is radial-inflow momentum fraction. Use $f_D$ (or $f_{ns}$) when transferring results into `InjectorGPN` docs.
  - $k$: denotes sand-grain roughness height here, whereas in `InjectorGPN` (`models-and-notation.md`, `glossary.md`) $k$ denotes rock permeability. Use $\varepsilon$ (or $k_s$ explicitly qualified as roughness) in project texts.
  - $P$: denotes static air pressure in Figs. 3–4 (p. 372), whereas in Fig. 9 (p. 376) $P$ denotes spacing between roughness protuberances.
  - $r$: denotes pipe inner radius ($d/2$) here, whereas in `InjectorGPN` $r$ is the radial coordinate on the conjugate grid.
  - $R$: denotes Reynolds number on p. 375 (PDF p. 10), whereas in `GasProducer` $R$ is the specific gas constant.

## Remarks

1. **Physical mechanism of transition and shielding:** The authors attribute the gradual transition of non-uniform surfaces to progressive onset of eddy shedding from grains of different sizes (largest grains trigger transition near $\rho V_* k_m / \mu \approx 5$), combined with wake shielding of smaller closely packed grains by isolated large protuberances. Surface V's independence of viscosity over $95\%$ smooth area implies rapid fanwise wake spreading behind isolated grains (p. 375, PDF p. 10). Curves running nearly parallel to the smooth law do not uniquely indicate "wall waviness" (Hopf 1923), because isolated non-uniform roughness reproduces the same behavior (p. 381, PDF p. 16).
2. **Model-reduction limits and scope:** The paper provides no closed-form transition equation (the composite implicit formula is introduced later in Colebrook 1939, Eq. (12)). All runs use a single pipe diameter ($5.35\text{ cm}$), air flow treated as incompressible, and bimodal sand roughness rather than commercial pipe deposits or multiphase flow. In addition, nozzle calibration assumes Eq. (2) holds exactly for Surface 0, coupling all measured $\lambda$ values to the smooth-pipe baseline ($\approx 1\%$ accuracy stated, p. 372).
3. **Internal consistency and anomalies (verified visually against scanned PDF pages):**
   - *Table II, Roughness IV, $\mathrm{Re} = 91{,}200$ (p. 378, PDF p. 13):* prints $\lambda = 0.0345$, contradicting neighboring rows ($0.0381$ at $66{,}500$; $0.0402$ at $110{,}000$) and the reported derived columns ($\log(\rho V_* k_s/\mu) = 1.902$ and deviation $-0.07$). Direct recalculation at $r/k_s = 40.3$ yields $\log = 1.871$ and deviation $-0.435$ for $\lambda = 0.0345$, whereas $\lambda = 0.0397$ reproduces $\log = 1.9015 \approx 1.902$ and deviation $-0.0698 \approx -0.070$ `[derived]`.
   - *p. 378 (PDF p. 13), bottom line:* prints $\rho V_* k_m / \nu = 5$ (kinematic viscosity $\nu$ instead of dynamic viscosity $\mu$); dimensionally the denominator must be $\mu$.
   - *Table I heading `> 150` vs Table II maxima (pp. 376–378):* Table I states $\rho V_* k / \mu > 150$, yet in Table II the maximum $\rho V_* k_s / \mu$ values are $84.0$ (I), $122.5$ (II), $170.0$ (III), $113.0$ (IV), and $59.7$ (V) `[derived]`. By contrast, $\rho V_* k_m / \mu$ reaches $549.5$–$639.7$ for Surfaces II–V (while uniform fine sand Surface I reaches only $\rho V_* k / \mu = 61.2$, barely above Nikuradse's $60$) `[derived]`.
   - *Fig. 11 ordinate definition and $k_m$ normalization discrepancy (p. 380, PDF p. 15):* Fig. 11 uses $k_m$ (not $k_s$) on the vertical axis, $2\log(3.7d/k_m) - \sqrt{\rho U^2/(8\tau)}$. On this plot, Surface I's plateau lies at $\approx 0$ `[visual estimate from Fig. 11]`, matching $k_m = k_s = 0.048\text{ cm}$ (calculated $+0.025$ `[derived]`) rather than physical grain size $k = 0.035\text{ cm}$ (calculated $+0.299$ `[derived]`). For Surfaces II–V, evaluating both axes at $k_m = 0.35\text{ cm}$ gives Table II maximum abscissa $\log(\rho V_* k_m/\mu) = 2.74$–$2.81$ and plateaus $-1.11$ (III), $-1.35$ (II), $-1.43$ (IV), $-1.92$ (V) `[derived]`, whereas Fig. 11 plots the Table II endpoints at $\log \approx 2.98$–$3.05$ and plateaus near $-1.65$ (III), $-1.85$ (II), $-1.95$ (IV), $-2.40$ (V) `[visual estimate from Fig. 11]`. Both axes simultaneously match a single constant $k_m \approx 0.62\text{ cm}$ (e.g., for Surface II Table II endpoints: $\log = 1.50, y = -1.60$ and $\log = 3.01, y = -1.84$; for Surface V max: $\log = 2.98, y = -2.41$ `[derived]`) – roughly $1.78\times$ the stated $0.35\text{ cm}$ physical diameter `[unverified/ambiguous]` (the paper does not report whether $0.62\text{ cm}$ reflects an equivalent sand factor applied to the large grains or a different physical dimension).
   - *p. 373 text vs Table I (p. 376):* large-grain area coverage for Roughness II is written "approximately $2\%$" in text and "$2\tfrac{1}{2}\%$" in Table I.
   - *Nominal diameter vs Tables I–II:* Table II ratios ($r/k_s = 55, 36.3, 28.5, 40.3, 69.6$) multiplied by $k_s$ imply effective radius $r_{\mathrm{eff}} = 2.640$–$2.660\text{ cm}$ ($d_{\mathrm{eff}} = 5.280$–$5.320\text{ cm}$), slightly below nominal $d = 5.35\text{ cm}$ `[derived]`. Inverting Eq. (3) at $d = 5.35\text{ cm}$ against Table I $\lambda$ yields slightly larger $k_s$ values than printed: I $0.0494$ (vs $0.048$), II $0.0743$ (vs $0.073$), III $0.0978$ (vs $0.093$, implying $d_{\mathrm{eff}} = 5.089\text{ cm}$), IV $0.0672$ (vs $0.066$), V $0.0385$ (vs $0.038$) `[derived]`.
   - *Table I Surface I ratio:* $0.048 / 0.035 = 1.371$, printed as $1.36$ `[derived]`.
   - *Eq. (2) algebraic rewrite (p. 373, PDF p. 8):* moves the factor $8$ from the RHS denominator of p. 367 Eq. (2) to the LHS numerator; algebraically equivalent.
   - *Smooth-regime limit across papers:* here Nikuradse's smooth upper bound is cited as $\rho V_* k / \mu = 4$ (pp. 367, 368, 370), whereas Colebrook (1939, p. 135) cites $3$.
   - *OCR note:* Adobe Acrobat Paper Capture omitted unnumbered displayed equations on pp. 368–369 from `text.txt` and missed Tables I and Figs. 1–11 captions in `inventory.md`; all values, formulas, and captions were verified visually from `page_image` (`MediaResolution: "high"`).
4. **Missing data / reproducibility for `VAL-*`:**
   - No raw ambient air temperature, static pressure, humidity, density $\rho$, or dynamic viscosity $\mu$ reported for any run; no check of Mach number or pressure drop ratio $(P_1 - P_2)/P_1$ for compressibility effects.
   - Only 50 representative points printed (10 per surface in Table II) out of $>200$ recorded points plotted in Figs. 6–7 and 10–11 (p. 381); Smooth-pipe (Surface 0) raw runs are omitted entirely.
   - No quantitative uncertainty budget for pressure taps, nozzle differential pressure, pipe diameter variation along the split seam, or repeat-run scatter (only qualitative "probably correct within 1 %" and "negligible").
   - Exact nozzle throat diameter, geometry of the diffusing baffle, bituminous/Chatterton's coating thickness, and exact dimensional layout (pitch/spacing) of the Roughness IV diamond patchwork and large grains on Surfaces II–V are not tabulated.
   - Therefore `val_ready: partial`: Table II supports qualitative/monotonicity checks and verification against smooth/rough transition behavior (excluding Roughness IV $\mathrm{Re} = 91{,}200$ unless corrected), but not strict uncertainty-bounded primary-fluid benchmark validation.

## Coverage

| Element | Range / list in PDF | Status | Reason / note |
|---|---|---|---|
| Sections | Cover (PDF p. 1), body text (pp. 367–381, PDF pp. 2–16), Summary (p. 381) | `covered` | All 16 pages visually read at high resolution |
| Equations | Eqs. (1), (2), (3), (4), (4a); unnumbered $h$, $V_*$, $\rho V_* k/\mu$ bounds, $du/dy$, $y_1$ limits, $\phi_1$, $\phi_2$, Eq. (2) rewrite (p. 373), Eq. (3) with $k_s$ (p. 375) | `covered` | All included in Key equation cards table |
| Tables | Table I (p. 376, PDF p. 11), Table II (pp. 377–378, PDF pp. 12–13; Surfaces I–V) | `covered` | All 9 rows of Table I and all 50 rows of Table II verified against page images and Python-checked |
| Figures | Figs. 1–11 plus inset 5a (pp. 370–380, PDF pp. 5–15) | `covered` | Visually verified; Figs. 6, 7, 10, 11 inspected despite 90° page rotation |
| Appendix | None in PDF | `skipped` | Absent in source |
| Nomenclature | Inline definitions (pp. 367–369, 376, 378) | `covered` | Mapped in `## Model Parameters` and `Notation and normalization conflicts` |
| References | 6 entries (p. 381, PDF p. 16) | `covered` | All 6 linked via `## References` (short notes already exist) |

## Excluded references

- Kármán–Prandtl theory (p. 367) – `no context / standard theory` (no separate entry in References).
- J. R. Freeman (footnote $\ddagger$, p. 369) – `no separate reference` (quoted via `[[Mills 1923 – flow of water in pipes]]`).

## Relevance to Project

- **Experimental foundation for Colebrook (1939) (`DEBT-010`, `DEBT-012`, `FEAT-011`):** This paper provides the physical justification and experimental transition data (especially Surface V, plotted alongside Eq. (12) in Colebrook 1939, Fig. 1) for adopting a monotonic transition friction law in commercial pipes and wellbore tubing (`BeggsBrill_statement.tex`, Section 3.5), rather than Nikuradse's uniform-sand curve.
- **Validation awareness:** Table II supplies 50 tabulated points across five roughness regimes for qualitative transition checks, keeping in mind the misprinted row in Roughness IV ($\mathrm{Re} = 91{,}200$), the Fig. 11 ordinate discrepancy noted above, and the bimodal sand geometry.
- **Relation to Project Priorities/Tasks:**
  - Направление 5 (`plans-2027`, многофазное течение в стволе, `DEBT-010`, `DEBT-012`, `FEAT-011`): подтверждает – экспериментально обосновывает монотонный характер переходной области сопротивления для неравномерной шероховатости (труба V), положенный затем в основу неявной формулы Колбрука–Уайта в `BeggsBrill_statement.tex` (раздел 3.5), и даёт 50 табличных точек (табл. II, с учётом опечатки $\lambda = 0.0345$ при $\mathrm{Re} = 91\,200$ для Roughness IV).
  - Направление 3 (контроли скважин, трение в стволе и формула Адамова, `AdamovPressureFactory`): уточняет – показывает, что для коммерческих труб с неравномерной шероховатостью рабочий диапазон часто целиком лежит в переходной зоне, а не в чисто квадратичном законе (аргумент против постоянной константы `friction_factor`).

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
