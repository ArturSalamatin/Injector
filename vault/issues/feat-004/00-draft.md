---
tags: [черновик, план, FEAT, adamov, gasproducer, inclined-well]
date: 2026-12-17
status: черновик
source: сессия 2026-12-16..2026-12-17
branch: feat/feat-004/inclined-adamov-gasproducer
base: project-setup
priority: P1
labels: [feature, code, docs, tests]
related: [FEAT-001, FEAT-002, FEAT-003, DEBT-008, VAL-001]
---

# Черновик FEAT-004: Обобщение формулы Адамова и контролей `GasProducer` на криволинейную траекторию `(MD, z)`

## Метаданные задачи
- **Канонический заголовок:** `FEAT-004: Сегментная формула Адамова и адаптация контролей GasProducer под траекторию (MD, z)`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `feat/feat-004/inclined-adamov-gasproducer`
- **Метки GitHub:** `[feature, code, docs, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** в ходе разбора Вопроса 3 (сессия 2026-12-17) принято решение выделить обобщение формулы Адамова и кода `GasProducer` для криволинейного ствола в самостоятельную задачу, отделив её от базового разделения `MD`/`z` (`FEAT-001`).
- **Входит в задачу (In-scope):**
  - обновление вывода формулы Адамова для произвольной траектории $(\mathrm{MD}, z)$ в `reports/gp_formulation.tex` (дифференциальное уравнение, посегментная свёртка $(A_i, \Theta_i)$ и предел при $\Delta z_k \to 0$);
  - переработка `AdamovPressureFactory` (`Injector/Properties/LogsFactory.hpp:710-847`) на посегментное интегрирование по объединённым узлам сетки `MD` и станций траектории $(\Delta\mathrm{MD}_k, \Delta z_k)$ с предвычислением $(A_i, \Theta_i)$ и численно устойчивым вычислением $\operatorname{expm1}(x)/x$ при $\Delta z_k \to 0$;
  - адаптация аналитических производных Якобиана в `WellSurfaceRateControlBC::set_triplet` (`Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp:224-260`) и `SurfacePressureControlBC::set_triplet` + `initial_added_unknowns` (`Injector/Model/Well/GasWell/WellSurfacePressureControl.hpp:228-247,437-450`) под предвычисленные коэффициенты $(A_i, \Theta_i)$;
  - перевод пошаговой реконструкции профиля давления выше $z_{\mathrm{ref}}$ в `GasWells::ResFlowProfileControl::WellReservoirFlowProfileControl::compute_well_pressure_profile` (`Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp:483-498`) и нижележащих гидростатических участков (`L439,463`) на согласованные $(\Delta\mathrm{MD}_k, \Delta z_k)$;
  - базовые Catch2-тесты `AdamovPressureFactory` и контролей `GasProducer` (проверка Якобиана конечными разностями, вертикальный предел $z \equiv \mathrm{MD}$, наклонный и горизонтальный сегмент $\Delta z_k = 0$).
- **Не входит (Out-of-scope):**
  - ввод 4 координат из Excel/JSON (`FEAT-003`);
  - базовый модуль траектории `(x, y, z, MD)`, перевод `first_coord = MD`, гидростатики `LowCompressible` и геотермы (`FEAT-001`);
  - сквозное подключение в обёртках всех 3 продуктов (`FEAT-002`) и полный кросс-продуктовый валидационный набор (`VAL-001`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-002` (в части `GasProducer`), `VAL-001` (в части газовых контролей)
  - `Зависит от:` `FEAT-001` (структура траектории и ось `first_coord = MD`), `DEBT-008` (унификация гидростатического перепада)
  - `Заметки Vault:` [[Наклонные скважины – ось MD, слабонаклонный 2D-пласт и разделение z(MD)]], [[2026-12-17 – проектирование наклонных скважин (MD и z)]]

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
1. `Injector/Properties/LogsFactory.hpp:746-813` (`AdamovPressureFactory`):
   - `alpha = rho_m * Gravity::value() / p_m`, `beta = 8.0 * f * rho_s^2 / (d^5 * pi^2) * (p_m / rho_m)`;
   - в `create(P_bot, Q_bot)` для $i < z_{\mathrm{ref\_id}}$ вычисляется `dz = z[i] - z_ref`, `A = exp(2 * alpha * dz)`, `theta = (beta / alpha) * (A - 1.0)`, `pressure[i] = sqrt(A * P_bot^2 + Q_s^2 * theta)`; при отрицательном подкоренном выражении выбрасывается `PhysicallyUnfeasibleRegime`.
