---
tags: [session, fix, RFP, GasProducer]
date: 2026-04-26
branch: fix/102/compare-against-python
commit: 0e5bab9
---

# 2026-04-26 — Исправление RFP граничного условия (issue #102)

## Задача
Сравнить GasProducer с Python-прототипом (`d:\Lessons\Grants\2025\GPN\Bugs\102\prototype\`).
Найти причину большого расхождения давлений в пласте.

## Анализ

### Python-прототип
- Управление: `Qstand` — заданный поверхностный расход 2000 м³/сут
- Граничное условие на скважине: `R[0] = flux_right - Qs * rho_s`
- Все члены уравнения нормированы на единицу `2π·h`

### C++ симулятор (RFP-режим)
- `history->rate()` = поверхностный объёмный расход Q_s [м³/с] (из JSON `well_rate`)
- `volume_rfp_w` = нормированные веса (сумма=1) распределения **поверхностного** дебита по слоям
- `volumetric_RFP(rate, z_id)` = `Q_s · w(z)` [м³_н.у./с]

### Найденная ошибка
В `RFPControlFunctorBC::operator()` массовый поток вычислялся как:
```cpp
vol_rfp * fluid.density(T_пл, P_пл)   // [м³_н.у./с] × [кг/м³_пл] — НЕВЕРНО
```
Должно быть:
```cpp
vol_rfp * rho_s                         // [м³_н.у./с] × [кг/м³_н.у.] = [кг/с] — ВЕРНО
```
При P=100 бар, T=350 К для метана: ρ_пл ≈ 70 кг/м³, ρ_s ≈ 0.73 кг/м³ → ошибка в ~96 раз.

Аналогичная ошибка в двух других местах:
- `get_pressure_at_sandface`: формула Дарси использовала поверхностный расход без пересчёта в пластовый
- `set_well_flow_field`: постобработка массовых потоков для FlowField

## Исправления
Файл: `Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp`

| Место | Было | Стало |
|---|---|---|
| BC (призабойная поверхность) | `vol_rfp * ρ(T_пл, P_пл)` + якобиан | `vol_rfp * rho_s`, якобиан = 0 |
| `get_pressure_at_sandface` | `rate * resistivity * μ` | `rate * (ρ_s/ρ_пл) * resistivity * μ` |
| `set_well_flow_field` | `ρ_пл * rate * volume_rfp_w` | `ρ_s * rate * volume_rfp_w` |
| Новое поле `rho_s` | — | инициализируется из `well_base.rho_s` |

## Тесты
Все Release-тесты прошли. `gas_field_SurfacePressure_control_test` падал и до изменений (floating-point артефакт на `WithinRel 1e-10`).

## Следующий шаг
Запустить GasProducer с `gas_launch.json` и сравнить профиль давления с Python-прототипом.
