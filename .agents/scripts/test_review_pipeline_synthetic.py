# -*- coding: utf-8 -*-
"""Синтетические offline-тесты канонизированных скриптов литературного конвейера."""

from __future__ import annotations

import json
import sys
from pathlib import Path

import pytest

WRITING_DIR = Path(__file__).resolve().parent
if str(WRITING_DIR) not in sys.path:
    sys.path.insert(0, str(WRITING_DIR))

import add_brief_notes as abn  # noqa: E402
import crossref_helpers as ch  # noqa: E402
import extract_structure as es  # noqa: E402
import fetch_bib_entry as fbe  # noqa: E402
import prepare_paper as pp  # noqa: E402
import register_paper as rp  # noqa: E402
import render_pdf_pages as rpp  # noqa: E402
import search_project_citations as spc  # noqa: E402


def test_crossref_helpers_normalization_and_html() -> None:
    raw = "Flow with <i>Re</i> &lt; 100 and Ma &gt; 0.1 \u2014 overview"
    assert ch.format_crossref_title(raw) == "Flow with Re < 100 and Ma > 0.1 \u2013 overview"
    assert ch.normalize_surname("O\u2019Brien") == "obrien"
    assert ch._extract_date_year({"published-print": {"date-parts": [[2021, 5]]}}, "published-print") == "2021"


def test_extract_structure_full_text_dir_and_colon_eqs(tmp_path: Path) -> None:
    ft_dir = tmp_path / "full text" / "Author 2020 – test"
    ft_dir.mkdir(parents=True)
    text = (
        "--- PAGE 1 ---\n"
        "1. Introduction\n"
        "u = v + w                                       \u00f06:14\u00de\n"
        "TABLE 1. Summary of parameters.\n"
        "References\n"
        "[1] Alpha A. (2018) Title one. J. Fluid 1, 10-20.\n"
        "[2] Beta B. (2019) Title two. J. Fluid 2, 30-40.\n"
        "[3] Gamma C. (2020) Title three. J. Fluid 3, 50-60.\n"
    )
    (ft_dir / "text.txt").write_text(text, encoding="utf-8")
    (ft_dir / "meta.txt").write_text("source_file: test.pdf\ntotal_pages: 1\n", encoding="utf-8")

    rc = es.main(["--full-text-dir", str(ft_dir)])
    assert rc == 0
    assert (ft_dir / "structure.json").is_file()
    assert (ft_dir / "inventory.md").is_file()
    data = json.loads((ft_dir / "structure.json").read_text(encoding="utf-8"))
    assert "6.14" in data["equations"] or "6:14" in data["equations"]
    assert es.is_valid_eq_id("6.14")
    assert not es.is_valid_eq_id("2020")
    assert data["schema_version"] == 2
    assert isinstance(data["suspect_pages"], list)


def test_extract_structure_split_sections_and_cite_freq(tmp_path: Path) -> None:
    read_txt = tmp_path / "text_read.txt"
    read_txt.write_text(
        "--- PAGE 1 ---\n"
        "1. Introduction\n"
        "Prior work [1] and [1] showed scaling.\n"
        "2. Method\n"
        "We follow [1] and [2].\n"
        "References\n"
        "[1] Alpha A. (2018) First paper. J. Test 1, 1-10.\n"
        "[2] Beta B. (2019) Second paper. J. Test 2, 11-20.\n",
        encoding="utf-8",
    )
    chunks_dir = tmp_path / "chunks"
    rc = es.main([
        "--text-read", str(read_txt),
        "--split-sections",
        "--chunks-dir", str(chunks_dir),
    ])
    assert rc == 0
    assert chunks_dir.is_dir()
    assert any(chunks_dir.glob("sec_*.txt"))