2. `Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp:246-252` (`SurfaceRateControlBC::set_triplet`):
   - жёстко вычисляет `dz = mesh_nodes(z_id) - z_ref`, `A_z = exp(2 * alpha * dz)`, `dp_wf_d_pref = A_z * p_ref / p_wf`.
3. `Injector/Model/Well/GasWell/WellSurfacePressureControl.hpp:235-247,437-450` (`SurfacePressureControlBC::set_triplet`, `initial_added_unknowns`):
   - аналогично использует `dz_top`, `A_top = exp(2 * alpha * dz_top)`, `theta_top = (beta / alpha) * (A_top - 1.0)` для производных `dF_0/dp_ref = A_top * p_ref / P_top` и `dF_0/dQ_s = Q_s * theta_top / P_top`.
4. `Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp:439,463,483-498`:
   - использует `z(i) - z(z_bot)` / `z(i) - z(z_top_perm)` в гидростатических участках и пошаговый Адамов `dz = z(i) - z(i+1)` выше `z_ref_id` при меняющемся расходе `Q_cur` по слоям.
5. `Injector/Model/Well/GasWell/WellBottomHolePressureControl.hpp:241`: использует `AdamovPressureFactory` через `well_pressure_factory`.

### 1.2. Зафиксированные решения (сессия 2026-12-17) и открытые вопросы для `/plan-task`
**Принятое решение автора (2026-12-17, Вопрос 3 – Вариант A):**
- Обобщение формулы Адамова выполняется через **точное посегментное интегрирование** ОДУ
  $$\frac{dP^2}{d\ell} = 2\alpha\frac{dz}{d\ell}\,P^2 + 2\beta Q_s^2$$
  по интервалам $(\Delta\mathrm{MD}_k, \Delta z_k)$. На каждом шаге вверх к устью ($\Delta z_k^{\uparrow} = z_{\text{верх}} - z_{\text{низ}} \le 0$, $\Delta\mathrm{MD}_k > 0$):
  $$P_{\text{верх}}^2 = a_k P_{\text{низ}}^2 + \vartheta_k Q_s^2, \qquad a_k = \exp(2\alpha\,\Delta z_k^{\uparrow}), \qquad \vartheta_k = -2\beta\,\Delta\mathrm{MD}_k \cdot \frac{\operatorname{expm1}(2\alpha\,\Delta z_k^{\uparrow})}{2\alpha\,\Delta z_k^{\uparrow}}.$$
- Свёртка от опорной точки $\ell_{\mathrm{ref}}$ к узлу $\ell_i$ сохраняет алгебраическую форму:
  $$P_i^2 = A_i P_{\mathrm{ref}}^2 + \Theta_i Q_s^2, \qquad A_i = \exp\bigl(2\alpha (z_i - z_{\mathrm{ref}})\bigr), \qquad \Theta_{\text{верх}} = a_k \Theta_{\text{низ}} + \vartheta_k,$$
  что сохраняет структуру аналитического Якобиана в `WellSurfaceRateControl` и `WellSurfacePressureControl`.

**Открытые вопросы для `/plan-task`:**
1. Уточнить объединение узлов сетки `MD` и узлов таблицы траектории `(x, y, z, MD)`: достаточно ли узлов измельчённой сетки `grid_z` (если $z(\ell)$ уже интерполируется) или при резких перегибах траектории внутри длинного непроницаемого/верхнего интервала нужно интегрировать по объединённой сетке узлов `{grid_z} U {trajectory.md}`? (На верхнем участке $Q = \mathrm{const}$ объединение узлов тривиально при предвычислении $(A_i, \Theta_i)$ в конструкторе `AdamovPressureFactory`.)
2. Проверить поведение `PhysicallyUnfeasibleRegime` при немонотонном участке `z(MD)` и проверить тесты `tests/gas_field_SurfacePressure_control_test.cpp:294-299` (где в тесте проверяется Якобиан в точке `z_top_id = 0ll`).

