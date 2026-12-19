---
tags: [session, doxygen, documentation]
date: 2026-04-23
---

# Сессия 2026-04-23 – Обновление Doxygen-комментариев

## Цель

Пройтись по всем файлам `Injector/` и привести Doxygen-комментарии к единому стилю на русском языке: исправить плохие формулировки, добавить `@brief` там где их нет, исправить баги в комментариях.

## Прогресс

### Завершено

- **Grids/** (8 файлов) – `ConcreteGrids.hpp`, `CoordinateSystem.hpp`, `GridRefiners.hpp`, `Grids1D.hpp`, `Grids2D.hpp`, `GridsFactory.hpp`, `Map/Grids1DMap.hpp`, `Map/Grids2DMap.hpp`
- **History/** (4 файла) – `History.hpp`, `InjectorRegimes.hpp`, `TemporalGrid.hpp`, `ZeroRatesFactory.hpp`
- **Model/Collector/** (4 файла) – `SomeCollector.hpp`, `MediumProperties.hpp`, `GasCollector.hpp`, `LiquidCollector.hpp`
- **Model/Heat/** (4 файла) – `HeatBoundaryConditions.hpp`, `HeatSolver.hpp`, `TemperatureField.hpp`, `CompressibleGasTempSolverFactory.hpp`
- **Model/Hydrodynamic/** (10 файлов) – `SomeFluidField.hpp`, `SomeRatesFactory.hpp`, `Incompressible/IncompressibleFluid.hpp`, `Incompressible/IncompressibleRatesFactory.hpp`, `Compressible/CompressibleFluid.hpp`, `Compressible/CompressibleFluidSolver.hpp`, `Compressible/CompressibleRatesFactory.hpp`, `Compressible/Gas/CompressibleGasFluid.hpp`, `Compressible/Gas/CompressibleGasRatesFactory.hpp`, `Compressible/Gas/CompressibleGasSolver.hpp`
- **Model/Phases/** (5 файлов) – `PhaseProperties.hpp`, `GasPhaseProperties.hpp`, `ThermodynamicParameters.hpp`, `FluidFactory.hpp`, `GasFactory.hpp`

### Завершено (продолжение)

- **Model/Well/** (10 файлов)
- **Model/ReservoirProduction/** (3 файла)
- **Model/Completion.hpp**, **Model/ExtrudedCasingFactory.hpp**
- **Properties/** (7 файлов)
- **Solver/** (14 файлов)

### Статус: ВСЕ ФАЙЛЫ ОБРАБОТАНЫ

## Накопленные правила стиля

1. `@param` всегда с именем параметра (не `@param (unnamed)`)
2. `@internal @brief` для защищённых вспомогательных (`make_*`) методов
3. «контрольных объёмов» – множественное число, не «контрольного объёма»
4. Баги в закрывающих комментариях пространств имён (`// WrongName`) – исправлять молча
5. Никаких тире «-» в комментариях – убирать или переформулировать
6. Каждое поле в списке инициализации конструктора – на отдельной строке
7. Опечатки исправлять молча (согласовано с пользователем)
8. Поля, перечисленные через запятую с одним `///` – разносить по строкам с отдельными комментариями
