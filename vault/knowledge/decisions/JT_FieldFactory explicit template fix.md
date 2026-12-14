---
tags: [decision, msvc, templates, c++20]
date: 2026-04-23
---

# JT_FieldFactory: explicit template вместо abbreviated

## Решение

В `Injector/Properties/JT_FieldFactory.hpp` заменены abbreviated function templates на explicit:

```cpp
// было:
static auto create_spatial(const auto &rates_factory)

// стало:
template<typename RatesFactory_t>
static auto create_spatial(const RatesFactory_t &rates_factory)
```

Аналогично для `create_temporal`.

Также: `return JT_SpatialComponent{...}` → `return Field{...}` — template alias CTAD не работает в C++20.

## Причина

MSVC 19.44 (VS 2022) не поддерживает abbreviated function templates (`const auto &`), когда deduction порождает несколько независимых template параметров — компилятор выдаёт C2100 (`_This=int`).

Template alias CTAD (`JT_SpatialComponent<Grid2D_t>`) не поддерживается в C++20, только в C++23.

## Правило

В MSVC C++20 проекте: всегда использовать explicit `template<typename T>` вместо `const auto &` в параметрах функций-членов шаблонных структур.