def test_render_pdf_pages_conflict_rejected(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    pdf_path = tmp_path / "dummy.pdf"
    pdf_path.write_bytes(b"%PDF-1.4\n%%EOF\n")
    monkeypatch.setattr(
        sys,
        "argv",
        [
            "render_pdf_pages.py",
            "--pdf", str(pdf_path),
            "--pages", "1",
            "--clip", "0,0,1,0.5",
            "--band", "mid",
            "--out-dir", str(tmp_path / "out"),
        ],
    )
    with pytest.raises(ValueError, match="взаимоисключающие"):
        rpp.main()


def test_search_project_citations_passport_areas(tmp_path: Path) -> None:
    (tmp_path / "custom_docs").mkdir()
    (tmp_path / "custom_docs" / "note.md").write_text(
        "As shown by Smith (2022), the bound holds.\n", encoding="utf-8"
    )
    (tmp_path / ".agents" / "project").mkdir(parents=True)
    (tmp_path / ".agents" / "project" / "passport.json").write_text(
        json.dumps({
            "domain_profile": {
                "citation_search_areas": [
                    {"path": "custom_docs", "exts": [".md"], "recursive": True}
                ]
            }
        }),
        encoding="utf-8",
    )
    specs = spc.load_area_specs(tmp_path)
    assert specs == (("custom_docs", (".md",), True),)
    report = spc.search_project(tmp_path, author="Smith", year=2022)
    assert len(report.hits) == 1
    assert report.hits[0].area == "custom_docs"


def test_fetch_bib_entry_offline_existing_bib_and_no_network(tmp_path: Path) -> None:
    bib = tmp_path / "external.bib"
    bib.write_text(
        "@article{Alpha2020,\n"
        "  author = {Alpha, A.},\n"
        "  title = {{Sample Title}},\n"
        "  journal = {J. Test},\n"
        "  year = {2020},\n"
        "  doi = {10.1000/xyz123}\n"
        "}\n",
        encoding="utf-8",
    )
    rc_dup = fbe.main([
        "--doi", "10.1000/xyz123",
        "--bib", str(bib),
        "--no-network",
        "--no-cache",
        "--json",
    ])
    assert rc_dup == 0

    rc_miss = fbe.main([
        "--doi", "10.1000/nonexistent999",
        "--bib", str(bib),
        "--no-network",
        "--no-cache",
        "--json",
    ])
    assert rc_miss == 0


def test_add_brief_notes_dry_run(tmp_path: Path) -> None:
    lit_dir = tmp_path / "vault" / "knowledge" / "literature"
    lit_dir.mkdir(parents=True)
    cited = lit_dir / "cited-references.md"
    cited.write_text("# Cited references\n\n| Работа | Год | Тема |\n|---|---|---|\n", encoding="utf-8")
    spec = tmp_path / "brief.json"
    spec.write_text(
        json.dumps([
            {
                "lang": "en",
                "author": "A. B. Delta",
                "year": 2021,
                "topic": "synthetic dry run",
                "title": "Synthetic Paper Title",
                "ru_topic": "синтетический тестовый прогон",
                "abstract": "Synthetic context from citing paper.",
                "journal": "J. Test",
                "volume": "10",
                "pages": "1-12",
                "relevance": "Benchmark for target model.",
                "cited_by": "Source 2022 – overview",
                "title_verified": False,
            }
        ]),
        encoding="utf-8",
    )
    rc = abn.main([
        "--input", str(spec),
        "--lit-dir", str(lit_dir),
        "--cited-ref", str(cited),
        "--dry-run",
    ])
    assert rc == 0
    assert not list(lit_dir.glob("Delta 2021*.md"))


def test_register_paper_help_and_prepare_paper_help() -> None:
    for mod in (rp, pp, abn, fbe, rpp, es, spc):
        assert callable(getattr(mod, "main", None))


def test_find_repo_root_uses_markers(tmp_path: Path) -> None:
    (tmp_path / "AGENTS.md").write_text("# root\n", encoding="utf-8")
    nested = tmp_path / "a" / "b" / "c"
    nested.mkdir(parents=True)
    assert es.find_repo_root(nested) == tmp_path.resolve()
    assert abn.find_repo_root(nested) == tmp_path.resolve()
    assert fbe.find_repo_root(nested) == tmp_path.resolve()
