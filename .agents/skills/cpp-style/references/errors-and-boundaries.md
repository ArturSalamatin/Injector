# Обработка ошибок, границы модулей и DLL/CMake

## 1. Разграничение `assert` и исключений (`Release`-безопасность)

В `InjectorGPN` рабочие расчёты и значительная часть тестов выполняются в конфигурации `Release` (`NDEBUG` определён, все `assert(...)` вырезаются компилятором). Поэтому ошибочная логика под `assert` в `Release` превращается в молчаливое разрушение решения или UB.

| Категория проверки | Механизм | Примеры |
|---|---|---|
| Внутренний инвариант алгоритма (гарантирован закрытым контрактом вызывающего кода) | `assert(...)` | Индекс внутри приватного цикла, размер буфера, уже проверенный конструктором |
| Внешний вход (JSON, CSV-таблицы, аргументы `Wrapper` и публичных фабрик) | `throw std::invalid_argument(...)` / `std::runtime_error(...)` | Отсутствующий ключ JSON, несогласованные длины векторов слоёв, немонотонная сетка таблиц `GasFactory` |
| Физически недопустимый режим и численный сбой | `throw std::runtime_error(...)` / `Logs::PhysicallyUnfeasibleRegime` | `tau <= 0`, сбой `lu.info() != Eigen::Success`, несошедшийся Ньютон, `NaN`/`Inf` в решении |

### Запрещённый антипаттерн `assert(false); throw ...;`
Встречается в `WellSurfaceRateControl.hpp#L108-L109`, `WellBottomHoleRateControl.hpp#L90-L91`:
```cpp
// ПЛОХО: в Debug роняет процесс через abort(), не давая поймать исключение в REQUIRE_THROWS:
assert(false);
throw std::runtime_error("Wrong radial coordinate in BC.");

// ХОРОШО: выбрасывать информативное исключение напрямую:
throw std::runtime_error("Wrong radial coordinate in BC.");
```

### Дешёвая проверка конечности (`NaN`/`Inf`) в `Release`
Вместо поэлементных `assert`-циклов (`Solver.hpp#L197-L201`), которые исчезают в `Release`, в конце шага достаточно одной векторизованной проверки Eigen (стоит единицы наносекунд на фоне `SparseLU`):
```cpp
if (!state.cur_state.allFinite() || !rhs.allFinite())
{
    throw std::runtime_error("Non-finite values detected after linear solve.");
}
```

### Каноническая валидация JSON при входе
Проверять структуру и положительность критических физических параметров явно (через `.at(...)` или `.contains(...)` + проверку типа и диапазона) до начала выделения сеток и матриц.

---

## 2. Изоляция слоёв: ядро, утилиты, DLL и тесты

Граф зависимостей проекта строго однонаправленный:
```text
Injector/ (header-only ядро)
   ▲
InjectorUser/ (прикладная сборка моделей / фабрики JSON)
   ▲
   ├── LowCompressible/ (DLL + CLI)
   ├── GasProducer/     (DLL + CLI)
   └── tests/           (Catch2-тесты и тестовые контексты tests/includes/)
```

- **Жёсткий запрет:** ни `Injector/`, ни `LowCompressible/`, ни `GasProducer/` не должны содержать `#include <tests/...>` (`Completion.hpp#L23-L24`, `Wrapper.cpp#L43-L59`, `GasWrapper.cpp#L48-L66` – см. `DEBT-003`).
- Если JSON-сборка или хелпер (`accumulate_steps`) нужен и продакшн-обёрткам, и тестам – он размещается в `Injector/` или `InjectorUser/`, а `tests/includes/` использует его оттуда.

---

## 3. Границы DLL (`LowCompressibleGPN`, `GasProducerGPN`) и предупреждения MSVC

1. **Никаких глобальных символов в публичных `.h`:** в `Wrapper.h` и `GasWrapper.h` не допускаются глобальные `using VR`, `using json`, глобальный `RealType` или мёртвые `class CustomVector;`. Все типы обёрток помещаются в пространство имён целевой библиотеки (`LowCompressible::`, `GasProducer::`).
2. **ABI-стабильный фасад (PIMPL для новых/перерабатываемых DLL):**
   - Экспорт `__declspec(dllexport)` на классе с полями `std::vector` и сигнатурой `const nlohmann::json&` с подавлением C4251 ломает бинарную совместимость при разных версиях/флагах STL клиента и DLL.
   - Для нового DLL-интерфейса скрывать реализацию за PIMPL (`struct Impl; std::unique_ptr<Impl> pimpl;`) и принимать/отдавать простые типы, строки JSON или явные буферы (при необходимости C-API).
3. **Запрет `#pragma warning(disable: ...)`:** не подавлять предупреждения компилятора (особенно `4723` деление на ноль в `Completion.hpp#L26-L27` или `4251`). Устранять первопричину предупреждения. Исключения допустимы только при включении внешних сторонних заголовков (`deps/eigen`, `Catch2`), если их нельзя править.

---

## 4. Гигиена `CMakeLists.txt`

- Не дублировать `find_program` и команды копирования (как двойной `find_program(PDFLATEX_EXECUTABLE pdflatex)` в корневом `CMakeLists.txt#L79-L81`).
- В `tests/CMakeLists.txt` общие тестовые данные копировать через единую зависимость (`copy_shared_test_data`), избегая гонок при сборке.
- Новые таргеты не должны отключать предупреждения; `/bigobj` остаётся только для существующих крупных DLL до декомпозиции заголовков (`DEBT-006`).
