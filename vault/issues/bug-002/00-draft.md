---
tags: [черновик, BUG, cpp, const-cast, ub]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: bug/bug-002/remove-const-cast-ub
labels: [bug, critical]
---

# Черновик BUG-002: Устранение UB с const_cast по const-полям классов

## Имя ветки Git
`bug/bug-002/remove-const-cast-ub`

## Метки GitHub (Labels)
`[bug, critical]`

## Канонический заголовок задачи
`BUG-002: Устранение UB с const_cast по const-полям в 11 файлах Injector/`

## 1. Проверенные факты и числа из сессии
Полный поиск `const_cast` по `Injector/` выявил 33 вхождения в 11 заголовочных файлах:
1. `Injector/Solver/FullImplicit/SimpleIterationSolver.hpp` (`L57`, `L80`, `L90`, `L91`, `L137`, `L138`) – запись в `const`-поля `init_capacity`, `init_guess_by_dt`, `cur_guess_by_dt`, `cur_D_guess_DP_by_dt`, `cur_guess`, `cur_D_guess_DP`.
2. `Injector/Model/Heat/HeatSolver.hpp` (`L63`, `L66`, `L68`, `L132`, `L133`) – запись в `const`-поля `tau`, `init_capacity`, `init_guess_by_dt`, `cur_guess_axes1`, `cur_guess_axes2`.
3. `Injector/Solver/CapacityTerm.hpp` (`L67`) – запись в `const Field_t capacity_by_dt`.
4. `Injector/Model/Well/CrossFlow.hpp` (`L75`, `L132`, `L367`, `L370`, `L372`, `L374`, `L382`) – запись в `const` поля `verticle_flux`, `cross_flow_data`, `rfp`, `cross_flow_handler`, `verticle_flux_in_cement`, `wfp`, `verticle_flux_in_well`.
5. `Injector/Model/Well/SomeWell.hpp` (`L172`, `L173`, `L174`) и `Injector/Model/Well/GasWell/SomeWell.hpp` (`L200`, `L201`, `L202`) – запись в `bottom_pressure`, `bottom_rate`, `well_pressure`.
6. `Injector/Model/Well/WellBottomHolePressureControl.hpp` (`L203`) и `Injector/Model/Well/WellBottomHoleRateControl.hpp` (`L201`) – перезапись `const ptr<const hydro_bc_type> hydro_bc`.
7. `Injector/Model/Phases/ThermodynamicParameters.hpp` (`L53`, `L74`, `L91`) – `PointTD::TDProperty::operator=` через `const_cast<RealType&>(val)`.
8. `Injector/Model/Collector/SomeCollector.hpp` (`L550`, `L552`) и `Injector/Model/Collector/MediumProperties.hpp` (`L152`, `L154`) – снятие `const` с `this->permeability`.

## 2. Суть задачи
- Убрать `const` у изменяемых полей состояния, переведя их в приватные/защищённые поля с `const`-геттерами `const T& x() const noexcept` (либо формируя значение до конструирования объекта в фабрике, как в `MediumProperties` / `SomeCollector`).
- В `ThermodynamicParameters.hpp` убрать `const` у `val` (либо сделать обёртку value-типом с приватным `val_` и явным `.value()`).

## 3. Подводные камни и критерии готовности (DoD)
- Часть кода и тестов может читать эти поля напрямую как публичные члены: потребуется аудит мест обращения перед сменой поля на метод.
- [ ] Ноль вхождений `const_cast` в `Injector/` (`python .agents/scripts/check_cpp_style.py Injector/**/*.hpp` не выдаёт `no-const-cast`).
- [ ] Сборка `Release`/`Debug` и полный прогон `ctest` без регрессий.
- [ ] Обновлён `CHANGELOG.md`.
