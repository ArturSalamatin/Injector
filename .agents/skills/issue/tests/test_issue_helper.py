"""Проверки операций канонического скрипта issue_helper.py на изолированных данных."""

import argparse
import importlib.util
import json
import os
import subprocess
from pathlib import Path

import pytest


SCRIPT = Path(os.environ.get("ISSUE_HELPER_PATH", Path(__file__).resolve().parents[1] / "scripts" / "issue_helper.py"))
spec = importlib.util.spec_from_file_location("issue_helper", SCRIPT)
helper = importlib.util.module_from_spec(spec)
spec.loader.exec_module(helper)


@pytest.fixture
def repo(tmp_path, monkeypatch):
    # Реестры создаются отдельно, чтобы проверки не изменили рабочий vault.
    root = tmp_path / "проект"
    for path in set(helper.REGISTRY_MAP.values()):
        target = root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text("", encoding="utf-8")
    monkeypatch.setattr(helper, "find_repo_root", lambda: root)
    monkeypatch.setattr(helper, "detect_github_repo", lambda _root: "owner/repo")
    return root


def call_update(url="https://github.com/owner/repo/issues/42", branch="fix/bug-001/example"):
    helper.cmd_update_vault(argparse.Namespace(id="BUG-001", issue_url=url, branch=branch))


def test_next_id_counts_only_type_and_keeps_gaps(repo, capsys):
    # Нумерация учитывает только префикс выбранного типа и не переиспользует пропуски.
    path = repo / helper.REGISTRY_MAP["BUG"]
    path.write_text("### BUG-001: a\n### DEBT-090: b\n### BUG-004: c\n", encoding="utf-8")
    helper.cmd_next_id(argparse.Namespace(type="BUG"))
    assert capsys.readouterr().out.strip() == "BUG-005"


def test_next_id_supports_all_six_types(repo, capsys):
    for prefix in ("BUG", "DEBT", "FEAT", "VAL", "TOOL", "RES"):
        helper.cmd_next_id(argparse.Namespace(type=prefix))
        assert capsys.readouterr().out.strip() == f"{prefix}-001"


def test_duplicate_requires_exact_id(repo, monkeypatch, capsys):
    # Идентификатор с дополнительной цифрой не является той же задачей.
    data = [
        {"number": 10, "title": "BUG-0010: другая", "url": "https://example/issues/10", "state": "OPEN"},
        {"number": 1, "title": "BUG-001: нужная", "url": "https://example/issues/1", "state": "OPEN"},
    ]
    monkeypatch.setattr(helper.subprocess, "run", lambda *a, **kw: subprocess.CompletedProcess(a[0], 0, json.dumps(data), ""))
    helper.cmd_check_duplicate(argparse.Namespace(id="BUG-001"))
    assert [item["number"] for item in json.loads(capsys.readouterr().out)["issues"]] == [1]


@pytest.mark.parametrize(
    "stdout", ["", '{"incomplete"', "{}", "null", "[1]", "[{}]", '[{"title":null}]', '[{"title":" "}]']
)
def test_duplicate_rejects_invalid_response(repo, stdout, monkeypatch, capsys):
    monkeypatch.setattr(
        helper.subprocess,
        "run",
        lambda *a, **kw: subprocess.CompletedProcess(a[0], 0, stdout, ""),
    )
    helper.cmd_check_duplicate(argparse.Namespace(id="BUG-001"))
    result = json.loads(capsys.readouterr().out)
    assert result["status"] == "error"
    assert result["found"] is False
    assert result["issues"] == []


def test_duplicate_accepts_empty_list(repo, monkeypatch, capsys):
    monkeypatch.setattr(
        helper.subprocess,
        "run",
        lambda *a, **kw: subprocess.CompletedProcess(a[0], 0, "[]", ""),
    )
    helper.cmd_check_duplicate(argparse.Namespace(id="BUG-001"))
    assert json.loads(capsys.readouterr().out) == {"status": "ok", "found": False, "issues": []}


def test_update_replaces_placeholders_and_preserves_neighbors(repo):
    # Заполнители заменяются, соседняя задача и окончания строк сохраняются.
    path = repo / helper.REGISTRY_MAP["BUG"]
    original = "### BUG-001: a\r\n- **GitHub:** – (после /issue)\r\n- **Ветка:** –\r\n- **Статус:** открыта\r\n\r\n### BUG-002: b\r\n- **GitHub:** [#3](https://github.com/x/y/issues/3)\r\n"
    path.write_bytes(original.encode("utf-8"))
    call_update()
    content = path.read_bytes().decode("utf-8")
    assert "- **GitHub:** [#42](https://github.com/owner/repo/issues/42)\r\n" in content
    assert "- **Ветка:** `fix/bug-001/example`\r\n" in content
    assert content.endswith("### BUG-002: b\r\n- **GitHub:** [#3](https://github.com/x/y/issues/3)\r\n")
    call_update()
    assert path.read_bytes().decode("utf-8") == content


