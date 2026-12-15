#!/usr/bin/env python3
"""Вспомогательный скрипт для автоматизации навыка issue.

Выполняет детерминированные операции:
- определение следующего доступного номера ID по 6 реестрам Vault (BUG, DEBT, FEAT, VAL, TOOL, RES);
- проверка дубликатов задач на GitHub через gh (с динамическим определением owner/repo из git remote);
- проверка наличия веток git;
- точечное обновление реестров задач в vault (поддерживаются табличные строки и секции ###).
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8")

REGISTRY_MAP = {
    "BUG": "vault/roadmap/известные баги.md",
    "DEBT": "vault/roadmap/технический долг.md",
    "FEAT": "vault/roadmap/планируемые фичи.md",
    "VAL": "vault/roadmap/валидационные кейсы.md",
    "TOOL": "vault/roadmap/инструменты проекта.md",
    "RES": "vault/roadmap/исследования и эксперименты.md",
}


def find_repo_root() -> Path:
    """Определяет корень репозитория git."""
    current = Path.cwd().resolve()
    for parent in [current, *current.parents]:
        if (parent / ".git").exists() or (parent / "vault").is_dir():
            return parent
    return current


def detect_github_repo(repo_root: Path) -> str | None:
    """Извлекает owner/repo из remote origin (HTTPS или SSH)."""
    res = subprocess.run(
        ["git", "remote", "get-url", "origin"],
        cwd=repo_root,
        capture_output=True,
        text=True,
        check=False,
        encoding="utf-8",
    )
    if res.returncode != 0 or not res.stdout.strip():
        return None
    url = res.stdout.strip()
    m = re.search(r"github\.com[:/]([^/\s]+/[^/\s]+?)(?:\.git)?/?$", url, re.IGNORECASE)
    return m.group(1) if m else None


def get_registry_path(repo_root: Path, prefix: str) -> Path:
    rel_path = REGISTRY_MAP.get(prefix.upper())
    if not rel_path:
        raise ValueError(f"Неизвестный тип задачи: {prefix}. Допустимы: {', '.join(REGISTRY_MAP)}")
    return repo_root / rel_path


def cmd_next_id(args: argparse.Namespace) -> None:
    repo_root = find_repo_root()
    prefix = args.type.upper()
    registry_file = get_registry_path(repo_root, prefix)

    if not registry_file.exists():
        print(f"Ошибка: файл реестра не найден: {registry_file}", file=sys.stderr)
        sys.exit(1)

    content = registry_file.read_text(encoding="utf-8")
    table_re = re.compile(rf"^\|\s*`?{re.escape(prefix)}-(\d+)`?\s*\|", re.MULTILINE)
    heading_re = re.compile(rf"^###\s+{re.escape(prefix)}-(\d+)\b", re.MULTILINE)

    numbers = [int(m.group(1)) for m in table_re.finditer(content)]
    numbers.extend(int(m.group(1)) for m in heading_re.finditer(content))

    next_num = max(numbers, default=0) + 1
    print(f"{prefix}-{next_num:03d}")


def cmd_check_duplicate(args: argparse.Namespace) -> None:
    repo_root = find_repo_root()
    task_id = args.id.upper()
    repo_name = detect_github_repo(repo_root)
    if not repo_name:
        print(json.dumps({"status": "no_remote", "found": False, "issues": []}, ensure_ascii=False))
        return

    cmd = [
        "gh",
        "issue",
        "list",
        "--repo",
        repo_name,
        "--search",
        task_id,
        "--state",
        "all",
        "--limit",
        "1000",
        "--json",
        "number,title,url,state",
    ]
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, check=False, encoding="utf-8")
    except FileNotFoundError:
        print(
            json.dumps(
                {"status": "error", "message": "Утилита gh не найдена в PATH.", "found": False, "issues": []},
                ensure_ascii=False,
            )
        )
        return

    if proc.returncode != 0:
        print(
            json.dumps(
                {"status": "error", "message": proc.stderr.strip(), "found": False, "issues": []},
                ensure_ascii=False,
            )
        )
        return

    try:
        issues = json.loads(proc.stdout)
    except json.JSONDecodeError:
        issues = None

    if not isinstance(issues, list) or any(
        not isinstance(issue, dict)
        or not isinstance(issue.get("title"), str)
        or not issue["title"].strip()
        for issue in issues
    ):
        print(
            json.dumps(
                {
                    "status": "error",
                    "message": "Некорректный список issue в ответе gh.",
                    "found": False,
                    "issues": [],
                },
                ensure_ascii=False,
            )
        )
        return

    title_id = re.compile(rf"^{re.escape(task_id)}(?=[:\s]|$)", re.IGNORECASE)
    matching = [iss for iss in issues if title_id.match(iss.get("title", ""))]
    print(
        json.dumps(
            {"status": "ok", "found": len(matching) > 0, "issues": matching},
            ensure_ascii=False,
            indent=2,
        )
    )


def cmd_check_branch(args: argparse.Namespace) -> None:
    repo_root = find_repo_root()
    branch = args.name.strip()
    proc_local = subprocess.run(["git", "branch", "--list", branch], cwd=repo_root, capture_output=True, text=True, check=False)
    local_exists = bool(proc_local.stdout.strip())

    proc_remote = subprocess.run(["git", "branch", "-r", "--list", f"origin/{branch}"], cwd=repo_root, capture_output=True, text=True, check=False)
    remote_exists = bool(proc_remote.stdout.strip())

    print(
        json.dumps(
            {"branch": branch, "exists": local_exists or remote_exists, "local": local_exists, "remote": remote_exists},
            ensure_ascii=False,
        )
    )


def update_table_row(lines: list[str], task_id: str, branch: str, issue_url: str, issue_num: str, newline: str) -> tuple[list[str], bool]:
    """Обновляет табличную строку реестра (колонку Ветка и ссылку на GitHub)."""
    row_re = re.compile(rf"^\|\s*`?{re.escape(task_id)}`?\s*\|", re.IGNORECASE)
    for idx, line in enumerate(lines):
        if row_re.match(line):
            parts = re.split(r"(?<!\\)\|", line.rstrip("\r\n"))
            # | ID | Название | Приоритет | Статус | План | Ветка | Описание |
            if len(parts) >= 8:
                parts[6] = f" `{branch}` "
                desc = parts[7].strip()
                gh_tag = f"[#{issue_num}]({issue_url})"
                if gh_tag not in desc and issue_url not in desc:
                    parts[7] = f" {desc} ({gh_tag}) " if desc else f" {gh_tag} "
                lines[idx] = "|".join(parts) + newline
                return lines, True
    return lines, False


def cmd_update_vault(args: argparse.Namespace) -> None:
    repo_root = find_repo_root()
    task_id = args.id.upper()
    prefix = task_id.split("-")[0]
    registry_file = get_registry_path(repo_root, prefix)

    if not registry_file.exists():
        print(f"Ошибка: файл реестра не найден: {registry_file}", file=sys.stderr)
        sys.exit(1)

    repo_name = detect_github_repo(repo_root)
    if repo_name:
        url_match = re.fullmatch(rf"https://github\.com/{re.escape(repo_name)}/issues/([1-9]\d*)/?", args.issue_url)
        if not url_match:
            raise ValueError(f"URL должен ссылаться на issue репозитория {repo_name}")
    else:
        url_match = re.fullmatch(r"https://github\.com/[^/]+/[^/]+/issues/([1-9]\d*)/?", args.issue_url)
        if not url_match:
            raise ValueError("Некорректный формат URL GitHub issue")

    issue_num = url_match.group(1)
    with registry_file.open(encoding="utf-8", newline="") as stream:
        content = stream.read()
    newline = "\r\n" if "\r\n" in content else "\n"
    lines = content.splitlines(keepends=True)

    # 1. Попытка найти секцию ### PREFIX-NNN
    section_start = -1
    section_end = len(lines)
    header_re = re.compile(rf"^###\s+{re.escape(task_id)}(?::|\s|$)", re.IGNORECASE)
    for i, line in enumerate(lines):
        if header_re.match(line):
            section_start = i
            break

    if section_start == -1:
        # 2. Fallback: обновление табличной строки
        updated_lines, updated_table = update_table_row(lines, task_id, args.branch, args.issue_url, issue_num, newline)
        if not updated_table:
            print(f"Ошибка: запись для {task_id} не найдена в {registry_file.name}", file=sys.stderr)
            sys.exit(1)
        new_content = "".join(updated_lines)
        if new_content != content:
            with registry_file.open("w", encoding="utf-8", newline="") as stream:
                stream.write(new_content)
            print(f"Обновлена таблица реестра: {registry_file.name} для {task_id}")
        else:
            print(f"Запись {task_id} в таблице реестра уже актуальна")
        return

    for i in range(section_start + 1, len(lines)):
        if lines[i].startswith("### "):
            section_end = i
            break

    section_lines = lines[section_start:section_end]
    github_entry = f"- **GitHub:** [#{issue_num}]({args.issue_url})"
    branch_entry = f"- **Ветка:** `{args.branch}`"

    updates = {"GitHub": (github_entry, args.issue_url.rstrip("/")), "Ветка": (branch_entry, args.branch)}
    missing = []
    for field, (entry, expected) in updates.items():
        indexes = [i for i, line in enumerate(section_lines) if line.strip().startswith(f"- **{field}:**")]
        if len(indexes) > 1:
            raise ValueError(f"Повтор поля {field} в {task_id}")
        if not indexes:
            missing.append(entry)
            continue
        index = indexes[0]
        value = section_lines[index].strip().split("**", 2)[-1].strip()
        if re.fullmatch(r"(?:[–\u2014-]\s*(?:\([^\n]*\))?)?", value):
            section_lines[index] = entry + (newline if section_lines[index].endswith(("\n", "\r")) else "")
        elif field == "GitHub":
            found = re.search(r"https://github\.com/[^\s)]+", value)
            if not found or found.group(0).rstrip("/") != expected:
                raise ValueError(f"Поле {field} уже содержит другое значение")
        else:
            found = re.match(r"`([^`]+)`|([^\s(]+)", value)
            if not found or (found.group(1) or found.group(2)) != expected:
                raise ValueError(f"Поле {field} уже содержит другое значение")

    insert_idx = len(section_lines)
    for idx, line in enumerate(section_lines):
        if line.strip().startswith(("- **Статус:**", "- **План:**")):
            insert_idx = idx
            break

    for entry in reversed(missing):
        if insert_idx and not section_lines[insert_idx - 1].endswith(("\n", "\r")):
            section_lines[insert_idx - 1] += newline
        section_lines.insert(insert_idx, entry + newline)

    new_content = "".join(lines[:section_start] + section_lines + lines[section_end:])
    if new_content != content:
        with registry_file.open("w", encoding="utf-8", newline="") as stream:
            stream.write(new_content)
        print(f"Обновлен реестр: {registry_file.name} для {task_id}")
    else:
        print(f"Записи GitHub и Ветка уже присутствуют в {task_id}")

    detail_match = None
    for line in section_lines:
        m = re.search(r"-\s+\*\*(?:Подробности|План):\*\*\s+\[\[(.*?)\]\]", line)
        if m:
            detail_match = m.group(1).split("|", 1)[0].split("#", 1)[0].strip()
            break

    if detail_match:
        vault = repo_root / "vault"
        if "/" in detail_match or "\\" in detail_match:
            relative = Path(detail_match)
            if relative.parts[0] == "vault":
                relative = Path(*relative.parts[1:])
            candidate = (vault / relative).with_suffix(".md")
            matches = [candidate] if candidate.resolve().is_relative_to(vault.resolve()) and candidate.is_file() else []
        else:
            matches = list(vault.rglob(f"{detail_match}.md"))
        if len(matches) == 1:
            candidate = matches[0]
            note_text = candidate.read_text(encoding="utf-8")
            if args.issue_url.rstrip("/") not in note_text:
                addition = f"\n**GitHub issue:** [#{issue_num}]({args.issue_url})\n"
                candidate.write_text(note_text + addition, encoding="utf-8")
                print(f"Обновлена заметка знаний: {candidate.name}")
        elif len(matches) > 1:
            print(f"Неоднозначная ссылка на заметку: {detail_match}", file=sys.stderr)


def main() -> None:
    parser = argparse.ArgumentParser(description="Вспомогательный скрипт для навыка issue")
    subparsers = parser.add_subparsers(dest="subcommand", required=True)

    p_next = subparsers.add_parser("next-id", help="Получить следующий свободный ID")
    p_next.add_argument("type", choices=["BUG", "DEBT", "FEAT", "VAL", "TOOL", "RES"], help="Тип задачи")
    p_next.set_defaults(func=cmd_next_id)

    p_dup = subparsers.add_parser("check-duplicate", help="Проверить дубликаты задачи на GitHub")
    p_dup.add_argument("id", help="Идентификатор задачи (например, BUG-001)")
    p_dup.set_defaults(func=cmd_check_duplicate)

    p_branch = subparsers.add_parser("check-branch", help="Проверить существование ветки git")
    p_branch.add_argument("name", help="Имя ветки")
    p_branch.set_defaults(func=cmd_check_branch)

    p_update = subparsers.add_parser("update-vault", help="Обновить запись в vault")
    p_update.add_argument("id", help="Идентификатор задачи")
    p_update.add_argument("--issue-url", required=True, help="URL созданного GitHub issue")
    p_update.add_argument("--branch", required=True, help="Имя ветки git")
    p_update.set_defaults(func=cmd_update_vault)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
