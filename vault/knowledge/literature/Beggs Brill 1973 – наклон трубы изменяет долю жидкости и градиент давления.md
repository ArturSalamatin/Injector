---
author: "H. Dale Beggs, James P. Brill"
year: 1973
title: "A Study of Two-Phase Flow in Inclined Pipes"
journal: "Journal of Petroleum Technology"
volume: "25"
issue: "5"
pages: "607–617"
article: "SPE 4007 (Transactions vol. 255)"
doi: "10.2118/4007-PA"
tags: [literature, двухфазное-течение, трубопроводы]
date: 2026-12-24
bibkey: BeggsBrill1973
source_type: [experiment, correlation]
depth: full
val_ready: partial
status: расширенная
chapters: [5, 1]
read: 1–11 of 11
source: "refs/beggs1973.pdf"
---

# Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления

**Beggs H. D., Brill J. P.** A Study of Two-Phase Flow in Inclined Pipes. *Journal of Petroleum Technology*, May 1973, pp. 607–617. Paper SPE 4007 (Transactions vol. 255, presented at SPE-AIME 47th Annual Fall Meeting, San Antonio, Tex., Oct. 8–11, 1972). DOI: 10.2118/4007-PA.

Empirical correlations for liquid holdup and two-phase Darcy friction factor in inclined smooth pipes at angles from $-90^\circ$ to $+90^\circ$, fitted to 584 air–water experiments and combined with a steady-state mechanical energy balance.

## Problem

The study determines how pipe inclination angle affects liquid holdup $H_L$ and total pressure gradient $-dp/dZ$ during steady, concurrent gas–liquid two-phase flow in circular pipes, targeting hilly-terrain pipelines and inclined or directional wells (pp. 607–608).

- **Governing mechanical balance (Appendix, pp. 616–617):** steady-state differential energy balance for $1\,\mathrm{lb_m}$ of mixture with no external work (Eq. A-1), split into elevation, acceleration, and frictional components (Eq. A-4):

$$
-\frac{dp}{dZ} = \left(\frac{\partial p}{\partial Z}\right)_{\mathrm{el}} + \left(\frac{\partial p}{\partial Z}\right)_{\mathrm{acc}} + \left(\frac{\partial p}{\partial Z}\right)_f.
$$

- **Test rig and instrumentation (pp. 609–610, Fig. 1):** transparent acrylic pipes of $90\,\mathrm{ft}$ total length (two $45\,\mathrm{ft}$ sections hinged at the center and joined by a flexible pipe of the same ID), mounted on an aluminum frame hoisted by an electric winch over a $50\,\mathrm{ft}$ derrick. Air was supplied by a Clark Model HO-6-4C four-stage reciprocating compressor ($150\,\mathrm{Mscf/D}$ at $3500\,\mathrm{psig}$) with a $20\,\mathrm{cu\,ft}$ volume tank (blown down through a regulator for high gas rates) and metered by an orifice meter with a Camco flow computer (calibrated with water manometer and dead-weight tester). Water was stored in a $100\,\mathrm{cu\,ft}$ tank with a heat exchanger (equalizing gas and liquid temperatures), pumped by a Pacific centrifugal pump ($60\,\mathrm{gal/min}$ at $95\,\mathrm{psig}$), and metered by a Foxboro magnetic flowmeter ($0\text{–}30$ and $0\text{–}100\,\mathrm{gal/min}$ ranges) plus Brooks rotameters ($0\text{–}1$ and $0\text{–}5\,\mathrm{gal/min}$). Holdup was trapped by five full-opening Ramcon pneumatically actuated ball valves (two uphill, two downhill, one bypass) actuated by a single switch. Pressure taps $P_1\text{–}P_4$ connected through plastic tubing and small liquid-knockout separators to variable-reluctance Pace pressure transducers (diaphragms $0\text{–}1\,\mathrm{psi}$ and $0\text{–}50\,\mathrm{psi}$) recorded on strip charts; absolute pressure was measured at $P_1$, and differential pressures across $P_1\text{–}P_2$, $P_2\text{–}P_3$, $P_3\text{–}P_4$, and $P_1\text{–}P_4$.
- **Fixed conditions within each run (pp. 609–610):** air–water working fluids; smooth transparent acrylic pipe; temperature equalized in heat exchanger and recorded at both ends of the test section; steady-state flow established before logging pressures; holdup valve trapping repeated at least 10 times and averaged (~45 min per test); tests repeated on $1.5\,\mathrm{in.}$ pipe at the same mass flux rates used for $1\,\mathrm{in.}$ pipe.
- **Between-run parameter matrix (584 runs total, pp. 609, 615):** pipe ID $d = 1$ and $1.5\,\mathrm{in.}$ ($25.4$ and $38.1\,\mathrm{mm}$ [derived]); gas rate $0\text{–}300\,\mathrm{Mscf/D}$; liquid rate $0\text{–}30\,\mathrm{gal/min}$; mean system pressure $p = 35\text{–}95\,\mathrm{psia}$; measured liquid holdup $H_L = 0\text{–}0.870$; measured pressure gradient $0\text{–}0.800\,\mathrm{psi/ft}$; 19 inclination angles $\theta \in \{0^\circ, \pm 5^\circ, \pm 10^\circ, \pm 15^\circ, \pm 20^\circ, \pm 35^\circ, \pm 55^\circ, \pm 75^\circ, \pm 85^\circ, \pm 90^\circ\}$ ($58$ horizontal, $263$ uphill, $263$ downhill runs in Table 2).
- **Explicit assumptions (stated by authors):**
  1. Steady-state flow, no external work done on or by the fluid (p. 616, Eq. A-1).
  2. Sufficient entrance length upstream of the test section to eliminate entrance effects (p. 609).
  3. Acceleration contribution from liquid expansion neglected relative to gas expansion: $d(G_L/\rho_L)/dZ \ll d(G_g/\rho_g)/dZ$ (p. 617).
  4. Change in gas mass flux neglected relative to change in gas density: $(1/\rho_g)dG_g/dZ \ll (G_g/\rho_g^2)d\rho_g/dZ$ (p. 617).
  5. Axial variations of molecular weight $M$, compressibility factor $z_g$, and absolute temperature $T$ neglected relative to pressure change in $d\rho_g/dZ$: $(1/M)dM/dZ - (1/z_g)dz_g/dZ - (1/T)dT/dZ \ll (1/p)dp/dZ$ (p. 617, Eq. A-9 to A-10).
  6. Horizontal flow-pattern classification (segregated, intermittent, distributed) used solely to select correlation equations, not to guarantee actual inclined flow structure (p. 612).
  7. In-situ mixture density $\rho_{tp}$ used for elevation and acceleration terms; no-slip density $\rho_{ns}$ used for wall friction loss (pp. 616–617).