## 2. Варианты, отброшенные гипотезы и решения автора
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Сегментное интегрирование $(\Delta\mathrm{MD}_k, \Delta z_k)$ с предвычислением $(A_i, \Theta_i)$** | Пошаговая рекурсия по сегментам вверх от `z_ref` с `expm1(x)/x` для малых $\Delta z_k$ | Точно для любой кусочно-линейной траектории; сохраняет аналитический Якобиан в `GasProducer`; единый код для вертикали, наклона и горизонтали | **Выбран** (решение автора 2026-12-17) |
| **2. Средний эффективный угол на пролёте $z_{\mathrm{ref}} \to z_i$** | Использовать $(z_i - z_{\mathrm{ref}})/(\ell_i - \ell_{\mathrm{ref}})$ в одной формуле без разбиения на сегменты | Неточно при переменной кривизне (вертикальный верх + наклонный низ), не согласуется с пошаговым `WellReservoirFlowProfileControl` | Отклонён (решение автора 2026-12-17) |

### Отброшенные гипотезы и тупиковые пути
Не обсуждалось в сессии.

### Ограничения и критерии приёмки от автора
- При $z \equiv \mathrm{MD}$ ($\Delta z_k = -\Delta\mathrm{MD}_k$) результаты и сходимость Ньютона во всех 4 контролях `GasProducer` (RFP, BHP, BHR, THP) совпадают с существующей вертикальной реализацией.
- При $\Delta z_k = 0$ (горизонтальный участок) нет деления на ноль, воспроизводится чисто фрикционное решение $P_2^2 = P_1^2 - 2\beta \Delta\mathrm{MD}\, Q_s^2$.
- Все производные Якобиана в `WellSurfaceRateControl` и `WellSurfacePressureControl` подтверждаются проверкой конечными разностями в Catch2.

## 3. Архитектура выбранного решения
1. В `AdamovPressureFactory` (`Injector/Properties/LogsFactory.hpp`):
   - в конструкторе предвычислить векторы коэффициентов `A_nodes` и `Theta_nodes` для всех узлов $i < z_{\mathrm{ref\_id}}$ по сегментам $(\Delta\mathrm{MD}_k, \Delta z_k)$ через вспомогательную функцию `expm1_over_x(x)` (ряд Тейлора $1 + x/2 + x^2/6 + x^3/24$ при $|x| < 10^{-8}$);
   - предоставить методы `A(ptrdiff_t id)` и `Theta(ptrdiff_t id)` для контролей `SurfaceRateControlBC` и `SurfacePressureControlBC`.
2. Обновить `WellSurfaceRateControlBC`, `WellSurfacePressureControlBC`, `WellSurfacePressureControl::initial_added_unknowns` и `WellReservoirFlowProfileControl::compute_well_pressure_profile` (вынести единый сегментный шаг Адамова как статический helper, чтобы исключить дублирование между `AdamovPressureFactory` и `compute_well_pressure_profile`).
3. Обновить раздел Адамова в `reports/gp_formulation.tex`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- В `WellSurfacePressureControl.hpp:441` начальное приближение берёт `dual_front()`, а `set_triplet` на строке `238` берёт `mesh_nodes(0)` – при проверке ненулевой кривизны у устья аккуратно согласовать точку привязки `p_surface` (отрезок от `dual_front()` до `mesh_nodes(0)` или значение на `mesh_nodes(0)`).
- На участке ниже $z_{\mathrm{ref}}$ в `AdamovPressureFactory` используется гидростатика (не Адамов); она переходит на $\Delta z = z_i - z_{\mathrm{ref}}$ через `FEAT-001` / `DEBT-008`.
- После реализации прогнать `ctest --test-dir build_tests -C Release --output-on-failure` (строго без `-j`) и пересобрать `reports/gp_formulation.tex` (`xelatex`).
