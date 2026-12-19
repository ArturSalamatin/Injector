---
tags: [physics-to-code, adamov, gp, thp]
date: 2026-04-30
---

# Формула Адамова → код

## Физика (gp_formulation §2.8.4)

Связывает забойное давление $P_\bh$, устьевое $P_\wh$ и дебит $Q_s$ для вертикальной скважины:

$$P_\bh^2 = P_\wh^2\,e^{2aL} + b\,Q_s^2$$

Коэффициенты:
$$a = \frac{\rho_m g}{p_m}, \qquad b = \frac{8f\rho_s^2}{D^5\pi^2}\,\frac{p_m}{\rho_m}$$

$L = z_\bh - z$ – расстояние от текущей точки до точки привязки (нижняя точка НКТ).

## Реализация: AdamovPressureFactory

**Файл:** `Injector/Properties/LogsFactory.hpp`, структура `AdamovPressureFactory`

Конструктор принимает: `z_ref` (глубина точки привязки), `fluid` (для вычисления $\rho_s$), `grid` (узлы по вертикали), параметры скважины `rho_m`, `p_m`, `d` (диаметр), `f` (коэффициент трения).

Вычисляет в конструкторе:
- `alpha` = $a = \rho_m g / p_m$
- `beta` = $b = 8f\rho_s^2 p_m / (d^5 \pi^2 \rho_m)$

Метод `create(p_ref, Q_mass)`:
- Ниже `z_ref`: гидростатика $P(z) = p_\mathrm{ref} + \bar\rho\,g(z - z_\mathrm{ref})$
- Выше `z_ref`: формула Адамова $P^2(z) = p_\mathrm{ref}^2\,e^{2a(z_\mathrm{ref}-z)} + b\,Q_\mathrm{mass}^2/\rho_s^2$

## Входные параметры из gas_launch.json

Узел `well`:
```json
{
  "tube_diameter": 0.1,      // D, м
  "friction_factor": 0.015,  // f (коэффициент Дарси–Вейсбаха)
  "rho_m": 1.0,              // ρ_m, кг/м³ – плотность в характерной точке ствола
  "p_m": 100                 // p_m, атм – давление в той же точке
}
```

`friction_factor` – **входной параметр**, не вычисляется по формуле ВНИИГаза автоматически. Типовое значение для стальных НКТ ≈ 0.015.

## Где используется

- Контроль THP: `GasWells::WellSurfacePressureControl` использует `AdamovPressureFactory` для связи $P_\bh$ и $Q_s$ в уравнении граничного условия
- Контроль RFP в GP: после сходимости итераций Ньютона вызывается `well_pressure_factory.create(p_ref, Q_mass)` для построения профиля давления в стволе
- Аналогичный класс `HydrostaticPressureFactory` используется в LC (только гидростатика, без трения)
