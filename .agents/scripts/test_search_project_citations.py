"""Тесты pytest для .agents/scripts/search_project_citations.py (TOOL-012)."""

from __future__ import annotations

import html
import json
import sys
import zipfile
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import search_project_citations as spc  # noqa: E402


def _make_docx(path: Path, body_xml: str, footnotes_xml: str | None = None) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    doc_xml = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
        f"<w:body>{body_xml}</w:body></w:document>"
    )
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("word/document.xml", doc_xml)
        if footnotes_xml is not None:
            fn_xml = (
                '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
                '<w:footnotes xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
                f"{footnotes_xml}</w:footnotes>"
            )
            zf.writestr("word/footnotes.xml", fn_xml)
    return path


def _p(runs: list[tuple[str, bool]], style: str = "") -> str:
    ppr = f'<w:pPr><w:pStyle w:val="{style}"/></w:pPr>' if style else ""
    parts = []
    for txt, is_sup in runs:
        rpr = '<w:rPr><w:vertAlign w:val="superscript"/></w:rPr>' if is_sup else ""
        esc = html.escape(txt)
        parts.append(f'<w:r>{rpr}<w:t xml:space="preserve">{esc}</w:t></w:r>')
    return f"<w:p>{ppr}{''.join(parts)}</w:p>"


def _en_cite_p(author: str, year: str, display: str, recnum: str = "37", prefix: str = "Lubrication theory ") -> str:
    payload = (
        f" ADDIN EN.CITE <EndNote><Cite><Author>{author}</Author>"
        f"<Year>{year}</Year><RecNum>{recnum}</RecNum>"
        f'<DisplayText><style face="superscript">{display}</style></DisplayText>'
        "</Cite></EndNote> "
    )
    esc_payload = html.escape(payload)
    return (
        "<w:p>"
        f'<w:r><w:t xml:space="preserve">{html.escape(prefix)}</w:t></w:r>'
        '<w:r><w:fldChar w:fldCharType="begin"/></w:r>'
        f'<w:r><w:instrText xml:space="preserve">{esc_payload}</w:instrText></w:r>'
        '<w:r><w:fldChar w:fldCharType="separate"/></w:r>'
        f'<w:r><w:rPr><w:vertAlign w:val="superscript"/></w:rPr><w:t>{html.escape(display)}</w:t></w:r>'
        '<w:r><w:fldChar w:fldCharType="end"/></w:r>'
        '<w:r><w:t>.</w:t></w:r>'
        "</w:p>"
    )


def test_expand_citation_numbers_ranges_and_lists() -> None:
    assert spc.expand_citation_numbers("8, 42-43") == {8, 42, 43}
    assert spc.expand_citation_numbers("1,2") == {1, 2}
    assert spc.expand_citation_numbers("10–12") == {10, 11, 12}
    assert spc.expand_citation_numbers("7,") == {7}


def test_expand_citation_numbers_rejects_negative_and_math() -> None:
    assert spc.expand_citation_numbers("–7") is None
    assert spc.expand_citation_numbers("-4") is None
    assert spc.expand_citation_numbers("−3") is None
    assert spc.expand_citation_numbers("2x") is None
    assert spc.expand_citation_numbers("1-200") is None
    assert spc.expand_citation_numbers("2009") is None


def test_is_math_power_context() -> None:
    assert spc.is_math_power_context("Q = 10") is True
    assert spc.is_math_power_context("x") is True
    assert spc.is_math_power_context("a + b") is True
    assert spc.is_math_power_context("value = ") is True
    assert spc.is_math_power_context("approximation") is False
    assert spc.is_math_power_context("lubrication theory ") is False


def test_docx_superscript_range_and_no_space_bib(tmp_path: Path) -> None:
    body = "".join(
        [
            _p([("We introduce a lubrication approximation", False), ("8, 42-43", True), (" to derive equations.", False)]),
            _p([("The regime has Q = 10", False), ("–42", True), (" in tests.", False)]),
            _p([("References", False)], style="Heading1"),
            _p([("42.Craster, R. V.; Matar, O. K., Dynamics and stability of thin liquid films. RMP 2009, 81, 1131-1198.", False)], style="EndNoteBibliography"),
        ]
    )
    _make_docx(tmp_path / "manuscript" / "sample.docx", body)
    report = spc.search_project(tmp_path, "Craster", 2009)
    hits = report.hits
    assert len(hits) == 2
    by_loc = {h.location: h for h in hits}
    assert by_loc["P0"].confidence == "superscript-num"
    assert by_loc["P0"].matched_token == "8, 42-43"
    assert "P1" not in by_loc
    assert by_loc["P3 (bibliography)"].confidence == "exact-author"
    assert "bib-entry" in by_loc["P3 (bibliography)"].methods


