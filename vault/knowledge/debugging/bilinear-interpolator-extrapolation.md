# Баг: билинейная экстраполяция даёт отрицательную плотность

## Симптом
`LU decomposition failed!` при BHP-управлении с CSV-таблицами, у которых `P_min > 0`.

## Причина
В `SomePhaseTableProperty` (GasPhaseProperties.hpp) индекс ячейки зажимается, но значение `p` в формуле – нет. При `p < P_ax[0]` вес `(p - P_l)` становится отрицательным → экстраполяция → физически бессмысленные значения (rho < 0).

## Где
`Injector/Model/Phases/GasPhaseProperties.hpp`  
Методы: `bilinear_interpolator`, `T_diff`, `P_diff`

## Исправление (коммит a08752f0)
```cpp
const auto t_c = std::clamp(static_cast<RealType>(t), T_l, T_r);
const auto p_c = std::clamp(static_cast<RealType>(p), P_l, P_r);
// использовать t_c, p_c вместо t, p в формуле
```

## Когда воспроизводится
Непроницаемые слои с `external_pressure = 0` при таблицах, начинающихся с `P_min > 0` (например, 1 бар).

## Решение по экстраполяции
Принято: константная экстраполяция (clamp). Вывод предупреждений в cerr – не нужен.
