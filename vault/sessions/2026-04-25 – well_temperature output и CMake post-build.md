---
tags: [session, output, cmake, gasproducer, lowcompressible]
date: 2026-04-25
---

# 2026-04-25 – well_temperature output и CMake post-build

## Что сделано

### 1. Восстановлен вывод температуры в скважине для GasProducer

В `GasProducer/GasWrapper.cpp` были закомментированы два блока вывода:

- `output/well_temperature.csv` – температура вдоль скважины
- `output/cement_temperature.csv` – температура цемента

Оба блока раскомментированы. Код идентичен аналогичному в `LowCompressible/Wrapper.cpp`.

**Коммит:** изменения в `GasProducer/GasWrapper.cpp`

### 2. Исправлено CMake: бинарники теперь копируются в bin/ при сборке

**Проблема:** `.exe` и `.dll` копировались в `bin/` только через `cmake --install`, но не при `cmake --build`. После сборки приходилось копировать вручную.

**Причина:** копирование бинарников было прописано через `install()`, а не через `add_custom_command(POST_BUILD)`.

**Решение:** добавлен `POST_BUILD` в оба CMakeLists:
- `GasProducer/CMakeLists.txt` – копирует `GasProducer.exe` и `GasProducerGPN.dll`
- `LowCompressible/CMakeLists.txt` – копирует `LowCompressible.exe` и `LowCompressibleGPN.dll`

### 3. Верификация

Оба симулятора запущены. Наборы выходных файлов совпадают (20 файлов каждый):

```
annulus-props.csv, casing_radius_pos.csv, cement-props.csv,
cement_temperature.csv, column-props.csv, flow-props.csv,
geotherma.csv, pressure/p_layer_0.csv, r_grid.csv,
rate/q_layer_0.csv, t_layer_0.csv, tube-props.csv,
well/rfp.csv, well/verticle_cement_flow.csv,
well/verticle_well_flow.csv, well/well_bottom_data.csv,
well/well_pressure.csv, well/wfp.csv,
well_temperature.csv, z_grid.csv
```

## Файлы изменены

- `GasProducer/GasWrapper.cpp` – раскомментированы блоки well_temperature и cement_temperature
- `GasProducer/CMakeLists.txt` – добавлен POST_BUILD для бинарников
- `LowCompressible/CMakeLists.txt` – добавлен POST_BUILD для бинарников