def test_update_refuses_existing_conflict_without_changes(repo):
    # Запись существующего issue не заменяется URL другой задачи.
    path = repo / helper.REGISTRY_MAP["BUG"]
    original = "### BUG-001: a\n- **GitHub:** [#7](https://github.com/owner/repo/issues/7)\n"
    path.write_text(original, encoding="utf-8")
    with pytest.raises((ValueError, SystemExit)):
        call_update()
    assert path.read_text(encoding="utf-8") == original


def test_update_rejects_wrong_repository(repo):
    # Нельзя записать в реестр ссылку на issue другого репозитория.
    path = repo / helper.REGISTRY_MAP["BUG"]
    original = "### BUG-001: a\n- **Статус:** открыта\n"
    path.write_text(original, encoding="utf-8")
    with pytest.raises((ValueError, SystemExit)):
        call_update(url="https://github.com/other/repo/issues/42")
    assert path.read_text(encoding="utf-8") == original


def test_existing_unrelated_github_link_does_not_block_note_update(repo):
    # Ссылка на другой репозиторий не заменяет ссылку на issue текущей задачи.
    path = repo / helper.REGISTRY_MAP["BUG"]
    note = repo / "vault/knowledge/debugging/заметка.md"
    note.parent.mkdir(parents=True)
    note.write_text("[источник](https://github.com/other/repo)\n", encoding="utf-8")
    path.write_text("### BUG-001: a\n- **Подробности:** [[заметка]]\n", encoding="utf-8")
    call_update()
    assert "https://github.com/owner/repo/issues/42" in note.read_text(encoding="utf-8")
    call_update()
    assert note.read_text(encoding="utf-8").count("/issues/42") == 1


def test_update_handles_draft_wikilink_with_alias(repo):
    # Подробности могут указывать на черновик с подписью ссылки Obsidian.
    path = repo / helper.REGISTRY_MAP["BUG"]
    note = repo / "vault/issues/bug-001/00-draft.md"
    note.parent.mkdir(parents=True)
    note.write_text("# Контекст\n", encoding="utf-8")
    path.write_text("### BUG-001: a\n- **Подробности:** [[vault/issues/bug-001/00-draft.md|черновик]]\n", encoding="utf-8")
    call_update()
    assert "https://github.com/owner/repo/issues/42" in note.read_text(encoding="utf-8")


def test_update_inserts_missing_fields_in_last_section(repo):
    # Последняя запись без завершающего перевода строки остаётся читаемой.
    path = repo / helper.REGISTRY_MAP["BUG"]
    path.write_text("### BUG-001: a", encoding="utf-8")
    call_update()
    content = path.read_text(encoding="utf-8")
    assert content.startswith("### BUG-001: a\n- **GitHub:**")
    assert "\n- **Ветка:** `fix/bug-001/example`\n" in content


def test_check_branch_with_actual_git(tmp_path, monkeypatch, capsys):
    # Проверяем реальную локальную ветку Git в каталоге с кириллицей.
    repo = tmp_path / "репозиторий"
    repo.mkdir()
    subprocess.run(["git", "init", "-q", str(repo)], check=True, capture_output=True)
    subprocess.run(["git", "-C", str(repo), "-c", "user.name=Test", "-c", "user.email=test@example.org", "commit", "--allow-empty", "-qm", "initial"], check=True, capture_output=True)
    subprocess.run(["git", "-C", str(repo), "branch", "fix/bug-001/example"], check=True, capture_output=True)
    monkeypatch.chdir(repo)
    helper.cmd_check_branch(argparse.Namespace(name="fix/bug-001/example"))
    assert json.loads(capsys.readouterr().out)["local"] is True
    helper.cmd_check_branch(argparse.Namespace(name="fix/bug-002/missing"))
    assert json.loads(capsys.readouterr().out)["exists"] is False


def test_find_root_in_git_worktree(tmp_path, monkeypatch):
    # В worktree служебный .git является файлом, а не каталогом.
    repo = tmp_path / "основной"
    worktree = tmp_path / "рабочее-дерево"
    repo.mkdir()
    subprocess.run(["git", "init", "-q", str(repo)], check=True, capture_output=True)
    subprocess.run(["git", "-C", str(repo), "-c", "user.name=Test", "-c", "user.email=test@example.org", "commit", "--allow-empty", "-qm", "initial"], check=True, capture_output=True)
    subprocess.run(["git", "-C", str(repo), "worktree", "add", "-qb", "test-branch", str(worktree)], check=True, capture_output=True)
    monkeypatch.chdir(worktree)
    assert helper.find_repo_root() == worktree.resolve()


