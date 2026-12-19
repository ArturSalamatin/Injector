---
tags: [черновик, план, DEBT, сетка, граничные-условия, регрессия]
date: 2026-12-19
status: черновик
source: сессия 2026-12-19
branch: debt/debt-009/remove-boundary-center-shift
base: project-setup
priority: P1
labels: [debt, code, tests]
related: [FEAT-005, FEAT-006, BUG-001]
---

# Черновик DEBT-009: Устранение сдвига граничных центров ячеек (`±1e-12`) в `CoordinateTypes` и переход на граничные ГУ с проверкой `LowCompressible` и `GasProducer`

## Метаданные задачи
- **Канонический заголовок:** `DEBT-009: Устранение сдвига граничных центров ячеек (±1e-12) в CoordinateTypes и переход на граничные ГУ с проверкой LowCompressible и GasProducer`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `debt/debt-009/remove-boundary-center-shift`
- **Метки GitHub:** `[debt, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** При проектировании модели скважины без расчёта окружающих пород (внешняя граница на внешней стенке цемента $r_w$, ячейка цемента `col(2)`) обнаружено, что в `Injector/Grids/CoordinateTypes.h` метод `cell_centers` принудительно сдвигает центры первой и последней ячеек к границам области на `tol = 1e-12`, а восточное граничное условие Дирихле (`EquationView::set_type_I`) перезаписывает всю строку крайней ячейки (уничтожая её теплоёмкость, осевую проводимость и конвективный баланс), вместо того чтобы задавать условие на внешней грани ячейки.
- **Входит в задачу (In-scope):**
  - Аудит и устранение принудительного сдвига центров граничных ячеек (`out.head(1) = nodes.head(1) + 1e-12`, `out.tail(1) = nodes.tail(1) - 1e-12`) в `R_CylCoord::cell_centers` и `CartesianCoordinate::cell_centers` (`Injector/Grids/CoordinateTypes.h`).
  - Перевод восточных (и проверка западных при наличии ГУ I рода) граничных условий на истинно граничную полушаговую дискретизацию (без перезаписи баланса крайней ячейки `set_type_I`), включая:
    - поддержку `BCType::third` в `GeneralBC::set_east_val` (`Injector/Solver/BoundaryConditions.hpp`);
    - корректный полушаговый учёт теплообмена и конвективного притока на внешней границе в `HeatSolver` / `FullImplicit::Solver` без двойного сложения `Q_conv` на диагонали;
    - заполнение потока на внешней грани `axes2_value.col(second_size)` в `SomeRatesFactory` (`Injector/Model/Hydrodynamic/SomeRatesFactory.hpp`) для полноразмерной сетки (`second_size > 3`);
    - перевод восточного ГУ по давлению ($P = P_e$ на $r_e$) в гидродинамике `LowCompressible` и `GasProducer` (включая корректный нелинейный вклад подвижности $K(P,T)$ в невязку и Якобиан `GasProducer`) на полушаговую проводимость к грани $r_e$, чтобы отказ от `-1e-12` не сместил радиус контура питания внутрь области на $\Delta r_{\max}/2$.
  - Полная проверка работоспособности и численной регрессии существующих симуляторов `LowCompressible`, `GasProducer` и всего комплекта Catch2-тестов (`ctest`), а также анализ влияния на `BUG-001`.
- **Не входит (Out-of-scope):**
  - Специфическая конфигурация модели «только скважина» без расчёта пород (3 радиальных столбца `[0, r_w]`, отвязка `HeatBC` от `get_pressure_field().rightCols(2ll)` и 4-узловые рефайнеры `GridRefiners`) – вынесено в `FEAT-005`.
  - Ввод и формулы конечного коэффициента теплоотдачи в породы $\alpha_{\mathrm{rock}}(z, t)$ – вынесено в `FEAT-006`.
  - Переход на криволинейные/наклонные скважины (`MD`/`TVD`) – `FEAT-001`..`FEAT-004`.
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-005`
  - `Зависит от:` `–`

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- `Injector/Grids/CoordinateTypes.h:249-281` (`R_CylCoord::cell_centers`): вычисляет объёмные логарифмические центры $r_{\mathrm{center}}$, проверяет `assert(out(idx) > nodes(idx))` и `assert(out(idx) < nodes(idx + 1ll))`, после чего на строках `276-278` перезаписывает граничные центры:
  ```cpp
  const RealType tol = 1e-12;
  out.head(1ll) = nodes.head(1ll) + tol;
  out.tail(1ll) = nodes.tail(1ll) - tol;
  ```
