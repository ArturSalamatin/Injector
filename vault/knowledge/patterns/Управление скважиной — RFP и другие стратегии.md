---
tags: [pattern, well, control, boundary-conditions]
date: 2026-04-22
---

# Управление скважиной — RFP и другие стратегии

## Стратегии управления (газ)

| Класс | Тип управления | Задаётся |
|---|---|---|
| `WellSurfaceRateControl` | Поверхностный дебит | `well_rate` [м³/сут в ст. усл.] |
| `WellSurfacePressureControl` | Давление на устье | `pressure` [атм] |
| `WellBottomHolePressureControl` | Забойное давление (BHP) | `pressure` [атм] |
| `WellReservoirFlowProfileControl` | Профиль притока (RFP) | `well_rate` + веса |

В JSON: `"control_type": "RFP"` / `"SurfaceRate"` / `"SurfacePressure"` / `"BHP"`

## Стратегии управления (жидкость)

- `WellBottomHoleRateControl`
- `WellBottomHolePressureControl`
- `WellReservoirFlowProfileControl`

## RFP — Reservoir Flow Profile (самый сложный)

Алгоритм:
1. Вычислить потенциал пласта по каждому перфорированному слою: `q_i ~ k_i·h_i·(P_пл,i - P_заб)`
2. Распределить суммарный дебит Q пропорционально потенциалу
3. Итеративно скорректировать P_заб до достижения Q_цел

Задание весов:
- `"KH"` — автоматически по произведению проницаемость × толщина
- `"explicit"` — массив `"weights"` в JSON

## Ключевые граничные условия на скважине

Скважина — **West граница** (r=0) расчётной области:
- Каждый слой: источниковый член в СЛАУ давления
- Дебит слоя входит в правую часть СЛАУ как `Q_i / V_i`

## Связанные заметки

- [[Solvers — FullImplicit и SplittingMethod]]
- [[JSON-конфигурация — структура gas_launch.json]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
