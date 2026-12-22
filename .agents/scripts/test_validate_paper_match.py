#!/usr/bin/env python3
"""Модульные тесты резервной проверки автора по meta.txt в validate_paper_match.py (TOOL-004)."""

from __future__ import annotations

import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import validate_paper_match as vpm  # noqa: E402

TITLE = "Thermal Multilayer Flow Model"
NOTE_TEXT = (
    "---\n"
    'author: "Gumenyuk, Yuliya"\n'
    "year: 2024\n"
    f'title: "{TITLE}"\n'
    "status: расширенная\n"
    "---\n\n"
    "# Note\n"
)


def _write_case(
    case_dir: Path,
    note_stem: str,
    note_body: str,
    pdf_text: str,
    meta_body: str | None,
) -> tuple[Path, Path, Path]:
    case_dir.mkdir(parents=True, exist_ok=True)
    note_path = case_dir / f"{note_stem}.md"
    text_path = case_dir / "text.txt"
    meta_path = case_dir / "meta.txt"
    note_path.write_text(note_body, encoding="utf-8")
    text_path.write_text(pdf_text, encoding="utf-8")
    if meta_body is not None:
        meta_path.write_text(meta_body, encoding="utf-8")
    return note_path, text_path, meta_path


def test_author_in_text_ignores_meta_warning(tmp_path: Path) -> None:
    note_body = (
        "---\n"
        'author: "Beggs, H. D."\n'
        "year: 1973\n"
        f'title: "{TITLE}"\n'
        "status: расширенная\n"
        "---\n\n# Note\n"
    )
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nH. D. Beggs and J. P. Brill\n"
    meta_body = (
        "source_file: refs/test.pdf\n"
        "note: vault/knowledge/literature/Beggs 1973.md\n"
        "pdfinfo:\n"
        "Author:          Beggs\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Beggs 1973", note_body, pdf_text, meta_body)
    errors, warnings, info = vpm.validate_single_note(note_path, text_path, meta_path)
    assert errors == []
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)
    assert any("exact-p12(beggs)" in item for item in info)


def test_author_in_last_page_ignores_meta_warning(tmp_path: Path) -> None:
    note_body = (
        "---\n"
        'author: "Smith, John"\n'
        "year: 2020\n"
        f'title: "{TITLE}"\n'
        "status: расширенная\n"
        "---\n\n# Note\n"
    )
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody\n=== стр. 2 ===\nMore\n=== стр. 3 ===\nAffiliation: John Smith\n"
    meta_body = "pdfinfo:\nAuthor:          John Smith\n"
    note_path, text_path, meta_path = _write_case(tmp_path, "Smith 2020", note_body, pdf_text, meta_body)
    errors, warnings, info = vpm.validate_single_note(note_path, text_path, meta_path)
    assert errors == []
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)
    assert any("exact-lastpage(smith)" in item for item in info)