- `Injector/Grids/CoordinateTypes.h:98-113` (`CartesianCoordinate::cell_centers`): аналогичный сдвиг на строках `108-110`:
  ```cpp
  const RealType tol = 1e-12;
  out.head(1ll) = nodes.head(1ll) + tol;
  out.tail(1ll) = nodes.tail(1ll) - tol;
  ```
  При этом на осях `South` и `North` тепловой и гидродинамической задач используются ГУ II рода (`IC_BC.hpp:150-170`, `WellBottomHolePressureControl.hpp:93-102`), а `face_interpolator` (`CoordinateTypes.h:148-163`, `FaceProperties.hpp:33-49`) между первой и второй ячейками по $z$ использует сдвинутый `mesh_nodes(0)` на расстоянии полного шага `z_1 - z_0` вместо `(z_1 - z_0)/2`.
- `Injector/Solver/EquationView.hpp:123-163`:
  - `set_type_I` обнуляет внедиагональные элементы строки `diag_id`, ставит `matrix(diag_id, diag_id) = desc.factor` (1.0) и `rhs = desc.value`, полностью затирая ёмкостной, осевой диффузионный и конвективный члены граничного контрольного объёма.
  - `set_type_III` прибавляет `desc.value * desc.factor` к `rhs` и `desc.factor` к `matrix(diag_id, diag_id)`, сохраняя все прочие слагаемые баланса ячейки.
- `Injector/Solver/BoundaryConditions.hpp:256-275` (`GeneralBC::set_east_val`): поддерживаются только `BCType::first` и `BCType::second`; при `BCType::third` срабатывает `assert(false)` (в отличие от `set_west_val` на строках `225-247`, где `BCType::third` реализован).
- `Injector/Model/Heat/HeatSolver.hpp:340-341`: в `assemble_matrix` уже добавляется конвективный уход через восточную грань (при притоке внутрь области, когда `cur_guess_neg_axes2 < 0`):
  ```cpp
  main_diag_coeffs.rightCols(1) -= convection_factor.cur_guess_neg_axes2.rightCols(1);
  ```
  Что вносит $+Q_{\mathrm{conv}, i}$ в диагональ матрицы для крайнего столбца. Если `set_type_III` дополнительно передаст $Q_{\mathrm{conv}, i}$ в `factor`, диагональный член удвоится.
- `Injector/Model/Hydrodynamic/SomeRatesFactory.hpp:213-229`: для полной сетки (`second_size > 3`) цикл заполняет `axes2_value.col(full_field_col)` только для `full_field_col < second_size`, поэтому крайний восточный столбец `axes2_value.col(second_size)` (внешняя грань $r_e = \mathrm{dual\_back}()$) остаётся равным `0.0`.
- `Injector/Model/Collector/SomeCollector.hpp:1418-1420` и `1616-1618`: `zeta_02(grid2D->second_coord().mesh_nodes(2ll))` явно ожидает истинный центр ячейки цемента `col(2)` (и при `N_r > 3` это внутренняя ячейка, не сдвинутая на `1e-12`, а при `N_r == 3` она стала бы сдвинутой к `r_w - 1e-12`).
- `Injector/Grids/Map/Grids2DMap.hpp:201` (`CylinderGridRock`): отображает сетку со сдвигом `left_margin = 3`, поэтому `grid2D_rocks->second_coord().mesh_nodes(0ll)` соответствует столбцу `col(3)` (первая ячейка пласта, не сдвинутая), а `mesh_nodes(last)` соответствует последнему столбцу полной сетки (сейчас сдвинутому к `r_e - 1e-12`).
- Восточное ГУ Дирихле $P = P_e$ в гидродинамике задаётся через `BCType::first` (`set_type_I`) во всех контролях:
  - `Injector/Model/Well/WellReservoirFlowProfileControl.hpp:74-79`
  - `Injector/Model/Well/WellBottomHolePressureControl.hpp:81-86`
  - `Injector/Model/Well/WellBottomHoleRateControl.hpp:83-88`
  - `Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp:93-99`
  - `Injector/Model/Well/GasWell/WellBottomHolePressureControl.hpp:102-108`
  - `Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp:102-107`
  - `Injector/Model/Well/GasWell/WellSurfacePressureControl.hpp:102-107`