- **Implicit assumptions (unstated):**
  1. Isothermal two-phase mixture along the test section (no energy balance, Joule–Thomson effect, or friction heating equation; temperature enters only parametrically via fluid properties, p. 614).
  2. Hydraulically smooth pipe wall in Eq. (13) with no relative roughness $\varepsilon/d$ parameter (p. 613).
  3. No interfacial mass transfer (flashing/condensation/dissolution) between gas and liquid (implied by neglecting $dG_g/dZ$ and $dG_L/dZ$).
  4. Air–water surface tension, viscosity, and density variations are masked because only one fluid pair was tested and both phases were turbulent in all runs (p. 611 explicitly notes the turbulence/two-fluid masking, though extrapolating $N_{Lv}$ without $\mu_L$ or $\rho_g$ effects remains implicit).
  5. Single uniform pipe diameter per segment; no local-loss terms (valves, fittings, perforations, or hinges).
  6. Equal accuracy of Eq. (11) across $\theta \in [-90^\circ, +90^\circ]$ using a fixed period factor $\gamma = 1.8$ (so $\phi = 1.8\theta$ peaks at $\theta = \pm 50^\circ$, where $\sin(\pm 90^\circ) = \pm 1$).
  7. No explicit non-negativity constraint $C \ge 0$ is stated anywhere in the 1973 text (later implementations add it).

## Method

Liquid holdup $H_L = V_L/V$ (p. 617) differs from the no-slip input liquid content $\lambda = q_L/(q_L + q_g)$ (p. 616) because of phase slippage. Stepwise multiple linear regression selected $\lambda$ and Froude number $N_{FR}$ for horizontal holdup $H_L(0)$ (excluding $N_{Lv}, N_{gv}, N_D, N_{Re}, p/p_a, q_g/q_L$ as statistically insignificant, p. 611). Inclined holdup is normalized as $\psi = H_L(\theta)/H_L(0)$ and fitted with a cubic sine polynomial in $\phi = 1.8\theta$. Because the correction factor $C$ depended on flow pattern (and was zero for uphill distributed flow), separate horizontal holdup and $C_+$ regressions were fitted for three horizontal regimes from Dukler et al. (Ref. 3), while a single $C_-$ equation covered all downhill runs.

Two-phase friction factor $f_{tp}$ was back-calculated from Eq. (1), normalized by the smooth-pipe no-slip Darcy factor $f_{ns}$, and correlated solely against $y = \lambda/[H_L(\theta)]^2$ after attempts to incorporate $H_L$ into Reynolds number failed (p. 613).

Pressure traverses (p. 614) proceed either by marching distance increments $\Delta Z$ for chosen pressure decrements $\Delta p$ with properties evaluated at average segment $(p, T)$ (Eq. 17; iterative when $T$ and $z_g$ vary with distance), or by integrating $(dZ/dp)\,dp$ for isothermal constant-angle segments (Eq. 18).

### Key Equation Cards

Original paper uses oilfield units with $g_c$; SI form drops $g_c$.

