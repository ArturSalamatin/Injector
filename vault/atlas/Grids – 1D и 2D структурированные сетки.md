---
tags: [atlas, grids, discretization]
date: 2026-04-22
updated: 2026-12-16
---

# Grids – 1D и 2D структурированные сетки

Полная таблица координат, измельчителей и отображений приведена в `.agents/project/architecture-map.md` (§2.1).

## Системы координат и 2D сетки

**Файлы:** `CoordinateSystem.hpp`, `CoordinateTypes.h`, `Grids1D.hpp`, `ConcreteGrids.hpp`, `GridsFactory.hpp`, `Grids2D.hpp`, `Map/Grids2DMap.hpp`

```text
CoordinateSystem2D<Axes1_t, Axes2_t> (концепт IStructuredGrid2D: Axes1, Axes2, Dim())
  └── StructuredGrid2D<CoordinateSystem_t>
        ├── StructuredCylinderGrid2DAxisymmetric  ← CylinderCoordinates (Z × R, основная)
        └── StructuredXYGrid2D                   ← Cartesian2DCoordinates (X × Y)

Grid2DMap<left_margin, Grid2D_t>                 ← невладеющее Eigen::Map-отображение без скважины
  └── CylinderGridRock = Grid2DMap<3ll, StructuredCylinderGrid2DAxisymmetric>
```

### 1D сетки и измельчители (`Grids1D.hpp`, `ConcreteGrids.hpp`, `GridRefiners.hpp`)
- Базовые классы: `GridDualStencils` $\to$ `GridDual` $\to$ `AxesGrid<CoordinateType_t>` (`size() = delete`, различать `mesh_size()` и `dual_size()`).
- Конкретные 1D сетки: `RGrid`, `ZGrid`, `XGrid`, `YGrid`, а также `TemporalGridDual` (`History/TemporalGrid.hpp`).
- Измельчители сопряжённой сетки (`GridRefiners.hpp`):
  - вертикальные: `EmptyRefiner`, `RefinerVerticle`, `RefinerVerticle_CrossFlow`;
  - радиальные (база `AbstractRefinerRadial`): `RefinerRadial_UniformWellHoles`, `RefinerRadial_LogWellHoles`.

## Генерация радиальной сетки (логарифмическая)

$$r_i = r_0 \cdot q^i, \qquad \max(r_{i+1} - r_i) \le r_{\max\text{\_step}}$$
Результат: мелкая сетка у ствола скважины, крупная – у внешнего контура.

JSON-параметры:
```json
"r_grid_type": "log",
"r_log_grid": {
  "r_max_step": 0.5,
  "q": 1.05
}
```

## Вертикальная сетка

Послойная разбивка по опорным границам пластов (`Grids::Factory::generate_dual_grid_stencils_from_steps`); внутри непроницаемых слоёв шаг ограничивается `z_minor_step` через `RefinerVerticle` / `RefinerVerticle_CrossFlow`.

## Объёмы и площади граней (цилиндрическая геометрия)

В `R_CylCoord::control_volumes` (`CoordinateTypes.h`) объём радиального кольца вычисляется как $(r_{j+1}^2 - r_j^2)/2$, а в `StructuredCylinderGrid2DAxisymmetric` (`Grids2D.hpp#L245-L276`) учитывается осесимметричный множитель $2\pi$:
- **Объём ячейки:** `its_volumes = V_zr * 2π = π (r_{j+1}^2 - r_j^2) Δz_i`;
- **Горизонтальные грани** (нормаль $\parallel Z$): `face_area_axes1 = second_coord.volumes() * 2π = π (r_{j+1}^2 - r_j^2)`;
- **Радиальные грани** (нормаль $\parallel R$): `face_area_axes2 = first_coord.volumes() * 2π = 2π Δz_i` (множитель радиуса / логарифмические веса учитываются при интерполяции в `FaceProperties.hpp` / `GasCollector.hpp`).

## Индексация и хранение полей на сетке

`to_linear(row, col)` в `StructuredGrid2D` (`Grids2D.hpp`) переводит 2D-индекс в линейный (column-major: `row + col * nz`). `Grid2DMap` (`Grids2DMap.hpp`) смещает столбцы на `left_margin` (`3ll` для коллектора).

```cpp
using GridNodeValues2D    = Eigen::ArrayXX<RealType>; // nz × nr – значения в узлах (Defines.h)
using FaceValuesContainer = GridNodeValues2D;         // значения на гранях (Defines.h#L182)
using cMapGridNodeValues2D = Eigen::Map<const GridNodeValues2D>;
```

## Связанные заметки

- Контрактная карта: `.agents/project/architecture-map.md`
- [[Архитектура проекта – модульная FVM-библиотека на C++20]]
- [[Стек технологий – C++20, Eigen, Catch2, nlohmann_json, OpenMP]]
- [[JSON-конфигурация – структура gas_launch.json]]
