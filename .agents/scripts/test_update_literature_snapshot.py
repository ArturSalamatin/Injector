#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Unit- и integration-тесты для update_literature_snapshot.py и предупреждения check_registries.py (TOOL-009)."""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import update_literature_snapshot as uls  # noqa: E402


def _build_repo(
    root: Path,
    *,
    refs_files: list[str] | None = None,
    incoming_files: list[str] | None = None,
    index_md: str | None = None,
    cited_md: str | None = None,
    priorities_text: str | None = None,
    eol: str = "\r\n",
    bom: bool = False,
) -> Path:
    refs_dir = root / "refs"
    inc_dir = refs_dir / "incoming"
    apps_dir = refs_dir / "applications"
    lit_dir = root / "vault" / "knowledge" / "literature"
    home_dir = root / "vault" / "00-home"
    bib_dir = root / "biblio"
    for d in (refs_dir, inc_dir, apps_dir, lit_dir, home_dir, bib_dir):
        d.mkdir(parents=True, exist_ok=True)

    for name in refs_files if refs_files is not None else ["a2020.pdf", "b2021.PDF"]:
        (refs_dir / name).write_bytes(b"%PDF-1.4")
    # Подкаталог applications/ не должен учитываться в refs/*.pdf
    (apps_dir / "ignored_app.pdf").write_bytes(b"%PDF-1.4")

    for name in incoming_files if incoming_files is not None else ["c2022.pdf", "README.md", "notes.docx"]:
        (inc_dir / name).write_bytes(b"data")

    if index_md is None:
        index_md = (
            "# Библиографический реестр\n\n"
            "## 1. Раздел один\n\n"
            "| Статья | Описание | Статус |\n|---|---|---|\n"
            "| [[Alpha 2020 – demo]] | описание | расширенная |\n\n"
            "## 2. Раздел два\n\n"
            "| Статья | Описание | Статус |\n|---|---|---|\n\n"
            "## 3. Раздел три\n\n"
            "| Статья | Описание | Статус |\n|---|---|---|\n"
            "| [[Beta 2021 – demo]] | описание | расширенная |\n"
        )
    (lit_dir / "index-literature.md").write_text(index_md, encoding="utf-8")

    if cited_md is None:
        cited_md = (
            "# Краткие заметки\n\n"
            "| Автор | Тема | Раздел | Заметка |\n|---|---|---|---|\n"
            "| A, 2001 | тема | 1 | [[A 2001 – one]] |\n"
            "| B, 2002 | тема | 2 | [[B 2002 – two]] |\n"
            "| C, 2003 | тема | 3 | [[C 2003 – three]] |\n"
        )
    (lit_dir / "cited-references.md").write_text(cited_md, encoding="utf-8")

    if priorities_text is None:
        priorities_text = (
            "---\n"
            "tags: [home, priorities]\n"
            "date: 2026-12-01\n"
            "---\n\n"
            "# Текущие приоритеты\n\n"
            "## Snapshot проекта (2026-12-01)\n"
            "| Метрика | Значение |\n"
            "|---|---|\n"
            "| Открытых задач | TOOL: 1 |\n"
            "| Литература (`refs/` и `vault/knowledge/literature/`) | `0` PDF в `refs/` |\n"
            "| Базовые материалы в наличии | заявка |\n"
        )
    encoded = priorities_text.replace("\n", eol).encode("utf-8")
    if bom:
        encoded = b"\xef\xbb\xbf" + encoded
    (home_dir / "текущие приоритеты.md").write_bytes(encoded)
    return root


