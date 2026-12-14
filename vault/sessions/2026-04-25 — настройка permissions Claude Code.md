---
tags: [session, tooling, claude-code]
date: 2026-04-25
---

# 2026-04-25 — Настройка permissions Claude Code

## Что сделано

- Запущен скилл `fewer-permission-prompts`: анализ транскриптов 50+ сессий
- Выявлено, что Bash-команды уже покрыты `Bash(*)` в `.claude/settings.json`
- Промпт на разрешение возникал для инструмента **Write** (запись в Vault), не Bash
- Добавлены в `permissions.allow`:
  - `Write(d:\Lessons\Grants\2025\GPN\Vault\*)`
  - `Edit(d:\Lessons\Grants\2025\GPN\Vault\*)`

## Файл изменён

`d:\Lessons\Grants\2025\GPN\Injector\.claude\settings.json`

## Итог

Запись в Obsidian Vault теперь не требует подтверждения.