- `tests/includes/IC_BC.hpp:124-134, 160-170`: в `FunctorBC` восточная граница для добычи использует `BC_I(geotherma(z_id))`, для закачки `BC_II(0.0)`. Попутно замечено в `IC_BC.hpp:164`: на нижней границе `North` записано `std::min(0.0, flow) * T` без знака минус, хотя `HeatSolver.hpp:338` вычитает `neg_axes1` из диагонали (работает лишь пока на забое `flow_axes1 = 0`).

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- Проверить все места в `Injector/` и `tests/`, где предполагается `mesh_nodes(0) == dual_front()` или `mesh_nodes(last) == dual_back()` (включая `InitialCondition`, `WellHoles`, `IncompressibleFluid`, `SplittingMethod/Solver.hpp`, `FaceInterpolator` и все тесты в `tests/*_test.cpp`).
- Проверить влияние удаления сдвига `±1e-12` в `CartesianCoordinate::cell_centers` (`Z`-ось): не ухудшит ли это точность существующих тестов и как оно взаимодействует с `face_interpolator` по $z$ и с `Well` (`mesh_nodes(z_id)`).
- Определить способ задания восточного ГУ по давлению на $r_e$ после удаления `-1e-12`:
  - Вариант А: перевод восточного ГУ по давлению на полушаговую проводимость $T_{\mathrm{ext},i} = \frac{2\pi h_i}{\ln(r_e / r_{N_r-1})} A_{i,N_r-1}$ (для `GasProducer` – с учётом нелинейности $K(P, T)$ в невязке и Якобиане через `BC_II_Newton` / `BC_III`, аналогично призабойному ГУ в `GasWell/WellBottomHolePressureControl.hpp:90-99`).
  - Вариант Б: перенос граничной оценки подвижности или добавление фиктивного граничного узла.
- Определить допустимую погрешность регрессии в сравнении «до / после» для `LowCompressible` и `GasProducer` (особенно в сравнении с аналитическим решением `IncompressibleFluidField` и тестами `GasFlow_test`, `gas_field_*_control_test`), а также проверить, не связано ли `BUG-001` с краевым узлом.

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Убрать `±1e-12` и перевести внешние ГУ на граничную (полушаговую) формулировку** | `mesh_nodes` лежат в истинных центрах КО; ГУ Дирихле/Робена на гранях записываются через полушаговую проводимость (`BC_III` + конвективный вклад в `rhs`), сохраняя баланс КО | Физически и математически точный FVM-баланс; открывает единую схему с ГУ III рода для `FEAT-005`/`FEAT-006`; требует аккуратного обновления восточных ГУ давления и потока в `SomeRatesFactory` и полной регрессионной проверки `LC`/`GP` | **Выбран** (решение автора 2026-12-19) |
| **2. Оставить `-1e-12` и передать `BC_III` в `set_east_val`** | Использовать `BC_III` при `mesh_nodes.tail(1) = r_back - 1e-12` | При `alpha_rock = inf` проводимость $F_{\mathrm{cond}} \sim 10^{12}$ создаёт экстремально плохо обусловленную СЛАУ и искажает теплоёмкость/сопротивление `col(2)` при $N_r = 3$ | **Отклонён** |
| **3. Зафиксировать только 1-е приближение `set_type_I` без рефакторинга `CoordinateTypes`** | Оставить `set_type_I` на `col(2)` для новой модели без пород | Уничтожает теплоёмкость, вертикальную проводимость и конвекцию цемента `col(2)`, несовместимо с учётом $\alpha_{\mathrm{rock}}$ (`FEAT-006`) | **Отклонён** |

