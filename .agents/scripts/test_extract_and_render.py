#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Unit- и integration-тесты для extract_text.py и render_pdf_pages.py (TOOL-013)."""

from __future__ import annotations

import shutil
import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPTS_DIR.parent.parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import extract_text as et  # noqa: E402
import render_pdf_pages as rpp  # noqa: E402
import validate_paper_match as vpm  # noqa: E402


def _make_two_col_page(lines: int = 25) -> str:
    return "\n".join(
        f"Left column text segment number {i:02d} with fluid film model      Right column text segment number {i:02d} with stability"
        for i in range(lines)
    )


def _make_one_col_page(lines: int = 25) -> str:
    return "\n".join(
        f"Single column paragraph line number {i:02d} with continuous flowing scientific prose across the page width."
        for i in range(lines)
    )


@pytest.mark.parametrize(
    ("pages_data", "expected_offset"),
    [
        # Craster & Matar 2009: p1 bottom, p2-p3 top
        (
            [
                (1, "REVIEWS OF MODERN PHYSICS\nbody\n0034-6861/2009/81(3)/1131(68)   1131   ©2009 APS"),
                (2, "1132   R. V. Craster and O. K. Matar\nbody"),
                (3, "R. V. Craster and O. K. Matar   1133\nbody"),
            ],
            1130,
        ),
        # Campana 2004: p1 has range 431–454, p2-p3 have 432/433
        (
            [
                (1, "IJMF 30 (2004) 431–454\nbody"),
                (2, "432   D. Campana et al.\nbody"),
                (3, "D. Campana et al.   433\nbody"),
            ],
            430,
        ),
        # Hammond 1983: banner on T0, running page on T1
        (
            [
                (1, "Downloaded from Cambridge Core\nJ. Fluid Mech. (1983), vol. 137   363\nbody"),
                (2, "Downloaded from Cambridge Core\n364   P. S. Hammond\nbody"),
                (3, "Downloaded from Cambridge Core\nAn annular film   365\nbody"),
            ],
            362,
        ),
        # Socha & De Carlo 2008: article-internal page numbers
        (
            [
                (1, "body\nProc. of SPIE Vol. 7078 70780A-1"),
                (2, "body\nProc. of SPIE Vol. 7078 70780A-2"),
                (3, "body\nProc. of SPIE Vol. 7078 70780A-3"),
            ],
            0,
        ),
        # Halpern 2008: explicit 1-based Page N
        (
            [
                (1, "NIH Public Access\nAuthor Manuscript"),
                (2, "Halpern et al.   Page 2\nbody"),
                (3, "Halpern et al.   Page 3\nbody"),
            ],
            0,
        ),
        # Constant year / volume must not create fake offset
        (
            [
                (1, "Vol. 81   2009\nbody"),
                (2, "Vol. 81   2009\nbody"),
                (3, "Vol. 81   2009\nbody"),
            ],
            0,
        ),
        # Single page cannot establish offset
        ([(1, "1131\nbody")], 0),
        # Non-consecutive match must be rejected
        (
            [
                (1, "1131\nbody"),
                (2, "no number here\nbody"),
                (3, "1133\nbody"),
            ],
            0,
        ),
        # Figure / Table / Eq. prefixes must be ignored
        (
            [
                (1, "Fig. 11\nTable 21\nbody"),
                (2, "Fig. 12\nTable 22\nbody"),
                (3, "Fig. 13\nTable 23\nbody"),
            ],
            0,
        ),
        # Subset starting at page 5 still computes offset against actual PDF page number
        (
            [
                (5, "1135   R. V. Craster\nbody"),
                (6, "R. V. Craster   1136\nbody"),
            ],
            1130,
        ),
    ],
)
def test_detect_page_offset(pages_data: list[tuple[int, str]], expected_offset: int) -> None:
    assert et.detect_page_offset(pages_data) == expected_offset


def test_detect_two_column_modes() -> None:
    two_col_pages = [(1, _make_two_col_page()), (2, _make_two_col_page())]
    one_col_pages = [(1, _make_one_col_page()), (2, _make_one_col_page())]
    assert et.detect_two_column(two_col_pages, is_layout_backend=True) == "true"
    assert et.detect_two_column(one_col_pages, is_layout_backend=True) == "false"
    assert et.detect_two_column(two_col_pages, is_layout_backend=False) == "unknown"