| Eq. (p.) | Formula / description | Symbol meaning & dimensions / units | Assumptions and valid range | Limits / singularities |
|---|---|---|---|---|
| (1), (A-15) (pp. 608, 617) | $-\frac{dp}{dZ} = \frac{\frac{g}{g_c}\sin\theta\,\rho_{tp} + \frac{f_{tp} G_m v_m}{2 g_c d}}{1 - \rho_{tp} v_m v_{sg}/(g_c p)}$ | $p$: abs. pressure; $Z$: axial distance; $\theta$: angle from horizontal ($\theta > 0$ uphill); $\rho_{tp} = \rho_L H_L + \rho_g(1-H_L)$; $G_m = G_L + G_g = \rho_{ns} v_m$; $v_m = v_{sL} + v_{sg}$; $d$: ID; $f_{tp}$: Darcy friction factor; $g_c$: unit conversion factor | Steady flow, Eqs. (A-1)–(A-14) assumptions; acceleration denominator $< 1$ | Reduces to single-phase as $H_L \to 1$ or $0$; sonic choking singularity as $\rho_{tp} v_m v_{sg}/(g_c p) \to 1$ |
| (2) (p. 611) | $\psi = H_L(\theta)/H_L(0)$ | $\psi$: dimensionless inclination correction factor | Requires $H_L(0) > 0$ | Undefined at $H_L(0) = 0$ (pure gas) |
| (3) (p. 611) | $H_L(0) = A \lambda^\alpha N_{FR}^\beta$ | Preliminary regime-independent fit (values of $A, \alpha, \beta$ not reported) | Air–water horizontal runs; turbulent phases | Superseded by Eqs. (19)–(21) because poor at low $H_L$ |
| (4) (p. 611) | $\psi = \sum_{i=0}^{n} B_i \sin^i(\gamma\theta)$ | General least-squares sine polynomial; $\gamma$: angle multiplier | Empirical shape with extrema near $\theta = \pm 50^\circ$ | Reduced to Eq. (5) |
| (5) (p. 611) | $\psi = 1 + C(\sin\phi - \frac{1}{3}\sin^3\phi)$, $\phi = 1.8\theta$ | $\phi$ in degrees (i.e., $1.8 \cdot 50^\circ = 90^\circ$); intermediate form uses $B_1, B_3$ | $\psi(0) = 1$; extrema at $\phi = \pm 90^\circ$ ($\theta = \pm 50^\circ$) where $\sin\phi - \frac{1}{3}\sin^3\phi = \pm\frac{2}{3}$ | $\psi(\pm 50^\circ) = 1 \pm \frac{2}{3}C$ (hence factor $1.5 = 3/2$ in Eqs. 6–7) |
| (6)–(7) (p. 611) | $C_+ = (\psi_{\max} - 1)1.5$, $C_- = (1 - \psi_{\min})1.5$ | Definition of empirical uphill/downhill amplitudes from curves | Measured extrema near $\pm 50^\circ$ | Matches Eq. (5) at $\phi = \pm 90^\circ$ |
| Unnumbered (p. 612) | $C = (1-\lambda)\ln(D \lambda^\delta N_{FR}^\varepsilon N_{Lv}^\zeta)$ | General regression form for $C_+$ and $C_-$; $D, \delta, \varepsilon, \zeta$: fitted constants | Missing Eq. (8) label between (7) and (9) | $\lambda \to 1 \Rightarrow C \to 0$; $\lambda \to 0^+ \Rightarrow \ln$ diverges |
| (9)–(10) (pp. 612–613) | $L_1 = \exp(-4.62 - 3.757X - 0.481X^2 - 0.0207X^3)$; $L_2 = \exp(1.061 - 4.602X - 1.609X^2 - 0.179X^3 + 0.635\times 10^{-3}X^5)$ | $X = \ln\lambda$ (dimensionless); $N_{FR} < L_1$: segregated; $N_{FR} > L_1, L_2$: distributed; $L_1 < N_{FR} < L_2$: intermittent | Fitted to Fig. 6 log–log map | Strict inequalities leave $N_{FR} = L_1, L_2$ undefined; $\lambda \to 0^+$ diverges; $L_1 = L_2$ crosses 3 times (see Remarks) |
| (11) (p. 613) | $H_L(\theta) = H_L(0)\{1 + C[\sin(1.8\theta) - \frac{1}{3}\sin^3(1.8\theta)]\}$ | Angle $\theta$ in degrees (convert to radians in trig functions) | Stated restrictions: $H_L(0) \ge \lambda$ and $0 \le H_L(\theta) \le 1$ (no $C \ge 0$ stated) | Piecewise slope jump at $\theta = 0^\circ$ when $C_+ \ne C_-$ |
| (12) (p. 613) | $f_{tp} = \left[\frac{dp}{dZ}\left(1 - \frac{\rho_{tp} v_m v_{sg}}{g_c p}\right) - \frac{g}{g_c}\sin\theta\,\rho_{tp}\right]\frac{2 g_c d}{G_m v_m}$ | Back-calculation of Darcy $f_{tp}$ from measured $dp/dZ$ | **Sign erratum in PDF:** should be $-dp/dZ$ to match Eq. (1) | Requires $G_m v_m > 0$ |
| (13) (p. 613) | $f_{ns} = \left[2\log_{10}\left(\frac{N_{Re\,ns}}{4.5223\log_{10} N_{Re\,ns} - 3.8215}\right)\right]^{-2}$ | Smooth-pipe Darcy friction factor (unreferenced explicit approximation) | Turbulent smooth pipe; agrees with Prandtl–Kármán within $-0.41\%$ at $Re=3\times 10^3$ and $\pm 0.08\%$ at $10^4\text{–}10^7$ [derived] | No roughness $\varepsilon/d$; log argument breaks down at very low $N_{Re\,ns}$ |
| (14) (p. 613) | $N_{Re\,ns} = \frac{[\rho_L\lambda + \rho_g(1-\lambda)] v_m d}{\mu_L\lambda + \mu_g(1-\lambda)} = \frac{G_m d}{\mu_L\lambda + \mu_g(1-\lambda)}$ | No-slip mixture Reynolds number (dimensionless) | Reduces to single-phase $Re$ at $\lambda = 0$ and $\lambda = 1$ | Linearly weighted $\mu_m = \mu_L\lambda + \mu_g(1-\lambda)$ |
| (15)–(16) (p. 613) | $\frac{f_{tp}}{f_{ns}} = e^S$, $y = \frac{\lambda}{[H_L(\theta)]^2}$, $S = \frac{\ln y}{-0.0523 + 3.182\ln y - 0.8725(\ln y)^2 + 0.01853(\ln y)^4}$; patch $S = \ln(2.2y - 1.2)$ for $1 < y < 1.2$ | $y, S$: dimensionless; $f_{tp}/f_{ns}$: two-phase friction multiplier | $y > 0$; patch removes pole inside $(1, 1.2)$ | **Pole #1:** $y \approx 1.01665$ (patched); **unmentioned pole #2:** $y \approx 2.629\times 10^{-4}$ ($\ln y \approx -8.2437$) [derived]; tiny jump at $y = 1.2$: $S_{\mathrm{main}} = 0.36547$ vs $S_{\mathrm{mid}} = 0.36464$ [derived]; as $y \to 0^+$, $S \to 0^-$ |
| (17) (p. 614) | $\Delta Z = \Delta p \left[\frac{1 - \bar{\rho}_{tp}\bar{v}_m\bar{v}_{sg}/(g_c\bar{p})}{(g/g_c)\sin\theta\,\bar{\rho}_{tp} + \bar{f}_{tp}\bar{G}_m\bar{v}_m/(2 g_c d)}\right]$ | Barred variables evaluated at average segment $(p, T)$; $\Delta p$: pressure decrement | Marching scheme; iterative if $T(Z), z_g$ vary | Denominator $= 0$ if downhill gravity cancels friction (pressure gradient zero) |
| (18) (p. 614) | $\Delta Z = \int_{p_1}^{p_2} \frac{dZ}{dp}\,dp$ | Graphical/numerical integration at constant $\theta$ and $T$ | Isothermal, constant-angle segment | Integrand diverges where $dp/dZ = 0$ |
| (19)–(21) (Table 1, p. 613) | $H_L(0) = a\lambda^b / N_{FR}^c$: Segregated $(0.98, 0.4846, 0.0868)$; Intermittent $(0.845, 0.5351, 0.0173)$; Distributed $(1.065, 0.5824, 0.0609)$ | $N_{FR} = v_m^2/(gd)$ (dimensionless) | Horizontal flow groups; subject to $H_L(0) \ge \lambda$ | Jump discontinuities across $L_1, L_2$; $H_L(0) \to \infty$ as $N_{FR} \to 0^+$ (clamped to $\le 1$) |
| (22)–(24) (Table 1, p. 613) | $C_+ = (1-\lambda)\ln\!\left[\frac{0.011 N_{Lv}^{3.539}}{\lambda^{3.768} N_{FR}^{1.614}}\right]$ (seg.); $(1-\lambda)\ln\!\left[\frac{2.96\lambda^{0.305} N_{FR}^{0.0978}}{N_{Lv}^{0.4473}}\right]$ (int.); $0$ (dist.) | $N_{Lv} = v_{sL}[\rho_L/(g\sigma)]^{0.25}$ (dimensionless) | Uphill flow ($\theta > 0$); $\sigma$: surface tension | $\ln$ argument can fall below $1$ (giving $C_+ < 0$); diverges as $\lambda \to 0^+$ or $N_{Lv} \to 0^+$ |
| (25) (Table 1, p. 613) | $C_- = (1-\lambda)\ln\!\left[\frac{4.7 N_{Lv}^{0.1244}}{\lambda^{0.3692} N_{FR}^{0.5056}}\right]$ | Same expression for all three horizontal groups | Downhill flow ($\theta < 0$) | Exponent on $N_{FR}$ verified as `0.5056` from high-DPI crop of Table 1 |
| (A-1)–(A-14) (pp. 616–617) | Differential mechanical energy balance, $dh = \sin\theta\,dZ$, $(\partial p/\partial Z)_f$, $(\partial p/\partial Z)_{\mathrm{acc}} = -\frac{\rho_{tp} v_m v_{sg}}{g_c p}\frac{dp}{dZ}$, $\rho_g = \frac{pM}{z_g RT}$, $(\partial p/\partial Z)_{\mathrm{el}} = \frac{g}{g_c}\rho_{tp}\sin\theta$ | Engineering gas law with compressibility $z_g$, gas constant $R$, molecular weight $M$ | Basis for Eq. (1); mixes total $d/dZ$ and partial $\partial/\partial Z$ notation | Drops $dG_g/dZ$, $dM/dZ$, $dz_g/dZ$, $dT/dZ$ |

