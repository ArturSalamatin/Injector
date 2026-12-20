#!/usr/bin/env python3
"""Регрессионные unit/smoke-тесты для .agents/scripts/gh_safe.py."""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import gh_safe  # noqa: E402


def test_backoff_dns_flush_and_rest_fallback() -> None:
    gh_calls: list[str] = []
    rest_calls: list[str] = []
    sleeps: list[float] = []
    flushes: list[bool] = []

    def fake_gh() -> gh_safe.CmdResult:
        gh_calls.append("gh")
        return gh_safe.CmdResult(
            1, "", 'Post "https://api.github.com/graphql": net/http: TLS handshake timeout'
        )

    def fake_rest() -> gh_safe.CmdResult:
        rest_calls.append("rest")
        if len(rest_calls) == 1:
            return gh_safe.CmdResult(28, "", "curl: (28) Connection timed out after 15001 milliseconds")
        return gh_safe.CmdResult(0, '{"ok": true}', "")

    res = gh_safe.execute_with_fallback(
        fake_gh,
        fake_rest,
        sleep_fn=sleeps.append,
        flush_fn=lambda: flushes.append(True) or True,
    )
    assert res.returncode == 0
    assert len(gh_calls) == 2
    assert len(rest_calls) == 2
    assert sleeps == [3.0, 8.0, 15.0]
    assert len(flushes) == 3


def test_non_retryable_fails_immediately() -> None:
    calls = 0
    sleeps: list[float] = []
    flushes: list[bool] = []

    def fake_gh() -> gh_safe.CmdResult:
        nonlocal calls
        calls += 1
        return gh_safe.CmdResult(1, "", "HTTP 404: Not Found", http_status=404)

    res = gh_safe.execute_with_fallback(
        fake_gh,
        lambda: gh_safe.CmdResult(0, "should-not-run", ""),
        sleep_fn=sleeps.append,
        flush_fn=lambda: flushes.append(True) or True,
    )
    assert res.returncode == 1
    assert calls == 1
    assert sleeps == []
    assert flushes == []


def test_issue_create_idempotency_avoids_duplicate() -> None:
    create_attempts = 0
    sleeps: list[float] = []

    def fake_gh(args: list[str]) -> gh_safe.CmdResult:
        nonlocal create_attempts
        if args[:2] == ["issue", "create"]:
            create_attempts += 1
            return gh_safe.CmdResult(
                1, "", 'Post "https://api.github.com/graphql": net/http: TLS handshake timeout'
            )
        if args[:2] == ["issue", "list"]:
            payload = [
                {
                    "number": 15,
                    "title": "TOOL-003: Унификация устойчивой работы навыков",
                    "url": "https://github.com/ArturSalamatin/SUP-RScF-MONG-2026/issues/15",
                    "state": "OPEN",
                }
            ]
            return gh_safe.CmdResult(0, json.dumps(payload, ensure_ascii=False), "")
        raise AssertionError(f"Unexpected gh args: {args}")

    res = gh_safe.issue_create_safe(
        "ArturSalamatin/SUP-RScF-MONG-2026",
        "TOOL-003: Унификация устойчивой работы навыков",
        body_text="Тело задачи",
        labels=["tool", "tools"],
        gh_runner=fake_gh,
        rest_runner=lambda *a, **kw: pytest.fail("REST fallback не должен вызываться при найденном дубликате"),
        sleep_fn=sleeps.append,
        flush_fn=lambda: True,
    )
    assert res.returncode == 0
    assert res.stdout.strip().endswith("/issues/15")
    assert create_attempts == 1
    assert sleeps == [3.0]