### Отброшенные гипотезы и тупиковые пути
- Отброшена гипотеза о том, что сдвиг `-1e-12` можно оставить для `LowCompressible`/`GasProducer`, поменяв только один файл: сетка `StructuredCylinderGrid2DAxisymmetric` общая для тепла и давления, а при $N_r = 3$ (`FEAT-005`) последняя ячейка – цемент, в которой сдвиг ломает `zeta_02(mesh_nodes(2))`.
- Выявлена ловушка двойного учёта конвекции: нельзя складывать `Q_conv` внутрь `BC_III.factor`, так как `HeatSolver::assemble_matrix` уже прибавляет `-cur_guess_neg_axes2.rightCols(1)` к диагонали.

### Ограничения и критерии приёмки от автора
- Выделена как отдельная самостоятельная задача.
- Работоспособность уже существующих симуляторов (`LowCompressible`, `GasProducer`) и существующих Catch2-тестов должна полностью сохраняться (полный прогон `ctest` + регрессионное сопоставление кривых давления и температуры до и после).

## 3. Архитектура выбранного решения
1. **`Injector/Grids/CoordinateTypes.h`:** удаление искусственного сдвига `±1e-12` из `R_CylCoord::cell_centers` (и по результатам аудита из `CartesianCoordinate::cell_centers`); добавление/проверка инварианта `dual_nodes(idx) < mesh_nodes(idx) < dual_nodes(idx + 1)` для всех ячеек включая граничные.
2. **`Injector/Solver/BoundaryConditions.hpp` & `EquationView.hpp`:** добавление обработки `BCType::third` в `GeneralBC::set_east_val`, а также поддержка комбинированного восточного условия (кондуктивное `BC_III` + конвективный поток в `rhs` при втекании в область без удвоения диагонали).
3. **`Injector/Model/Heat/HeatSolver.hpp` & `Injector/Solver/FullImplicit/Solver.hpp`:** проверка знака и вклада конвекции в правой части на восточной (и попутно северной) границе.
4. **`Injector/Model/Hydrodynamic/SomeRatesFactory.hpp`:** заполнение крайнего восточного столбца `axes2_value.col(second_size)` на границе $r_e$ для корректного расчёта конвективного переноса тепла на восточной грани.
5. **Восточное ГУ по давлению в `Well/*.hpp` и `GasWell/*.hpp`:** перевод `r == grid_ptr->second_coord().dual_back()` на полушаговую проводимость (для `LC` и `GP`, включая производную по давлению в Якобиане для `GP`) так, чтобы $P|_{r = r_e} = P_e$ выполнялось именно на внешней грани $r_e$, а не в центре последней ячейки.
6. **Верификация:** сборка `LowCompressible`, `GasProducer`, `tests/`, запуск полного `ctest`, а также сравнительные тесты с аналитикой (стационарный радиальный логарифмический профиль $P(r)$ и $T(r)$ для одно- и многослойной системы).

## 4. Подводные камни, пограничные случаи и проверки для плана
- При закачке (`p_inner > p_outer`) в `HeatBC` (`Injector/Model/Heat/HeatBoundaryConditions.hpp:67-72`) на восточной границе действует `BCType::second` (нулевой кондуктивный поток на границе, но при этом при ненулевом `axes2_value.col(second_size) > 0` в матрице `HeatSolver` должен быть корректный конвективный вынос из последней ячейки: `main_diag_coeffs` в `HeatSolver.hpp:334-341` использует `pos_axes2` только для внутренних граней `leftCols(sz2)`, нужно отдельно проверить восточную грань при оттоке наружу!).
- В `GasWell/*Control.hpp` нелинейное уравнение давления решается методом Ньютона с контролем невязки: при изменении восточного ГУ на полушаговую проводимость необходимо проверить сходимость Ньютона и точность аналитического Якобиана (сравнение с конечными разностями).
- В `CartesianCoordinate::cell_centers` обязательно проверить `Well` и `HydrostaticPressureFactory`, использующие `grid_z.mesh_nodes(0)` и `grid_z.mesh_nodes(last)`, и `tests/hydrostatic_pressure_test.cpp`.
- Учесть возможную связь с `WellBottomHolePressureControl`, `IncompressibleFluidField` (аналитика на границе $r_e$) и тестом `tests/incompressible_fluid_field_test.cpp`.
