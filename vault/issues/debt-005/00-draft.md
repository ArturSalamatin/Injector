---
tags: [черновик, DEBT, cpp, headers, namespaces]
date: 2026-12-15
status: черновик
source: сессия 2026-12-15
branch: debt/debt-005/clean-headers-namespaces
labels: [debt]
---

# Черновик DEBT-005: Очистка заголовков от using namespace и глобальных псевдонимов

## Имя ветки Git
`debt/debt-005/clean-headers-namespaces`

## Метки GitHub (Labels)
`[debt]`

## Канонический заголовок задачи
`DEBT-005: Удаление using namespace и глобальных псевдонимов из заголовочных файлов`

## 1. Проверенные факты и числа из сессии
- `using namespace` в заголовках `Injector/`:
  - `Injector/Model/Completion.hpp`: 6 раз `using namespace std;` (`L661`, `L730`, `L837`, `L900`, `L1011`, `L1913`);
  - `Injector/Model/Collector/SomeCollector.hpp#L596`: `using namespace std;`;
  - `Injector/Model/ExtrudedCasingFactory.hpp`: 5 раз `using namespace Eigen;` (`L46`, `L78`, `L113`, `L143`, `L165`);
  - `Injector/Model/Phases/GasFactory.hpp#L326`: `using namespace GPN;`;
  - `using namespace Eigen::placeholders;` в `Grids1D.hpp`, `Grids1DMap.hpp` и ряде файлов `Well/`.
- Публичные заголовки DLL:
  - `GasProducer/GasWrapper.h#L16-L19` и `LowCompressible/Wrapper.h#L16-L19`: глобальные `using VR = std::vector<RealType>;`, `using json = nlohmann::json;`, мёртвый `class CustomVector;`, дублированный `#include <vector>` (`L3` и `L12`), закомментированный старый конструктор (~40 строк);
  - `GasProducer/Defines.h` и `LowCompressible/Defines.h`: глобальный `using RealType = double;`.

## 2. Суть задачи
- Убрать все `using namespace` из `.hpp` (заменив на явные `std::`, `Eigen::`, `Eigen::last`, `GPN::`).
- Очистить `GasWrapper.h` и `Wrapper.h` от глобальных `using VR`, `using json`, `class CustomVector;`, повторного `#include <vector>` и закомментированных простыней. Перенести `RealType` обёрток в их пространства имён или использовать `GPN::RealType`.

## 3. Подводные камни и критерии готовности (DoD)
- Проверить внешние вызовы `LowCompressible` (`main.cpp`) и `GasProducer` (`gas_main.cpp`), чтобы не сломать клиентский код, опиравшийся на глобальные `VR`/`json`/`RealType`.
- [ ] Ноль `using namespace` в заголовках `Injector/`.
- [ ] Все таргеты и `ctest` (`Release`/`Debug`) собираются и проходят.
- [ ] Обновлён `CHANGELOG.md`.
