---
tags: [physics-to-code, well-controls, lc, gp]
date: 2026-04-30
---

# Контроли на скважине → код

Каждый контроль реализован отдельным классом в `Injector/Model/Well/` (LC) и `Injector/Model/Well/GasWell/` (GP). Все классы реализуют интерфейс `SomeWell` и различаются типом граничного условия на призабойной грани.

---

## RFP — Reservoir Flow Profile

**Физика** (lc §2.8.1, gp §2.8.1): задан суммарный расход $Q$ и его распределение по пластам $w_i$ ($\sum w_i = 1$, $w_i$ могут быть отрицательными). ГУ II рода на $r = r_w$.

**LC:** `Model/Well/WellReservoirFlowProfileControl.hpp`
- ГУ: $\dot{m}_i = w_i Q$ (объёмный расход), задаётся в `RFPControlFunctorBC::operator()`
- После решения: $P_\mathrm{well}(z_i) = P_{1,i} + Q_i R_i$ через `get_pressure_at_sandface()`
- Сопротивление $R_i = w_i / T_{1/2}^w$; вычисляется раз в конструкторе (`set_resistivity`)

**GP:** `Model/Well/GasWell/WellReservoirFlowProfileControl.hpp`
- ГУ: $\dot{m}_i = w_i Q_s \rho_s$ (массовый расход в условиях пользователя)
- Поскольку $\rho_s$ — константа, вклад в матрицу Якоби равен нулю
- После сходимости Ньютона: давление в скважине строится через `AdamovPressureFactory::create(p_ref, Q_mass)` (gp §2.5)

---

## BHP — BottomHole Pressure

**Физика** (lc §2.8.2, gp §2.8.2): задано $P_\bh(t)$. ГУ III рода (Дюпюи) — поток пропорционален $(P_\mathrm{well} - P_{1,i})$.

**LC:** `Model/Well/WellBottomHolePressureControl.hpp`
- Тип граничного условия: добавляет $+T_{1/2}^w$ к диагонали, $+T_{1/2}^w P_\mathrm{well}$ в правую часть СЛАУ

**GP:** `Model/Well/GasWell/WellBottomHolePressureControl.hpp`
- То же, но $T_{1/2}^w = 2\pi h_i/\ln(r_1/r_w) \cdot \rho_{1,i}k_i/\mu_{1,i}$ (массовая трансмиссивность)
- Давление в скважине $P_\mathrm{well}(z_i)$ берётся из гидростатики \eqref{eq:hydrostatic_gp} ниже $z_\bh$ и из Адамова выше

---

## BHR — BottomHole Rate

**Физика** (lc §2.8.3, gp §2.8.3): задан суммарный расход $Q$; $P_\bh$ — дополнительная неизвестная. Система расширяется на 1 уравнение $\sum Q_i = Q$.

**LC:** `Model/Well/WellBottomHoleRateControl.hpp`
- Использует тот же FullImplicit-решатель, добавляет строку и столбец для $P_\bh$

**GP:** `Model/Well/GasWell/WellSurfaceRateControl.hpp`
- **Важно:** `WellSurfaceRateControl` — это BHR в GP (контроль по расходу в условиях пользователя $(P_s, T_s)$, не в стандартных атмосферных)
- Расход каждого пласта: $Q_{s,i} = Q_{\mathrm{res},i}\,\rho_{1,i}/\rho_s$ (пересчёт через плотности, без явного Z-фактора)

---

## THP — Tubing Head Pressure (только GP)

**Физика** (gp §2.8.4): задано устьевое давление $P_\wh(t)$. Связь с $P_\bh$ и $Q_s$ — формула Адамова.

**GP:** `Model/Well/GasWell/WellSurfacePressureControl.hpp`
- Добавляет дополнительное уравнение из формулы Адамова в матрицу Якоби
- Производная $\partial Q_s/\partial P_{i0}$ добавляется в соответствующую строку Якоби
- Коэффициенты $a = \rho_m g/p_m$ и $b = 8f\rho_s^2 p_m/(D^5\pi^2\rho_m)$ — из `AdamovPressureFactory`; параметры `rho_m`, `p_m`, `f`, `d` читаются из `gas_launch.json → well`

---

## WFP — Well Flow Profile

**Физика** (lc §2.9, gp §2.9): профиль массового расхода вдоль ствола. Формируется для всех контролей и используется как конвективный поток в тепловой задаче.

**Реализация:** `Model/Well/SomeWell.hpp`, метод `set_well_flow_field()`
- Суммирует расходы пластов снизу вверх с учётом ЗКЦ (`verticle_flux_in_well`, `verticle_flux_in_cement`)
- Результат сохраняется в `FlowField` и передаётся в `HeatSolver` через `FlowFactory`

---

## Соответствие имён классов и контролей

| Контроль | LC класс | GP класс |
|---|---|---|
| RFP | `WellReservoirFlowProfileControl` | `GasWells::WellReservoirFlowProfileControl` |
| BHP | `WellBottomHolePressureControl` | `GasWells::WellBottomHolePressureControl` |
| BHR | `WellBottomHoleRateControl` | `GasWells::WellSurfaceRateControl` |
| THP | — | `GasWells::WellSurfacePressureControl` |
