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
import os
import shlex


def _check_git_add(cmd: str) -> str | None:
    parts = re.split(r'[;&|\n]+', cmd)
    for part in parts:
        part = part.strip()
        if not part:
            continue
        try:
            tokens = shlex.split(part, posix=False)
        except Exception:
            tokens = part.split()
        if not tokens:
            continue
        idx = 0
        while idx < len(tokens) and re.match(r'^[A-Za-z_][A-Za-z0-9_]*=.*', tokens[idx]):
            idx += 1
        if idx >= len(tokens):
            continue
        base_tok = os.path.basename(tokens[idx]).lower()
        if base_tok in ('git', 'git.exe'):
            git_args = tokens[idx+1:]
            work_dir = '.'
            g_idx = 0
            while g_idx < len(git_args):
                arg = git_args[g_idx]
                if arg in ('-C', '-c') and g_idx + 1 < len(git_args):
                    if arg == '-C':
                        work_dir = git_args[g_idx+1].strip('"\'')
                    g_idx += 2
                    continue
                break
            if g_idx < len(git_args) and git_args[g_idx] == 'add':
                add_args = git_args[g_idx+1:]
                for a in add_args:
                    a_clean = a.strip('"\'')
                    if a_clean == '--' or a_clean.startswith('-'):
                        if a_clean in ('-A', '--all', '-u', '--update'):
                            return (
                                f"Команда 'git add {a_clean}' в проекте запрещена (AGENTS.md). "
                                "Указывайте добавляемые файлы явно по имени."
                            )
                        continue
                    if a_clean in ('.', '*'):
                        return (
                            f"Команда 'git add {a_clean}' в проекте запрещена (AGENTS.md). "
                            "Указывайте добавляемые файлы явно по имени."
                        )
                    if a_clean.endswith('/') or a_clean.endswith('\\'):
                        return (
                            f"Добавление каталога ('git add {a_clean}') в проекте запрещено (AGENTS.md, «Commit Protocol & Attribution»). "
                            "Указывайте добавляемые файлы явно по имени."
                        )
                    target_path = os.path.join(work_dir, a_clean) if not os.path.isabs(a_clean) else a_clean
                    if os.path.isdir(target_path):
                        return (
                            f"Добавление каталога ('git add {a_clean}') в проекте запрещено (AGENTS.md, «Commit Protocol & Attribution»). "
                            "Указывайте добавляемые файлы явно по имени."
                        )
    return None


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

    # 2. Запрет git stash (общее хранилище для всех worktree)
    if re.search(r'(?:^|[;&|\s])git(?:\s+-[Cc]\s+\S+)*\s+stash\b', cmd):
        return (
            "Команда 'git stash' в проекте запрещена (AGENTS.md): хранилище stash общее для всех worktree. "
            "Работайте в ветке задачи."
        )

    # 3. Запрет массового добавления файлов (git add ., -A, --all, -u, --update, *) и каталогов, а также git commit -a/-am/--all
    git_add_err = _check_git_add(cmd)
    if git_add_err:
        return git_add_err
    if re.search(
        r'(?:^|[;&|\s])git(?:\s+-[Cc]\s+\S+)*\s+add\b(?:[^;&|]*\s)?(-A|--all|-u|--update|\.)(?=\s|$|[;&|])',
        cmd,
    ):
        return (
            "Массовое добавление файлов ('git add .', '-A', '--all', '-u', '--update') в проекте запрещено (AGENTS.md). "
            "Указывайте добавляемые файлы явно по имени."
        )
    if re.search(r'(?:^|[;&|\s])git(?:\s+-[Cc]\s+\S+)*\s+commit\b(?:[^;&|]*\s)?(?:-[a-zA-Z]*a[a-zA-Z]*|--all)(?=\s|$|[;&|])', cmd):
        return (
            "Флаги 'git commit -a' / '-am' / '--all' в проекте запрещены (AGENTS.md). "
            "Добавляйте изменённые файлы явно по имени."
        )

    # 4. Запрет упоминания ИИ в сообщениях коммитов, PR и Issues (включая файлы -F/--file)
    ai_pat = (
        r'co-authored-by:|generated\s+(?:by|with)|🤖|'
        r'(?:claude|gemini|chatgpt|openai|anthropic|codex|cursor|copilot|windsurf|deepseek)\b'
    )
    if re.search(r'(?:^|[;&|\s])(?:git(?:\s+-[Cc]\s+\S+)*\s+commit|gh\s+(?:pr|issue)\s+(?:create|edit|comment))\b', cmd):
        if re.search(ai_pat, cmd, re.IGNORECASE):
            return (
                "В сообщениях коммитов, PR и Issues запрещено упоминать ИИ "
                "(AGENTS.md, раздел «Commit Protocol & Attribution»). Уберите строки атрибуции и повторите."
            )
        m_file = re.search(r'(?:-F|--file)(?:=|\s+)(?:"([^"]+)"|\'([^\']+)\'|(\S+))', cmd)
        if m_file:
            from pathlib import Path
            msg_path = Path(m_file.group(1) or m_file.group(2) or m_file.group(3))
            if msg_path.is_file():
                try:
                    if re.search(ai_pat, msg_path.read_text(encoding="utf-8", errors="ignore"), re.IGNORECASE):
                        return (
                            f"В файле сообщения '{msg_path}' найдено упоминание ИИ "
                            "(AGENTS.md, раздел «Commit Protocol & Attribution»). Уберите строки атрибуции и повторите."
                        )
                except OSError:
                    pass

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
            # Протокол Claude Code: exit 0 обязателен, чтобы hookSpecificOutput JSON был применён
            out = {
                "hookSpecificOutput": {
                    "hookEventName": "PreToolUse",
                    "permissionDecision": "deny",
                    "permissionDecisionReason": reason
                }
            }
            print(json.dumps(out, ensure_ascii=False))
            sys.exit(0)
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