def test_docx_sections_after_references_not_treated_as_bib(tmp_path: Path) -> None:
    body = "".join(
        [
            _p([("References", False)], style="Heading1"),
            _p([("7.Hammond, P. S., Nonlinear adjustment. JFM 1983, 137, 363-384.", False)], style="EndNoteBibliography"),
            _p([("Appendix A", False)], style="Heading1"),
            _p([("Equation (4) follows Hammond (1983). Later we extend Hammond’s model.", False)]),
        ]
    )
    _make_docx(tmp_path / "manuscript" / "app.docx", body)
    report = spc.search_project(tmp_path, "Hammond", 1983)
    locs = {h.location: h for h in report.hits}
    assert "P1 (bibliography)" in locs
    assert locs["P3"].confidence == "exact-author"
    assert "bib-entry" not in locs["P3"].methods


def test_docx_endnote_html_unescape_and_dedup(tmp_path: Path) -> None:
    body = "".join(
        [
            _en_cite_p("Hammond", "1983", "7", recnum="37"),
            _en_cite_p("Hammond", "1982", "8", recnum="38"),
            _p([("References", False)], style="Heading1"),
            _p([("7.Hammond, P. S., Nonlinear adjustment. JFM 1983, 137, 363-384.", False)], style="EndNoteBibliography"),
        ]
    )
    _make_docx(tmp_path / "manuscript" / "en.docx", body)
    report = spc.search_project(tmp_path, "Hammond", 1983)
    by_loc = {h.location: h for h in report.hits}
    assert by_loc["P0"].confidence == "endnote"
    assert "endnote-xml" in by_loc["P0"].methods
    assert "P1" not in by_loc
    assert report.other_year_filtered == 1


def test_docx_split_superscript_runs_merged(tmp_path: Path) -> None:
    body = "".join(
        [
            _p([("Lubrication model", False), ("8, ", True), ("42", True), ("-43", True), (" applies here.", False)]),
            _p([("References", False)], style="Heading1"),
            _p([("42. Craster, R. V., Review. 2009.", False)]),
        ]
    )
    _make_docx(tmp_path / "manuscript" / "split.docx", body)
    report = spc.search_project(tmp_path, "Craster", 2009)
    p0 = [h for h in report.hits if h.location == "P0"]
    assert len(p0) == 1
    assert p0[0].confidence == "superscript-num"
    assert p0[0].matched_token == "8, 42-43"


def test_docx_footnotes_xml_scanned(tmp_path: Path) -> None:
    body = _p([("Body text without citation.", False)])
    fn = _p([("See Craster and Matar (2009) for details.", False)])
    _make_docx(tmp_path / "manuscript" / "fn.docx", body, footnotes_xml=fn)
    report = spc.search_project(tmp_path, "Craster", 2009)
    assert len(report.hits) == 1
    assert report.hits[0].location == "footnotes:P0"
    assert report.hits[0].confidence == "exact-author"


def test_docx_bracket_reference_expansion(tmp_path: Path) -> None:
    body = "".join(
        [
            _p([("Prior studies [8, 42-43] show capillary instability. Also eq. [42] is dummy.", False)]),
            _p([("References", False)], style="Heading1"),
            _p([("42. Craster, R. V., Film dynamics. 2009.", False)]),
        ]
    )
    _make_docx(tmp_path / "manuscript" / "br.docx", body)
    report = spc.search_project(tmp_path, "Craster", 2009)
    p0 = [h for h in report.hits if h.location == "P0"]
    assert len(p0) == 1
    assert p0[0].confidence == "superscript-num"
    assert p0[0].matched_token == "[8, 42-43]"


def test_diacritics_and_compound_surnames(tmp_path: Path) -> None:
    draft_dir = tmp_path / "Draft"
    draft_dir.mkdir(parents=True)
    (draft_dir / "note.md").write_text(
        "Model follows Núñez (2012) and de Gennes (1985).\n"
        "A ﬁlm study… by Craster (2009) shows stability.\n",
        encoding="utf-8",
    )
    r1 = spc.search_project(tmp_path, "Nunez", 2012)
    assert len(r1.hits) == 1 and r1.hits[0].confidence == "exact-author"
    r2 = spc.search_project(tmp_path, "de Gennes", 1985)
    assert len(r2.hits) == 1 and r2.hits[0].confidence == "exact-author"
    r3 = spc.search_project(tmp_path, "Craster", 2009)
    assert len(r3.hits) == 1 and r3.hits[0].matched_token == "Craster"


def test_corrupt_docx_and_temp_lock_handled_gracefully(tmp_path: Path) -> None:
    ms = tmp_path / "manuscript"
    ms.mkdir(parents=True)
    (ms / "broken.docx").write_bytes(b"not a zip archive")
    (ms / "~$locked.docx").write_bytes(b"lock file")
    (ms / "good.md").write_text("Craster (2009) review.\n", encoding="utf-8")
    report = spc.search_project(tmp_path, "Craster", 2009)
    assert len(report.hits) == 1
    assert any("broken.docx" in w for w in report.warnings)
    assert not any("~$locked.docx" in w for w in report.warnings)