def test_author_in_pdfinfo_meta_only_warns_without_error(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nInternal specification without author on title page.\n"
    meta_body = (
        "source_file: refs/Combined Multilayer.pdf\n"
        "note: vault/knowledge/literature/Gumenyuk 2024.md\n"
        "total_pages: 6\n"
        "pdfinfo:\n"
        "Author:          Yuliya Gumenyuk\n"
        "Creator:         Microsoft Word 2019\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, info = vpm.validate_single_note(note_path, text_path, meta_path)
    assert errors == []
    meta_warns = [w for w in warnings if "[WARN_AUTHOR_IN_META_ONLY]" in w]
    assert len(meta_warns) == 1
    assert any("meta-author(gumenyuk)" in item for item in info)


def test_note_and_pre_pdfinfo_lines_do_not_bypass_check(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody with no author surname.\n"
    meta_body = (
        "source_file: refs/Gumenyuk_2024.pdf\n"
        "note: vault/knowledge/literature/Gumenyuk 2024 – test.md\n"
        "warnings: Gumenyuk mention before pdfinfo\n"
        "Author: Yuliya Gumenyuk\n"
        "pdfinfo:\n"
        "Creator: Microsoft Word 2019\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, _ = vpm.validate_single_note(note_path, text_path, meta_path)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e and "gumenyuk" in e for e in errors)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)


def test_wrong_pdfinfo_author_still_fails(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody with no author surname.\n"
    meta_body = (
        "note: vault/knowledge/literature/Gumenyuk 2024.md\n"
        "pdfinfo:\n"
        "Author:          Totally Different\n"
    )
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, _ = vpm.validate_single_note(note_path, text_path, meta_path)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e for e in errors)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)


@pytest.mark.parametrize(
    "meta_body",
    [
        None,
        "pdfinfo:\nAuthor:          \nCreator: Word\n",
        "pdfinfo:\nAuthorEmail: gumenyuk@example.com\n",
        "source_file: refs/doc.pdf\nnote: Gumenyuk 2024.md\n",
    ],
)
def test_missing_meta_file_or_empty_author_still_fails(tmp_path: Path, meta_body: str | None) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nBody with no author surname.\n"
    note_path, text_path, meta_path = _write_case(tmp_path, "Gumenyuk 2024", NOTE_TEXT, pdf_text, meta_body)
    errors, warnings, _ = vpm.validate_single_note(note_path, text_path, meta_path)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e for e in errors)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings)
    if meta_body is not None:
        assert vpm.extract_pdfinfo_author(meta_body) == ""
    assert vpm.extract_pdfinfo_author("pdfinfo:\nAuthor:   \nAuthor:   Real Name\n") == "Real Name"


def test_meta_author_uses_exact_match_with_diacritics_and_particles(tmp_path: Path) -> None:
    pdf_text = f"=== стр. 1 ===\n{TITLE}\nNo author in body.\n"

    n1, t1, m1 = _write_case(
        tmp_path / "fuzzy",
        "Gumenyuk 2024",
        NOTE_TEXT,
        pdf_text,
        "pdfinfo:\nAuthor:          Yuliya Gumeniuk\n",
    )
    errors_f, warnings_f, _ = vpm.validate_single_note(n1, t1, m1)
    assert any("[FATAL HALLUCINATION_DETECTED]" in e for e in errors_f)
    assert not any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings_f)

    n2, t2, m2 = _write_case(
        tmp_path / "diacritic",
        "Gumenyuk 2024",
        NOTE_TEXT,
        pdf_text,
        "pdfinfo:\nAuthor:          G\u00dcMENYUK, Yuliya\n",
    )
    errors_d, warnings_d, _ = vpm.validate_single_note(n2, t2, m2)
    assert errors_d == []
    assert any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings_d)

    van_note = (
        "---\n"
        'author: "van der Waals, Johannes"\n'
        "year: 1873\n"
        f'title: "{TITLE}"\n'
        "status: расширенная\n"
        "---\n\n# Note\n"
    )
    n3, t3, m3 = _write_case(
        tmp_path / "particle",
        "van der Waals 1873",
        van_note,
        pdf_text,
        "pdfinfo:\nAuthor:          Johannes van der Waals\n",
    )
    errors_p, warnings_p, info_p = vpm.validate_single_note(n3, t3, m3)
    assert errors_p == []
    assert any("[WARN_AUTHOR_IN_META_ONLY]" in w for w in warnings_p)
    assert any("meta-author(waals)" in item for item in info_p)


def test_cli_strict_all_treats_meta_author_as_warning(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    lit_dir = tmp_path / "vault" / "knowledge" / "literature"
    ft_dir = lit_dir / "full text" / "Gumenyuk 2024"
    ft_dir.mkdir(parents=True)
    (lit_dir / "Gumenyuk 2024.md").write_text(NOTE_TEXT, encoding="utf-8")
    (ft_dir / "text.txt").write_text(f"=== стр. 1 ===\n{TITLE}\nBody.\n", encoding="utf-8")
    (ft_dir / "meta.txt").write_text(
        "note: vault/knowledge/literature/Gumenyuk 2024.md\n"
        "pdfinfo:\nAuthor:          Yuliya Gumenyuk\n",
        encoding="utf-8",
    )
    (lit_dir / "index-literature.md").write_text("[[Gumenyuk 2024]]\n", encoding="utf-8")

    rc_all = vpm.main(["--all", "--strict", "--repo-root", str(tmp_path)])
    out_all = capsys.readouterr().out
    assert rc_all == 0
    assert "[WARN_AUTHOR_IN_META_ONLY]" in out_all

    rc_note = vpm.main(["--note", "Gumenyuk 2024", "--repo-root", str(tmp_path)])
    out_note = capsys.readouterr().out
    assert rc_note == 0
    assert "[WARN_AUTHOR_IN_META_ONLY]" in out_note


def test_real_gumenyuk_meta_extracts_author() -> None:
    repo_root = SCRIPTS_DIR.parent.parent
    meta_path = (
        repo_root
        / "vault"
        / "knowledge"
        / "literature"
        / "full text"
        / "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах"
        / "meta.txt"
    )
    assert meta_path.is_file()
    meta_text = meta_path.read_text(encoding="utf-8-sig")
    assert vpm.extract_pdfinfo_author(meta_text) == "Yuliya Gumenyuk"