**Calculation algorithm (p. 614, Steps 1–11):** compute fluid/flow quantities and dimensionless numbers at $(p, T)$ → compute $L_1, L_2$ (Eqs. 9–10) → classify horizontal pattern → compute $H_L(0)$ (Eqs. 19–21) → compute $C$ (Eqs. 22–25) → compute $\phi = 1.8\theta$ and $\psi$ (Eq. 5) → compute $H_L(\theta) = H_L(0)\psi$ and $\rho_{tp}$ → compute $f_{tp}/f_{ns}$ (Eq. 16) → compute $f_{ns}$ (Eq. 13 or Moody chart) → $f_{tp} = (f_{tp}/f_{ns})f_{ns}$ → compute $dp/dZ$ (Eq. 1).

## Results

- **Qualitative inclination behavior (Figs. 2–3, pp. 610–611, 615):** holdup $H_L$ and normalized correction $\psi$ vary non-monotonically with pipe angle, reaching a maximum near $+50^\circ$ and a minimum near $-50^\circ$ from horizontal (`[reported]`). Visual inspection of Fig. 2–3 (`[visual estimate from Figs. 2–3]`): for $\lambda = 0.010$, $H_L(0) \approx 0.115$, $H_L(+55^\circ) \approx 0.215$ ($\psi \approx 1.85$), and $H_L(-55^\circ) < 0.01$ ($\psi \approx 0.04$); for $\lambda = 0.156$, $H_L(0) \approx 0.255$, $H_L(+55^\circ) \approx 0.35$ ($\psi \approx 1.40$), and $H_L(-55^\circ) \approx 0.055$ ($\psi \approx 0.22$); for $\lambda = 0.264$, $H_L(0) \approx 0.225$, $H_L(+55^\circ) \approx 0.275$ ($\psi \approx 1.22$), and $H_L(-55^\circ) \approx 0.09$ ($\psi \approx 0.42$).
- **Flow-pattern transition observation (p. 611):** segregated flow was never observed at any angle greater than $+3^\circ$ from horizontal (`[reported]`). In downhill flow, segregated flow dominates until near-vertical angles transition to semiannular/annular flow where viscous wall drag slows the liquid film and increases $H_L$ (`[reported]`).
- **Directional well and hilly-terrain implications (pp. 614–615):** pressure gradient in a well inclined $15^\circ\text{–}20^\circ$ from vertical ($70^\circ\text{–}75^\circ$ from horizontal) can exceed that in a vertical well (`[reported]`). Pressure recovery occurs on downhill segments, though uphill and downhill hydrostatic contributions generally do not cancel because $H_L$ differs (`[reported]`).
- **Horizontal holdup discontinuities (Fig. 5, p. 612):** curves for $N_{FR} = 0.1$ and $N_{FR} = 0.5$ display sharp discontinuous breaks at the segregated–intermittent boundary (`[reported]`).
- **Statistical accuracy vs own database (Table 2, p. 615, `[reported]`):** percent error defined as $(\text{calculated} - \text{observed})/\text{observed} \times 100$ (p. 614); standard deviation computed with population denominator $N^2$ inside sqrt (p. 615). All weighted means below match Table 2 summary rows to $0.01\%$ (`[derived]`).

