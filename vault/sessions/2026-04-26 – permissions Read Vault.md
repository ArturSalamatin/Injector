---
tags: [session, permissions, claude-code]
date: 2026-04-26
---

# Сессия 2026-04-26 – Разрешение Read для Vault

## Что сделано

Настройка разрешений Claude Code для автоматического чтения файлов Vault без подтверждения.

### Проблема
При старте сессии Claude Code запрашивал подтверждение на чтение файлов Vault (например, `00-home/index.md`). Это мешало автоматическому чтению приоритетов при старте.

### Причина
В `.claude/settings.json` уже были разрешения `Write` и `Edit` для Vault, но отсутствовало `Read`.

### Решение
Добавлено в `.claude/settings.json` → `permissions.allow`:
```json
"Read(d:\\Lessons\\Grants\\2025\\GPN\\Vault\\*)"
```

### Контекст
- `Bash(*)` уже был разрешён – поэтому Bash-команды не требовали подтверждения
- Файлы вне проектной директории требуют явного `Read(path*)` в allowlist
- Скан транскриптов показал: основные команды (`cmake`, `ctest`, `.exe`) уже покрыты существующими правилами

## Файл изменён
- [.claude/settings.json](d:/Lessons/Grants/2025/GPN/Injector/.claude/settings.json)
