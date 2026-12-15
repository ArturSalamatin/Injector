---
tags: [черновик, DEBT, cpp, const-correctness, cptr]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: debt/debt-002/fix-cptr-constness
labels: [debt]
---

# Черновик DEBT-002: Исправление определения cptr<T> и аудит const-корректности

## Имя ветки Git
`debt/debt-002/fix-cptr-constness`

## Метки GitHub (Labels)
`[debt]`

## Канонический заголовок задачи
`DEBT-002: Исправление cptr<T> на std::shared_ptr<const T> и аудит const-корректности в ядре`

## 1. Проверенные факты и числа из сессии
- `Injector/Grids/Defines.h#L191-L196`:
  - Doxygen-комментарий гласит: `Умный указатель на константный объект.`;
  - фактическое определение: `template <typename T> using cptr = std::shared_ptr<T>;` (тождественно `ptr<T>`).
- Следствие в коде: повсеместное смешение `const cptr<Grid2D_t>` (указатель константен, объект мутируем) и `const ptr<const History_t>` (`Injector/Model/Well/GasWell/WellSurfaceRateControl.hpp#L58`).

## 2. Суть задачи
- Изменить псевдоним в `Injector/Grids/Defines.h` на `template <typename T> using cptr = std::shared_ptr<const T>;`.
- Поправить все места в `Injector/`, `LowCompressible/`, `GasProducer/` и `tests/`, где через `cptr<T>` выполнялась мутация объекта (перевести их на `ptr<T>`) либо убрать избыточные `ptr<const T>` в пользу `cptr<T>`.

## 3. Подводные камни и критерии готовности (DoD)
- Массовая проверка компиляции во всех конфигурациях, включая все тесты `tests/`.
- [ ] `cptr<T>` действительно указывает на `const T`.
- [ ] Полный `ctest` в `Release` и `Debug` проходит с нулём новых предупреждений MSVC.
- [ ] Обновлён `CHANGELOG.md`.
