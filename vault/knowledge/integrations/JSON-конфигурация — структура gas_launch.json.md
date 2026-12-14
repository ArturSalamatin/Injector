---
tags: [integration, config, json]
date: 2026-04-22
---

# JSON-конфигурация — структура gas_launch.json

Главный конфиг для `GasProducer`. Находится в `tests/test_data/gas_launch.json`.

## Верхний уровень

```json
{
  "well":       { ... },   // параметры НКТ
  "fluid":      { ... },   // свойства флюида
  "collector":  { ... },   // свойства коллектора (массивы на 18 слоёв)
  "grid":       { ... },   // параметры расчётной сетки
  "completion": { ... },   // конструкция скважины
  "history":    { ... }    // временная история и управление
}
```

## Секция `well`

```json
"well": {
  "tube_diameter": 0.1,    // внутренний диаметр НКТ, м
  "friction_factor": 0.015,// коэффициент трения
  "rho_m": 1.0,            // средняя плотность флюида в НКТ, кг/м³
  "p_m": 100               // среднее давление, атм
}
```

## Секция `fluid`

Для газа — пути к CSV-таблицам:
```json
"fluid": {
  "density_path": "input/density.csv",
  "viscosity_path": "input/viscosity.csv",
  "specific_heat_capacity_path": "input/specific_heat_capacity.csv",
  "joule_thomson_path": "input/joule_thomson.csv",
  "adiabatic_factor_path": "input/adiabatic_factor.csv",
  "standard_temperature": 273,
  "standard_pressure": 1
}
```

Для жидкости — скалярные значения (`density`, `viscosity`, `heat_conductivity`, `joule_thomson`…).

## Секция `collector` (массивы длиной 18)

```json
"collector": {
  "thickness": [...],              // толщины слоёв, м
  "is_perforated": [...],          // 0/1 — перфорирован ли слой
  "porosity": [...],               // безразмерная
  "permeability": [...],           // м²
  "external_pressure": [...],      // пластовое давление, атм
  "rate_division_type": "KH",      // "KH" | "explicit"
  "medium_compressibility": [...], // только для жидкости
  "heatConductivity": [...],
  "solidDensity": [...],
  "solidSpecificHeatCapacity": [...],
  "cross_flow": { "from_coord": [], "to_layers": [] },
  "hydrostat": { "z_ref": 787.5 },
  "geotherma": {
    "type": "interpolate",         // "const" | "interpolate"
    "interpolate": { "z_nodes": [...], "t_vals": [...] }
  }
}
```

## Секция `grid`

```json
"grid": {
  "z_minor_step": 20,              // шаг по Z, м
  "r_start": 0,
  "r_end": 20,
  "r_grid_type": "log",            // "log" | "uniform"
  "r_log_grid": { "r_max_step": 0.5, "q": 1.05 }
}
```

## Секция `completion`

Описывает НКТ, затруб, обсадку, цемент — вложенные объекты с полями `inner_radius`, `radial_thickness`, `heat_conductivity`, `density`, `specific_heat_capacity`, `depth_interval`.

## Секция `history`

```json
"history": {
  "t_unit": "d",                   // единица времени: "d" (сутки)
  "t_minor_step": 1,               // шаг интегрирования
  "history_type": "dynamic",       // "static" | "dynamic"
  "control_type": "RFP",           // тип управления скважиной
  "dynamic": {
    "t_major_step": [1.0, 1.0, ...],
    "well_rate": [0.00231, ...],
    "pressure": [350, ...],
    "inlet_temperature": [293, ...]
  }
}
```

## Связанные заметки

- [[GasWrapper — интерфейс газового симулятора]]
- [[Wrapper — интерфейс жидкостного симулятора]]
- [[Grids — 1D и 2D структурированные сетки]]
- [[Управление скважиной — RFP и другие стратегии]]
