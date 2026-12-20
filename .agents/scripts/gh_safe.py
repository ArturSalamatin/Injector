#!/usr/bin/env python3
"""Единый отказоустойчивый транспорт для операций GitHub CLI (gh) и REST fallback.

Решает проблему обрывов `TLS handshake timeout` (фиксированный 10s лимит в Go net/http)
и ~60s DNS-ротации `api.github.com` за счёт:
- единых флагов среды (`GH_NO_UPDATE_NOTIFIER=1`, `GH_TELEMETRY=0`);
- экспоненциального backoff `(3, 8, 15, 30)` с и сброса DNS-кэша (`ipconfig /flushdns`);
- проверки идемпотентности `issue create` по `<ID>` перед каждой повторной попыткой;
- безопасного REST fallback через `curl.exe -4` (токен передаётся только через stdin `-K -`).
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.parse
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")

BACKOFF_DELAYS: tuple[float, ...] = (3.0, 8.0, 15.0, 30.0)
CURL_CONNECT_TIMEOUT = 15
CURL_MAX_TIME = 60
TASK_ID_PREFIX_RE = re.compile(r"^([A-Z]+-\d+)(?=[:\s]|$)", re.IGNORECASE)

TRANSIENT_ERROR_RE = re.compile(
    r"TLS handshake timeout"
    r"|i/o timeout"
    r"|context deadline exceeded"
    r"|connection timed out"
    r"|Operation timed out"
    r"|connection reset"
    r"|unexpected EOF"
    r"|Could not resolve host"
    r"|Failed to connect"
    r"|HTTP/2 stream"
    r"|stream error"
    r"|error connecting to api\.github\.com"
    r"|HTTP\s+(?:429|500|502|503|504)\b",
    re.IGNORECASE,
)

NON_RETRYABLE_ERROR_RE = re.compile(
    r"unknown command"
    r"|unknown flag"
    r"|accepts \d+ arg"
    r"|required flag"
    r"|not logged into any GitHub hosts"
    r"|authentication failed"
    r"|Bad credentials"
    r"|HTTP\s+(?:400|401|403|404|422)\b",
    re.IGNORECASE,
)


class GhSafeError(RuntimeError):
    """Ошибка выполнения операции GitHub с очищенным от секретов сообщением."""

    def __init__(self, message: str, result: CmdResult | None = None) -> None:
        super().__init__(message)
        self.result = result


@dataclass
class CmdResult:
    returncode: int
    stdout: str
    stderr: str
    http_status: int | None = None


def _parse_json_result(res: CmdResult, context: str, default_empty: str = "{}") -> tuple[Any, CmdResult | None]:
    """Безопасно разбирает JSON из CmdResult без падения с неперехваченным traceback."""
    try:
        return json.loads(res.stdout or default_empty), None
    except json.JSONDecodeError as exc:
        err = CmdResult(1, res.stdout, f"Некорректный JSON ({context}): {exc}", res.http_status)
        return None, err


def redact_secret(text: str, token: str | None) -> str:
    """Маскирует токен авторизации во всех строках вывода и ошибок."""
    if not text or not token:
        return text
    return text.replace(token, "***REDACTED***")


def build_gh_env(base_env: dict[str, str] | None = None) -> dict[str, str]:
    """Формирует окружение для `gh` с отключённой телеметрией и нотификатором обновлений."""
    env = dict(base_env if base_env is not None else os.environ)
    env["GH_NO_UPDATE_NOTIFIER"] = "1"
    env["GH_TELEMETRY"] = "0"
    env["NO_COLOR"] = "1"
    return env


def detect_github_repo(repo_root: Path | None = None) -> str | None:
    """Извлекает `owner/repo` из git remote origin (SSH или HTTPS)."""
    cwd = str(repo_root) if repo_root else None
    res = subprocess.run(
        ["git", "remote", "get-url", "origin"],
        cwd=cwd,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    if res.returncode != 0 or not res.stdout.strip():
        return None
    m = re.search(
        r"github\.com[:/]([^/\s]+/[^/\s]+?)(?:\.git)?/?$",
        res.stdout.strip(),
        re.IGNORECASE,
    )
    return m.group(1) if m else None


def resolve_repo(repo_arg: str | None, repo_root: Path | None = None) -> str:
    """Возвращает `owner/repo` из аргумента или `git remote get-url origin`."""
    if repo_arg and repo_arg.strip():
        cleaned = repo_arg.strip()
        if cleaned.startswith("github.com/"):
            cleaned = cleaned[len("github.com/") :]
        return cleaned.strip("/")
    detected = detect_github_repo(repo_root)
    if not detected:
        raise GhSafeError("Не удалось определить репозиторий GitHub (передайте --repo owner/name).")
    return detected


def read_utf8_file(path: str | Path) -> str:
    """Читает текстовый файл в UTF-8 с прозрачным снятием BOM."""
    return Path(path).read_text(encoding="utf-8-sig")


def extract_task_id(title: str | None, explicit_task_id: str | None = None) -> str | None:
    """Извлекает идентификатор вида `TOOL-003` из аргумента или заголовка тикета."""
    if explicit_task_id and explicit_task_id.strip():
        return explicit_task_id.strip().upper()
    if title:
        m = TASK_ID_PREFIX_RE.match(title.strip())
        if m:
            return m.group(1).upper()
    return None


def is_non_retryable(text: str, http_status: int | None = None) -> bool:
    """Определяет детерминированные ошибки, при которых повтор бессмыслен."""
    if http_status is not None and 400 <= http_status < 500 and http_status != 429:
        return True
    return bool(NON_RETRYABLE_ERROR_RE.search(text))


def is_transient_error(text: str, http_status: int | None = None, returncode: int = 1) -> bool:
    """Определяет транзиентные сетевые/TLS/DNS/5xx-сбои, допускающие backoff и fallback."""
    if is_non_retryable(text, http_status):
        return False
    if http_status is not None and (http_status == 429 or http_status >= 500):
        return True
    if TRANSIENT_ERROR_RE.search(text):
        return True
    # Код curl 6 (DNS), 7 (connect), 28 (timeout), 35 (TLS), 52/56 (recv/empty)
    if returncode in (6, 7, 28, 35, 52, 56) and "curl" in text.lower():
        return True
    return False


def flush_dns_cache() -> bool:
    """Сбрасывает локальный DNS-кэш Windows при сетевых/TLS-таймаутах."""
    if not sys.platform.startswith("win"):
        return False
    try:
        res = subprocess.run(
            ["ipconfig", "/flushdns"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
        return res.returncode == 0
    except OSError:
        return False


def get_github_token(env: dict[str, str] | None = None) -> str:
    """Получает токен из переменных среды или `gh auth token` без печати в консоль."""
    env_map = env if env is not None else os.environ
    for key in ("GH_TOKEN", "GITHUB_TOKEN"):
        val = env_map.get(key, "").strip()
        if val:
            return val
    try:
        res = subprocess.run(
            ["gh", "auth", "token"],
            env=build_gh_env(env_map),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
    except FileNotFoundError as exc:
        raise GhSafeError("Утилита gh не найдена и не заданы GH_TOKEN/GITHUB_TOKEN.") from exc
    token = res.stdout.strip()
    if res.returncode != 0 or not token:
        raise GhSafeError("Не удалось получить токен авторизации через `gh auth token`.")
    return token


def run_gh_cli(
    gh_args: list[str],
    run_cmd: Callable[..., subprocess.CompletedProcess[str]] = subprocess.run,
) -> CmdResult:
    """Запускает нативный `gh` CLI с отключённой телеметрией."""
    try:
        proc = run_cmd(
            ["gh", *gh_args],
            env=build_gh_env(),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
        return CmdResult(proc.returncode, proc.stdout or "", proc.stderr or "")
    except FileNotFoundError:
        return CmdResult(127, "", "gh executable not found in PATH")


def _escape_curl_cfg(value: str) -> str:
    return value.replace("\\", "\\\\").replace('"', '\\"')


def run_curl_rest(
    method: str,
    endpoint: str,
    payload: dict[str, Any] | list[Any] | None = None,
    token: str | None = None,
    connect_timeout: int = CURL_CONNECT_TIMEOUT,
    max_time: int = CURL_MAX_TIME,
    run_cmd: Callable[..., subprocess.CompletedProcess[str]] = subprocess.run,
) -> CmdResult:
    """Выполняет запрос к GitHub REST API через `curl.exe -4` со скрытым токеном в `-K -`."""
    auth_token = token if token is not None else get_github_token()
    url = endpoint if endpoint.startswith("https://") else f"https://api.github.com/{endpoint.lstrip('/')}"
    curl_bin = shutil.which("curl.exe") or shutil.which("curl") or "curl.exe"

    curl_cfg = "\n".join(
        [
            f'header = "Authorization: Bearer {_escape_curl_cfg(auth_token)}"',
            'header = "Accept: application/vnd.github+json"',
            'header = "X-GitHub-Api-Version: 2022-11-28"',
            'header = "User-Agent: sup-rscf-gh-safe"',
            "",
        ]
    )

    tmp_path: Path | None = None
    try:
        cmd = [
            curl_bin,
            "-4",
            "-sS",
            "--connect-timeout",
            str(connect_timeout),
            "--max-time",
            str(max_time),
            "-X",
            method.upper(),
            "-K",
            "-",
            "-w",
            "\n__HTTP_STATUS__:%{http_code}",
        ]
        if payload is not None:
            with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", suffix=".json", delete=False, newline="\n"
            ) as tmp:
                json.dump(payload, tmp, ensure_ascii=False)
                tmp_path = Path(tmp.name)
            cmd.extend(["-H", "Content-Type: application/json; charset=utf-8", "--data-binary", f"@{tmp_path}"])
        cmd.append(url)

        proc = run_cmd(
            cmd,
            input=curl_cfg,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
    except FileNotFoundError:
        return CmdResult(127, "", "curl.exe not found in PATH")
    finally:
        if tmp_path is not None:
            tmp_path.unlink(missing_ok=True)

    raw_out = redact_secret(proc.stdout or "", auth_token)
    raw_err = redact_secret(proc.stderr or "", auth_token)
    http_status: int | None = None
    body_text = raw_out

    marker = "\n__HTTP_STATUS__:"
    if marker in raw_out:
        body_text, status_part = raw_out.rsplit(marker, 1)
        status_str = status_part.strip()
        if status_str.isdigit():
            http_status = int(status_str)
    elif raw_out.startswith("__HTTP_STATUS__:"):
        status_str = raw_out[len("__HTTP_STATUS__:") :].strip()
        body_text = ""
        if status_str.isdigit():
            http_status = int(status_str)

    if proc.returncode != 0:
        return CmdResult(proc.returncode, body_text, raw_err, http_status)

    if http_status is not None and http_status >= 400:
        err_msg = f"HTTP {http_status}: {body_text.strip() or raw_err.strip()}"
        return CmdResult(1, body_text, redact_secret(err_msg, auth_token), http_status)

    return CmdResult(0, body_text, raw_err, http_status)


def execute_with_fallback(
    gh_fn: Callable[[], CmdResult] | None,
    rest_fn: Callable[[], CmdResult] | None,
    *,
    rest_only: bool = False,
    delays: tuple[float, ...] = BACKOFF_DELAYS,
    sleep_scale: float = 1.0,
    sleep_fn: Callable[[float], None] = time.sleep,
    flush_fn: Callable[[], bool] = flush_dns_cache,
    pre_retry_hook: Callable[[int, str], CmdResult | None] | None = None,
    gh_attempts_before_rest: int = 2,
) -> CmdResult:
    """Выполняет операцию с backoff, сбросом DNS и переключением с `gh` на REST `curl.exe -4`.

    Попытки 1..`gh_attempts_before_rest` используют `gh_fn` (если доступно и не задан `--rest-only`);
    при повторном транзиентном сбое оставшиеся попытки переключаются на `rest_fn`.
    """
    max_attempts = len(delays) + 1
    use_rest = rest_only or gh_fn is None
    last_result = CmdResult(1, "", "Не выполнено ни одной попытки.")
    gh_failures = 0

    for attempt in range(1, max_attempts + 1):
        if attempt > 1 and pre_retry_hook is not None:
            short_circuit = pre_retry_hook(attempt, "rest" if use_rest else "gh")
            if short_circuit is not None:
                return short_circuit

        transport = "rest" if (use_rest and rest_fn is not None) else "gh"
        if transport == "rest":
            assert rest_fn is not None
            res = rest_fn()
        else:
            assert gh_fn is not None
            res = gh_fn()
            if res.returncode == 127 and "not found" in res.stderr.lower() and rest_fn is not None:
                # Бинарник `gh` отсутствует: немедленный переход на REST без лишней паузы
                use_rest = True
                res = rest_fn()

        if res.returncode == 0:
            return res

        last_result = res
        combined_err = f"{res.stderr}\n{res.stdout}".strip()
        if not is_transient_error(combined_err, res.http_status, res.returncode):
            return res

        if transport == "gh":
            gh_failures += 1
            if rest_fn is not None and gh_failures >= gh_attempts_before_rest:
                use_rest = True

        if attempt <= len(delays):
            flush_fn()
            wait_sec = delays[attempt - 1] * max(0.0, sleep_scale)
            if wait_sec > 0:
                sleep_fn(wait_sec)

    return last_result


def _rest_paginated_get(
    endpoint_base: str,
    limit: int,
    rest_runner: Callable[..., CmdResult],
) -> list[dict[str, Any]]:
    items: list[dict[str, Any]] = []
    page = 1
    sep = "&" if "?" in endpoint_base else "?"
    while len(items) < limit:
        res = rest_runner("GET", f"{endpoint_base}{sep}per_page=100&page={page}")
        if res.returncode != 0:
            raise GhSafeError(res.stderr.strip() or f"REST GET failed for {endpoint_base}", result=res)
        batch, err_res = _parse_json_result(res, f"REST GET {endpoint_base}", default_empty="[]")
        if err_res is not None:
            raise GhSafeError(err_res.stderr, result=err_res)
        if not isinstance(batch, list) or not batch:
            break
        items.extend(batch)
        if len(batch) < 100:
            break
        page += 1
    return items[:limit]


def _normalize_rest_issue(item: dict[str, Any]) -> dict[str, Any]:
    return {
        "number": item.get("number"),
        "title": item.get("title", ""),
        "url": item.get("html_url", ""),
        "state": str(item.get("state", "")).upper(),
        "body": item.get("body") or "",
        "labels": [{"name": lb.get("name", "")} for lb in item.get("labels", []) if isinstance(lb, dict)],
        "author": {"login": (item.get("user") or {}).get("login", "")},
        "createdAt": item.get("created_at", ""),
        "closedAt": item.get("closed_at"),
    }


def issue_list_data(
    repo: str,
    *,
    search: str = "",
    state: str = "open",
    limit: int = 100,
    rest_only: bool = False,
    delays: tuple[float, ...] = BACKOFF_DELAYS,
    sleep_scale: float = 1.0,
    gh_runner: Callable[[list[str]], CmdResult] = run_gh_cli,
    rest_runner: Callable[..., CmdResult] = run_curl_rest,
    sleep_fn: Callable[[float], None] = time.sleep,
    flush_fn: Callable[[], bool] = flush_dns_cache,
) -> list[dict[str, Any]]:
    """Возвращает список тикетов (`number`, `title`, `url`, `state`) с отказоустойчивым транспортом."""
    gh_args = [
        "issue",
        "list",
        "--repo",
        repo,
        "--state",
        state,
        "--limit",
        str(limit),
        "--json",
        "number,title,url,state",
    ]
    if search:
        gh_args.extend(["--search", search])

    def _gh() -> CmdResult:
        return gh_runner(gh_args)

    def _rest() -> CmdResult:
        fetch_limit = max(limit * 10, 1000) if search else max(limit * 2, 100)
        try:
            raw_items = _rest_paginated_get(
                f"repos/{repo}/issues?state={urllib.parse.quote(state)}",
                fetch_limit,
                rest_runner,
            )
        except GhSafeError as exc:
            return exc.result if exc.result is not None else CmdResult(1, "", str(exc))
        issues = [_normalize_rest_issue(it) for it in raw_items if "pull_request" not in it]
        if search:
            tokens = [t.lower() for t in search.split() if t.strip()]
            issues = [
                it
                for it in issues
                if all(tok in f"{it['title']}\n{it['body']}".lower() for tok in tokens)
            ]
        slim = [
            {"number": it["number"], "title": it["title"], "url": it["url"], "state": it["state"]}
            for it in issues[:limit]
        ]
        return CmdResult(0, json.dumps(slim, ensure_ascii=False), "")

    res = execute_with_fallback(
        _gh,
        _rest,
        rest_only=rest_only,
        delays=delays,
        sleep_scale=sleep_scale,
        sleep_fn=sleep_fn,
        flush_fn=flush_fn,
    )
    if res.returncode != 0:
        raise GhSafeError(res.stderr.strip() or res.stdout.strip() or "Ошибка получения списка issues.")
    try:
        data = json.loads(res.stdout)
    except json.JSONDecodeError as exc:
        raise GhSafeError(f"Некорректный JSON от issue list: {exc}") from exc
    if not isinstance(data, list):
        raise GhSafeError("Некорректный формат списка issues.")
    return data


def find_existing_issue_by_task_id(
    repo: str,
    task_id: str,
    *,
    rest_only: bool = False,
    delays: tuple[float, ...] = BACKOFF_DELAYS,
    sleep_scale: float = 1.0,
    gh_runner: Callable[[list[str]], CmdResult] = run_gh_cli,
    rest_runner: Callable[..., CmdResult] = run_curl_rest,
    sleep_fn: Callable[[float], None] = time.sleep,
    flush_fn: Callable[[], bool] = flush_dns_cache,
) -> dict[str, Any] | None:
    """Ищет существующий тикет с префиксом `task_id` в заголовке (для идемпотентности `create`)."""
    issues = issue_list_data(
        repo,
        search=task_id,
        state="all",
        limit=1000,
        rest_only=rest_only,
        delays=delays,
        sleep_scale=sleep_scale,
        gh_runner=gh_runner,
        rest_runner=rest_runner,
        sleep_fn=sleep_fn,
        flush_fn=flush_fn,
    )
    pat = re.compile(rf"^{re.escape(task_id)}(?=[:\s]|$)", re.IGNORECASE)
    for iss in issues:
        if isinstance(iss, dict) and pat.match(str(iss.get("title", "")).strip()):
            return iss
    return None


def _cmd_issue_list(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    data = issue_list_data(
        repo,
        search=args.search or "",
        state=args.state,
        limit=args.limit,
        rest_only=args.rest_only,
        sleep_scale=args.sleep_scale,
    )
    if args.json:
        fields = [f.strip() for f in args.json.split(",") if f.strip()]
        filtered = [{k: item.get(k) for k in fields} for item in data]
        print(json.dumps(filtered, ensure_ascii=False, indent=2))
        return 0

    for item in data:
        print(f"#{item.get('number')}\t{item.get('state')}\t{item.get('title')}\t{item.get('url')}")
    return 0


def _cmd_issue_view(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    gh_args = ["issue", "view", str(args.number), "--repo", repo]
    if args.comments:
        gh_args.append("--comments")
    if args.json:
        gh_args.extend(["--json", args.json])

    def _gh() -> CmdResult:
        return run_gh_cli(gh_args)

    def _rest() -> CmdResult:
        r_iss = run_curl_rest("GET", f"repos/{repo}/issues/{args.number}")
        if r_iss.returncode != 0:
            return r_iss
        iss_raw, err_iss = _parse_json_result(r_iss, f"issue view #{args.number}")
        if err_iss is not None:
            return err_iss
        iss = _normalize_rest_issue(iss_raw)
        comments: list[dict[str, Any]] = []
        if args.comments:
            try:
                raw_c = _rest_paginated_get(f"repos/{repo}/issues/{args.number}/comments", 500, run_curl_rest)
            except GhSafeError as exc:
                return exc.result if exc.result is not None else CmdResult(1, "", str(exc))
            comments = [
                {
                    "id": c.get("id"),
                    "author": {"login": (c.get("user") or {}).get("login", "")},
                    "body": c.get("body") or "",
                    "createdAt": c.get("created_at", ""),
                }
                for c in raw_c
            ]
        if args.json:
            iss["comments"] = comments
            fields = [f.strip() for f in args.json.split(",") if f.strip()]
            out_obj = {k: iss.get(k) for k in fields}
            return CmdResult(0, json.dumps(out_obj, ensure_ascii=False, indent=2), "")

        lines = [
            f"title:\t{iss['title']}",
            f"state:\t{iss['state']}",
            f"author:\t{iss['author']['login']}",
            f"labels:\t{', '.join(lb['name'] for lb in iss['labels'])}",
            f"url:\t{iss['url']}",
            "--",
            iss["body"],
        ]
        if comments:
            lines.append("\n-- comments --")
            for c in comments:
                lines.append(f"\n[{c['author']['login']} @ {c['createdAt']}]\n{c['body']}")
        return CmdResult(0, "\n".join(lines), "")

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout, end="" if res.stdout.endswith("\n") else "\n")
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def issue_create_safe(
    repo: str,
    title: str,
    *,
    body_text: str = "",
    body_file: str | None = None,
    labels: list[str] | None = None,
    assignees: list[str] | None = None,
    task_id: str | None = None,
    rest_only: bool = False,
    sleep_scale: float = 1.0,
    gh_runner: Callable[[list[str]], CmdResult] = run_gh_cli,
    rest_runner: Callable[..., CmdResult] = run_curl_rest,
    sleep_fn: Callable[[float], None] = time.sleep,
    flush_fn: Callable[[], bool] = flush_dns_cache,
) -> CmdResult:
    """Создаёт тикет с обязательной проверкой отсутствия дубликата перед каждым повтором."""
    resolved_task_id = extract_task_id(title, task_id)
    label_list = [lb.strip() for raw in (labels or []) for lb in raw.split(",") if lb.strip()]
    assignee_list = [asg.strip() for raw in (assignees or []) for asg in raw.split(",") if asg.strip()]
    resolved_body = read_utf8_file(body_file) if body_file else body_text

    def _gh() -> CmdResult:
        tmp_body: Path | None = None
        try:
            cmd = ["issue", "create", "--repo", repo, "--title", title]
            if body_file:
                cmd.extend(["--body-file", str(body_file)])
            else:
                with tempfile.NamedTemporaryFile(
                    mode="w", encoding="utf-8", suffix=".md", delete=False, newline="\n"
                ) as tmp:
                    tmp.write(resolved_body)
                    tmp_body = Path(tmp.name)
                cmd.extend(["--body-file", str(tmp_body)])
            for lb in label_list:
                cmd.extend(["--label", lb])
            for asg in assignee_list:
                cmd.extend(["--assignee", asg])
            return gh_runner(cmd)
        finally:
            if tmp_body is not None:
                tmp_body.unlink(missing_ok=True)

    def _rest() -> CmdResult:
        resolved_assignees: list[str] = []
        for asg in assignee_list:
            if asg == "@me":
                r_user = rest_runner("GET", "user")
                if r_user.returncode != 0:
                    return r_user
                user_obj, err_user = _parse_json_result(r_user, "GET user")
                if err_user is not None:
                    return err_user
                login = user_obj.get("login", "")
                if login:
                    resolved_assignees.append(login)
            else:
                resolved_assignees.append(asg)
        payload: dict[str, Any] = {"title": title, "body": resolved_body}
        if label_list:
            payload["labels"] = label_list
        if resolved_assignees:
            payload["assignees"] = resolved_assignees
        r_post = rest_runner("POST", f"repos/{repo}/issues", payload=payload)
        if r_post.returncode != 0:
            return r_post
        created, err_post = _parse_json_result(r_post, "POST issue")
        if err_post is not None:
            return err_post
        return CmdResult(0, str(created.get("html_url", "")), "")

    def _pre_retry(_attempt: int, transport: str) -> CmdResult | None:
        if not resolved_task_id:
            return None
        try:
            existing = find_existing_issue_by_task_id(
                repo,
                resolved_task_id,
                rest_only=(transport == "rest" or rest_only),
                delays=(2.0,),
                sleep_scale=sleep_scale,
                gh_runner=gh_runner,
                rest_runner=rest_runner,
                sleep_fn=sleep_fn,
                flush_fn=flush_fn,
            )
        except GhSafeError:
            return None
        if existing and existing.get("url"):
            return CmdResult(0, str(existing["url"]), "")
        return None

    return execute_with_fallback(
        _gh,
        _rest,
        rest_only=rest_only,
        sleep_scale=sleep_scale,
        sleep_fn=sleep_fn,
        flush_fn=flush_fn,
        pre_retry_hook=_pre_retry,
    )


def _cmd_issue_create(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    res = issue_create_safe(
        repo,
        args.title,
        body_text=args.body or "",
        body_file=args.body_file,
        labels=args.label,
        assignees=args.assignee,
        task_id=args.task_id,
        rest_only=args.rest_only,
        sleep_scale=args.sleep_scale,
    )
    if res.stdout:
        print(res.stdout.strip())
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def _cmd_issue_comment(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    body_text = read_utf8_file(args.body_file) if args.body_file else (args.body or "")

    def _gh() -> CmdResult:
        if args.body_file:
            return run_gh_cli(["issue", "comment", str(args.number), "--repo", repo, "--body-file", args.body_file])
        return run_gh_cli(["issue", "comment", str(args.number), "--repo", repo, "--body", body_text])

    def _rest() -> CmdResult:
        r_post = rest_post_comment(repo, args.number, body_text, run_curl_rest)
        return r_post

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout.strip())
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def rest_post_comment(
    repo: str,
    number: int,
    body_text: str,
    rest_runner: Callable[..., CmdResult] = run_curl_rest,
) -> CmdResult:
    """Публикует комментарий к issue через REST API."""
    r_post = rest_runner("POST", f"repos/{repo}/issues/{number}/comments", payload={"body": body_text})
    if r_post.returncode != 0:
        return r_post
    data, err_data = _parse_json_result(r_post, f"POST comment #{number}")
    if err_data is not None:
        return err_data
    return CmdResult(0, str(data.get("html_url", "")), "")


def _cmd_issue_close(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    comment_text = read_utf8_file(args.comment_file) if args.comment_file else (args.comment or "")

    def _gh() -> CmdResult:
        cmd = ["issue", "close", str(args.number), "--repo", repo]
        if comment_text:
            cmd.extend(["--comment", comment_text])
        if args.reason:
            cmd.extend(["--reason", args.reason])
        return run_gh_cli(cmd)

    def _rest() -> CmdResult:
        if comment_text:
            r_c = rest_post_comment(repo, args.number, comment_text, run_curl_rest)
            if r_c.returncode != 0:
                return r_c
        patch_payload: dict[str, Any] = {"state": "closed"}
        if args.reason == "not planned":
            patch_payload["state_reason"] = "not_planned"
        elif args.reason in ("completed", "duplicate"):
            patch_payload["state_reason"] = args.reason
        r_p = run_curl_rest("PATCH", f"repos/{repo}/issues/{args.number}", payload=patch_payload)
        if r_p.returncode != 0:
            return r_p
        closed, err_p = _parse_json_result(r_p, f"PATCH close #{args.number}")
        if err_p is not None:
            return err_p
        return CmdResult(0, str(closed.get("html_url", "")), "")

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout.strip())
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def _cmd_issue_edit(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    add_labels = [lb.strip() for raw in (args.add_label or []) for lb in raw.split(",") if lb.strip()]
    rem_labels = [lb.strip() for raw in (args.remove_label or []) for lb in raw.split(",") if lb.strip()]

    def _gh() -> CmdResult:
        cmd = ["issue", "edit", str(args.number), "--repo", repo]
        for lb in add_labels:
            cmd.extend(["--add-label", lb])
        for lb in rem_labels:
            cmd.extend(["--remove-label", lb])
        return run_gh_cli(cmd)

    def _rest() -> CmdResult:
        if add_labels:
            r_add = run_curl_rest(
                "POST", f"repos/{repo}/issues/{args.number}/labels", payload={"labels": add_labels}
            )
            if r_add.returncode != 0:
                return r_add
        for lb in rem_labels:
            encoded = urllib.parse.quote(lb, safe="")
            r_del = run_curl_rest("DELETE", f"repos/{repo}/issues/{args.number}/labels/{encoded}")
            if r_del.returncode != 0 and r_del.http_status != 404:
                return r_del
        return CmdResult(0, f"https://github.com/{repo}/issues/{args.number}", "")

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout.strip())
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def _cmd_label_list(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    gh_args = ["label", "list", "--repo", repo, "--limit", str(args.limit)]
    if args.json:
        gh_args.extend(["--json", args.json])

    def _gh() -> CmdResult:
        return run_gh_cli(gh_args)

    def _rest() -> CmdResult:
        try:
            items = _rest_paginated_get(f"repos/{repo}/labels", args.limit, run_curl_rest)
        except GhSafeError as exc:
            return exc.result if exc.result is not None else CmdResult(1, "", str(exc))
        if args.json:
            fields = [f.strip() for f in args.json.split(",") if f.strip()]
            out = [{k: it.get(k) for k in fields} for it in items]
            return CmdResult(0, json.dumps(out, ensure_ascii=False, indent=2), "")
        lines = [f"{it.get('name', '')}\t#{it.get('color', '')}\t{it.get('description') or ''}" for it in items]
        return CmdResult(0, "\n".join(lines), "")

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout, end="" if res.stdout.endswith("\n") else "\n")
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def _cmd_label_create(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    color = args.color.lstrip("#") if args.color else ""

    def _gh() -> CmdResult:
        cmd = ["label", "create", args.name, "--repo", repo]
        if color:
            cmd.extend(["--color", color])
        if args.description:
            cmd.extend(["--description", args.description])
        return run_gh_cli(cmd)

    def _rest() -> CmdResult:
        payload: dict[str, Any] = {"name": args.name}
        if color:
            payload["color"] = color
        if args.description:
            payload["description"] = args.description
        return run_curl_rest("POST", f"repos/{repo}/labels", payload=payload)

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout.strip())
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def upsert_comment_safe(
    repo: str,
    number: int,
    prefix: str,
    body_text: str,
    *,
    body_file: str | None = None,
    rest_only: bool = False,
    sleep_scale: float = 1.0,
    gh_runner: Callable[[list[str]], CmdResult] = run_gh_cli,
    rest_runner: Callable[..., CmdResult] = run_curl_rest,
    sleep_fn: Callable[[float], None] = time.sleep,
    flush_fn: Callable[[], bool] = flush_dns_cache,
) -> CmdResult:
    """Атомарно обновляет существующий комментарий по префиксу или создаёт новый."""

    def _find_comment_id(comments: list[dict[str, Any]]) -> int | None:
        for c in comments:
            if isinstance(c, dict) and str(c.get("body", "")).lstrip().startswith(prefix):
                cid = c.get("id")
                if isinstance(cid, int):
                    return cid
        return None

    def _gh() -> CmdResult:
        r_list = gh_runner(["api", f"repos/{repo}/issues/{number}/comments?per_page=100"])
        if r_list.returncode != 0:
            return r_list
        comments, err_list = _parse_json_result(r_list, f"gh api comments #{number}", default_empty="[]")
        if err_list is not None:
            return err_list
        cid = _find_comment_id(comments)
        if cid is not None:
            if body_file:
                return gh_runner(["api", f"repos/{repo}/issues/comments/{cid}", "-X", "PATCH", "-F", f"body=@{body_file}"])
            return gh_runner(["api", f"repos/{repo}/issues/comments/{cid}", "-X", "PATCH", "-f", f"body={body_text}"])
        if body_file:
            return gh_runner(["issue", "comment", str(number), "--repo", repo, "--body-file", body_file])
        return gh_runner(["issue", "comment", str(number), "--repo", repo, "--body", body_text])

    def _rest() -> CmdResult:
        try:
            comments = _rest_paginated_get(f"repos/{repo}/issues/{number}/comments", 500, rest_runner)
        except GhSafeError as exc:
            return exc.result if exc.result is not None else CmdResult(1, "", str(exc))
        cid = _find_comment_id(comments)
        if cid is not None:
            r_patch = rest_runner("PATCH", f"repos/{repo}/issues/comments/{cid}", payload={"body": body_text})
            if r_patch.returncode != 0:
                return r_patch
            data, err_patch = _parse_json_result(r_patch, f"PATCH comment #{cid}")
            if err_patch is not None:
                return err_patch
            return CmdResult(0, str(data.get("html_url", "")), "")
        return rest_post_comment(repo, number, body_text, rest_runner)

    return execute_with_fallback(
        _gh,
        _rest,
        rest_only=rest_only,
        sleep_scale=sleep_scale,
        sleep_fn=sleep_fn,
        flush_fn=flush_fn,
    )


def _cmd_upsert_comment(args: argparse.Namespace) -> int:
    repo = resolve_repo(args.repo)
    body_text = read_utf8_file(args.body_file)
    res = upsert_comment_safe(
        repo,
        args.number,
        args.prefix,
        body_text,
        body_file=args.body_file,
        rest_only=args.rest_only,
        sleep_scale=args.sleep_scale,
    )
    if res.stdout:
        print(res.stdout.strip())
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def _cmd_api(args: argparse.Namespace) -> int:
    endpoint = args.endpoint.lstrip("/")
    if "{owner}" in endpoint or "{repo}" in endpoint:
        repo = resolve_repo(args.repo)
        owner, name = repo.split("/", 1)
        endpoint = endpoint.replace("{owner}", owner).replace("{repo}", name)

    def _gh() -> CmdResult:
        cmd = ["api", endpoint, "-X", args.method]
        if args.body_file:
            cmd.extend(["-F", f"body=@{args.body_file}"])
        return run_gh_cli(cmd)

    def _rest() -> CmdResult:
        payload: dict[str, Any] | None = None
        if args.body_file:
            payload = {"body": read_utf8_file(args.body_file)}
        return run_curl_rest(args.method, endpoint, payload=payload)

    res = execute_with_fallback(_gh, _rest, rest_only=args.rest_only, sleep_scale=args.sleep_scale)
    if res.stdout:
        print(res.stdout, end="" if res.stdout.endswith("\n") else "\n")
    if res.returncode != 0 and res.stderr:
        print(res.stderr.strip(), file=sys.stderr)
    return res.returncode


def _add_common_flags(p: argparse.ArgumentParser) -> None:
    p.add_argument("--repo", "-R", default=None, help="Репозиторий owner/name (по умолчанию из origin)")
    p.add_argument("--rest-only", action="store_true", help="Сразу использовать REST API через curl.exe -4")
    p.add_argument("--sleep-scale", type=float, default=1.0, help="Масштаб пауз backoff (по умолчанию 1.0)")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Отказоустойчивый транспорт GitHub CLI + REST fallback.")
    sub = parser.add_subparsers(dest="group", required=True)

    # issue ...
    p_issue = sub.add_parser("issue", help="Операции с GitHub Issues")
    sub_issue = p_issue.add_subparsers(dest="action", required=True)

    p_list = sub_issue.add_parser("list", help="Список тикетов")
    _add_common_flags(p_list)
    p_list.add_argument("--search", "-S", default="", help="Строка поиска")
    p_list.add_argument("--state", "-s", default="open", choices=["open", "closed", "all"])
    p_list.add_argument("--limit", "-L", type=int, default=30)
    p_list.add_argument("--json", default="", help="Список полей JSON через запятую")
    p_list.set_defaults(func=_cmd_issue_list)

    p_view = sub_issue.add_parser("view", help="Просмотр тикета и комментариев")
    p_view.add_argument("number", type=int, help="Номер тикета")
    _add_common_flags(p_view)
    p_view.add_argument("--comments", "-c", action="store_true", help="Загрузить комментарии")
    p_view.add_argument("--json", default="", help="Список полей JSON через запятую")
    p_view.set_defaults(func=_cmd_issue_view)

    p_create = sub_issue.add_parser("create", help="Идемпотентное создание тикета")
    _add_common_flags(p_create)
    p_create.add_argument("--title", "-t", required=True)
    p_create.add_argument("--body", "-b", default="")
    p_create.add_argument("--body-file", "-F", default=None)
    p_create.add_argument("--label", "-l", action="append", default=[])
    p_create.add_argument("--assignee", "-a", action="append", default=[])
    p_create.add_argument("--task-id", default=None, help="Идентификатор задачи (например, TOOL-003)")
    p_create.set_defaults(func=_cmd_issue_create)

    p_comment = sub_issue.add_parser("comment", help="Публикация комментария")
    p_comment.add_argument("number", type=int)
    _add_common_flags(p_comment)
    p_comment.add_argument("--body", "-b", default="")
    p_comment.add_argument("--body-file", "-F", default=None)
    p_comment.set_defaults(func=_cmd_issue_comment)

    p_close = sub_issue.add_parser("close", help="Закрытие тикета")
    p_close.add_argument("number", type=int)
    _add_common_flags(p_close)
    p_close.add_argument("--comment", "-c", default="")
    p_close.add_argument("--comment-file", default=None)
    p_close.add_argument("--reason", "-r", default=None, choices=["completed", "not planned", "duplicate"])
    p_close.set_defaults(func=_cmd_issue_close)

    p_edit = sub_issue.add_parser("edit", help="Изменение меток тикета")
    p_edit.add_argument("number", type=int)
    _add_common_flags(p_edit)
    p_edit.add_argument("--add-label", action="append", default=[])
    p_edit.add_argument("--remove-label", action="append", default=[])
    p_edit.set_defaults(func=_cmd_issue_edit)

    # label ...
    p_label = sub.add_parser("label", help="Операции с метками репозитория")
    sub_label = p_label.add_subparsers(dest="action", required=True)

    p_lbl_list = sub_label.add_parser("list", help="Список меток")
    _add_common_flags(p_lbl_list)
    p_lbl_list.add_argument("--limit", "-L", type=int, default=100)
    p_lbl_list.add_argument("--json", default="")
    p_lbl_list.set_defaults(func=_cmd_label_list)

    p_lbl_create = sub_label.add_parser("create", help="Создание метки")
    p_lbl_create.add_argument("name")
    _add_common_flags(p_lbl_create)
    p_lbl_create.add_argument("--color", "-c", default="")
    p_lbl_create.add_argument("--description", "-d", default="")
    p_lbl_create.set_defaults(func=_cmd_label_create)

    # upsert-comment ...
    p_upsert = sub.add_parser("upsert-comment", help="Обновление комментария по префиксу или создание нового")
    p_upsert.add_argument("number", type=int)
    _add_common_flags(p_upsert)
    p_upsert.add_argument("--prefix", default="## Аудит плана")
    p_upsert.add_argument("--body-file", "-F", required=True)
    p_upsert.set_defaults(func=_cmd_upsert_comment)

    # api ...
    p_api = sub.add_parser("api", help="Прямой вызов REST/gh api с backoff")
    p_api.add_argument("endpoint")
    _add_common_flags(p_api)
    p_api.add_argument("-X", "--method", default="GET")
    p_api.add_argument("--body-file", default=None)
    p_api.set_defaults(func=_cmd_api)

    return parser


def main() -> None:
    parser = build_parser()
    args = parser.parse_args()
    try:
        rc = args.func(args)
    except GhSafeError as exc:
        print(f"Ошибка gh_safe: {exc}", file=sys.stderr)
        sys.exit(1)
    sys.exit(rc)


if __name__ == "__main__":
    main()
