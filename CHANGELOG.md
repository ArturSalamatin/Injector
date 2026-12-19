# Журнал изменений (Changelog)

Все заметные изменения проекта `InjectorGPN` (`LowCompressible`, `GasProducer`, ядро `Injector/`, тесты и формальные документы) документируются в этом файле.
Формат основан на [Keep a Changelog](https://keepachangelog.com/ru/1.0.0/).

## [Unreleased]

### Добавлено
- Математическая постановка двухфазного течения в стволе скважины `reports/BeggsBrill/BeggsBrill_statement.tex` (и схема `reports/BeggsBrill/figures/pipe_geometry.tex`): общий эйлеров баланс импульса и массы, осреднение по переменному сечению наклонной трубы, масштабный анализ и замыкание по корреляциям Беггса–Брилла в терминах фаз нефть ($o$) и газ ($g$) с учётом бокового притока, разгазирования и местных сопротивлений.
- Навык C++20-стандарта `.agents/skills/cpp-style/` с прогрессивным раскрытием (`SKILL.md` и 6 профильных справочников в `references/`), статический чекер `.agents/scripts/check_cpp_style.py` (`--diff`), интеграция в навык `implement`, актуализация `.clang-format` (`Allman`, `NamespaceIndentation: All`, `PointerAlignment: Left`), отчёт аудита `vault/reviews/2026-12-15_cpp-style-audit.md` и регистрация задач `TOOL-001`, `BUG-002`, `DEBT-002`–`DEBT-007`.
- Кросс-модельная инфраструктура настройки: контракт `AGENTS.md`, справочники `.agents/project/`, защитный хук `.agents/hooks.json` + `.agents/scripts/pre_tool_guard.py`, исключения `.geminiignore`, 6 реестров задач в `vault/roadmap/`, 5-колоночный глоссарий `vault/knowledge/glossary.md`, библиографические индексы и `refs/README.md`, `CMakePresets.json`, `.clang-format`.