| Angle (deg) | $N$ | $H_L$ Avg. Error (%) | $H_L$ Std. Dev. (%) | $-dp/dZ$ Avg. Error (%) | $-dp/dZ$ Std. Dev. (%) |
|---:|---:|---:|---:|---:|---:|
| $0$ | 58 | $-0.87$ | $5.51$ | $+2.57$ | $6.03$ |
| $+5$ | 33 | $-1.46$ | $7.07$ | $+1.57$ | $6.52$ |
| $+10$ | 32 | $-0.34$ | $5.70$ | $+1.43$ | $5.84$ |
| $+15$ | 32 | $-0.14$ | $5.44$ | $+1.30$ | $6.27$ |
| $+20$ | 32 | $-0.95$ | $5.72$ | $+2.03$ | $6.64$ |
| $+35$ | 30 | $+0.63$ | $6.83$ | $+0.97$ | $6.92$ |
| $+55$ | 30 | $+0.78$ | $5.63$ | $+1.22$ | $5.50$ |
| $+75$ | 31 | $+0.83$ | $5.75$ | $+1.77$ | $7.59$ |
| $+85$ | 16 | $-0.12$ | $5.11$ | $+0.24$ | $6.32$ |
| $+90$ | 27 | $+0.18$ | $7.27$ | $+1.79$ | $5.96$ |
| **All uphill** | **263** | **$-0.09$** | **$6.19$** | **$+1.43$** | **$6.45$** |
| $-5$ | 33 | $+0.13$ | $7.45$ | $+1.98$ | $9.32$ |
| $-10$ | 32 | $-0.84$ | $8.90$ | $-1.51$ | $17.73$ |
| $-15$ | 32 | $+1.16$ | $8.09$ | $+0.57$ | $15.94$ |
| $-20$ | 32 | $+0.29$ | $7.17$ | $+1.47$ | $10.30$ |
| $-35$ | 30 | $-4.17$ | $10.59$ | $+2.95$ | $11.24$ |
| $-55$ | 30 | $-3.13$ | $13.57$ | $-1.83$ | $11.85$ |
| $-75$ | 31 | $-0.75$ | $9.13$ | $+0.05$ | $9.61$ |
| $-85$ | 16 | $-1.20$ | $6.68$ | $-0.39$ | $3.11$ |
| $-90$ | 27 | $+5.47$ | $11.23$ | $+0.44$ | $6.47$ |
| **All downhill** | **263** | **$-0.34$** | **$9.82$** | **$+0.47$** | **$11.89$** |
| **All tests** | **584** | **$-0.28$** | **$7.98$** | **$+1.11$** | **$9.30$** |

- **Note on peak scatter:** downhill pressure-gradient SD peaks at $-10^\circ$ ($17.73\%$) and $-15^\circ$ ($15.94\%$); downhill holdup bias and scatter peak at $-90^\circ$ ($+5.47\%$, SD $11.23\%$), $-55^\circ$ ($-3.13\%$, SD $13.57\%$), and $-35^\circ$ ($-4.17\%$, SD $10.59\%$) (`[reported]`). Note that Table 2 evaluates in-sample fit to the correlation's own air–water database, not independent oil/gas field validation.

- **Authors' conclusions (p. 615):** inclination definitely affects $H_L$ and pressure drop; $H_L$ peaks near $+50^\circ$ and reaches a minimum near $-50^\circ$; downhill pressure recovery exists and should be included in pipeline design; horizontal flow-pattern grouping improves $H_L(0)$ accuracy; $\lambda$ and $N_{FR}$ are primary correlating parameters; friction loss depends strongly on $H_L$; the correlation applies to $1$ and $1.5\,\mathrm{in.}$ smooth circular air–water pipes at all angles.

## Model Parameters