def test_token_redaction_and_curl_stdin_isolation() -> None:
    secret = "ghp_SUPERSECRET123456789"
    captured: dict[str, object] = {}

    def fake_run(cmd: list[str], **kwargs: object) -> subprocess.CompletedProcess[str]:
        captured["cmd"] = cmd
        captured["input"] = kwargs.get("input")
        return subprocess.CompletedProcess(
            cmd,
            0,
            stdout=f"error echo {secret}\n__HTTP_STATUS__:500",
            stderr=f"trace token={secret}",
        )

    res = gh_safe.run_curl_rest(
        "POST",
        "repos/owner/repo/issues/15/comments",
        payload={"body": "Привет, мир – тест $H_0$"},
        token=secret,
        run_cmd=fake_run,
    )
    assert res.returncode == 1
    assert res.http_status == 500
    assert secret not in " ".join(captured["cmd"])  # type: ignore[arg-type]
    assert secret in str(captured["input"])
    assert secret not in res.stdout
    assert secret not in res.stderr
    assert "***REDACTED***" in res.stderr


def test_utf8_cyrillic_body_preserved_with_bom(tmp_path: Path) -> None:
    note = tmp_path / "comment.md"
    text = "### Контекст – проверка кириллицы\nФормула $H_0 / R$ и тире – среднее.\n"
    note.write_text(text, encoding="utf-8-sig")

    captured_payload: dict[str, object] = {}

    def fake_run(cmd: list[str], **kwargs: object) -> subprocess.CompletedProcess[str]:
        data_flag_idx = cmd.index("--data-binary")
        payload_path = Path(cmd[data_flag_idx + 1][1:])
        captured_payload["data"] = json.loads(payload_path.read_text(encoding="utf-8"))
        return subprocess.CompletedProcess(
            cmd,
            0,
            stdout='{"html_url": "https://github.com/o/r/issues/1#issuecomment-1"}\n__HTTP_STATUS__:201',
            stderr="",
        )

    read_text = gh_safe.read_utf8_file(note)
    assert not read_text.startswith("\ufeff")
    res = gh_safe.run_curl_rest(
        "POST",
        "repos/o/r/issues/1/comments",
        payload={"body": read_text},
        token="dummy-token",
        run_cmd=fake_run,
    )
    assert res.returncode == 0
    assert captured_payload["data"] == {"body": text}


def test_upsert_comment_patch_and_post() -> None:
    calls: list[tuple[str, str]] = []

    def fake_rest_patch(method: str, endpoint: str, **kwargs: object) -> gh_safe.CmdResult:
        calls.append((method, endpoint))
        if method == "GET":
            return gh_safe.CmdResult(
                0,
                json.dumps([{"id": 777, "body": "## Аудит плана TOOL-003\nСтарый текст"}]),
                "",
            )
        return gh_safe.CmdResult(0, json.dumps({"html_url": "https://github.com/o/r/issues/1#issuecomment-777"}), "")

    res_patch = gh_safe.upsert_comment_safe(
        "o/r",
        1,
        "## Аудит плана",
        "## Аудит плана TOOL-003\nНовый текст",
        rest_only=True,
        rest_runner=fake_rest_patch,
    )
    assert res_patch.returncode == 0
    assert calls == [("GET", "repos/o/r/issues/1/comments?per_page=100&page=1"), ("PATCH", "repos/o/r/issues/comments/777")]

    calls.clear()

    def fake_rest_post(method: str, endpoint: str, **kwargs: object) -> gh_safe.CmdResult:
        calls.append((method, endpoint))
        if method == "GET":
            return gh_safe.CmdResult(0, json.dumps([{"id": 10, "body": "### Контекст при открытии"}]), "")
        return gh_safe.CmdResult(0, json.dumps({"html_url": "https://github.com/o/r/issues/1#issuecomment-999"}), "")

    res_post = gh_safe.upsert_comment_safe(
        "o/r",
        1,
        "## Аудит плана",
        "## Аудит плана TOOL-003\nНовый текст",
        rest_only=True,
        rest_runner=fake_rest_post,
    )
    assert res_post.returncode == 0
    assert calls == [("GET", "repos/o/r/issues/1/comments?per_page=100&page=1"), ("POST", "repos/o/r/issues/1/comments")]


