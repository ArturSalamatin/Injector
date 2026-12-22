---
author: "Schulkes, R. M. S. M.; Rinde, Trygve; Utvik, Ole Harald"
year: 1999
title: "Pipe Flow With Radial Inflow: Experimental and Modeling Work"
journal: "Journal of Fluids Engineering"
volume: "121"
issue: "1"
pages: "106–111"
doi: "10.1115/1.2821989"
tags: [literature, pipe-flow, radial-inflow, perforated-pipe, friction-factor, horizontal-well, experiment]
date: 2026-12-21
status: расширенная
chapters: [5, 1]
read: 1–6 of 6
source: "refs/schulkes1999.pdf"
---

# Schulkes Rinde Utvik 1999 – pipe flow with radial inflow

**Schulkes, R. M. S. M., Rinde, Trygve, and Utvik, Ole Harald.** Pipe Flow With Radial Inflow: Experimental and Modeling Work. *Journal of Fluids Engineering* (*Transactions of the ASME*), March 1999, Vol. 121, No. 1, pp. 106–111. DOI: 10.1115/1.2821989. (Manuscript received January 20, 1998; revised October 5, 1998.)

This experimental and modeling study quantifies the pressure drop in single-phase turbulent pipe flow with radial fluid inflow through commercial well-completion liners (a perforated steel pipe and a wire-wrapped screen), finding that radial inflow reduces the apparent frictional pressure drop relative to fully developed flow correlations and establishing a one-parameter effective friction factor.

## Problem

The study addresses single-phase incompressible pipe flow with density $\rho$, dynamic viscosity $\mu$, internal diameter $D = 2R$, and mean axial velocity $u(x)$ along a perforated or slotted pipe segment of length $L$ where fluid of the same physical properties enters radially through wall openings at radial velocity $v$ (Fig. 1, p. 107). The perforated wall area fraction is $\Phi$, so the inflow area over an axial element $\delta x$ equals $\Phi \cdot \delta x \cdot 2\pi R$, and the radial volume flow rate per unit length is $\hat{q} = q/L = \pi D \Phi v$.

The engineering motivation is pressure-drop prediction in long ($> 1\text{ km}$) horizontal oil wells completed in thin ($10\text{–}15\text{ m}$), high-permeability reservoirs, where wellbore frictional losses can become comparable to the reservoir drawdown (p. 106). Because radial inflow causes continuous flow development, fully developed turbulent pipe flow does not occur anywhere along the perforated section (p. 106).

The baseline frictional pressure drop for fully developed single-phase flow is the Darcy–Weisbach equation (p. 106):

$$
\Delta p = f \frac{L}{D} \frac{1}{2} \rho u^2, \tag{1.1}
$$