| Parameter | Symbol in paper | Value / range | Units (paper) | Project notation | Note |
|---|---|---|---|---|---|
| Pipe internal diameter | $d$ | $1,\;1.5$ | in. ($25.4,\;38.1\,\mathrm{mm}$) | $D$ (`tube_diameter`) | Smooth acrylic pipes |
| Test section length | – | $90$ ($2 \times 45$) | ft ($\approx 27.4\,\mathrm{m}$) | $L$ | Hinged at center |
| System pressure | $p$ | $35\text{–}95$ | psia | $P$ | Mean pressure; $p_a$ atmospheric |
| Gas flow rate | $q_g$ | $0\text{–}300$ | Mscf/D | $Q_g$ | Air, vented after separator |
| Liquid flow rate | $q_L$ | $0\text{–}30$ | gal/min | $Q_L$ | Water, recirculated |
| Measured liquid holdup | $H_L$ | $0\text{–}0.870$ | – | $H_L$ (or $H_o$ in `BeggsBrill_statement.tex`) | Trapped volume ratio |
| Measured pressure gradient | $-dp/dZ$ | $0\text{–}0.800$ | psi/ft | $-dP/d\ell$ | Includes elevation, friction, acc. |
| Inclination angle | $\theta$ | $-90\text{ to }+90$ (19 angles) | deg | $\theta$ | Measured from horizontal; $>0$ uphill |
| Angle scaling factor | $\gamma$ | $1.8$ | – | $1.8$ | $\phi = 1.8\theta$ |
| Input liquid content | $\lambda$ | $0\text{–}1$ | – | $\lambda$ | $q_L/(q_L + q_g)$ at in-situ conditions |
| Mixture Froude number | $N_{FR}$ | $0.1\text{–}1000$ (Fig. 6) | – | $\mathrm{Fr}$ / $N_{FR}$ | $v_m^2/(gd)$ |
| Liquid velocity number | $N_{Lv}$ | not tabulated | – | $N_{Lv}$ | $v_{sL}(\rho_L/(g\sigma))^{0.25}$ |
| Diameter number | $N_D$ | not tabulated | – | $N_D$ | $d(\rho_L g/\sigma)^{0.5}$ |
| Gas velocity number | $N_{gv}$ | not tabulated | – | $N_{gv}$ | $v_{sg}(\rho_L/(g\sigma))^{0.25}$ |
| No-slip Reynolds number | $N_{Re\,ns}$ | not tabulated | – | $\mathrm{Re}_{ns}$ | Eq. (14) |
| Darcy friction factor | $f_{tp}, f_{ns}, f_{sp}$ | Eqs. (13), (16) | – | $f_{tp}, f_{ns}$ | Moody/Darcy convention ($4 \times$ Fanning) |
| Auxiliary friction function | $S$ | Eq. (16) | – | $S$ | $f_{tp}/f_{ns} = e^S$ |
| Holdup–input ratio | $y$ | $\lambda/[H_L(\theta)]^2$ | – | $y$ | Argument of $S(y)$ |
| Gravitational conversion | $g_c$ | $32.174$ (oilfield, omitted in SI) | $\mathrm{lb_m\cdot ft/(lb_f\cdot s^2)}$ | omitted in SI | Mislabeled "gravitational constant" in Nomenclature (p. 615) |

- **Notation and normalization conflicts:**
  - $H_L$ (paper) vs $H_o$ (used in `reports/BeggsBrill/BeggsBrill_statement.tex` and `glossary.md` clamping example).
  - $\lambda$ = input liquid content (`no-slip liquid holdup`) here and in `BeggsBrill_statement.tex`, **conflicts** with $\lambda$ = radial-inflow momentum factor in `Schulkes1999` (see `glossary.md` `## Расхождения`).
  - $Z$ = axial distance along inclined pipe in paper, **conflicts** with $Z(P,T)$ = gas compressibility factor in `InjectorGPN` (`z_g` in paper!) and $z$ = vertical geological depth in `Injector/`.
  - $\phi = 1.8\theta$ = scaled inclination angle in paper, **conflicts** with $\phi$ = porosity in `Injector/`.
  - $\gamma$ = specific gravity (Nomenclature, p. 616) and also sine-frequency multiplier (Eq. 4, p. 611) within the paper itself.
  - $C$ = inclination coefficient here vs $C$ = various constants; $S$ = friction exponent here vs saturation in porous-media literature.
  - $d$ = pipe ID here vs $D$ (`tube_diameter`) in `Injector/`.
  - $f$ = Darcy friction factor (factor $2g_c d$ in Eq. A-5); Singh & Griffith (Ref. 15) used Fanning friction factor (p. 608).
  - `input liquid content` (paper) vs canonical Russian term «расходная доля жидкости» (`no-slip liquid holdup` in `glossary.md`).

## Remarks

