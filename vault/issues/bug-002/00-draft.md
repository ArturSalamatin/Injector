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
`BUG-002: Устранение UB с const_cast по const-полям в SimpleIterationSolver, SomeCollector и MediumProperties`

## 1. Проверенные факты и числа из сессии
- `Injector/Solver/FullImplicit/SimpleIterationSolver.hpp`:
  - поля `init_capacity`, `init_guess_by_dt`, `cur_guess_by_dt`, `cur_D_guess_DP_by_dt` (`L97-L103`) и `cur_guess`, `cur_D_guess_DP` (`L144-L146`) объявлены как `const Field_t`;
  - изменение этих полей выполняется через `const_cast<Field_t &>(...)` в `L57-L58`, `L80`, `L90-L91`, `L137-L138`.
- `Injector/Model/Collector/SomeCollector.hpp#L550-L552`: `const_cast<FaceProperties::Permeability<Grid2D_rocks_t> &>(this->permeability)` модифицирует `face_vals_axes1` и `face_vals_axes2`.
- `Injector/Model/Collector/MediumProperties.hpp#L152-L154`: аналогичный `const_cast` по `this->permeability`.

## 2. Суть задачи
- Убрать `const` у изменяемых полей состояния и заменить публичный мутируемый доступ на приватные/защищённые не-`const` поля с `const`-геттерами (или перенести обнуление непроницаемых слоёв в фабрику до конструирования объекта `MediumProperties`/`SomeCollector`).
- Проверить все остальные вхождения `const_cast` в `Injector/` и полностью исключить снятие `const` для записи.

## 3. Подводные камни и критерии готовности (DoD)
- Риск: часть вызывающего кода может обращаться к этим полям напрямую как к публичным членам; нужно проанализировать все обращения в `Injector/` и `tests/`.
- [ ] Ноль вхождений `const_cast` в `Injector/` для модификации полей.
- [ ] Сборка `Release`/`Debug` и полный прогон `ctest` без регрессий.
- [ ] Обновлён `CHANGELOG.md`.