def _add_minimal_bib_and_notes(root: Path) -> None:
    lit_dir = root / "vault" / "knowledge" / "literature"
    bib_dir = root / "biblio"
    (bib_dir / "external.bib").write_text(
        "@article{Alpha2020,\n  author = {A},\n  year = {2020},\n  title = {Demo}\n}\n"
        "@article{Beta2021,\n  author = {B},\n  year = {2021},\n  title = {Demo}\n}\n",
        encoding="utf-8",
    )
    for stem, author, year in (("Alpha 2020 – demo", "Alice Alpha", 2020), ("Beta 2021 – demo", "Bob Beta", 2021)):
        (lit_dir / f"{stem}.md").write_text(
            f"---\nauthor: {author}\nyear: {year}\ntitle: Demo film stability paper\n"
            "tags: [lit]\ndate: 2026-12-22\nstatus: расширенная\nread: 1-5 из 5\n"
            "topic: '1'\njournal: Journal of Fluid Mechanics\n---\n\n"
            "## Problem\nWe examine thin film stability in a cylindrical tube with capillary forces.\n\n"
            "## Method\nThe lubrication model yields equation (1) for dimensionless film thickness $H$.\n\n"
            "## Results\nDimensionless growth rate reaches a maximum near wavelength $2\\pi\\sqrt{2}$ in eq. (1).\n\n"
            "## Remarks\nThe asymptotic model holds for small initial film thickness ratios $H_0 \\ll 1$.\n\n"
            "## Relevance to Project\nНаправление 2: подтверждает – предельный случай $Q = 0$ для модели М.3.\n",
            encoding="utf-8",
        )


def test_counts_non_recursive_and_case_insensitive(tmp_path: Path) -> None:
    root = _build_repo(tmp_path)
    inc_sub = root / "refs" / "incoming" / "nested"
    inc_sub.mkdir()
    (inc_sub / "ignored.pdf").write_bytes(b"%PDF")

    counts = uls.collect_literature_counts(root)
    assert counts.refs_pdfs == 2
    assert counts.incoming_pdfs == 1
    assert counts.incoming_non_pdf == 2
    assert counts.expanded_total == 2
    assert counts.expanded_by_section == {1: 1, 2: 0, 3: 1}
    assert counts.expanded_unsectioned == 0
    assert counts.brief_total == 3


@pytest.mark.parametrize(
    ("non_pdf", "expected_suffix"),
    [
        (0, "`1` PDF в `refs/incoming/`"),
        (1, "`1` PDF (+ `1` служебного файла) в `refs/incoming/`"),
        (2, "`1` PDF (+ `2` служебных файла) в `refs/incoming/`"),
        (4, "`1` PDF (+ `4` служебных файла) в `refs/incoming/`"),
        (5, "`1` PDF (+ `5` служебных файлов) в `refs/incoming/`"),
        (11, "`1` PDF (+ `11` служебных файлов) в `refs/incoming/`"),
        (21, "`1` PDF (+ `21` служебного файла) в `refs/incoming/`"),
    ],
)
def test_plural_service_files(non_pdf: int, expected_suffix: str) -> None:
    counts = uls.LiteratureCounts(
        refs_pdfs=1,
        incoming_pdfs=1,
        incoming_non_pdf=non_pdf,
        expanded_total=1,
        expanded_by_section={1: 1},
        expanded_unsectioned=0,
        brief_total=0,
    )
    rendered = uls.format_literature_value(counts)
    assert rendered.endswith(expected_suffix)
    assert "раздел 1: 1" in rendered


def test_non_contiguous_and_empty_sections() -> None:
    c_non = uls.LiteratureCounts(2, 0, 0, 2, {1: 1, 4: 1}, 0, 0)
    assert "разделы 1:1, 4:1" in uls.format_literature_value(c_non)

    c_empty = uls.LiteratureCounts(0, 0, 0, 0, {}, 0, 0)
    val_empty = uls.format_literature_value(c_empty)
    assert "раздел" not in val_empty
    assert val_empty == "`0` PDF в `refs/` (`0` расширенных заметок в `index-literature.md`; `0` кратких в `cited-references.md`), `0` PDF в `refs/incoming/`"


@pytest.mark.parametrize(("eol", "bom"), [("\r\n", False), ("\n", False), ("\r\n", True)])
def test_apply_preserves_eol_and_bom_and_is_idempotent_across_dates(tmp_path: Path, eol: str, bom: bool) -> None:
    root = _build_repo(tmp_path, eol=eol, bom=bom)
    p = root / uls.PRIORITIES_REL

    res1 = uls.apply_literature_snapshot(root, date_str="2026-12-22")
    assert res1.status == "updated"
    assert res1.changed is True

    raw1 = p.read_bytes()
    assert raw1.startswith(b"\xef\xbb\xbf") is bom
    if eol == "\r\n":
        assert raw1.count(b"\r\n") == raw1.count(b"\n")
    else:
        assert b"\r\n" not in raw1

    text1 = raw1[3:].decode("utf-8") if bom else raw1.decode("utf-8")
    assert "date: 2026-12-22" in text1
    assert "## Snapshot проекта (2026-12-22)" in text1
    assert "| Открытых задач | TOOL: 1 |" in text1
    assert "| Базовые материалы в наличии | заявка |" in text1
    assert "разделы 1–3: 1/0/1" in text1
    assert "\u2014" not in text1

    # Повторный запуск с другой датой при неизменных счётчиках ничего не меняет
    res2 = uls.apply_literature_snapshot(root, date_str="2026-12-30")
    assert res2.status == "ok"
    assert res2.changed is False
    assert p.read_bytes() == raw1


