---
tags: [physics-to-code, heat, lc, gp]
date: 2026-04-30
---

# Уравнение теплообмена → код

## Итоговое уравнение (оба симулятора)

**Уравнение** (lc_formulation §3.1, gp_formulation §3.1):
$$C_p^\mathrm{eff}\frac{\partial T}{\partial t} + \rho c_p\mathbf{v}\cdot\nabla T = \operatorname{div}(\lambda\nabla T) + \rho c_p\varepsilon_I(\mathbf{v}\cdot\nabla P) + \phi(1+\rho c_p\varepsilon_I)\frac{\partial P}{\partial t}$$

Слагаемые правой части: теплопроводность + эффект Джоуля–Томсона (от $\nabla P$) + адиабатический (от $\partial P/\partial t$). Единица в коэффициенте при $\partial P/\partial t$ обязательна – адиабатический нагрев есть даже для идеального газа.

## Реализация: HeatSolver

**Файл:** `Injector/Model/Heat/HeatSolver.hpp`
Класс `EqSolver::Heat::FullImplicit::FullImplicitSolver<Grid2D, Capacity, Laplace, Convection, BC, JT>`.

- `Capacity` → $C_p^\mathrm{eff} V_{ij} / \tau$ (временной член). Вычисляется однократно в `start_divide_by_time_step(tau)`.
- `Laplace` → кондуктивные потоки $\lambda_r$, $\lambda_z$ на гранях. Нелинейные коэффициенты берутся с **предыдущего** временного слоя (`set_start`) и не пересчитываются внутри шага.
- `Convection` → конвективные потоки $\dot{m}^+$, $\dot{m}^-$ по схеме upwind (lc_formulation §4.3.1). Разделение на $\dot{m}^+ = \max(\dot{m},0)$ и $\dot{m}^- = \min(\dot{m},0)$.
- `JT` → слагаемые $S_{JT}$ и $S_{ad}$. Вычисляется в `JT_FieldFactory`.

Метод `advance(tau)` → собирает матрицу и правую часть, применяет ГУ, решает SparseLU. Один проход (нет итераций внутри шага).

## Слагаемое Джоуля–Томсона: JT_FieldFactory

**Файл:** `Injector/Properties/JT_FieldFactory.hpp` (и `CompressibleGasTempSolverFactory.hpp`)

Для **LowCompressible** (`PhasePropertiesJT`): $\varepsilon_I \approx -1/(\rho c_p)$, эффект мал. Используется полный класс JT.

Для **GasProducer** (`FieldGas`): $\varepsilon_I = (T\alpha_T - 1)/(\rho c_p)$, где $\alpha_T = 1/T - (1/Z)(\partial Z/\partial T)_P$ (gp_formulation §3.2). Эффект существен ($\approx 0.3$ К/МПа).

Для модели `PointGas` (упрощённая): используется `EmptyJT` – заглушка, обнуляющая оба слагаемых. Выбор в compile-time через `std::conditional_t<is_same_v<Fluid, PointGas>, EmptyJT, JT<...>>`.

## Расчётная область для температуры

Тепловая задача решается **во всей** области $r \in [0, r_e]$, включая скважину. В непроницаемых пластах ($k=0$, $\phi=0$) $S_{JT}$ и $S_{ad}$ автоматически обнуляются. В скважинных ячейках $\phi$ задаётся особым образом (lc_formulation §3.3.1, gp_formulation §3.4.1): $\phi=1$ в НКТ, $\phi \approx 0$ в цементе.

## Анизотропная теплопроводность скважины

`Injector/Model/Collector/SomeCollector.hpp`, метод `HeatProps::apply_well(completion)`:
- **Радиальное** направление: $1/\lambda_r^\mathrm{cas} = \sum \ln(r_{o,i}/r_{i,i})/\lambda_i$ (последовательные сопротивления НКТ+затруб+колонна). В потоке: $\lambda_r \to \infty$.
- **Вертикальное** направление: $\lambda_z^\mathrm{cas} A_\mathrm{cas} = \sum \lambda_i A_i$ (параллельные пути).
- Тепловые сопротивления $\zeta_0(r_1)$ и $\zeta_{02}(r_2)$ задают проводимости на гранях скважина–обсадка–цемент (lc_formulation §3.3.4).

## Эффективный центр ячейки обсадки

`Injector/Model/Completion.hpp`, метод `ExtrudedCasing::radial_node_position()`:
Находит $r_\mathrm{node}$ как взвешенное по $(\rho c_p)_i$ «лоградиальное» среднее через интегралы $I_i = 2\pi(\rho c_p)_i\int r\ln r\,dr$ (lc_formulation Приложение А). Это нетривиально: наивное $r=(r_{ti}+r_{co})/2$ некорректно при разных теплоёмкостях слоёв.
