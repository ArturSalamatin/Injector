#!/usr/bin/env python3
"""
Единый кросс-агентский PreToolUse-хук для Antigravity (Gemini) и Claude Code.
Single Source of Truth для правил безопасности вызовов Git и shell-команд.

Поддерживает полиморфный протокол:
- Если на stdin поступает формат Claude Code (ключ "tool_input"), возвращает ответ в формате Claude.
- Если на stdin поступает формат Antigravity (ключ "toolCall"), возвращает ответ в формате Antigravity.
"""

import sys
import json
import re


def check_command(cmd: str) -> str | None:
    if not cmd:
        return None

    # 1. Запрет fast-forward слияний в базовую ветку (--ff, --ff-only)
    if re.search(r'(?:^|[;&|\s])git(?:\s+-[Cc]\s+\S+)*\s+merge\b', cmd):
        if re.search(r'(?<!no-)--ff(-only)?\b', cmd):
            return (
                "Fast-forward слияние (--ff / --ff-only) в проекте запрещено "
                "(AGENTS.md, навык merge). Влитие веток выполняется строго с флагом --no-ff."
            )

    # 2. Запрет массового добавления файлов через git add . / -A / --all
    if re.search(r'(?:^|[;&|\s])git(?:\s+-[Cc]\s+\S+)*\s+add\s+(-A|--all|\.)\s*(?:$|[;&|\s])', cmd):
        return (
            "Команды 'git add .' и 'git add -A' в проекте запрещены (AGENTS.md). "
            "Указывайте добавляемые файлы явно по имени."
        )

    # 3. Запрет упоминания ИИ в сообщениях коммитов и PR
    if re.search(r'(?:^|[;&|\s])(?:git(?:\s+-[Cc]\s+\S+)*\s+commit|gh\s+pr\s+(?:create|edit))\b', cmd):
        if re.search(r'co-authored-by:|generated\s+(?:by|with)|🤖|(?:claude|gemini|chatgpt|openai|anthropic|codex)\b', cmd, re.IGNORECASE):
            return (
                "В сообщениях коммитов и PR запрещено упоминать ИИ "
                "(AGENTS.md, раздел «Commit Protocol & Attribution»). Уберите строки атрибуции и повторите."
            )

    return None


def extract_cmd(payload: dict) -> str:
    """Извлечение команды из различных форматов payload (Antigravity, Claude Code, CLI)."""
    if not isinstance(payload, dict):
        return ""

    # Antigravity формат
    if "toolCall" in payload:
        args = payload.get("toolCall", {}).get("args", {})
        if isinstance(args, dict):
            return args.get("CommandLine") or args.get("command") or ""

    # Claude Code формат
    if "tool_input" in payload:
        t_in = payload.get("tool_input", {})
        if isinstance(t_in, dict):
            return t_in.get("command") or t_in.get("CommandLine") or ""

    # Прямые ключи
    return payload.get("CommandLine") or payload.get("command") or ""


def main() -> None:
    try:
        raw = sys.stdin.read()
        if not raw.strip():
            return

        payload = json.loads(raw)
    except Exception:
        return

    cmd = extract_cmd(payload)
    reason = check_command(cmd)

    if reason:
        if "tool_input" in payload and "command" in payload.get("tool_input", {}):
            # Протокол Claude Code
            out = {
                "hookSpecificOutput": {
                    "hookEventName": "PreToolUse",
                    "permissionDecision": "deny",
                    "permissionDecisionReason": reason
                }
            }
        else:
            # Протокол Antigravity / универсальный
            out = {
                "decision": "deny",
                "reason": reason
            }
        print(json.dumps(out, ensure_ascii=False))
        sys.exit(1)
    else:
        if "toolCall" in payload:
            out = {"decision": "allow"}
            print(json.dumps(out, ensure_ascii=False))
        sys.exit(0)


if __name__ == "__main__":
    main()
