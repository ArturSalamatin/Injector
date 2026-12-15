---
tags: [черновик, DEBT, cpp, templates, eigen]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: debt/debt-004/shadowing-and-sparse-lu-cache
labels: [debt]
---

# Черновик DEBT-004: Затенение шаблонных параметров и кэширование SparseLU

## Имя ветки Git
`debt/debt-004/shadowing-and-sparse-lu-cache`

## Метки GitHub (Labels)
`[debt]`

## Канонический заголовок задачи
`DEBT-004: Устранение затенения шаблонного параметра в SimpleIterationSolver и локального lu в Solver`

## 1. Проверенные факты и числа из сессии
- `Injector/Solver/FullImplicit/SimpleIterationSolver.hpp`:
  - `NonlinearTemporalTerm` (`L39` `template <typename Capacity_t>`) повторно объявляет `template <typename Capacity_t>` на конструкторе (`L50`);
  - `NonlinearLaplaceTerm` (`L112` `template <typename Laplace_t>`) повторно объявляет `template <typename Laplace_t>` на конструкторе (`L123`).
  - Такое затенение запрещено стандартом C++ и не компилируется на GCC/Clang.
- `Injector/Solver/FullImplicit/Solver.hpp`:
  - объявлено поле `Eigen::SparseLU<SpMatrix> lu;` (`L526`);
  - внутри `solve_linear_problem` (`L540-L541`) создаётся локальная переменная `Eigen::SparseLU<SpMatrix> lu;`, затеняющая поле класса, и на каждом шаге заново запускается `analyzePattern(A)`.

## 2. Суть задачи
- Удалить избыточные/затеняющие шаблонные параметры конструкторов в `SimpleIterationSolver.hpp` (либо переименовать в `U_t` / использовать `Capacity_t`/`Laplace_t` класса напрямую или универсальную ссылку с другим именем типа).
- В `FullImplicit::Solver` (и проверить родственные решатели вроде `WellRateControlSolver.hpp`, `EquationView.hpp`) переиспользовать поле `this->lu`, вызывая `analyzePattern(A)` однократно при неизменной структуре разреженности матрицы, и замерять эффект по времени тестов.

## 3. Подводные камни и критерии готовности (DoD)
- Проверить, меняется ли паттерн ненулевых элементов матрицы `A` при смене режима BC (например, I $\leftrightarrow$ II род в `applyBC`); если паттерн может меняться, отслеживать флаг `pattern_analyzed_` по смене структуры/ненулевых позиций или по `A.nonZeros()`.
- [ ] Убрано затенение шаблонных параметров и локальный `lu` (либо удалено мёртвое поле `lu` с объяснением, если паттерн динамический).
- [ ] Все тесты `Release`/`Debug` проходят.
- [ ] Обновлён `CHANGELOG.md`.
