# Models, Physics-to-Code Mapping & Notation Invariants

Reference supplement to `AGENTS.md` for `InjectorGPN`. Read before modifying solvers, thermodynamic/hydrodynamic properties, well controls, or LaTeX formulation documents (`reports/`, `plans-2027/`).

---

## 1. Model Hierarchy

| Model | Entry / Target | Pressure Equation | Fluid Properties | Controls | Wellbore Friction |
|---|---|---|---|---|---|
| **M.1: `LowCompressible`** | `LowCompressible/Wrapper.*`, `LowCompressibleGPN` | Linear piezoconductivity: $\beta\,\partial_t P - \operatorname{div}((k/\mu)\nabla P) = 0$, $\beta = \phi_0(c_f + c_r)$ | Constant $\mu$, $\rho_0$, $c_f$, $c_r$ | RFP, BHP, BHR (WHP/THP not implemented) | Ignored; hydrostatic $P_{\mathrm{well}}(z_i) = P_{\mathrm{bh}} + \rho_0 g(z_i - z_{\mathrm{bh}})$ |
| **M.2: `GasProducer`** | `GasProducer/GasWrapper.*`, `GasProducerGPN` | Nonlinear real-gas Newton solver: $\phi\,\partial_t\rho - \operatorname{div}((\rho k/\mu)\nabla P) = 0$, $P = Z(P,T)\rho RT$ | `PointGas` (`EmptyJT`, constant) or `FieldGas` (`FullJT`, tabulated CSV: $Z, \mu, c_p, \varepsilon_I, \eta_S$) | RFP, BHP, BHR (`WellSurfaceRateControl` at user $P_s, T_s$), THP (`WellSurfacePressureControl`) | Hydrostatic below $z_{\mathrm{bh}}$, Adamov formula above $z_{\mathrm{bh}}$ |
| **M.3: `Incompressible`** | `IncompressibleFluidField` | Analytical stationary solution (no SLAE) | Constant properties | Reference / benchmark | None |

---

## 2. Computational Domains & Boundary Conditions

| Subproblem | Radial Domain | Vertical Domain | Notes |
|---|---|---|---|
| **Hydrodynamics (Pressure)** | $[r_w,\, r_e]$ | Permeable layers only | Darcy velocity $\mathbf{v} = -(k/\mu)\nabla P$ strictly in permeable layers |
| **Heat Transfer (Temperature)** | $[0,\, r_e]$ | Full $[0,\, Z]$ | Conjugate grid: wellbore + cement + permeable layers + impermeable layers |

Temperature boundary conditions (FVM grid orientation):
- **West ($r = 0$ / wellbore):** boundary kind I or II depending on well configuration.
- **East ($r = r_e$):** geotherm temperature profile.
- **South (wellhead):** inlet condition (`flux * T_inlet`).
- **North (bottomhole):** boundary flux condition (`flux * T_inlet`).

---

## 3. Critical Sign & Physical Conventions

1. **Thermal equation (both LC and GP):**
   $$C_p^{\mathrm{eff}}\,\frac{\partial T}{\partial t} + \rho c_p\,\mathbf{v}\cdot\nabla T = \operatorname{div}(\lambda\nabla T) + \rho c_p \varepsilon_I (\mathbf{v}\cdot\nabla P) + \phi(1 + \rho c_p \varepsilon_I)\frac{\partial P}{\partial t}$$
   where $1 + \rho c_p \varepsilon_I = \rho c_p \eta_S$.
   - The leading `1` in $(1 + \rho c_p \varepsilon_I)$ (`adiabatic_weight`) is **mandatory**: in the ideal-gas limit ($T\alpha_T = 1$), $\varepsilon_I = 0$ (zero Joule–Thomson cooling), while adiabatic compression heating $S_{\mathrm{ad}} = \phi\,\partial P/\partial t \neq 0$.
   - For natural gas: $\varepsilon_I \approx +0.3\text{ K/MPa}$ (cooling on pressure drop), $\eta_S > 0$ always.
   - For weakly compressible liquid (LC): $\varepsilon_I \approx -1/(\rho c_p) < 0$ (small).
2. **Joule–Thomson units invariant:** Always verify CSV input units for $\varepsilon_I$ (`K/Pa` vs `K/bar`) against solver internal SI units (`Pa`, `K`, `s`).
3. **RFP density & WFP invariant (`GasProducer`):**
   - RFP boundary condition uses constant user reference density $\rho_s$ ($\dot{m}_i = w_i Q_s \rho_s$), NOT local reservoir density; Jacobian receives zero derivative contribution from RFP rate.
   - Wellbore pressure reconstruction (`AdamovPressureFactory`) accumulates cumulative mass rate from **WFP** (including ZKC cross-flow), never directly from raw RFP weights.
4. **BHR naming warning (`GasProducer`):** `GasWells::WellSurfaceRateControl` implements BHR at user-specified $(P_s, T_s)$ from `gas_launch.json`, NOT standard atmospheric conditions.

---

## 4. C++20 Template & Factory Mapping

| Concept / Layer | Primary Files (`Injector/`) | Key Types / Patterns |
|---|---|---|
| Structured 1D/2D grids | `Grids/Grids1D.hpp`, `Grids/Grids2D.hpp`, `Grids/GridRefiners.hpp` | `StructuredCylinderGrid2DAxisymmetric`, `to_linear(row, col)`, log radial refinement ($r_i = r_0 q^i$, $\Delta r \le r_{\max}$) |
| Collector & completion | `Model/Collector/SomeCollector.hpp`, `Model/Completion.hpp` | `CollectorDataFactory<Fluid_t, Grid2D_t>` (`PointGas`, `FieldGas`, `PhasePropertiesJT`) |
| Hydrodynamic fields | `Model/Hydrodynamic/*`, `Model/ReservoirProduction/*` | `SomeFluidField<...>`, `CompressibleFluidField`, `CompressibleGasField`, `IncompressibleFluidField` |
| Well controls | `Model/Well/*.hpp`, `Model/Well/GasWell/*.hpp` | `SomeWell`, `WellReservoirFlowProfileControl`, `WellBottomHolePressureControl`, `WellBottomHoleRateControl`, `WellSurfaceRateControl`, `WellSurfacePressureControl`, `CrossFlow`, `AdamovPressureFactory` |
| Heat & Joule–Thomson | `Model/Heat/TemperatureField.hpp`, `Model/Heat/HeatSolver.hpp`, `Properties/JT_FieldFactory.hpp` | `std::conditional_t<std::is_same_v<Fluid_t, PointGas>, EmptyJT, FullJT>`, `create_spatial`, `create_temporal` |
| Solvers | `Solver/FullImplicit/Solver.hpp`, `Solver/SplittingMethod/Solver.hpp` | `FullImplicitSolver::advance(tau)`, Newton Jacobian + `BoundaryConditions.hpp` |
| Field properties & logs | `Properties/PhysicalField.hpp`, `Properties/FlowField.hpp`, `Properties/Logs.hpp` | `GridNodeValues2D = Eigen::ArrayXXd`, `FaceValuesContainer`, `cptr<T> = std::shared_ptr<const T>` |
