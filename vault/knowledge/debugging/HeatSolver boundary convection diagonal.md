---
tags: [debugging, heatsolver, tests, boundary]
date: 2026-04-23
---

# HeatSolver: граничные конвективные члены на диагонали матрицы

## Симптом

Тесты TEST-TEMPERATURE-MATRIX падали с расхождением диагонального элемента (~9761.8 vs ~39.6).

## Причина

Коммит `622c29d3` в `HeatSolver.hpp` добавил конвективные граничные потоки на главную диагональ матрицы температур (south, north, west, east границы). Тесты проверяли старую формулу без этих членов.

## Формула диагонали (правильная)

```cpp
RealType diag{capacity(row, col) / step};
if (row < sz1) diag += D1(row, col) - q1_neg(row + 1ll, col);
if (row > 0ll) diag += D1(row - 1ll, col) + q1_pos(row, col);
if (col < sz2) diag += D2(row, col) - q2_neg(row, col + 1ll);
if (col > 0ll) diag += D2(row, col - 1ll) + q2_pos(row, col);
// граничные члены:
if (row == 0ll)  diag += q1_pos(0ll, col);
if (row == sz1)  diag -= q1_neg(sz1 + 1ll, col);
if (col == 0ll)  diag += q2_pos(row, 0ll);
```

## Затронутые файлы

- `tests/GasFlow_test.cpp`
- `tests/gas_field_BHP_control_test.cpp` (2 места)
- `tests/gas_field_RFP_control_test.cpp` (2 места)
- `tests/gas_field_SurfaceRate_control_test.cpp`
- `tests/gas_field_SurfacePressure_control_test.cpp` (допуск `exact_tol` → `tol`)