- **Internal consistency and anomalies:**
  1. **Sign erratum in Eq. (12) (p. 613):** solving Eq. (1) for $f_{tp}$ yields $-dp/dZ$, not $+dp/dZ$ as printed in Eq. (12).
  2. **Unmentioned second real pole of $S(y)$ in Eq. (16) (p. 613):** the quartic denominator $D(x) = -0.0523 + 3.182 x - 0.8725 x^2 + 0.01853 x^4$ ($x = \ln y$) has **two** real roots (`[derived]`): $x = 0.016511 \Rightarrow y \approx 1.01665$ (inside the patched interval $1 < y < 1.2$) and an unmentioned second root $x = -8.243668 \Rightarrow y \approx 2.629 \times 10^{-4}$, across which $e^S$ jumps from $0.00114$ ($y = 2.5\times 10^{-4}$) to $4.43\times 10^5$ ($y = 2.7\times 10^{-4}$). This directly motivates `DEBT-010`.
  3. **Junction behavior of $S(y)$ (p. 613, `[derived]`):** at $y = 1.0$, $S_{\mathrm{main}} = S_{\mathrm{mid}} = 0$ (continuous); at $y = 1.2$, $S_{\mathrm{main}} = 0.36547$ vs $S_{\mathrm{mid}} = 0.36464$ (small jump $\Delta S \approx 8.3\times 10^{-4}$). As $y \to 0^+$, $S \sim 1/(0.01853(\ln y)^3) \to 0^-$ from below (so $f_{tp}/f_{ns} < 1$ just above the second pole, e.g., $0.971$ at $y = 10^{-6}$). For no-slip flow ($H_L = \lambda < 1$), $y = 1/\lambda > 1$, yielding $f_{tp}/f_{ns} > 1$ (e.g., $1.50$ at $\lambda = 0.5$) despite zero slip.
  4. **Mismatch between Fig. 7 (p. 614) and Eq. (16) (p. 613):** direct evaluation of Eq. (16) (`[derived]`) yields a universal peak $e^S = 3.180$ at $y = 52.2$ for every fixed $H_L$ curve that reaches that $y$, and a dip to $e^S = 1.000$ wherever $\lambda = H_L^2$ (e.g., $\lambda = 0.0025$ for $H_L = 0.05$, $\lambda = 0.01$ for $H_L = 0.1$, $\lambda = 0.81$ for $H_L = 0.9$). By contrast, Fig. 7 (`[visual estimate from Fig. 7]`) shows no dip to $1.000$, peaks near $2.75$ ($H_L = 0.05, \lambda \approx 0.1$), $2.8$ ($H_L = 0.1, \lambda \approx 0.5$), $1.8$ ($H_L = 0.3, \lambda \approx 0.6$), and $1.4$ ($H_L = 0.9, \lambda \approx 0.8$), and turns downward toward $\lambda = 1$ for both $H_L = 0.3$ and $H_L = 0.9$ (where Eq. (16) is still rising monotonically to $2.135$ and $1.439$ respectively). Cause is not explained in the text.
  5. **Fig. 2 anomaly for $\lambda = 0.264$ (p. 611):** at $\theta = 0^\circ$, the measured triangle plots at $H_L(0) \approx 0.22\text{–}0.23$ (`[visual estimate from Fig. 2]`), strictly below $\lambda = 0.264$, contradicting the restriction $H_L(0) \ge \lambda$ imposed in Eq. (11). Possible causes (gas expansion between inlet and test section, negative slip, or legend value) cannot be verified without raw run data in Ref. 2.
  6. **Flow-pattern boundary crossings and oscillation in Eqs. (9)–(10) (pp. 612–613, `[derived]`):** $L_1$ and $L_2$ cross three times: at $\lambda = 1.37\times 10^{-4}$ ($L = 202.2$), $\lambda = 8.47\times 10^{-4}$ ($L = 184.0$), and $\lambda = 0.01230$ ($L = 78.3$). Between $\lambda \approx 1.37\times 10^{-4}$ and $8.47\times 10^{-4}$, the fifth-order polynomial in Eq. (10) swings above $L_1$ (e.g., $L_2 = 316.9 > L_1 = 191.4$ at $\lambda = 3\times 10^{-4}$), reopening a spurious intermittent wedge absent from Fig. 6. Near $\lambda = 1.0$, Eq. (10) gives $L_2 = e^{1.061} = 2.889$, whereas the drawn curve in Fig. 6 drops below $N_{FR} = 1$ (`[visual estimate from Fig. 6]`).
  7. **Missing Eq. (8) numbering (p. 612):** the general $C$ equation on p. 612 is unnumbered, leaving a jump from Eq. (7) (p. 611) to Eq. (9) (p. 612).
  8. **Unreferenced Eq. (13) (p. 613):** no citation is provided for the explicit smooth-pipe friction factor formula.
  9. **Typos and minor errata in PDF:** summation lower limits printed as $\sum_0^N$ instead of $\sum_1^N$ in both Average percent error (p. 614) and Standard deviation (p. 615); spelling typos "farily" (p. 611, left col.) and "polynominal" (p. 611, right col.); Conclusion 2 (p. 615) writes "angles of $+90^\circ$ and $+20^\circ$" while explaining vertical-to-horizontal correlation transfer; Nomenclature (p. 615) calls $g_c$ "gravitational constant" rather than unit conversion factor; $\gamma$ is overloaded in Nomenclature vs Eq. (4).
  10. **Non-smoothness and Newtonian solver risk:** discontinuous jumps in $H_L(0)$ across $L_1, L_2$ (Fig. 5), slope jump at $\theta = 0^\circ$ ($C_+ \ne C_-$), clamping kinks at $H_L(0) = \lambda$ and $H_L(\theta) \in [0, 1]$, and the $S(y)$ jump at $y = 1.2$ degrade differentiability for Newton solvers (such as `GasProducer` extensions).
  11. **No thermal balance:** Appendix derives only the mechanical energy balance; Joule–Thomson cooling, heat exchange with formation, and flashing enthalpy changes are excluded.
  12. **Transferability limits:** smooth small-diameter acrylic pipes ($1, 1.5\,\mathrm{in.}$), air–water only, low pressures ($35\text{–}95\,\mathrm{psia}$). Authors explicitly note that extrapolation to larger pipes and different fluids requires testing (pp. 613–614).
- **Missing data / reproducibility for `VAL-*`:**
  - **Raw dataset absent:** none of the 584 experimental runs are tabulated in the paper; authors defer to Beggs's PhD dissertation (Ref. 2, U. of Tulsa, 1972).
  - **Unreported fluid and test conditions:** exact mixture temperatures $T$, water/air densities $\rho_L, \rho_g$, viscosities $\mu_L, \mu_g$, surface tension $\sigma$, and $N_{Re\,ns}$ / $N_{Lv}$ / $N_{gv}$ / $N_D$ ranges are not reported.
  - **Measurement uncertainty absent:** transducer full-scale ranges ($0\text{–}1$, $0\text{–}50\,\mathrm{psi}$) and flowmeter ranges are given, but no instrument accuracy ($\pm\delta$), repeatability across the $\ge 10$ valve closures, or error bars on Figs. 2–3 are provided.
  - **Per-regime/per-diameter breakdown absent:** Table 2 aggregates by angle only; no separate error statistics are given for $1$ vs $1.5\,\mathrm{in.}$ pipes or for segregated vs intermittent vs distributed subsets, and preliminary Eq. (3) coefficients ($A, \alpha, \beta$) are omitted.
  - **Exact conditions for Figs. 2–3 curves omitted:** only $\lambda$ values ($0.264, 0.156, 0.010$) are listed, without corresponding $N_{FR}, N_{Lv}, d$, or $p$.
  - **Verification status (`val_ready: partial`):** correlation equations themselves can be verified as formula/implementation regression checks (once Eq. 12 erratum, `S(y)` patch, and `C` clamping choices are documented), but experimental validation against the 584 runs requires acquiring Ref. 2 (Beggs 1972).

## Coverage

