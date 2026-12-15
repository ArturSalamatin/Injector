# Каталог антипаттернов проекта (Legacy vs Целевой стандарт)

Реальные паттерны, обнаруженные в кодовой базе при аудите. В новом коде они **запрещены**. При встрече в legacy-файлах во время посторонней задачи `/implement` не раздувать текущий diff – проверять наличие задачи в `vault/roadmap/` и при необходимости заводить новую через `/draft`.

---

| № | Антипаттерн и где встречается | Почему это дефект / риск | Целевой стандарт | Задача |
|---|---|---|---|---|
| 1 | `const`-поле + `const_cast` для записи (33 случая в 11 файлах: `SimpleIterationSolver.hpp`, `HeatSolver.hpp`, `CrossFlow.hpp`, `ThermodynamicParameters.hpp`, `SomeCollector.hpp`, `MediumProperties.hpp`, `SomeWell.hpp`, `CapacityTerm.hpp`, `WellBottomHole*Control.hpp`) | **Undefined Behavior** в C++ при мутации объекта, объявленного `const`; обман интерфейса чтения | Приватное изменяемое поле `T field_;` + `const T& field() const noexcept` | `BUG-002` |
| 2 | `template <typename T> using cptr = std::shared_ptr<T>;` (`Defines.h#L195-L196`) + `ptr<const T>` / `const cptr<T>` | `cptr<T>` не защищает объект от изменения вопреки названию и Doxygen | `std::shared_ptr<const T>` (пока не закрыт `DEBT-002`, явно писать `cptr<const T>`) | `DEBT-002` |
| 3 | `#include <tests/includes/...>` внутри `Completion.hpp`, `Wrapper.cpp`, `GasWrapper.cpp` (+ дубли `#include` в `GasWrapper.cpp#L48,#L63` и `#L52,#L56`) | Ядро нельзя собрать без тестов; продакшн-DLL зависят от тестовых сборочных хелперов | Боевые фабрики JSON и общие утилиты живут в `Injector/` / `InjectorUser/` | `DEBT-003` |
| 4 | Повторное `template <typename Capacity_t>` в конструкторе (`SimpleIterationSolver.hpp`); локальное `Eigen::SparseLU lu;` при наличии поля `lu` (`Solver.hpp#L526,#L540`) | Нарушение стандарта C++ (`-Wshadow`, падает на GCC/Clang); потеря кэширования символической факторизации | Уникальное имя параметра шаблона или прямое использование типа класса; переиспользование `this->lu` | `DEBT-004` |
| 5 | `using namespace std;` / `Eigen;` / `GPN;` в `.hpp` (`Completion.hpp`, `SomeCollector.hpp`, `ExtrudedCasingFactory.hpp`, `GasFactory.hpp`); глобальные `VR`, `json`, `RealType`, мёртвый `class CustomVector;` (`Wrapper.h`, `GasWrapper.h`) | Загрязнение пространства имён всех трансляций, конфликты перегрузок и символов | Полная квалификация `std::`, `Eigen::last`, `GPN::` в заголовках; типы обёрток внутри их `namespace` | `DEBT-005` |
| 6 | Монолитные `.hpp` на 900–1959 строк (`SomeCollector.hpp`, `Completion.hpp`, `LogsFactory.hpp`, `Logs.hpp`, `GasPhaseProperties.hpp`); копипаст `Solver.hpp`/`WellRateControlSolver.hpp`; шаблоны из 8 параметров (`Gas<...>`, опечатка `Volumetic`) | Медленная компиляция, `/bigobj`, рассинхронизация фиксов между копиями решателей, нечитаемые ошибки шаблонов | 300–400 строк на `.hpp`; композиция сборки СЛАУ/`applyBC`; политики + концепты C++20 | `DEBT-006` |
| 7 | Проверка внешних входов, `tau > 0`, `NaN`/`Inf` только через `assert` (`Solver.hpp#L152-L201`, `SimpleIterationSolver.hpp#L69`, `JT_FieldFactory.hpp#L94-L96`); `assert(false); throw ...;` (`WellSurfaceRateControl.hpp#L108`) | В `Release` `assert` исчезает (молчаливое повреждение решения); `assert(false)` роняет `Debug` через `abort` до `throw` | `assert` – только внутренние инварианты; вход, `tau <= 0`, LU, `.allFinite()` – через `throw` | `DEBT-007` |
| 8 | `const GridNodeValues2D operator()(...) const` (`CompressibleGasSolverFactory.hpp#L93`); `operator RealType()` / `operator Eigen::ArrayX()` (`Defines.h`, `Completion.hpp`, `ThermodynamicParameters.hpp`) | Верхнеуровневый `const` на возврате по значению блокирует move; неявные касты скрывают аллокации Eigen | Возврат по значению без `const`; явные `.value()` / `.array()` | Правило `cpp-style` |
| 9 | Смешение `nodes.size()` с `1ull` (`CoordinateTypes.h`, `SplitX.hpp`); `(RealType)9.81` C-style касты; неполный `if constexpr` без `else` (`Grids2D.hpp#L87-L94`); `#pragma warning(disable: 4723/4251)` | Беззнаковое переполнение, молчаливый возврат `void`, скрытие деления на ноль (4723) и ABI-проблем DLL (4251) | `Eigen::Index` / `std::ptrdiff_t`, `static_cast`, `else { static_assert(...); }`, PIMPL на границе DLL | Правило `cpp-style` (автоматическая ловля в `check_cpp_style.py`) |

---

## Быстрые пары «Плохо $\to$ Хорошо» из реальных задач

1. **Конструктор шаблонного наследника с полями базы (`CompressibleGasRatesFactory.hpp`):**
   - Плохо: использовать `first_size` напрямую без `using Base::first_size;` или `this->first_size` (ошибка two-phase lookup).
   - Хорошо: `using Base = ...; using Base::first_size;` в начале `struct`.
2. **Возврат ленивого Eigen-выражения:**
   - Плохо: `auto diff(const GridNodeValues2D& a, const GridNodeValues2D& b) { return a - b; }` (возвращает expression template со ссылками).
   - Хорошо: `GridNodeValues2D diff(...) { return a - b; }` (материализует или применяет NRVO в конкретный массив).
3. **Заглушка без физики (`EquationView.hpp`):**
   - Плохо: `if (use_jt)` внутри горячего расчётного цикла или утиная типизация без проверки интерфейса.
   - Хорошо: `std::conditional_t<has_jt, FullJT, EmptyJT>` + общий `concept IJTComponent`.
