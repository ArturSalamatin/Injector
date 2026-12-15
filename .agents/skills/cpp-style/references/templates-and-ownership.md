# Шаблоны C++20, владение и типобезопасность

## 1. Статический полиморфизм и идиомы C++20

### 1.1. Без `dynamic_cast` и с исчерпывающим `if constexpr`
В `Injector/` виртуальная диспетчеризация сведена к минимуму (`BCFunctorBase`, `GridRefiner`), а `dynamic_cast` запрещён. Выбор ветки по типу выполняется через `std::conditional_t` и `if constexpr`.

```cpp
// ПЛОХО (Grids2D.hpp#L87-L94 – если Axes_t не совпадёт, функция вернёт void или не скомпилируется внятно):
template <typename Axes_t>
const auto& coordinate() const
{
    if constexpr (std::is_same<Axes_t, Axes1>::value)
        return first_coord();
    if constexpr (std::is_same<Axes_t, Axes2>::value)
        return second_coord();
}

// ХОРОШО (исчерпывающая ветка else + понятная диагностика):
template <typename Axes_t>
const auto& coordinate() const
{
    if constexpr (std::is_same_v<Axes_t, Axes1>)
        return first_coord();
    else if constexpr (std::is_same_v<Axes_t, Axes2>)
        return second_coord();
    else
        static_assert(std::is_same_v<Axes_t, Axes1>, "Unsupported Axes_t for StructuredGrid2D::coordinate()");
}
```
*(Примечание: в C++20 `static_assert(false, ...)` внутри `if constexpr` до C++23 может сработать всегда до инстанцирования в части компиляторов – поэтому в `else` писать зависимое от шаблонного параметра условие `std::is_same_v<Axes_t, void>` или вспомогательный `always_false_v<Axes_t>`!)*

### 1.2. Two-phase lookup в шаблонных наследниках (`using Base::...;`)
При наследовании шаблонного класса от шаблонной базы компилятор в первой фазе не ищет неквалифицированные имена в зависимом базовом классе. Канонический приём проекта (как в `CompressibleGasRatesFactory.hpp`):

```cpp
template <typename Grid2D_t, typename Well_t, typename History_t, typename Fluid_t, typename Hydrodynamics_t>
struct CompressibleGasRatesFactory
    : public FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
{
    using Base = FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
    using Base::first_size;
    using Base::grid2D_rocks;
    // альтернативно в теле методов использовать this->first_size
};
```

### 1.3. Контракт compile-time заглушек (`Empty*` и теги)
В проекте отсутствующие физические механизмы отключаются на этапе компиляции через `EmptyConvectionField`, `EmptyJT` (`EquationView.hpp`) и `std::conditional_t` (`JT_FieldFactory`).
- **Правило:** заглушка (`Null Object`) обязана предоставлять **полный минимальный интерфейс**, ожидаемый вызывающим шаблоном, принимать неиспользуемые аргументы с `[[maybe_unused]]` и соответствовать тому же концепту, что и боевая реализация.
- **Поведение:** `EmptyJT::values()` возвращает нулевую матрицу корректного размера `(rows, cols)` (или тег проверяется в `if constexpr`, если нужно вообще не аллоцировать матрицу в горячем цикле).

### 1.4. Приватное наследование как инструмент контракта
- **Допустимо:** узкий фасад с явным открытием операций через `using` (как `InterpolatedDataContainer : private StepPropertyContainer` в `Logs.hpp#L27-L35`), когда нужно запретить случайные методы базы.
- **Нежелательно:** смешение наследования данных и валидации вида `struct InjectorTemperature : public StepPropertyGrid, private AssertNonNegative` (`History.hpp#L55-L89`), если валидатор внутри опирается только на `assert` (вырезается в `Release`) или мешает агрегатной инициализации. Предпочтительнее явная проверка в теле конструктора (через `throw` для входных данных) или свободная функция-валидатор `validate_non_negative(...)`.

### 1.5. Концепты C++20 вместо голого `auto` и списков на 8 параметров
- **Когда допустим `auto`-параметр:** в коротких приватных хелперах и лямбдах внутри одного файла (`auto operator()(auto id) const` в простом контейнере).
- **Когда обязателен `concept`:** на публичном API классов, фабрик, решателей и операторов. Концепт даёт однострочную диагностику ошибки вместо 200 строк стека шаблонов.
- **Группировка политик:** вместо передачи 6–8 независимых параметров шаблона (`Gas<Viscosity_t, Density_t, ..., HeatConductivity_t>` в `GasPhaseProperties.hpp`) группировать свойства в политику (`PhaseTraits_t`) и проверять концептом:

```cpp
template <typename T>
concept IGrid2D = requires(const T& g) {
    typename T::Axes1;
    typename T::Axes2;
    { T::Dim() } -> std::convertible_to<std::size_t>;
    { g.first_coord().mesh_size() } -> std::convertible_to<std::ptrdiff_t>;
    { g.second_coord().mesh_size() } -> std::convertible_to<std::ptrdiff_t>;
    { g.to_linear(std::ptrdiff_t{}, std::ptrdiff_t{}) } -> std::convertible_to<std::ptrdiff_t>;
};

template <typename Op_t>
concept INonlinearTerm = requires(const Op_t& op, const GridNodeValues2D& P) {
    { op(P) } -> std::convertible_to<GridNodeValues2D>;
    { op.D_DP(P) } -> std::convertible_to<GridNodeValues2D>;
};

template <typename JT_t>
concept IJTComponent = requires(JT_t jt, const RealType tau) {
    jt.init(tau);
    { jt.values() } -> std::convertible_to<GridNodeValues2D>;
};
```