@pytest.mark.parametrize(
    "bad_text",
    [
        "---\ndate: 2026-12-01\n---\n## Snapshot проекта (2026-12-01)\n| Открытых задач | 1 |\n",
        "---\ndate: 2026-12-01\n---\n## Snapshot проекта (2026-12-01)\n| Литература | a |\n| Литература | b |\n",
        "---\n---\n## Snapshot проекта (2026-12-01)\n| Литература | a |\n",
        "---\ndate: 2026-12-01\n---\n# Без заголовка Snapshot\n| Литература | a |\n",
        "---\ndate: 2026-12-01\n---\n## Snapshot проекта (2026-12-01)\n## Snapshot проекта (2026-12-02)\n| Литература | a |\n",
    ],
)
def test_format_errors_abort_without_modifying_file(tmp_path: Path, bad_text: str) -> None:
    root = _build_repo(tmp_path, priorities_text=bad_text)
    p = root / uls.PRIORITIES_REL
    before = p.read_bytes()

    with pytest.raises(uls.SnapshotFormatError):
        uls.apply_literature_snapshot(root, date_str="2026-12-22")
    assert p.read_bytes() == before

    proc = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "update_literature_snapshot.py"), "--root", str(root), "--check"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert proc.returncode == 2
    assert "[ERROR_SNAPSHOT_FORMAT]" in proc.stderr


def test_cli_check_apply_json_and_bad_date(tmp_path: Path) -> None:
    root = _build_repo(tmp_path)
    chk = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "update_literature_snapshot.py"), "--root", str(root), "--check"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert chk.returncode == 1
    assert "[SNAPSHOT_STALE]" in chk.stdout

    bad_d = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "update_literature_snapshot.py"), "--root", str(root), "--date", "2026-02-30"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert bad_d.returncode == 2

    upd = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "update_literature_snapshot.py"), "--root", str(root), "--date", "2026-12-22", "--json"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert upd.returncode == 0
    payload = json.loads(upd.stdout)
    assert payload["status"] == "updated"
    assert payload["counts"]["refs_pdfs"] == 2
    assert payload["counts"]["brief_total"] == 3

    chk_ok = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "update_literature_snapshot.py"), "--root", str(root), "--check"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert chk_ok.returncode == 0
    assert "[SNAPSHOT_OK]" in chk_ok.stdout


def test_check_registries_warns_only_in_corpus_mode(tmp_path: Path) -> None:
    root = _build_repo(tmp_path)
    _add_minimal_bib_and_notes(root)

    corpus = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py"), "--root", str(root)],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert corpus.returncode == 0, corpus.stdout + corpus.stderr
    assert "[WARN_SNAPSHOT_STALE]" in corpus.stdout

    note_mode = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py"), "--root", str(root), "--note", "Alpha 2020 – demo"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert note_mode.returncode == 0, note_mode.stdout + note_mode.stderr
    assert "[WARN_SNAPSHOT_STALE]" not in note_mode.stdout

    # После применения предупреждение исчезает
    uls.apply_literature_snapshot(root, date_str="2026-12-22")
    corpus_ok = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py"), "--root", str(root)],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert corpus_ok.returncode == 0, corpus_ok.stdout + corpus_ok.stderr
    assert "[WARN_SNAPSHOT_STALE]" not in corpus_ok.stdout


def test_check_registries_skips_when_priorities_missing(tmp_path: Path) -> None:
    root = _build_repo(tmp_path)
    _add_minimal_bib_and_notes(root)
    (root / uls.PRIORITIES_REL).unlink()

    res = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py"), "--root", str(root)],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert res.returncode == 0, res.stdout + res.stderr
    assert "WARN_SNAPSHOT" not in res.stdout