def test_rest_issue_list_filters_pull_requests() -> None:
    def fake_rest(method: str, endpoint: str, **kwargs: object) -> gh_safe.CmdResult:
        return gh_safe.CmdResult(
            0,
            json.dumps(
                [
                    {"number": 15, "title": "TOOL-003: Задача", "html_url": "https://github.com/o/r/issues/15", "state": "open", "body": ""},
                    {"number": 16, "title": "TOOL-003 PR", "html_url": "https://github.com/o/r/pull/16", "state": "open", "pull_request": {"url": "..."}},
                ]
            ),
            "",
        )

    items = gh_safe.issue_list_data("o/r", search="TOOL-003", state="all", rest_only=True, rest_runner=fake_rest)
    assert len(items) == 1
    assert items[0]["number"] == 15
    assert items[0]["url"] == "https://github.com/o/r/issues/15"


def test_rest_paginated_curl35_preserves_retry() -> None:
    calls = 0
    sleeps: list[float] = []
    flushes: list[bool] = []

    def fake_rest(method: str, endpoint: str, **kwargs: object) -> gh_safe.CmdResult:
        nonlocal calls
        calls += 1
        if calls == 1:
            return gh_safe.CmdResult(35, "", "curl: (35) schannel: next InitializeSecurityContext failed")
        return gh_safe.CmdResult(0, "[]", "")

    items = gh_safe.issue_list_data(
        "o/r",
        search="TOOL-003",
        state="all",
        rest_only=True,
        rest_runner=fake_rest,
        sleep_fn=sleeps.append,
        flush_fn=lambda: flushes.append(True) or True,
    )
    assert items == []
    assert calls == 2
    assert sleeps == [3.0]
    assert len(flushes) == 1


def test_cli_parser_and_gh_env() -> None:
    env = gh_safe.build_gh_env({"PATH": "C:\\bin"})
    assert env["GH_NO_UPDATE_NOTIFIER"] == "1"
    assert env["GH_TELEMETRY"] == "0"
    assert env["NO_COLOR"] == "1"

    parser = gh_safe.build_parser()
    ns = parser.parse_args(["upsert-comment", "15", "--body-file", "c.md", "--rest-only"])
    assert ns.group == "upsert-comment"
    assert ns.number == 15
    assert ns.rest_only is True


def test_issue_helper_check_duplicate_contract(monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]) -> None:
    import argparse
    import importlib.util

    helper_path = SCRIPTS_DIR.parent / "skills" / "issue" / "scripts" / "issue_helper.py"
    spec = importlib.util.spec_from_file_location("issue_helper_under_test", helper_path)
    assert spec is not None and spec.loader is not None
    helper = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(helper)

    monkeypatch.setattr(helper, "detect_github_repo", lambda _root: "o/r")
    monkeypatch.setattr(
        gh_safe,
        "issue_list_data",
        lambda *_a, **_kw: [{"number": 15, "title": "TOOL-003: Тест", "url": "https://github.com/o/r/issues/15", "state": "OPEN"}],
    )
    helper.cmd_check_duplicate(argparse.Namespace(id="TOOL-003"))
    ok_out = json.loads(capsys.readouterr().out)
    assert ok_out["status"] == "ok"
    assert ok_out["found"] is True
    assert ok_out["issues"][0]["number"] == 15

    def raise_err(*_a: object, **_kw: object) -> list[dict[str, object]]:
        raise gh_safe.GhSafeError("TLS timeout")

    monkeypatch.setattr(gh_safe, "issue_list_data", raise_err)
    helper.cmd_check_duplicate(argparse.Namespace(id="TOOL-003"))
    err_out = json.loads(capsys.readouterr().out)
    assert err_out == {"status": "error", "message": "TLS timeout", "found": False, "issues": []}


if __name__ == "__main__":
    sys.exit(pytest.main([__file__, "-v"]))
