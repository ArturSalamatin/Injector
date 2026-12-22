---
tags: [черновик, план, FEAT, конструкция-скважины, пакер, Completion, геометрия]
date: 2026-12-22
status: черновик
source: сессия 2026-12-22
branch: feat/feat-020/below-packer-completion-geometry
base: project-setup
priority: P1
labels: [feature, code, tests]
related: [FEAT-005, FEAT-013, FEAT-016, FEAT-017, FEAT-019, FEAT-022, FEAT-023, BUG-004]
---

# Черновик FEAT-020: Поддержка конструкции скважины ниже пакера в `Completion`/`ExtrudedCasingFactory` и смены диаметра `col(0)`

## Метаданные задачи
- **Канонический заголовок:** `FEAT-020: Поддержка конструкции скважины ниже пакера в Completion/ExtrudedCasingFactory и смены диаметра col(0)`
- **Приоритет:** `P1`
- **Базовая ветка (`base`):** `project-setup`
- **Запланированная ветка:** `feat/feat-020/below-packer-completion-geometry`
- **Метки GitHub:** `[feature, code, tests]`

## 0. Контекст возникновения и границы задачи
- **Триггер в сессии:** При проектировании теплового конвейера двухфазного симулятора автор зафиксировал обязательное конструктивное правило: **НКТ с пакером заканчиваются строго выше самого верхнего проницаемого пласта** ($z_{\mathrm{packer}} < z_{\mathrm{top,perf}}$). Проверка `Injector/Model/Completion.hpp:1861-1889` прямо на диске подтвердила, что методы `zeta_0` и `zeta_02` **жёстко предполагают** присутствие всех трёх слоёв (`Tube`, `Annulus`, `Column`) на каждой глубине `id` по всей длине скважины.
- **Входит в задачу (In-scope):**
  1. Расширить представление конструкции скважины (`Completion`, `ExtrudedCasing`, `VarExtrudedCasingFactory` – с полной обратной совместимостью для `LowCompressible` и `GasProducer`) на 3 зоны по глубине:

| Зона ствола | Диаметр `col(0)` | Состав `col(1)` | Состав `col(2)` | Стыковка с другими задачами |
|---|---|---|---|---|
| Выше пакера ($z < z_{\mathrm{packer}}$) | $D_{\mathrm{tube,in}}$ (НКТ) | стенка НКТ + затруб + стенка обсадной колонны | цемент $[r_{\mathrm{col,out}}, r_w]$ | Совпадает с текущим `Completion.hpp`; в `FEAT-022` $r_{\mathrm{in}} = r_{\mathrm{tube,in}}$ |
| На глубине пакера ($z = z_{\mathrm{packer}}$) | скачок $D_{\mathrm{col,in}} \to D_{\mathrm{tube,in}}$ | переходная грань ячейки | цемент | Местные потери сужения в `FEAT-013` |
| Ниже пакера ($z > z_{\mathrm{packer}}$, все перфорированные пласты) | $D_{\mathrm{col,in}}$ (обсадная колонна) | **только** стенка обсадной колонны (нет НКТ и нет затруба!) | цемент $[r_{\mathrm{col,out}}, r_w]$ | `SlipModel_t` (`FEAT-016`) получает $D_{\mathrm{col,in}}$; в `FEAT-022` $r_{\mathrm{in}} = r_{\mathrm{col,in}}$ |

  2. Корректное вычисление `zeta_0(r1)`, `zeta_02(r2)`, `integral_casing_radial_heat_conductivity`, `casing_volumetric_heat_capacity`, `casing_area`, `integral_vertical_casing_heat_conductivity` и профилированной площади потока `flow.area(z)` в обоих интервалах.
  3. `Release`-безопасная проверка (`throw`) корректности `z_packer`: $z_{\mathrm{packer}} < z_{\mathrm{top,perf}}$, отсутствие притоков выше пакера, совпадение границы пакера с гранью z-сетки (или явное правило разбиения).
  4. Модульные Catch2-тесты геометрии, площадей, объёмов, `zeta_0`/`zeta_02`, телескопического сокращения `r_2` ниже пакера и регрессии существующих `casing_test.cpp` и `apply_well_test.cpp`.
- **Не входит (Out-of-scope):**
  - Гидравлическая формула местного сопротивления Борда–Карно на сужении у пакера (`FEAT-013`).
  - Внутренний плёночный коэффициент теплоотдачи $\alpha_{\mathrm{film}}$ (`FEAT-022`).
  - Обобщение `TemperatureField` и сборка `WellboreHeatDataFactory` / `WellboreHeatFlowFactory` (`FEAT-017`).
  - Исправление пустого конструктора `CollectorHeatDataFactory<PhasePropertiesJT>` (`BUG-004`).