where $f$ is the Darcy friction factor (evaluated from Haaland's 1983 explicit correlation).

### Fixed conditions and experimental setup

Experiments were carried out at Norsk Hydro ASA (co-operative program with Saga, Statoil, and Norsk Hydro, p. 110) using water as the working fluid (p. 107) in two commercially available horizontal-well liner geometries (Section 3, p. 107; Fig. 2, p. 107; Table 1, p. 107):

- **Pipe 1 (HALLIBURTON liner):** perforated steel pipe, inner diameter $D = 0.16\text{ m}$, perforated length $L = 6\text{ m}$, perforation density $64\text{ m}^{-1}$, perforation diameter $9.5\text{ mm}$, open area fraction $\Phi = 9.1 \times 10^{-3}$ (Table 3, p. 109). Differential pressure taps: DP1/8 ($L_{1/8} = 0.55\text{ m}$), DP1/4 ($L_{1/4} = 1.15\text{ m}$), DP1/2 ($L_{1/2} = 7.52\text{ m}$), DP1/1 ($L_{1/1} = 9.60\text{ m}$).
- **Pipe 2 (wire-wrapped CONSLOT screen):** triangular wire (base $3\text{–}4\text{ mm}$) wrapped around longitudinal supporting rods with wire spacing (slot width) $150\text{ }\mu\text{m}$, inner diameter $D = 0.15\text{ m}$ (Section 3, p. 107; note Table 3 discrepancy below), tested length $L = 8.15\text{ m}$, open area fraction $\Phi = 2.1 \times 10^{-2}$ (Table 3, p. 109). Differential pressure taps: DP1/4 ($L_{1/4} = 8.33\text{ m}$), DP1/2 ($L_{1/2} = 8.33\text{ m}$), DP1/1 ($L_{1/1} = 9.53\text{ m}$).

Pressure cells were calibrated across ranges with accuracy $\delta \Delta p_m / \Delta p_m = 0.002$ ($0.2\%$ of full range); water flow rates were set by manual regulating valves with control accuracy $\delta Q / Q = 0.005$ ($0.5\%$ of volume flow rate) (p. 107; Appendix, p. 111).

### Varied parameters across runs

Each pipe underwent two experimental campaigns (Section 4, pp. 107–108; Table 2, p. 108):

1. **No radial inflow ($q = 0$):** axial flow rate varied to determine the baseline friction factor $f(\mathrm{Re})$ in smooth upstream/downstream sections and across the perforated/screened section (Fig. 3(a, b), p. 108).
2. **With radial inflow:** axial volume flow rate $Q$ was held fixed while radial flow rate per unit length $\hat{q}$ was raised stepwise (Table 2, p. 108):
   - Pipe 1: $Q \in \{50, 75, 100, 150, 175, 200\}\text{ m}^3\text{hr}^{-1}$, $\hat{q} = 0 \to 3.9\text{ m}^3\text{hr}^{-1}/\text{m}$.
   - Pipe 2: $Q \in \{25, 50, 75, 100, 125, 150\}\text{ m}^3\text{hr}^{-1}$, $\hat{q} = 0 \to 2.5\text{–}3.4\text{ m}^3\text{hr}^{-1}/\text{m}$ (specifically $2.8, 2.8, 3.4, 2.5, 3.4, 2.7\text{ m}^3\text{hr}^{-1}/\text{m}$ respectively).

For cross-study comparison (Table 3, p. 109), the authors re-analyzed two additional perforated-pipe datasets covering $\Phi = 5.4 \times 10^{-4}$ to $2.8 \times 10^{-2}$ and pipe diameters $D = 0.022\text{ m}$ to $0.16\text{ m}$: Schulkes and Utvik (1998) ($D = 0.15\text{ m}$, $L = 8.3\text{ m}$, $\Phi = 5.4 \times 10^{-4}$) and Su and Gudmundsson (1995) ($D = 0.022\text{ m}$, $L = 0.9\text{ m}$, $\Phi = 1.4 \times 10^{-2}\text{–}2.8 \times 10^{-2}$).

## Method

### One-dimensional momentum balance (Section 2, p. 107)

Averaging across the pipe cross-section over an axial element $\delta x$ yields the rate of change of axial momentum (momentum out minus momentum in):

$$
\frac{d}{dt}(\delta m \cdot u) = \frac{\partial}{\partial t}(\rho u)\,\delta x \pi R^2 + \frac{\partial}{\partial x}(\rho u^2)\,\delta x \pi R^2 + \delta M_{xr}. \tag{2.1}
$$

The radially entering mass flux $\rho v \cdot 2\pi R \Phi\,\delta x$ is assumed to carry an effective axial velocity $\lambda u$ (where $\lambda \ll 1$ parameterizes local near-wall boundary-layer momentum transfer), giving (for inflow only, no outflow):

$$
\delta M_{xr} = -2\pi R \lambda \Phi \rho u v\,\delta x. \tag{2.2}
$$

Equating Eq. (2.1) to the axial pressure and wall-shear forces,

$$
\frac{d}{dt}(\delta m \cdot u) = -\frac{\partial p}{\partial x}\pi R^2 \delta x - 2\pi R \tau_w \delta x, \qquad \tau_w = \frac{1}{8}\rho f u^2, \tag{2.3–2.4}
$$

gives the 1D governing momentum equation:

$$
\frac{\partial}{\partial t}(\rho u) + \frac{\partial}{\partial x}(\rho u^2) - \frac{2\lambda\Phi}{R}\rho u v = -\frac{\partial p}{\partial x} - \frac{f}{2D}\rho u^2. \tag{2.5}
$$

### Baseline friction factor and three-term decomposition (Section 4, p. 108)

For no-inflow runs, $f$ is fitted to Haaland's (1983) explicit formula (note that Eq. (4.1) omits the minus sign before $1.8$, which leaves the squared result unchanged; $\log$ denotes base-10 logarithm):

$$
f = \left[1.8 \log\left(\frac{6.9}{\mathrm{Re}} + \left(\frac{\epsilon}{3.7D}\right)^{1.11}\right)\right]^{-2}. \tag{4.1}
$$

When radial inflow occurs, the fully developed frictional pressure drop along $[0, L]$ is approximated as

$$
\Delta p_f = \frac{\rho}{2D}\int_0^L f(u) u^2\,dl, \tag{4.2}
$$

and the total pressure drop is decomposed into frictional, acceleration, and correction terms (following Su and Gudmundsson, 1995; Schulkes and Utvik, 1998):

$$
\Delta p = \Delta p_f + \Delta p_a + \Delta p_c, \qquad \Delta p_a = \rho\bigl(u(L)^2 - u(0)^2\bigr). \tag{4.3–4.4}
$$

From each measured pressure drop $\Delta p_m$, the correction term is extracted as $\Delta p_c = \Delta p_m - \Delta p_f - \Delta p_a$ and normalized as $\Delta p_c / \Delta p_f$ against the dimensional flux ratio $\hat{q}/Q$ ($\text{m}^{-1}$).

### Empirical correlation and identification of $\lambda$ (Sections 5–6, pp. 109–110)

Plotting $\Delta p_c / \Delta p_f$ versus $\hat{q}/Q$ reveals a linear trend passing through the origin:

$$
\Delta p_c = -\alpha D \Delta p_f \times \frac{\hat{q}}{Q}, \qquad \Delta p = \Delta p_f \left(1 - \alpha D \frac{\hat{q}}{Q}\right) + \Delta p_a. \tag{5.1–5.2}
$$

Integrating steady-state Eq. (2.5) over $[0, L]$ (using $D = 2R$) yields:

$$
\int_0^L -\frac{\partial p}{\partial l}\,dl = \Delta p = \Delta p_f + \Delta p_a - \frac{4\lambda\Phi\rho}{D}\int_0^L v u\,dl. \tag{6.1}
$$

Equating Eqs. (5.2) and (6.1) (Eqs. (6.2)–(6.3)) and substituting $Q = \pi R^2 u(0)$ and $\hat{q} = \pi D \Phi v$ (with constant $v$) yields:

$$
\lambda = \frac{\alpha}{2u(0)}\frac{\int_0^L f(u) u^2\,dl}{\int_0^L u\,dl}. \tag{6.4}
$$

Because axial flow rate changed by at most $10\%$ in the lowest-$Q$ runs of Table 2 (and less at higher $Q$), approximating $u(l) \approx u(0)$ simplifies Eq. (6.4) to:

$$
\lambda = \frac{\alpha}{2} f. \tag{6.5}
$$

Substituting Eq. (6.5) back into Eq. (2.5) yields the momentum equation with an effective friction factor $\tilde{f}$:

$$
\frac{\partial}{\partial t}(\rho u) + \frac{\partial}{\partial x}(\rho u^2) = -\frac{\partial p}{\partial x} - \frac{\tilde{f}}{2D}\rho u^2, \qquad \tilde{f} = f \left[1 - 4\alpha\Phi\frac{v}{u}\right]. \tag{6.6–6.7}
$$

### Error analysis (Appendix, p. 111)

For no-inflow friction factors, standard propagation yields:

$$
\frac{\delta f}{f} = \frac{\delta \Delta p_m}{\Delta p_m} + 2\frac{\delta Q}{Q} = 0.002 + 2(0.005) = 0.012. \tag{A.1}
$$

For the correction pressure term $\Delta p_c$, combining $\delta\Delta p_m / \Delta p_m = 0.002$ with $\delta\Delta p_a, \delta\Delta p_f \propto \rho u^2 (\delta\phi/\phi)$ ($\delta\phi/\phi = 0.005$, from Schulkes and Utvik, 1998) gives the numerator $\approx 0.01\rho u^2$, and estimating $\Delta p_f$ via Eq. (1.1) yields:

$$
\frac{\delta \Delta p_c}{\Delta p_c} = \frac{\delta\Delta p_m + \delta\Delta p_f + \delta\Delta p_a}{\Delta p_c} \approx \frac{0.02}{\alpha L f} \times \frac{Q}{\hat{q}}. \tag{A.2–A.3}
$$

## Results

- **No-inflow baseline friction factors (Fig. 3, p. 108):** Haaland's Eq. (4.1) fits experimental data within $< 2\%$ ($\delta f = 0.012f$ from Eq. (A.1)):
  - Pipe 1 (Fig. 3(a), perforated liner, $64\text{ holes/m}$): effective sand roughness $\epsilon = 10^{-5}\text{ m}$; plotted over $\mathrm{Re} \approx 3\times 10^4\text{–}2.6\times 10^5$ with $f \approx 0.015\text{–}0.0225$. The authors note this roughness is lower than expected given the perforation density.
  - Pipe 2 (Fig. 3(b), wire-wrapped CONSLOT screen): effective sand roughness $\epsilon = 1.5\times 10^{-3}\text{ m}$; plotted over $\mathrm{Re} \approx 4\times 10^4\text{–}2.6\times 10^5$ with $f \approx 0.036\text{–}0.039$.
- **Negative correction term $\Delta p_c$ (Fig. 4, p. 109):** For both pipes, data from different axial flow rates collapse onto a straight line through the origin with negative slope, showing that Eq. (4.2) overestimates actual frictional pressure drop:
  - Pipe 1 (Fig. 4(a)): $\Delta p_c / \Delta p_f$ drops from $0$ to $\approx -0.19$ as $\hat{q}/Q$ rises to $\approx 0.054\text{ m}^{-1}$.
  - Pipe 2 (Fig. 4(b)): $\Delta p_c / \Delta p_f$ drops from $0$ to $\approx -0.14$ as $\hat{q}/Q$ rises to $\approx 0.11\text{ m}^{-1}$.
- **Fitted coefficient $\alpha$ across geometries (Fig. 5, p. 109):**
  - Across perforated pipes (Schulkes and Utvik, 1998 at $\Phi = 5.4\times 10^{-4}$; Pipe 1 at $\Phi = 9.1\times 10^{-3}$; Su and Gudmundsson, 1995 at $\Phi = 1.4\times 10^{-2}\text{–}2.8\times 10^{-2}$), $\alpha$ remains roughly constant despite a $\sim 50$-fold variation in $\Phi$ and a $\sim 7$-fold variation in $D$, yielding $\alpha = 26.1 \pm 7.6$. (Visually from Fig. 5: Schulkes and Utvik 1998 $\alpha \approx 28$; Pipe 1 $\alpha \approx 36$; Su and Gudmundsson 1995 five points spanning $\alpha \approx 17.5\text{–}28.5$.)
  - For the very rough wire-wrapped screen (Pipe 2, $\Phi = 2.1\times 10^{-2}$), $\alpha$ is substantially lower ($\approx 11\text{–}12$ visually in Fig. 5, error bar $\approx 8\text{–}14$).
- **Axial momentum-transfer parameter $\lambda$ (Section 6, p. 110):**
  - Perforated pipes ($\alpha \approx 26.1$, $\mathrm{Re} > 5\times 10^4$, $f \approx 0.015\text{–}0.019$): $0.2 \le \lambda \le 0.25$.
  - Very rough wire-wrapped screen (Pipe 2, $\alpha \approx 11$, $f \approx 0.037$): $\lambda \approx 0.2$. Thus $\lambda$ stays close to $0.2$ across wide variations in roughness, $\mathrm{Re}$, and geometry, and satisfies $\lambda < 1$.
- **Significance criterion (Eqs. (6.8)–(6.9), p. 110):** The correction term $\Delta p_c$ becomes comparable to $\Delta p_f$ when $\alpha D \hat{q}/Q \approx 1$. For a perforated interval of length $L$ where most of the flow enters through perforations ($\hat{q} \approx Q/L$), this requires $\alpha D / L \approx 1$, i.e., substantial axial flow buildup over a length of roughly $30D$ or less.
- **Uncertainty of $\Delta p_c$ (Appendix, p. 111):** Relative error grows as $\hat{q}/Q$ drops: at $\hat{q}/Q = 0.05\text{ m}^{-1}$, $\delta\Delta p_c \approx 0.1\Delta p_c$ ($10\%$); at $\hat{q}/Q = 0.01\text{ m}^{-1}$, $\delta\Delta p_c \approx 0.5\Delta p_c$ ($50\%$). Consequently, determination of $\alpha$ is dominated by the largest $\hat{q}/Q$ points.

## Model Parameters

| Parameter | Symbol in paper | Value / Range | Units | Project notation | Note |
|---|---|---|---|---|---|
| Pipe inner diameter | $D$ ($= 2R$) | $0.022\text{–}0.16$ | m | $D$ (`tube_diameter`) | Table 3; see Pipe 2 discrepancy below |
| Perforated length | $L$ | $0.9\text{–}8.3$ | m | $\Delta\ell$ | Table 3 |
| Perforated area fraction | $\Phi$ | $5.4\times 10^{-4}\text{–}2.8\times 10^{-2}$ | – | – | Table 3 |
| Effective sand roughness | $\epsilon$ | $10^{-5}$ (Pipe 1); $1.5\times 10^{-3}$ (Pipe 2) | m | $\varepsilon$ | Fitted via Haaland Eq. (4.1) |
| Axial Reynolds number | $\mathrm{Re}$ | $\approx 3\times 10^4\text{–}2.6\times 10^5$ | – | $N_{\mathrm{Re}}$ | Fig. 3(a, b) |
| Darcy friction factor | $f$ | $0.015\text{–}0.0225$ (Pipe 1); $0.036\text{–}0.039$ (Pipe 2) | – | $f_D$, $\Lambda$ | No-inflow Darcy definition |
| Dimensional flux ratio | $\hat{q}/Q$ | $0\text{–}0.054$ (Pipe 1); $0\text{–}0.11$ (Pipe 2) | $\text{m}^{-1}$ | – | Fig. 4(a, b); $\hat{q} = q/L$ |
| Empirical correction parameter | $\alpha$ | $26.1 \pm 7.6$ (perforated); $\approx 11$ (Pipe 2) | – | – | Dimensionless; Eq. (5.1) |
| Axial momentum fraction | $\lambda$ | $0.2\text{–}0.25$ (perforated); $\approx 0.2$ (Pipe 2) | – | – | Eq. (6.5), $\lambda = (\alpha/2)f$ (distinct from no-slip holdup $\lambda$ in Beggs–Brill) |
| Effective friction factor | $\tilde{f}$ | $f[1 - 4\alpha\Phi(v/u)]$ | – | – | Eq. (6.7), valid for $v/u \ll 1$ |

## Remarks

1. **Physical mechanism and regime boundary ("lubrication" vs. "obstruction").** For small inflow velocity ratios ($v/u \ll 1$), radial inflow reduces the apparent friction factor because incoming fluid enters the axial core carrying nonzero average axial momentum $\lambda u$ (Eq. (2.2)), rather than zero axial momentum as assumed in purely radial-inflow momentum balances. The authors explicitly warn (p. 110, citing Schulkes and Utvik, 1998) that Eq. (6.7) is restricted to $v/u \ll 1$: near $v/u \approx 1$, an abrupt transition occurs from "lubrication" (reduced $\tilde{f}$) to "obstruction" (increased pressure drop).
2. **Unphysical negative $\tilde{f}$ and toe singularity.** If $4\alpha\Phi(v/u) > 1$ (equivalently $\alpha D \hat{q}/Q > 1$), Eq. (6.7) predicts $\tilde{f} < 0$. Near the closed toe of a horizontal well where $u(x) \to 0$ with finite inflow $\hat{q}$, the ratio $\hat{q}/Q(x) \to \infty$ violates both $v/u \ll 1$ and the derivation assumption $u(l) \approx u(0)$ used to pass from Eq. (6.4) to Eq. (6.5).
3. **One-dimensional reduction and momentum-flux factor.** Eq. (4.4) writes $\Delta p_a = \rho(u(L)^2 - u(0)^2)$, implicitly assuming a flat velocity profile (momentum-flux correction factor $\beta_m = 1$). Because radial inflow continuously reshapes the turbulent velocity profile, variations in $\beta_m$ along $[0, L]$ are absorbed into the empirical correction $\Delta p_c$ and thus into $\alpha$ and $\lambda$.
4. **Effect of wall roughness and small-scale assumption.** The paper attributes the lower $\alpha$ of Pipe 2 ($\approx 11$ vs. $26.1$) to high wall roughness ($\epsilon = 1.5\times 10^{-3}\text{ m}$), yielding roughly constant $\lambda \approx 0.2$ via Eq. (6.5). However, $\lambda = (\alpha/2)f$ was derived using only $\sim 10\%$ max axial flow variation across short sections ($L = 6\text{–}8.15\text{ m}$), and only one wire-wrapped screen was tested; generalizing $\lambda \approx 0.2$ to arbitrary multiphase flows or high-flux-ratio perforated completions is unsupported by the data presented.
5. **Internal discrepancies and typos in the published paper:**
   - **Pipe 2 diameter:** Section 3 (p. 107) states $D = 0.15\text{ m}$, whereas Table 3 (p. 109) lists `0.16 m`.
   - **Table 1 (p. 107):** Both DP1/4 and DP1/2 for Pipe 2 are listed as $8.33\text{ m}$, although Fig. 2(b) shows distinct tap locations.
   - **Fig. 5 caption (p. 109):** Refers to $\alpha$ "as defined in Eq. (3.1.1)"; the actual definition in the text is Eq. (5.1).
   - **Pipe 1 max $\hat{q}/Q$:** Table 2 (p. 108) lists $Q = 50\text{ m}^3\text{hr}^{-1}$ with $\hat{q} = 0 \to 3.9\text{ m}^3\text{hr}^{-1}/\text{m}$ (maximum $0.078\text{ m}^{-1}$), while Fig. 4(a) plots points only up to $\hat{q}/Q \approx 0.054\text{ m}^{-1}$ (no explanation is given for omitted higher values).
   - **Appendix notation (p. 111):** Defines the dimensionless flux ratio $\phi = q/Q$ in prose right before using the dimensional ratio $Q/\hat{q}$ in Eq. (A.3); dimensionally Eq. (A.3) is consistent because $L$ appears in $\alpha L f$. Also `Moody, L. M.` (p. 110) is a typo for `L. F. Moody`, and `Society of Petroleum Eengineers Journal` (p. 111) is misspelled.
   - **Eq. (4.1) sign:** Prints $+1.8\log(\dots)$ instead of $-1.8\log(\dots)$ as in Haaland (1983); squaring cancels the sign error.
6. **Single-phase scope and missing comparisons.** Experiments cover only single-phase water flow. Data from Olsen and Eckert (1966), Ouyang et al. (1996), and Yuan et al. (1996) could not be re-analyzed using Eq. (5.1) because the original papers lacked the required data (p. 109).

## Relevance to Project

- **Direct link to `BeggsBrill_statement.tex` (`FEAT-013`, Sections 3.6–3.7):** Line 490 of `reports/BeggsBrill/BeggsBrill_statement.tex` currently assumes zero axial momentum source from radial inflow ("Отдельного источника продольного импульса из пластов при принятом радиальном притоке нет"). Schulkes et al. (1999) show that for single-phase turbulent flow at $v/u \ll 1$, radial inflow contributes an effective axial momentum source parameterized by $\lambda \approx 0.2\text{–}0.25$ (Eqs. (2.2), (2.5), (6.5)), reducing the apparent friction factor by $4\alpha\Phi(v/u)$ (Eq. (6.7)). The criterion $\alpha D / L \approx 1$ (Eq. (6.9), i.e. $L \lesssim 30D$) also provides a quantitative check for deciding whether the inflow-correction term matters for a given perforated interval length in `InjectorGPN` (for example, $D = 0.15\text{ m}$ implies $30D \approx 4.5\text{ m}$, which is comparable to individual perforated sub-layers!).
- **Notation clash warning:** Schulkes et al. use $\lambda$ for the axial momentum-transfer fraction of radial inflow (Eq. (2.2)) and $\Phi$ for perforated area fraction, whereas `glossary.md` and `BeggsBrill_statement.tex` reserve $\lambda$ for no-slip liquid holdup, $\Lambda$ / $f_D$ for the Darcy friction factor, and $\Phi_{\mathrm{loc}}$ for the two-phase local-loss multiplier (Section 3.7, `eq:bb_local_loss_jump`–`eq:bb_local_loss_ratio`), while `Injector/` uses $\phi$ for porosity. Any inclusion in `reports/` or `Injector/` must rename Schulkes's $\lambda$ to $\lambda_{\mathrm{in}}$ and $\Phi$ to $\Phi_{\mathrm{perf}}$.
- **Experimental reference for `LowCompressible` / `GasProducer`:** Confirms Haaland's (1983) explicit correlation (Eq. (4.1) in this paper) fits single-phase no-inflow liner data within $< 2\%$ at $\epsilon = 10^{-5}\text{ m}$ (perforated steel) and $\epsilon = 1.5\times 10^{-3}\text{ m}$ (wire-wrapped screen), and cautions that single-phase Darcy friction must be combined with $\Delta p_a = \rho(u(L)^2 - u(0)^2)$ rather than $\frac{1}{2}\rho\Delta(u^2)$ when mass enters along a perforated section.
- **Relation to Project Priority/Task:**
  - Направление 5 (`plans-2027`, многофазное течение в стволе, `FEAT-013`, разделы 3.6–3.7 `BeggsBrill_statement.tex`): ставит под вопрос – ограничивает допущение нулевого источника продольного импульса при боковом притоке в `BeggsBrill_statement.tex` (строка 490), давая для однофазного предела ($v/u \ll 1$) поправку к коэффициенту трения Дарси Eq. (6.7) ($\tilde{f} = f[1 - 4\alpha\Phi v/u]$, $\alpha = 26.1 \pm 7.6$, $\lambda \approx 0.2\text{–}0.25$) и критерий значимости $\alpha D / L \approx 1$ ($L \lesssim 30D$, для $D = 0.15\text{ m}$ это $\sim 4.5\text{ m}$).

Chapters: 5, 1.

## Cited in

- (not yet cited in existing vault notes or `reports/*.tex`)

## References

- [[Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow]]
- [[Moody 1947 – approximate explicit formula for pipe friction factors]]
- [[Schlichting 1936 – spaced roughness resistance experiments]]
- [[Aggarwal Hollingsworth Mayhew 1972 – turbulent flow friction with suction in porous tube]]
- [[Olsen Eckert 1966 – turbulent flow in porous tube with uniform fluid injection]]
- [[Ouyang Arbabi Aziz 1996 – general wellbore flow model for horizontal well completions]]
- [[Schulkes Utvik 1998 – single-phase pressure drop in perforated pipe with radial inflow]]
- [[Schulkes Utvik Rinde 1997 – multiphase flow with radial inflow in horizontal wells]]
- [[Su Gudmundsson 1995 – pressure drop in partly perforated pipes]]
- [[Yuan Sarica Brill 1996 – effect of perforation density on single-phase flow in horizontal wells]]

## See also

- [[Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления]]
- [[beggs-brill-statement-notes]]
- [[gp-formulation-notes]]
- [[adamov-formula]]
