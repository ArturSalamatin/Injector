# Стиль тестирования в Catch2 (`tests/`)

## 1. Структура файла и шаблон теста

- Имена новых тестовых файлов: `snake_case_test.cpp` в `tests/`, регистрация через `add_catch2_test(<имя>)` в `tests/CMakeLists.txt`.
- Допускается `using namespace` только внутри `.cpp` теста (никогда не писать `using namespace` в `tests/includes/*.hpp`!).
- Переиспользуемую инициализацию сцены выносить в контексты `tests/includes/` (`BaseTestContext`, `make_gas_test_context`, `make_heat_test_context`), а логические сценарии внутри `TEST_CASE` разделять через `SECTION(...)` или `#pragma region ...` / `#pragma endregion`.

```cpp
/**
 * @file sample_model_test.cpp
 * @brief Верификация предельного режима и обработки ошибок новой модели.
 */
#include <fstream>
#include <numbers>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <nlohmann/json.hpp>

#include "includes/make_gas_test_context.hpp"

using namespace Catch::Matchers;
using namespace GPN;
using json = nlohmann::json;

namespace
{
    constexpr RealType exact_tol{1e-12};
    constexpr RealType tol{1e-8};
} // namespace

TEST_CASE("SampleModel_Verification", "[gas][verification]")
{
    std::ifstream f{"gasflow_test_data.json"};
    REQUIRE(f.is_open());
    json data = json::parse(f);

    SECTION("Zero-rate limit preserves hydrostatic equilibrium")
    {
        // ... расчёт ...
        REQUIRE(pressure.allFinite());
        REQUIRE_THAT(max_diff, WithinAbs(0.0, exact_tol));
    }

    SECTION("Invalid negative time step throws in both Debug and Release")
    {
        REQUIRE_THROWS_AS(solver.advance(-1.0), std::invalid_argument);
    }
}
```

---

## 2. Четыре обязательных класса проверок для научных моделей

При добавлении решателя, свойства флюида или граничного условия недостаточно одного прогона «happy path» по JSON. Тест должен покрывать:

1. **Предельный или аналитический переход** (с допуском `exact_tol{1e-12}` или обоснованным `tol`):
   - например, идеальный газ ($T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$, $S_{\mathrm{ad}} = \phi\,\partial P/\partial t$), нулевой дебит (сохранение равновесной геотермы / гидростатики), однородный случай.
2. **Консервативность / баланс:** сверка интегрального притока/расхода через границу с изменением массы или энергии в области.
3. **Конечность и отсутствие `NaN`/`Inf`:** явный `REQUIRE(field.allFinite())` после серии шагов.
4. **Негативный сценарий (`REQUIRE_THROWS_AS`):** проверка выброса исключения на невалидном входе (`tau <= 0`, рассогласованные размеры слоёв), работающая **и в `Debug`, и в `Release`**.

---

## 3. Допуски, детерминизм и правила `ctest`

- Использовать матчеры Catch2 (`WithinRel(ref, tol)`, `WithinAbs(ref, exact_tol)`) – не сравнивать `double` через `==` (кроме явных флагов вроде `is_permeable == 1.0`).
- **Строго последовательный `ctest`:** тесты читают и копируют общие файлы в `tests/test_data/` и рабочую директорию `build_tests/`. Никогда не запускать `ctest -j` или `--parallel`, а также не модифицировать файлы в `tests/test_data/` из кода теста.
- В `/implement`:
  - после каждого шага прогонять целевой тест в `Release`;
  - перед финализацией – полный `ctest` последовательно в `Release` **и** `Debug`, сравнивая с baseline число тестов и расхождения между конфигурациями.
