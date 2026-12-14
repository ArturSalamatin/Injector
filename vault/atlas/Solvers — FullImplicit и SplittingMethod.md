---
tags: [atlas, solver, numerical-methods]
date: 2026-04-22
---

# Solvers — FullImplicit и SplittingMethod

## FullImplicit::Solver

**Файл**: `Injector/Solver/FullImplicit/Solver.hpp`

Безусловно устойчивая схема (можно брать сколь угодно большой шаг по времени).

### Шаблонные параметры
```cpp
template<
    typename Grid2D_t,
    typename Capacity_t,
    typename ConvectionTermFactory_t,
    typename BC_t>
struct Solver;
```

### Алгоритм `advance(tau)`
1. Собрать разреженную матрицу A (трёхдиагональный блочный вид)
2. Применить ГУ через `GeneralBC`
3. Решить `A·u^{n+1} = RHS` → **Eigen SparseLU**
4. Сохранить состояние

### Вспомогательные решатели
- `SimpleIterationSolver.hpp` — итерации простой точки
- `WellRateControlSolver.hpp` — ГУ на скважину интегрированы в СЛАУ

---

## SplittingMethod::Solver (ADI)

**Файл**: `Injector/Solver/SplittingMethod/Solver.hpp`

Метод переменных направлений (Alternating Direction Implicit).

### Алгоритм
```
Шаг 1 (SplitX): решить трёхдиаг. СЛАУ вдоль Z при фиксированных R
Шаг 2 (SplitY): решить трёхдиаг. СЛАУ вдоль R при фиксированных Z
```

Каждый шаг — трёхдиагональная система (эффективнее SparseLU).

### Файлы
| Файл | Роль |
|---|---|
| `Solver.hpp` | Оркестрация, порядок расщепления |
| `BaseSplit.hpp` | Базовый класс шага расщепления |
| `SplitX.hpp` | Расщепление вдоль первой координаты (Z) |
| `SplitY.hpp` | Расщепление вдоль второй координаты (R) |

---

## Выбор между схемами

→ [[Выбор FullImplicit против SplittingMethod]]

## Граничные условия

`BoundaryConditions.hpp` содержит шаблон `GeneralBC` — унифицированный способ задания ГУ для любого решателя.

Для температуры — четыре границы:
- **West** (r=0): скважина — ГУ I или II рода
- **East** (r=R_e): геотерма — ГУ I рода
- **South** (z=дно): фиксированная T
- **North** (z=верх): поток × T_inlet

## Связанные заметки

- [[Выбор FullImplicit против SplittingMethod]]
- [[Model — коллектор, скважина, тепло, гидродинамика, фазы]]
- [[Архитектура проекта — модульная FVM-библиотека на C++20]]