- **Связи с задачами (для `/issue` и `/plan-task`):**
  - `Блокирует:` `FEAT-017`, `FEAT-022`
  - `Зависит от:` `FEAT-023`
  - `Смежно:` `FEAT-005` (3-столбцовая сетка `[0, r_w]` и `F_cond = 2πh λ_cem / ln(r_w / r_2)`), `FEAT-013` (местные потери на сужении у пакера)

## 1. Факты, замеры и гипотезы из сессии

### 1.1. Подтверждено в сессии (файлы, строки, формулы, логи)
- **`Injector/Model/Completion.hpp:1861-1878` (`zeta_0`):** жёстко обращается к `sandwich[MaterialType::Tube]`, `sandwich[MaterialType::Annulus]`, `sandwich[MaterialType::Column]` и для каждого `id` считает составное сопротивление через `Tube.radial_heat_conductivity(id)` и `Annulus.radial_heat_conductivity(id)`.
- **`Injector/Model/Completion.hpp:1883-1889` (`zeta_02`):** принимает скаляр `const RealType r2` и вычисляет `1 / integral_casing_radial_heat_conductivity() + log(r2 / Column.outer_radius) / Sandface.heat_conductivity()`.
- **`Injector/Model/Collector/SomeCollector.hpp:1236-1245`:** `BaseCollectorHeatDataFactory::make_solid_vol_heatcapacity` масштабирует `col(1ll)` через `completion.casing_area() / grid2D->face_area_axes1(1ll)`.
- **`Injector/Model/Collector/SomeCollector.hpp:1528-1531, 1548`:** `col(0ll)` масштабируется через `flow.area() / grid2D->face_area_axes1(0ll)`, где `flow` – один `ExtrudedRing`.

### 1.2. Непроверенные гипотезы и открытые вопросы для `/plan-task`
- **Выбор представления радиальной 2D-сетки** (см. таблицу вариантов в Разделе 2): необходимо проверить на `/plan-task`, не теряется ли при единой сетке `[0, r_tube_in, r_col_out, r_w]` теплоёмкость движущегося флюида в кольцевой зоне $[r_{\mathrm{tube,in}}, r_{\mathrm{col,in}}]$ ниже пакера (и не считается ли она сталью!).
- Проверить все `assert(r_inner < r_outer)`, `is_tight_casing` и `log(r_outer / r_inner)` в `Completion.hpp`, `WellHoles.hpp` и `GridRefiners.hpp` при отсутствии `Tube`/`Annulus` ниже пакера.
- Проверить все места в `SomeCollector.hpp`, где `flow.area()` используется как скаляр вместо 1D-массива по $z$.

### 1.3. Точные фрагменты кода
```cpp
// Injector/Model/Completion.hpp:1861-1878
const Eigen::ArrayX<RealType> zeta_0(const auto r1) const
{
    const auto &Tube{sandwich[MaterialType::Tube]};
    const auto &Annulus{sandwich[MaterialType::Annulus]};
    const auto &Column{sandwich[MaterialType::Column]};
    ...
    out(id) = r1(id) < Tube.outer_radius(id)
                  ? log(r1(id) / Tube.inner_radius(id)) / Tube.heat_conductivity()(id)
              : (r1(id) < Column.inner_radius(id))
                  ? 1 / Tube.radial_heat_conductivity(id) + log(r1(id) / Tube.outer_radius(id)) / Annulus.heat_conductivity()(id)
                  : 1 / Tube.radial_heat_conductivity(id) + 1 / Annulus.radial_heat_conductivity(id) + log(r1(id) / Column.inner_radius(id)) / Column.heat_conductivity()(id);
```
```cpp
// Injector/Model/Completion.hpp:1883-1889
const Eigen::ArrayX<RealType> zeta_02(const RealType r2) const
{
    const auto &Column{sandwich[MaterialType::Column]};
    const auto &Sandface{sandwich[MaterialType::Cement]};
    return 1 / integral_casing_radial_heat_conductivity() +
           log(r2 / Column.outer_radius) / Sandface.heat_conductivity();
}
```

### 1.4. Минимальная команда воспроизведения
Не применимо (будут добавлены Catch2-тесты в `tests/casing_test.cpp` или отдельный файл; запуск `ctest --test-dir build_tests -C Release --output-on-failure` строго без `-j`).

### 1.5. Почему не поймали существующие проверки
Существующие `LowCompressible`, `GasProducer` и `casing_test.cpp` проверяют только непрерывные кольца НКТ/затруба/колонны по всей глубине скважины.

### 1.6. Краевые условия / режимы
- Выше пакера: точное совпадение `zeta_0`, `zeta_02`, `casing_area`, `flow.area` с текущим `Completion.hpp`.
- Ниже пакера: нулевой вклад `Tube` и `Annulus`; `flow.area = π * r_col_in^2`; телескопическое сокращение `r_2` даёт точное сопротивление *только* стенки обсадной колонны + цемента.
- Вырожденный случай (пакер ниже забоя): 100% регрессия `LowCompressible` и `GasProducer`.
- Ошибка входа: `z_packer >= z_top_perf` или приток выше пакера → `throw` в `Release`.

