---
tags: [session, build, tests, fix]
date: 2026-04-23
---

# 2026-04-23 — Чистая сборка, тесты, GasProducer, LowCompressible

## Задача

1. Собрать все цели с чистого листа (тесты, исполняемые файлы, документация)
2. Проверить, что все тесты проходят
3. Проверить, что GasProducer.exe и LowCompressible.exe собираются, выполняются без ошибок и результаты в CSV физичны

## Результат

- Все **33 теста** проходят
- **GasProducer.exe** — работает, 18 CSV, данные физически корректны
- **LowCompressible.exe** — работает, 20 CSV, данные физически корректны
- Коммит: `db257f99` — `fix: build errors, test diagonal formulas, tolerances after HeatSolver boundary update`

## Исправленные ошибки

### 1. MSVC abbreviated templates (C2100)
`JT_FieldFactory.hpp` — `const auto &rates_factory` → `template<typename RatesFactory_t>`  
Причина: MSVC C++20 не поддерживает abbreviated templates при deduction нескольких типов.  
→ [[decision: JT_FieldFactory explicit template fix]]

### 2. Template alias CTAD (C2641)
`JT_FieldFactory.hpp` — `JT_SpatialComponent{...}` → `Field{...}`  
Причина: CTAD с template alias не работает в C++20 (только C++23).

### 3. Недостающий аргумент `overall_temperature`
`run_heat_test.hpp` (×2), `heat_compressible_fluid_field_RFP_control_test.cpp` (×1)  
Причина: `CompressibleRatesFactory` получил новый параметр в ветке GasSimulatorRelease, call-sites не обновлены.

### 4. Отсутствующие ключи в JSON
`tests/test_data/gasflow_test_data.json` — добавлены `joule_thomson_path`, `adiabatic_factor_path`

### 5. Граничные члены в формуле диагонали матрицы температур
5 тест-файлов (6 мест) — добавлены три условия:
```cpp
if (row == 0ll)  diag += q1_pos(0ll, col);
if (row == sz1)  diag -= q1_neg(sz1 + 1ll, col);
if (col == 0ll)  diag += q2_pos(row, 0ll);
```
Причина: `HeatSolver.hpp` коммит `622c29d3` добавил конвективные граничные члены на диагональ, тесты не обновились.  
→ [[debugging: HeatSolver boundary convection diagonal]]

### 6. Точность допуска
`gas_field_SurfacePressure_control_test.cpp` стр. 303, 306 — `exact_tol=1e-12` → `tol=1e-8`  
Причина: floating-point даёт ~2e-10 относительную погрешность.

## Физичность результатов

**GasProducer.exe** (RFP-режим):
- Давление вдоль скважины: 33.7–37.3 МПа (гидростатика) ✓
- Расход: 2.315×10⁻³ кг/с только в перфорированном слое (z=787.5 м) ✓
- Забойное давление: 352.4 атм, стабильное ✓

**LowCompressible.exe** (RFP-режим):
- Расход: 2.315×10⁻³ м³/с, стабильный ✓
- Забойное давление: NaN — запроектировано (`WellReservoirFlowProfileControl` не решает давление в RFP-режиме) ✓

## Для запуска exe

Рядом с exe нужны:
- `separators.json`
- `input/` с CSV (`density`, `viscosity`, `specific_heat_capacity`, `joule_thomson`, `adiabatic_factor`)
- `gas_launch.json` / `injector_launch.json` (из `tests/test_data/`)
- папки `output/pressure/`, `output/rate/`, `output/well/`
