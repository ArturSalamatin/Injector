---
tags: [integration, api, gas, wrapper]
date: 2026-04-22
---

# GasWrapper – интерфейс газового симулятора

## Расположение

`GasProducer/GasWrapper.h` + `GasWrapper.cpp`

## Назначение

Публичный C++ API модуля `GasProducerGPN.dll`. Принимает `nlohmann::json` конфиг, инициализирует симулятор, выполняет расчёт.

## Использование

```cpp
#include "GasWrapper.h"
#include <nlohmann/json.hpp>

nlohmann::json config = nlohmann::json::parse(/*...*/);
GPN::GasWrapper simulator(config);
simulator.run();
auto results = simulator.get_results();
```

## Точка входа (исполняемый файл)

`GasProducer/gas_main.cpp` – считывает `gas_launch.json`, создаёт `GasWrapper`, запускает.

## Конфигурация

→ [[JSON-конфигурация – структура gas_launch.json]]

## Входные CSV-таблицы

Газовый симулятор использует табличные зависимости свойств от давления:

| Таблица | Свойство |
|---|---|
| `input/density.csv` | Плотность ρ(P) |
| `input/viscosity.csv` | Вязкость μ(P) |
| `input/specific_heat_capacity.csv` | Теплоёмкость Cp(P) |
| `input/joule_thomson.csv` | Коэффициент JT μ_JT(P) [K/bar] |
| `input/adiabatic_factor.csv` | Адиабатический коэффициент γ(P) |

Формат CSV: два столбца – `P [атм] | Значение`.

## Отличия от LowCompressible

- Газ: реальный z-фактор, `FieldGas` с табличными свойствами
- JT-эффект включён полностью (`FullJT`, не `EmptyJT`)
- 4 стратегии управления скважиной vs 3 у жидкости

## Связанные заметки

- [[Wrapper – интерфейс жидкостного симулятора]]
- [[JSON-конфигурация – структура gas_launch.json]]
- [[Управление скважиной – RFP и другие стратегии]]
- [[Джоуль–Томсон – JT_FieldFactory и EmptyJT]]