def test_detect_glyph_issues_and_ranges() -> None:
    pages = [
        (1, "clean line"),
        (2, "lambda \u242d and bracket \u5171"),
        (3, "closing \u5172"),
        (4, "clean"),
        (5, "pua \ue001"),
        (7, "mu \u242e"),
        (8, "sigma \u2434"),
    ]
    flagged, counts = et.detect_glyph_issues(pages)
    assert flagged == [2, 3, 5, 7, 8]
    assert et.format_page_ranges(flagged) == "2-3, 5, 7-8"
    assert et.format_page_ranges([]) == "none"
    assert counts == {"control_pictures": 3, "pua": 1, "cjk_brackets": 2}


# Имя теста намеренно не содержит подстроки 'ocr', т.к. pytest включает его в tmp_path (source_file:), а is_ocr_meta() сканирует весь meta.txt.
def test_write_extracted_meta_safety(tmp_path: Path) -> None:
    pdf_stub = tmp_path / "vector.pdf"
    pdf_stub.write_bytes(b"%PDF-1.4\n")
    pages = [
        (1, "1131\n" + _make_two_col_page(20) + "\n\u242d\u5171\u5172"),
        (2, "1132\n" + _make_two_col_page(20)),
        (3, "1133\n" + _make_two_col_page(20)),
    ]
    out_vec = tmp_path / "vec"
    et.write_extracted(
        pdf_stub,
        out_vec,
        1,
        3,
        68,
        "Creator: XPP\nProducer: Acrobat Distiller 6.0.1 (Windows)\nPages: 68",
        pages,
        "note.md",
    )
    meta_vec = (out_vec / "meta.txt").read_text(encoding="utf-8")
    assert "page_offset: 1130" in meta_vec
    assert "two_column: true" in meta_vec
    assert "glyph_issues_pages: 1" in meta_vec
    assert "glyph_issues_summary: control_pictures=1, pua=0, cjk_brackets=2" in meta_vec
    assert "long_doc_flag: true" in meta_vec
    assert "warnings:" not in meta_vec.lower()
    assert vpm.is_ocr_meta(meta_vec) is False

    # Existing OCR detection must remain intact
    out_scan = tmp_path / "scan"
    et.write_extracted(
        pdf_stub,
        out_scan,
        1,
        3,
        10,
        "Creator: Acrobat 5.0 Paper Capture Plug-in for Windows\nPages: 10",
        pages,
        "note.md",
    )
    meta_scan = (out_scan / "meta.txt").read_text(encoding="utf-8")
    assert "warnings:" in meta_scan.lower()
    assert "long_doc_flag: false" in meta_scan
    assert vpm.is_ocr_meta(meta_scan) is True


def test_write_extracted_preserves_manual_ocr_layer(tmp_path: Path) -> None:
    pdf_stub = tmp_path / "scanned1921.pdf"
    pdf_stub.write_bytes(b"%PDF-1.4\n")
    pages = [(1, "clean line without equation numbers")]
    out_dir = tmp_path / "washburn"
    out_dir.mkdir(parents=True, exist_ok=True)
    manual_line = "ocr_layer: yes (scanned 1921 Physical Review PDF with noisy OCR)"
    (out_dir / "meta.txt").write_text(
        f"source_file: refs/washburn1921.pdf\n{manual_line}\npdfinfo:\n"
        "Producer: iText 1.4 (by lowagie.com)\n"
        "ocr_layer: should_be_ignored_inside_pdfinfo\n",
        encoding="utf-8",
    )
    et.write_extracted(
        pdf_stub,
        out_dir,
        1,
        1,
        11,
        "Creator: Copyright (c) 1921 the American Physical Society\nProducer: iText 1.4 (by lowagie.com)\nPages: 11",
        pages,
        "note.md",
    )
    meta_after = (out_dir / "meta.txt").read_text(encoding="utf-8")
    assert manual_line in meta_after
    assert "should_be_ignored_inside_pdfinfo" not in meta_after
    assert vpm.is_ocr_meta(meta_after) is True
    assert meta_after.index(manual_line) < meta_after.index("pdfinfo:")

    # Свежее извлечение в пустой каталог не добавляет ocr_layer:
    out_fresh = tmp_path / "washburn_fresh"
    et.write_extracted(
        pdf_stub,
        out_fresh,
        1,
        1,
        11,
        "Creator: Copyright (c) 1921 the American Physical Society\nProducer: iText 1.4 (by lowagie.com)\nPages: 11",
        pages,
        "note.md",
    )
    meta_fresh = (out_fresh / "meta.txt").read_text(encoding="utf-8")
    assert "ocr_layer:" not in meta_fresh
    assert vpm.is_ocr_meta(meta_fresh) is False


