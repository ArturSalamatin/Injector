---
tags: [integration, api, liquid, wrapper]
date: 2026-04-22
---

# Wrapper – интерфейс жидкостного симулятора

## Расположение

`LowCompressible/Wrapper.h` + `Wrapper.cpp`

## Назначение

Публичный C++ API модуля `LowCompressibleGPN.dll`. Моделирует фильтрацию малосжимаемой жидкости (вода, нефть) в пласте.

## Использование

```cpp
#include "Wrapper.h"
#include <nlohmann/json.hpp>

nlohmann::json config = nlohmann::json::parse(/*...*/);
GPN::Wrapper simulator(config);
simulator.run();
```

## Точка входа (исполняемый файл)

`LowCompressible/main.cpp` – считывает `injector_launch.json`, создаёт `Wrapper`, запускает.

## Конфигурация

`LowCompressible/separators.json` – шаблон конфигурации.

→ [[JSON-конфигурация – структура gas_launch.json]] (аналогичная структура)

## Физическая модель

- **Жидкость**: малосжимаемая, `medium_compressibility` в коллекторе обязательна
- **JT-эффект**: `EmptyJT` (заглушка, JT не рассчитывается для жидкости)
- **Свойства**: постоянные скалярные (не табличные), заданные в JSON

## Ключевые отличия от GasProducer

| Параметр | GasProducer | LowCompressible |
|---|---|---|
| Флюид | `FieldGas` | `PointGas`/жидкость |
| JT | `FullJT` | `EmptyJT` |
| Свойства | CSV-таблицы f(P) | Скалярные константы |
| Сжимаемость | z-фактор | `medium_compressibility` |
| Стратегий управления | 4 | 3 |

## Связанные заметки

- [[GasWrapper – интерфейс газового симулятора]]
- [[Расхождение расходов GP vs LC объясняется разными плотностями]]
- [[Джоуль–Томсон – JT_FieldFactory и EmptyJT]]