| Element | Range / list in PDF | Status | Reason / note |
|---|---|---|---|
| Sections | Title/Abstract, Introduction, Theory, Experimental Study (Liquid/Gas System, Liquid-Holdup & Pressure-Drop Measurement, Test Section, Testing Procedure), Development of Correlations (Liquid-Holdup, Friction-Factor), Discussion and Application of Results, Calculation Procedure, Statistical Analysis of Results, Conclusions, Acknowledgments | covered | All 11 pages visually inspected at high resolution |
| Equations | (1)–(7), unnumbered Eq. p. 612, (9)–(18), Table 1 (19)–(25), stat. formulas pp. 614–615, Appendix (A-1)–(A-15) | covered | Eq. (8) label absent in PDF; Eq. (12) sign erratum and Eq. (16) second pole verified |
| Tables | Table 1 (p. 613), Table 2 (p. 615) | covered | Table 1 verified via 300-DPI crop; all Table 2 summary means cross-checked |
| Figures | Fig. 1 (p. 609), Fig. 2 (p. 611), Fig. 3 (p. 611), Fig. 4 (p. 612), Fig. 5 (p. 612), Fig. 6 (p. 612), Fig. 7 (p. 614) | covered | Figs. 2, 3, 6, 7 inspected via high-DPI crops; anomalies found in Figs. 2, 6, 7 |
| Appendix | Development of Pressure-Gradient Equation, Eqs. (A-1)–(A-15) (pp. 616–617) | covered | Full derivation and assumptions recorded |
| Nomenclature | Main symbols, Subscripts, Arbitrary Constants (pp. 615–616) | covered | Conflicts with project notation and internal $\gamma$/$g_c$ issues logged |
| References | Refs. 1–15 (p. 616) | covered | All 15 already have brief context-only notes in vault |

## Excluded references

None – all 15 references cited in the paper already have corresponding brief notes in `vault/knowledge/literature/` (see `## References` below).

## Relevance to Project

The correlations supply wellbore/pipeline gas–liquid hydraulic closures ($H_L(\theta)$ and $f_{tp}$) separate from porous-medium filtration and relative permeabilities. In `InjectorGPN`, single-phase liquid (`LowCompressible`) and real-gas (`GasProducer`) formulations (`reports/lc_formulation.tex`, `reports/gp_formulation.tex`) handle thermal–hydrodynamic coupling; multiphase extensions (`reports/BeggsBrill/BeggsBrill_statement.tex`, `plans-2027/02-analysis.tex`) must handle the second pole of $S(y)$ (`DEBT-010`), replace or supplement the smooth-pipe $f_{ns}$ Eq. (13) with Colebrook–White/Haaland for rough tubing (`DEBT-012`, `FEAT-011`), document deviations from the 1973 original (e.g., $C \ge 0$, transition smoothing), and supply an independent energy equation.

- **Связь с направлением проекта:** Направление 5: уточняет – задаёт базовую эмпирическую корреляцию объёмной доли жидкости $H_L(\theta)$ и двухфазного коэффициента трения $f_{tp}$ для гидравлического расчёта наклонных участков ствола (`reports/BeggsBrill/BeggsBrill_statement.tex`, `plans-2027/02-analysis.tex`, `DEBT-010`).

Chapters: 5, 1.

## Cited in

- `plans-2027/01-discussions.tex` – discussion of selecting Beggs–Brill for wellbore hydraulics.
- `plans-2027/02-analysis.tex` – applicability analysis, phased transition to multiphase hydraulics, reference to `BeggsBrill_statement.tex`.
- `plans-2027/05-sources.tex` (L19) – bibliographic link to NeqSim (`PipeBeggsAndBrills`) and Beggs & Brill (1973).
- `reports/BeggsBrill/BeggsBrill_statement.tex` (L758, L1208, L2185) – mathematical formulation of the Beggs–Brill model for constant-diameter pipe flow and Fig. 6 flow-pattern map.

References to Beggs–Robinson and Vasquez–Beggs correlations concern different publications.

## References

Numbering matches the paper's reference list (p. 616). All linked notes were compiled from citation context only.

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

- [[beggs-brill-statement-notes]] – рабочие заметки по постановке `reports/BeggsBrill/BeggsBrill_statement.tex`.
- [[vault/issues/debt-010/00-draft.md|DEBT-010]] – дополнение раздела 3.5 `BeggsBrill_statement.tex`: скрытый полюс $S(y)$ при $y \approx 2.63\times 10^{-4}$, стыки на $y = 1$ и $1.2$, предел $y = 0$, формула Колбрука–Уайта.
- [[Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах]] – методический документ заказчика по осреднению PVT и кривых притока многопластовых скважин (использует перепад давления по стволу между пластами и свойства смеси).
- [[Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws]] – базовый однофазный коэффициент трения Дарси в переходной области для шероховатых труб, применяемый вместо гладкой ветви $f_{ns}$ в `BeggsBrill_statement.tex` (раздел 3.5).
- [[Colebrook White 1937 – experiments with fluid-friction in roughened pipes]] – экспериментальное обоснование плавного перехода для неравномерной шероховатости стенки.
- [[Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow]] – явная аппроксимация коэффициента трения Дарси (погрешность $< \pm 1.5\%$ к формуле Колбрука–Уайта) для прямой замены или начального приближения при расчёте $f_{ns}$ в разделе 3.5 `BeggsBrill_statement.tex`.
- [[Schulkes Rinde Utvik 1999 – pipe flow with radial inflow]] – однофазные опыты с радиальным притоком в перфорированной трубе и проволочном фильтре ($\alpha = 26.1 \pm 7.6$, $\lambda \approx 0.2\text{–}0.25$, критерий $L \lesssim 30D$), релевантные разделу 3.6 `BeggsBrill_statement.tex` (`FEAT-013`).
- [[gp-formulation-notes]] – рабочие заметки по однофазной газовой постановке `reports/gp_formulation.tex`.
- [[glossary]] – двуязычный глоссарий канонической терминологии `InjectorGPN`.