def test_missing_dirs_full_text_excluded_and_cyrillic_filename(tmp_path: Path) -> None:
    sp = tmp_path / "Submission_Proposal" / "Zripov-papers"
    sp.mkdir(parents=True)
    (sp / "статья.pdf").write_bytes(b"%PDF-1.4")
    _make_docx(sp / "список_статей.docx", _p([("Craster and Matar (2009) cited.", False)]))
    ft = tmp_path / "vault" / "knowledge" / "literature" / "full text" / "Other"
    ft.mkdir(parents=True)
    (ft / "noise.md").write_text("Craster (2009) inside full text should be skipped.\n", encoding="utf-8")
    lit = tmp_path / "vault" / "knowledge" / "literature" / "Other 2010.md"
    lit.write_text("See Craster (2009).\n", encoding="utf-8")

    report = spc.search_project(tmp_path, "Craster", 2009)
    assert "Submissions" in report.missing_dirs
    assert report.skipped_pdfs == 1
    files = {h.file for h in report.hits}
    assert "Submission_Proposal/Zripov-papers/список_статей.docx" in files
    assert "vault/knowledge/literature/Other 2010.md" in files
    assert not any("full text" in f for f in files)


def test_other_year_filtered_in_markdown(tmp_path: Path) -> None:
    draft = tmp_path / "Draft"
    draft.mkdir(parents=True)
    (draft / "refs.md").write_text(
        "Craster and Matar (2006) vertical fiber.\nCraster and Matar (2009) review.\n",
        encoding="utf-8",
    )
    report = spc.search_project(tmp_path, "Craster", 2009)
    assert len(report.hits) == 1
    assert report.hits[0].location == "L2"
    assert report.other_year_filtered == 1


def test_cli_note_mode_skips_self_and_outputs_json(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    lit = tmp_path / "vault" / "knowledge" / "literature"
    lit.mkdir(parents=True)
    note = lit / "Craster and Matar 2009 – review.md"
    note.write_text(
        "---\nauthor: R. V. Craster, O. K. Matar\nyear: 2009\n---\nBody mentions Craster (2009).\n",
        encoding="utf-8",
    )
    draft = tmp_path / "Draft"
    draft.mkdir(parents=True)
    (draft / "d.md").write_text("Craster (2009) Lubrication.\n", encoding="utf-8")

    rc = spc.main(["--repo-root", str(tmp_path), "--note", note.name, "--json"])
    assert rc == 0
    out = capsys.readouterr().out
    data = json.loads(out)
    assert data["query"]["author_folded"] == "craster"
    assert data["query"]["year"] == 2009
    assert data["self_note_skipped"] is not None
    assert len(data["hits"]) == 1
    assert data["hits"][0]["file"] == "Draft/d.md"


def test_cli_missing_args_returns_2(capsys: pytest.CaptureFixture[str]) -> None:
    assert spc.main([]) == 2
    assert spc.main(["--author", "Craster"]) == 2
    assert spc.main(["--author", "Craster", "--year", "1700"]) == 2
    err = capsys.readouterr().err
    assert "Ошибка" in err


def test_extract_first_surname_suffixes_and_particles() -> None:
    assert spc.extract_first_surname("D. P. Gaver 3rd, O. E. Jensen, D. Halpern") == "Gaver"
    assert spc.extract_first_surname("D. R. Otis Jr., E. P. Ingenito, R. D. Kamm") == "Otis"
    assert spc.extract_first_surname("J. D. van der Waals") == "van der Waals"


def test_docx_endnote_context_offset_and_other_year_suppression(tmp_path: Path) -> None:
    prefix = (
        "First introductory sentence about pipes. "
        "Second background sentence about annular films. "
        "The model was suggested by Hammond"
    )
    body = "".join(
        [
            _en_cite_p("Hammond", "1983", "7", recnum="37", prefix=prefix),
            _p([("References", False)], style="Heading1"),
            _p([("7.Hammond, P. S., Nonlinear adjustment. JFM 1983, 137, 363-384.", False)], style="EndNoteBibliography"),
        ]
    )
    _make_docx(tmp_path / "manuscript" / "ctx.docx", body)
    r83 = spc.search_project(tmp_path, "Hammond", 1983)
    p0 = [h for h in r83.hits if h.location == "P0"]
    assert len(p0) == 1
    assert p0[0].confidence == "endnote"
    assert "suggested by Hammond" in p0[0].context
    r82 = spc.search_project(tmp_path, "Hammond", 1982)
    assert not [h for h in r82.hits if h.location == "P0"]


def test_preceding_author_year_and_frontmatter_year_filter(tmp_path: Path) -> None:
    body = _p([("Gauglitz & Radke (1988) extended Hammond’s model by retaining full curvature.", False)])
    _make_docx(tmp_path / "manuscript" / "p619.docx", body)
    lit = tmp_path / "vault" / "knowledge" / "literature"
    lit.mkdir(parents=True)
    (lit / "Craster 2009.md").write_text(
        "---\nauthor: R. V. Craster, O. K. Matar\nyear: 2009\n---\nBody text.\n",
        encoding="utf-8",
    )
    rh = spc.search_project(tmp_path, "Hammond", 1983)
    assert len(rh.hits) == 1 and rh.hits[0].location == "P0" and rh.hits[0].confidence == "heuristic"
    rc2006 = spc.search_project(tmp_path, "Craster", 2006)
    assert len(rc2006.hits) == 0 and rc2006.other_year_filtered >= 1