@pytest.mark.parametrize(
    ("rel_pdf", "expected_offset", "expected_two_col", "expected_long", "expected_ocr", "expect_glyphs"),
    [
        ("refs/craster2009.pdf", 1130, "true", "true", False, True),
        ("refs/stone1926.pdf", 694, "false", "true", False, False),
        ("refs/campana2004.pdf", 430, "false", "true", False, False),
        ("refs/hammond1983.pdf", 362, "false", "true", True, False),
        ("refs/goren1962.pdf", 308, "false", "false", True, False),
        ("refs/washburn1921.pdf", 0, "false", "false", False, False),
    ],
)
def test_extract_text_real_repo_pdfs(
    tmp_path: Path,
    rel_pdf: str,
    expected_offset: int,
    expected_two_col: str,
    expected_long: str,
    expected_ocr: bool,
    expect_glyphs: bool,
) -> None:
    pdf_path = REPO_ROOT / rel_pdf
    if not pdf_path.is_file():
        pytest.skip(f"PDF отсутствует: {pdf_path}")
    out_dir = tmp_path / pdf_path.stem
    total_pages, raw_info, pages_data, end_page = et.extract_with_poppler(pdf_path, 1, 3)
    et.write_extracted(pdf_path, out_dir, 1, end_page, total_pages, raw_info, pages_data, "")
    meta_text = (out_dir / "meta.txt").read_text(encoding="utf-8")
    assert f"page_offset: {expected_offset}" in meta_text
    assert f"two_column: {expected_two_col}" in meta_text
    assert f"long_doc_flag: {expected_long}" in meta_text
    assert vpm.is_ocr_meta(meta_text) is expected_ocr
    if expect_glyphs:
        assert "glyph_issues_pages: none" not in meta_text
    else:
        assert "glyph_issues_pages: none" in meta_text


@pytest.mark.parametrize(
    ("spec", "total", "expected"),
    [
        ("12,46", 68, [12, 46]),
        ("12-14,50", 68, [12, 13, 14, 50]),
        ("12\u201314, 12, 5", 68, [5, 12, 13, 14]),
    ],
)
def test_parse_page_spec_valid(spec: str, total: int, expected: list[int]) -> None:
    assert rpp.parse_page_spec(spec, total_pages=total) == expected


@pytest.mark.parametrize(
    ("spec", "total"),
    [
        ("", 68),
        ("   ", 68),
        ("0", 68),
        ("-3", 68),
        ("14-12", 68),
        ("abc", 68),
        ("12,,46", 68),
        ("69", 68),
    ],
)
def test_parse_page_spec_invalid(spec: str, total: int) -> None:
    with pytest.raises(ValueError):
        rpp.parse_page_spec(spec, total_pages=total)


@pytest.mark.parametrize("backend", ["pdftoppm", "pymupdf"])
def test_render_pdf_pages_backends(tmp_path: Path, backend: str) -> None:
    pdf_path = REPO_ROOT / "refs" / "craster2009.pdf"
    if not pdf_path.is_file():
        pytest.skip(f"PDF отсутствует: {pdf_path}")
    if backend == "pdftoppm" and not shutil.which("pdftoppm"):
        pytest.skip("pdftoppm не установлен")
    if backend == "pymupdf":
        pytest.importorskip("fitz")

    out_dir = tmp_path / f"png_{backend}"
    used_backend, rendered = rpp.render_pdf_pages(
        pdf_path=pdf_path,
        pages_spec="12,46",
        out_dir=out_dir,
        dpi=150,
        backend=backend,
    )
    assert used_backend == backend
    assert [p.name for p in rendered] == ["page_012.png", "page_046.png"]
    for png in rendered:
        assert png.is_file()
        data = png.read_bytes()
        assert len(data) > 1000
        assert data.startswith(b"\x89PNG\r\n\x1a\n")


def test_render_pdf_pages_invalid_dpi_and_no_dir_created(tmp_path: Path) -> None:
    pdf_path = REPO_ROOT / "refs" / "craster2009.pdf"
    if not pdf_path.is_file():
        pytest.skip(f"PDF отсутствует: {pdf_path}")
    out_dir = tmp_path / "should_not_exist"
    with pytest.raises(ValueError):
        rpp.render_pdf_pages(pdf_path=pdf_path, pages_spec="1", out_dir=out_dir, dpi=10)
    assert not out_dir.exists()
    with pytest.raises(ValueError):
        rpp.render_pdf_pages(pdf_path=pdf_path, pages_spec="999", out_dir=out_dir, dpi=150)
    assert not out_dir.exists()


if __name__ == "__main__":
    raise SystemExit(pytest.main([__file__, "-v"]))