## 2. Варианты, отброшенные гипотезы и решения автора

### Решение о выделении задачи
| Вариант | Устройство | Плюсы и минусы | Итог |
|---|---|---|---|
| **1. Отдельная задача `FEAT-020` перед `FEAT-017`** | Изолировать геометрию ниже пакера и `Completion.hpp` (1931 строка) от теплового конвейера `TemperatureField` | Чистые границы задач, независимое тестирование `zeta_0`/`zeta_02` и площадей | **Выбран** (решение автора 2026-12-22) |
| **2. Фиктивная тонкая НКТ (`1e-9 м`) через `VarRing`** | Имитировать отсутствие НКТ сверхтонким кольцом со свойствами потока | Деление на ~0, плохая обусловленность и неверная площадь `flow.area()` в Беггсе–Брилле | Отклонён |
| **3. Считать поток в НКТ до самого забоя** | Игнорировать реальную глубину пакера | Противоречит требованию автора и искажает $v_m, N_{\mathrm{FR}}, N_{\mathrm{Re}}, \Delta p$ в интервале перфорации | Отклонён |

### Кандидаты представления 2D-сетки (уточняется на `/plan-task`)
| Вариант | Устройство | Плюсы и минусы | Статус |
|---|---|---|---|
| **А. Единая радиальная сетка `[0, r_tube_in, r_col_out, r_w]`** | Поправка площадей/объёмов по $z$ (по образцу `SomeCollector.hpp:1241, 1528`): **весь** вертикальный движущийся поток ($\pi r_{\mathrm{col,in}}^2$) живёт строго в **`col[0]`** (1D-массив `flow.area(z)`), в **`col[1]`** – **строго** твёрдая стенка обсадной колонны ($\pi(r_{\mathrm{col,out}}^2 - r_{\mathrm{col,in}}^2)$, `axes1.col(1) = 0`), в **`col[2]`** – **строго** цемент ($\pi(r_w^2 - r_{\mathrm{col,out}}^2)$); `porosity = [1, 0, 0]` сохраняется по всей длине | Не ломает `StructuredCylinderGrid2DAxisymmetric`, `FaceInterpolator` и `F_cond` в `FEAT-005` (внешний радиус цемента $r_w$ и центр $r_2$ не меняются!). **Объёмную долю перфораций не учитываем:** горизонтально флюид условно движется с бесконечной скоростью через бесконечно тонкие каналы в цементе и колонне (решение автора 2026-12-22) | Основной кандидат |
| **Б. Зависящие от $z$ радиальные узлы сетки** | В `col(0)` радиальная граница равна $r_{\mathrm{tube,in}}$ выше пакера и $r_{\mathrm{col,in}}$ ниже | Геометрически нагляднее, **но:** требует глубокой переработки `Grid2D`, `Grids1D` и `FaceInterpolator` | Тяжёлый альтернативный |

### Отброшенные гипотезы и тупиковые пути
- Включение переработки `Completion.hpp` прямо в `FEAT-017`.

### Ограничения и критерии приёмки от автора
- НКТ с пакером заканчиваются строго выше самого верхнего проницаемого пласта (`z_packer < z_top_perf`).
- Полная регрессия `LowCompressible`, `GasProducer`, `casing_test.cpp`, `apply_well_test.cpp`.

## 3. Архитектура выбранного решения
Расширить `Completion.hpp` / `ExtrudedCasingFactory.hpp` профилем присутствия `Tube`/`Annulus` по `z_packer`, добавить безопасные ветки ниже пакера в `zeta_0`, `zeta_02`, `integral_casing_radial_heat_conductivity`, `casing_area`, `flow.area(z)` и `Release`-проверку `z_packer < z_top_perf`.

## 4. Подводные камни, пограничные случаи и проверки для плана
- **Строгое разделение материалов (уточнение автора 2026-12-22):** теплоёмкость кольца обсадной колонны **всегда** остаётся в `col[1]`, цемента – в `col[2]`, вертикально движущейся жидкости – в `col[0]` (`flow.area(z) = π * r_col_in^2` ниже пакера). Никакой жидкости/разгазирования в `col[1]` и `col[2]` нет: объёмная доля перфораций не учитывается (мгновенный горизонтальный проход через бесконечно тонкие каналы).
- **Совместимость с `FEAT-005`:** проверить, что ниже пакера радиус центра цемента `r_2 = mesh_nodes(2)` и внешний радиус $r_w$ остаются неизменными, сохраняя корректность `F_cond = 2πh λ_cem / ln(r_w / r_2)`.
- Проверить согласование `r_node_position()` при `col(0)` и `col(1)` выше и ниже пакера (отдельно проверить, чтобы `zeta_02 - zeta_0 > 0` везде!).
- Проверить все места в `SomeCollector.hpp`, где `flow.area()` вызывается как скаляр вместо 1D-массива по $z$.