def test_registry_commit_leaves_other_task_draft_untracked(tmp_path):
    # Коммит общего реестра включает обе записи и не добавляет черновик другой задачи.
    repo = tmp_path / "общий-реестр"
    repo.mkdir()
    subprocess.run(["git", "init", "-q", str(repo)], check=True, capture_output=True)
    registry = repo / "реестр.md"
    draft = repo / "vault/issues/bug-002/00-draft.md"
    draft.parent.mkdir(parents=True)
    draft.write_text("контекст другой задачи\n", encoding="utf-8")
    registry.write_text("### BUG-001: первая\n### BUG-002: вторая\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(repo), "add", "--", "реестр.md"], check=True, capture_output=True)
    subprocess.run(["git", "-C", str(repo), "-c", "user.name=Test", "-c", "user.email=test@example.org", "commit", "-qm", "registry"], check=True, capture_output=True)
    tree = subprocess.run(["git", "-C", str(repo), "-c", "core.quotepath=false", "ls-tree", "-r", "--name-only", "HEAD"], check=True, capture_output=True, text=True, encoding="utf-8")
    assert "реестр.md" in tree.stdout
    assert "00-draft.md" not in tree.stdout
    assert draft.read_text(encoding="utf-8") == "контекст другой задачи\n"


def test_update_table_row_handles_escaped_pipes_and_plain_rows():
    url = "https://github.com/owner/repo/issues/6"
    branch = "tool/tool-002/draft-skill-registry-sync"
    row_with_pipe = (
        "| `TOOL-002` | Заголовок | P1 | 🟡 БЭКЛОГ – 2026-12-07 | "
        "[[vault/issues/tool-002/00-draft.md\\|черновик 00-draft.md]] | "
        "`old-branch` | Описание задачи |\n"
    )
    updated, ok = helper.update_table_row([row_with_pipe], "TOOL-002", branch, url, "6", "\n")
    assert ok is True
    assert updated[0] == (
        "| `TOOL-002` | Заголовок | P1 | 🟡 БЭКЛОГ – 2026-12-07 | "
        "[[vault/issues/tool-002/00-draft.md\\|черновик 00-draft.md]] | "
        f"`{branch}` | Описание задачи ([#6]({url})) |\n"
    )

    # Повторный вызов не дублирует ссылку на issue.
    updated_again, ok_again = helper.update_table_row(updated, "TOOL-002", branch, url, "6", "\n")
    assert ok_again is True and updated_again[0].count(url) == 1

    # Обычная строка без \| сохраняет обратную совместимость.
    row_plain = "| `DEBT-002` | Заголовок | P2 | 🟡 БЭКЛОГ | [[debt-002]] | `old-branch` | Описание |\n"
    updated_plain, ok_plain = helper.update_table_row([row_plain], "DEBT-002", "debt/debt-002/slug", url, "6", "\n")
    assert ok_plain is True
    assert "[[debt-002]] | `debt/debt-002/slug` | Описание ([#6](" in updated_plain[0]


def test_update_vault_table_updates_row_and_linked_draft_and_knowledge(repo):
    # Табличный реестр обновляет ветку, URL в описании, черновик 00-draft.md и заметку.
    path = repo / helper.REGISTRY_MAP["BUG"]
    draft = repo / "vault/issues/bug-001/00-draft.md"
    draft.parent.mkdir(parents=True)
    draft.write_text("# Черновик BUG-001\n", encoding="utf-8")
    note = repo / "vault/knowledge/debugging/отладка.md"
    note.parent.mkdir(parents=True)
    note.write_text("# Отладка\n", encoding="utf-8")
    path.write_text(
        "| ID | Название | Приоритет | Статус | План | Ветка | Описание |\n"
        "|---|---|---|---|---|---|---|\n"
        "| BUG-001 | Заголовок | P1 | 🟡 БЭКЛОГ | – | `bug/bug-001/old` | [[отладка]] ([[vault/issues/bug-001/00-draft.md\\|черновик]]) |\n",
        encoding="utf-8",
    )
    helper.cmd_update_vault(
        argparse.Namespace(
            id="BUG-001",
            issue_url="https://github.com/owner/repo/issues/42",
            branch="bug/bug-001/example",
        )
    )
    updated = path.read_text(encoding="utf-8")
    assert "| `bug/bug-001/example` |" in updated
    assert "([#42](https://github.com/owner/repo/issues/42))" in updated
    assert "**GitHub issue:** [#42](https://github.com/owner/repo/issues/42)" in draft.read_text(encoding="utf-8")
    assert "**GitHub issue:** [#42](https://github.com/owner/repo/issues/42)" in note.read_text(encoding="utf-8")

    # Повторный вызов идемпотентен.
    helper.cmd_update_vault(
        argparse.Namespace(
            id="BUG-001",
            issue_url="https://github.com/owner/repo/issues/42",
            branch="bug/bug-001/example",
        )
    )
    assert draft.read_text(encoding="utf-8").count("/issues/42") == 1
    assert note.read_text(encoding="utf-8").count("/issues/42") == 1


def test_update_vault_table_rejects_conflicting_issue_url(repo):
    path = repo / helper.REGISTRY_MAP["BUG"]
    original = (
        "| ID | Название | Приоритет | Статус | План | Ветка | Описание |\n"
        "|---|---|---|---|---|---|---|\n"
        "| BUG-001 | Заголовок | P1 | 🟡 БЭКЛОГ | – | `bug/bug-001/example` | Описание ([#7](https://github.com/owner/repo/issues/7)) |\n"
    )
    path.write_text(original, encoding="utf-8")
    with pytest.raises((ValueError, SystemExit)):
        helper.cmd_update_vault(
            argparse.Namespace(
                id="BUG-001",
                issue_url="https://github.com/owner/repo/issues/42",
                branch="bug/bug-001/example",
            )
        )
    assert path.read_text(encoding="utf-8") == original


def test_update_table_row_rejects_unescaped_pipe():
    row_bad = "| BUG-001 | Заголовок | P1 | 🟡 БЭКЛОГ | – | `bug/bug-001/x` | [[a|b]] |\n"
    with pytest.raises(ValueError):
        helper.update_table_row([row_bad], "BUG-001", "bug/bug-001/x", "https://github.com/owner/repo/issues/1", "1", "\n")


def test_duplicate_matches_brackets_and_dash_variants(repo, monkeypatch, capsys):
    data = [
        {"number": 11, "title": "[BUG-001] заголовок", "url": "https://example/issues/11", "state": "OPEN"},
        {"number": 12, "title": "BUG-001–коротко", "url": "https://example/issues/12", "state": "OPEN"},
        {"number": 13, "title": "BUG-0010: другая", "url": "https://example/issues/13", "state": "OPEN"},
    ]
    monkeypatch.setattr(helper.subprocess, "run", lambda *a, **kw: subprocess.CompletedProcess(a[0], 0, json.dumps(data), ""))
    helper.cmd_check_duplicate(argparse.Namespace(id="BUG-001"))
    nums = [item["number"] for item in json.loads(capsys.readouterr().out)["issues"]]
    assert nums == [11, 12]


def test_update_vault_accepts_case_insensitive_repo_url_and_preserves_crlf(repo):
    path = repo / helper.REGISTRY_MAP["BUG"]
    draft = repo / "vault/issues/bug-001/00-draft.md"
    draft.parent.mkdir(parents=True)
    draft.write_bytes(b"# Draft\r\n- item")
    path.write_text(
        "| ID | Название | Приоритет | Статус | План | Ветка | Описание |\r\n"
        "|---|---|---|---|---|---|---|\r\n"
        "| BUG-001 | Заголовок | P1 | 🟡 БЭКЛОГ | – | – | Описание |\r\n",
        encoding="utf-8",
    )
    helper.cmd_update_vault(
        argparse.Namespace(
            id="BUG-001",
            issue_url="https://github.com/OWNER/Repo/issues/99",
            branch="bug/bug-001/case-test",
        )
    )
    raw = draft.read_bytes()
    assert raw == b"# Draft\r\n- item\r\n\r\n**GitHub issue:** [#99](https://github.com/OWNER/Repo/issues/99)\r\n"


def test_update_vault_allows_dependency_issue_links_and_avoids_prefix_collision(repo):
    # Ссылки на #10 в зависимостях и другом репозитории не блокируют запись своего issue #1.
    path = repo / helper.REGISTRY_MAP["BUG"]
    draft = repo / "vault/issues/bug-001/00-draft.md"
    draft.parent.mkdir(parents=True)
    draft.write_text("Зависит от [#10](https://github.com/owner/repo/issues/10)\n", encoding="utf-8")
    path.write_text(
        "| ID | Название | Приоритет | Статус | План | Ветка | Описание |\n"
        "|---|---|---|---|---|---|---|\n"
        "| BUG-001 | Заголовок | P1 | 🟡 БЭКЛОГ | – | `bug/bug-001/x` | См. [внешний](https://github.com/other/repo/issues/5) (Зависит от: DEBT-002 [#10](https://github.com/owner/repo/issues/10)) |\n",
        encoding="utf-8",
    )
    helper.cmd_update_vault(
        argparse.Namespace(
            id="BUG-001",
            issue_url="https://github.com/owner/repo/issues/1",
            branch="bug/bug-001/x",
        )
    )
    updated = path.read_text(encoding="utf-8")
    assert "([#1](https://github.com/owner/repo/issues/1))" in updated
    assert "**GitHub issue:** [#1](https://github.com/owner/repo/issues/1)" in draft.read_text(encoding="utf-8")
