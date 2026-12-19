---
tags: [physics-to-code, pressure, lc, gp]
date: 2026-04-30
---

# Уравнение давления → код

## LowCompressible: уравнение пьезопроводности

**Уравнение** (lc_formulation, ур. 9–11):
$$\beta\,\frac{\partial P}{\partial t} - \frac{1}{r}\frac{\partial}{\partial r}\!\left(r\,\frac{k}{\mu}\frac{\partial P}{\partial r}\right) = 0, \quad \beta = \phi_0(c_f + c_r)$$

**Реализация:** `Injector/Model/Collector/LiquidCollector.hpp`
Класс `CollectorDataFactory<PhasePropertiesJT, Grid2D>` собирает коэффициенты:
- $\beta = \phi c_t$ → поле `beta` (произведение пористости и полной сжимаемости)
- $k/\mu$ → `mobility_axes2` (подвижность на радиальных гранях)
- Поток через грань $r_{j+1/2}$: $F = 2\pi h_i / \ln(r_{j+1}/r_j) \cdot (k/\mu) \cdot \Delta P$ – знаменатель логарифм, а не линейный шаг (lc_formulation §4.2)

Решатель: `Injector/Solver/FullImplicit/Solver.hpp` – `FullImplicit::Solver::advance(tau)`. Собирает трёхдиагональную СЛАУ по каждому пласту, решает `Eigen::SparseLU`.

Уравнение линейное – один проход, без итераций.

---

## GasProducer: нелинейное уравнение для плотности

**Уравнение** (gp_formulation, ур. 18–19):
$$\phi\,\frac{\partial\rho}{\partial t} - \frac{1}{r}\frac{\partial}{\partial r}\!\left(r\,\frac{\rho k}{\mu}\frac{\partial P}{\partial r}\right) = 0$$

Нелинейность: $\rho = \rho(P,T)$, $\mu = \mu(P,T)$ – табличные функции.

**Реализация:** `Injector/Model/Collector/GasCollector.hpp`
Класс `CollectorDataFactory<FieldGas, Grid2D>`:
- Массовая подвижность $A = \rho k/\mu$ → `laplace_factor_axes2` на гранях (интерполируется по средним $P$, $T$ соседних ячеек)
- Невязка $F_{ij}$ → `Injector/Solver/FullImplicit/SimpleIterationSolver.hpp`

Решатель: `SimpleIterationSolver` – итерации Ньютона. На каждой итерации:
1. Вычислить невязку $\mathbf{F}(\mathbf{P}^{(k)})$
2. Собрать матрицу Якоби $J$ (трёхдиагональная, элементы – gp_formulation §4.2.2)
3. Решить $J\,\delta\mathbf{P} = -\mathbf{F}$, обновить $\mathbf{P}$

Производная плотности $\partial\rho/\partial P = 1/(ZRT) - P(\partial Z/\partial P)/(Z^2RT)$ – вычисляется аналитически через таблицу $Z(P,T)$.

---

## Общее: логарифмическая сетка

В обоих симуляторах поток через радиальную грань содержит $\ln(r_{j+1}/r_j)$ в знаменателе (не $\Delta r$). Это точное решение уравнения Лапласа в радиальных координатах. Грани: $r_{j+1/2} = \sqrt{r_j r_{j+1}}$ (гармоническое среднее в логарифмической метрике).
