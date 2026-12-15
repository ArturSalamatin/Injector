#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Кросс-агентский PostToolUse-хук контроля предупреждений компилятора/линкера.

Поддерживает полиморфный протокол:
- Claude Code (ключ "tool_response"): проверяет вывод сборки C++/CMake на
  уникальные предупреждения компилятора и линкера MSVC (warning C*/LNK*, либо
  GCC/Clang при флаге --gcc). При обнаружении печатает сводку в stderr и
  завершается с кодом 2 (политика «warnings = errors»).
- Antigravity (ключ "toolCall" без "tool_response"): по текущей спецификации
  Antigravity PostToolUse не передаёт stdout/stderr выполненной команды в stdin,
  поэтому скрипт возвращает строгий JSON {} и код 0, не перетирая вывод сборки
  через overwriteResult.
"""

import argparse
import json
import re
import sys

MSVC_PATTERN = re.compile(r"warning\s+(?:C|LNK)[0-9]+")
GCC_PATTERN = re.compile(r"(?:^|:\s*)warning:\s")
BUILD_CMD_PATTERN = re.compile(
    r"(?:^|[;&|\s'\"])(?:cmake(?:\.exe)?|msbuild(?:\.exe)?|ninja(?:\.exe)?|"
    r"n?make(?:\.exe)?|devenv(?:\.exe)?|cl(?:\.exe)?|clang(?:\+\+)?|g\+\+|gcc)\b",
    re.IGNORECASE,
)


def extract_command(payload: dict) -> str:
    """Извлекает строку команды из Claude Code или Antigravity payload."""
    if "tool_input" in payload and isinstance(payload["tool_input"], dict):
        t_in = payload["tool_input"]
        return str(t_in.get("command") or t_in.get("CommandLine") or "")
    if "toolCall" in payload and isinstance(payload["toolCall"], dict):
        args = payload["toolCall"].get("args", {})
        if isinstance(args, dict):
            return str(args.get("CommandLine") or args.get("command") or "")
    return str(payload.get("command") or payload.get("CommandLine") or "")


def extract_response_text(payload: dict) -> str:
    """Извлекает текст stdout/stderr из tool_response (строка или словарь)."""
    resp = payload.get("tool_response", "")
    if isinstance(resp, str):
        return resp
    if isinstance(resp, dict):
        parts = [v for v in resp.values() if isinstance(v, str) and v]
        return "\n".join(parts)
    return ""


def find_unique_warnings(text: str, use_gcc: bool = False) -> list[str]:
    """Возвращает уникальные строки с предупреждениями в порядке появления."""
    pattern = GCC_PATTERN if use_gcc else MSVC_PATTERN
    seen: dict[str, None] = {}
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if line and pattern.search(line):
            seen.setdefault(line, None)
    return list(seen.keys())


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    if hasattr(sys.stderr, "reconfigure"):
        sys.stderr.reconfigure(encoding="utf-8", errors="replace")

    parser = argparse.ArgumentParser(
        description="PostToolUse-хук предупреждений компилятора (MSVC / GCC)"
    )
    parser.add_argument(
        "--gcc",
        action="store_true",
        help="Искать предупреждения GCC/Clang ('warning:') вместо MSVC ('warning C*/LNK*')",
    )
    parser.add_argument(
        "--max-examples",
        type=int,
        default=5,
        help="Максимум примеров предупреждений в выводе stderr (по умолчанию 5)",
    )
    args = parser.parse_args()

    raw_input = sys.stdin.buffer.read().decode("utf-8", errors="replace").strip()
    if not raw_input:
        return 0

    try:
        payload = json.loads(raw_input)
    except Exception:
        return 0

    if not isinstance(payload, dict):
        return 0

    # Antigravity PostToolUse: вывод run_command не передаётся в stdin (docs/hooks.md).
    if "toolCall" in payload and "tool_response" not in payload:
        print("{}")
        return 0

    cmd = extract_command(payload)
    if cmd and not BUILD_CMD_PATTERN.search(cmd):
        return 0

    output_text = extract_response_text(payload)
    if not output_text:
        return 0

    warnings = find_unique_warnings(output_text, use_gcc=args.gcc)
    if not warnings:
        return 0

    label = "warning:" if args.gcc else "warning C*/LNK*"
    print(
        f"ВНИМАНИЕ: сборка содержит {len(warnings)} уникальных предупреждений "
        f"компилятора/линкера ({label}). Исправь их – warnings = errors.",
        file=sys.stderr,
    )
    for example in warnings[: max(0, args.max_examples)]:
        print(f"  - {example}", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())