### 1.6. Запрет затенения шаблонного параметра в конструкторе
Конструктор внутри шаблонного класса **не имеет права** объявлять шаблонный параметр с тем же именем (как `template <typename Capacity_t>` внутри `struct NonlinearTemporalTerm` в `SimpleIterationSolver.hpp#L39-L52`). MSVC это прощает, но GCC/Clang отклоняют код как ошибку стандарта.

```cpp
// ПЛОХО:
template <typename Capacity_t>
struct NonlinearTemporalTerm
{
    template <typename Capacity_t> // затенение имени Capacity_t!
    NonlinearTemporalTerm(Capacity_t&& factor) : factor{std::move(factor)} {}
};

// ХОРОШО: использовать Capacity_t напрямую либо отдельное имя с ограничением:
template <typename Capacity_t>
struct NonlinearTemporalTerm
{
    explicit NonlinearTemporalTerm(Capacity_t factor)
        : factor{std::move(factor)}
    {}
    // или: template <std::constructible_from<Capacity_t> U_t> explicit NonlinearTemporalTerm(U_t&& factor)
};
```

---

## 2. Матрица владения, копирования и времени жизни

Правило выбора стратегии владения и copy/move для типов `InjectorGPN`:

| Категория типа | Примеры | Copy / Move | Передача и хранение |
|---|---|---|---|
| **Value-результаты и состояния** (поля, массивы) | `Field`, `State2D`, `StepProperty` | `Copy = default`, `Move = default` | Возвращать по значению (без `const`); в функции передавать по `const T&` |
| **Тяжёлые операторы, решатели, контексты** | `Capacity`, `Laplace`, `Solver`, `BaseTestContext` | `Copy = delete`, `Move = default` | Передавать по `const T&` / `T&&` / `ptr<T>`; никогда не копировать случайно |
| **Разделяемые неизменяемые ресурсы** | `Grid2D`, `History`, `Logs`, `Hydrodynamics` | Зависит от ресурса | Хранить через `cptr<const T>` / `std::shared_ptr<const T>` (до закрытия `DEBT-002`) |
| **Невладеющие представления** | `cMapGridNodeValues2D`, `const Fluid_t&` в функторе | – | Допустимы **строго** при условии, что владелец переживает объект-наблюдатель (иначе – `cptr<const T>`) |

- **Ловушка висячих ссылок и `Eigen::Map`:** если оператор (`Capacity` с `const cMapGridNodeValues2D& temperature`) или функтор (`SurfaceRateFunctorBC` с `const Fluid_t& fluid`) сохраняется дольше, чем буфер-источник, ссылка становится висячей. В публичной фабрике или конструкторе, принимающем `const T&` для сохранения в поле, **документировать требование времени жизни** в `@details`/`@param` или заменять хранение ссылки на `cptr<const T>`.

---

## 3. Типобезопасность, возврат значений и запрет `const_cast`

### 3.1. Никакого `const` на возврате по значению
Встречается в `CompressibleGasSolverFactory.hpp#L93`: `const GridNodeValues2D operator()(...) const`.
- **Почему плохо:** верхнеуровневый `const` на возврате по значению подавляет move-семантику у вызывающего кода и бесполезен для защиты от опечаток.
- **Правильно:** `GridNodeValues2D operator()(const GridNodeValues2D& P) const`.

### 3.2. Запрет `const_cast` по `const`-полям (UB)
Объявление поля как `const Field_t cur_guess;` с записью через `const_cast<Field_t&>(cur_guess) = ...;` (зафиксировано в 11 файлах `Injector/`, включая `SimpleIterationSolver.hpp`, `HeatSolver.hpp`, `CrossFlow.hpp`, `ThermodynamicParameters.hpp`) является **Undefined Behavior** в C++.

```cpp
// ПЛОХО (ThermodynamicParameters.hpp / SimpleIterationSolver.hpp):
struct BadWrapper
{
    BadWrapper& operator=(RealType b)
    {
        const_cast<RealType&>(val) = b; // UB!
        return *this;
    }
    const RealType val;
};

// ХОРОШО (приватное изменяемое поле + const-геттер):
struct GoodWrapper
{
    explicit constexpr GoodWrapper(RealType v) noexcept : val_{v} {}
    constexpr RealType value() const noexcept { return val_; }
    GoodWrapper& operator=(RealType b) noexcept { val_ = b; return *this; }
private:
    RealType val_;
};
```

### 3.3. Запрет неявных операторов приведения и C-style кастов
- Не объявлять `operator RealType()` (`Defines.h#L252`, `ThermodynamicParameters.hpp#L40`) и `operator Eigen::ArrayX<RealType>()` (`Defines.h#L91`, `Completion.hpp#L90`): они провоцируют скрытое копирование массивов Eigen и неоднозначность перегрузок. Вместо них использовать явные методы `.value()` или `.array()`.
- Не использовать C-style касты `(RealType)9.81`, `(ptrdiff_t)size`, `(RealType)0.0`: писать `9.81`, `0.0` или `static_cast<std::ptrdiff_t>(size)`.
