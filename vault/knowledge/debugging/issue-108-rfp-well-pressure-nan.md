---
tags: [debugging, rfp, well-pressure, adamov, nan]
date: 2026-05-02
issue: 108
---

# Issue 108: RFP — программа падает при Q=200 000 м³/сут

## Симптом
`PhysicallyUnfeasibleRegime` на t=0 с сообщением `P_bot=0 Pa`.

## Причина
Коммит `5384af22` заменил явный NaN в `well_pressure` (RFP) на вычисление по формуле Адамова с `p_ref = collector_pressure(z_ref_id, 0)`. Если `z_ref` попадает в непроницаемый слой — давление там 0, формула Адамова падает.

## Правило
В RFP режиме `well_pressure` и `p_ref` **всегда NaN** — опорное давление в скважине физически не определено.

## Исправление
Удалён `AdamovPressureFactory` из `WellReservoirFlowProfileControl`. `well_p` и `p_ref` задаются `quiet_NaN()` явно. Коммит `7a723c8d`, ветка `fix/108/program-fails`.
