#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Модульные и интеграционные тесты для resolve_missing_titles.py (TOOL-015).

Все сетевые вызовы замоканы через внедряемый opener; реальных HTTP-запросов нет.
"""
from __future__ import annotations

import email.message
import io
import json
import sys
import time
import urllib.error
from pathlib import Path
from typing import Any, List

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import resolve_missing_titles as rmt  # noqa: E402


class _FakeHeaders:
    def __init__(self, charset: str = "utf-8"):
        self._charset = charset

    def get_content_charset(self, default: str = "utf-8") -> str:
        return self._charset


class _FakeResponse:
    def __init__(self, payload: Any, charset: str = "utf-8"):
        if isinstance(payload, str):
            self._data = payload.encode(charset)
        else:
            self._data = json.dumps(payload, ensure_ascii=False).encode(charset)
        self.headers = _FakeHeaders(charset)

    def read(self) -> bytes:
        return self._data

    def __enter__(self) -> "_FakeResponse":
        return self

    def __exit__(self, exc_type: Any, exc: Any, tb: Any) -> bool:
        return False


def _make_http_error(code: int, retry_after: str | None = None) -> urllib.error.HTTPError:
    hdrs = email.message.Message()
    if retry_after is not None:
        hdrs["Retry-After"] = retry_after
    return urllib.error.HTTPError(
        url="https://api.crossref.org/works",
        code=code,
        msg=f"HTTP {code}",
        hdrs=hdrs,
        fp=io.BytesIO(b""),
    )


def _write_note(path: Path, text: str, eol: str = "\n") -> Path:
    normalized = text.replace("\r\n", "\n").replace("\n", eol)
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write(normalized)
    return path


def _sample_note_text(
    *,
    author: str = "J. M. Acton, H. E. Huppert, M. G. Worster",
    year: str = "2001",
    title: str = '"Title omitted in citing bibliography (Rev. Mod. Phys. 81, 1131)"',
    journal: str = '"Journal of Fluid Mechanics"',
    bib_line: str = "**J. M. Acton, H. E. Huppert, M. G. Worster.** *J. Fluid Mech.*, 2001, 440, 359 (title omitted in RMP bibliography).",
    extra_fm: str = "",
    status: str = "краткая (из контекста)",
    body_extra: str = "",
) -> str:
    return (
        "---\n"
        f"author: {author}\n"
        f"year: {year}\n"
        f"title: {title}\n"
        f"journal: {journal}\n"
        f"{extra_fm}"
        f"status: {status}\n"
        "---\n\n"
        "# Sample Note\n\n"
        "> [!warning] Note compiled from citation context.\n\n"
        f"{bib_line}\n\n"
        f"## Abstract\n\nText.{body_extra}\n"
    )


def _crossref_item(
    *,
    title: str = "Liquid-film dynamics over porous media",
    doi: str = "10.1017/S0022112001004700",
    family: str = "Acton",
    year_print: int | None = 2001,
    year_issued: int | None = 2001,
    year_online: int | None = None,
    volume: str | None = "440",
    page: str | None = "359-374",
    article_number: str | None = None,
    item_type: str = "journal-article",
    journal: str = "Journal of Fluid Mechanics",
) -> dict[str, Any]:
    item: dict[str, Any] = {
        "title": [title],
        "DOI": doi,
        "type": item_type,
        "author": [{"family": family, "given": "J. M."}],
        "container-title": [journal],
        "volume": volume,
    }
    if year_print is not None:
        item["published-print"] = {"date-parts": [[year_print]]}
    if year_issued is not None:
        item["issued"] = {"date-parts": [[year_issued]]}
    if year_online is not None:
        item["published-online"] = {"date-parts": [[year_online]]}
    if page is not None:
        item["page"] = page
    if article_number is not None:
        item["article-number"] = article_number
    return item


# 1
def test_scan_omitted_excludes_body_only_false_positives(tmp_path: Path) -> None:
    lit_dir = tmp_path / "lit"
    _write_note(lit_dir / "OmittedA 2001.md", _sample_note_text())
    _write_note(
        lit_dir / "OmittedB 2002.md",
        _sample_note_text(title='"Title omitted in citing bibliography"  # inline comment'),
    )
    _write_note(
        lit_dir / "UnverifiedC 2003.md",
        _sample_note_text(
            title='"Some title"',
            extra_fm="title_verified: false  # set when omitted\n",
        ),
    )
    _write_note(
        lit_dir / "FalsePos1 2004.md",
        _sample_note_text(title='"Real title"', body_extra=" Details omitted in appendix."),
    )
    _write_note(
        lit_dir / "FalsePos2 2005.md",
        _sample_note_text(title='"Another real title"', body_extra=" Terms omitted."),
    )
    _write_note(lit_dir / "index-literature.md", _sample_note_text())
    _write_note(lit_dir / "cited-references.md", _sample_note_text())
    _write_note(lit_dir / "verified-2001.md", _sample_note_text())

    found = [p.name for p in rmt.scan_omitted_notes(lit_dir)]
    assert found == ["OmittedA 2001.md", "OmittedB 2002.md", "UnverifiedC 2003.md"]


# 2
def test_parse_h1_bib_line_without_frontmatter_volume_pages(tmp_path: Path) -> None:
    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    q = rmt.load_note_query(p)
    assert q.parse_error == ""
    assert (q.first_author_norm, q.year, q.volume, q.first_page) == ("acton", "2001", "440", "359")


# 3
def test_parse_h1_bib_line_with_extra_semicolon_comment(tmp_path: Path) -> None:
    bonn = _write_note(
        tmp_path / "Bonn 2009.md",
        _sample_note_text(
            author="D. Bonn, J. Eggers, J. Meunier, E. Rolley",
            year="2009",
            journal='"Reviews of Modern Physics"',
            bib_line=(
                "**D. Bonn, J. Eggers, J. Meunier, E. Rolley.** *Rev. Mod. Phys.*, 2009, 81, 739 "
                "(title omitted in RMP bibliography; cited in several paragraphs as `2008`)."
            ),
        ),
    )
    ruyer = _write_note(
        tmp_path / "Ruyer-Quil 2008.md",
        _sample_note_text(
            author="C. Ruyer-Quil, P. Treveleyan, F. Giorgiutti-Dauphiné, C. Duprat, S. Kalliadasis",
            year="2008",
            bib_line=(
                "**C. Ruyer-Quil, P. Treveleyan, F. Giorgiutti-Dauphiné, C. Duprat, S. Kalliadasis.** "
                "*J. Fluid Mech.*, 2008, 603, 431 (title omitted in RMP bibliography; second author printed as `Treveleyan`)."
            ),
        ),
    )
    qb = rmt.load_note_query(bonn)
    qr = rmt.load_note_query(ruyer)
    assert (qb.first_author_norm, qb.year, qb.volume, qb.first_page) == ("bonn", "2009", "81", "739")
    assert (qr.first_author_norm, qr.year, qr.volume, qr.first_page) == ("ruyer-quil", "2008", "603", "431")


# 4
def test_parse_h1_bib_line_with_issue_number_and_article_number(tmp_path: Path) -> None:
    p = _write_note(
        tmp_path / "Aps 2019.md",
        _sample_note_text(
            author="A. B. Smith",
            year="2019",
            journal='"Physics of Fluids"',
            bib_line="**A. B. Smith.** *Phys. Fluids*, 2019, 31 (6), 063101 (title omitted in bibliography).",
        ),
    )
    q = rmt.load_note_query(p)
    assert q.parse_error == ""
    assert (q.volume, q.first_page) == ("31", "063101")


# 5
def test_parse_frontmatter_fallback_when_h1_missing(tmp_path: Path) -> None:
    p1 = _write_note(
        tmp_path / "FmPages 2001.md",
        _sample_note_text(bib_line="No structured bibliographic line here.", extra_fm="volume: 440\npages: 359--374\n"),
    )
    p2 = _write_note(
        tmp_path / "FmArticle 2019.md",
        _sample_note_text(
            year="2019",
            bib_line="No structured bibliographic line here.",
            extra_fm="volume: 31\narticle: 063101\n",
        ),
    )
    q1 = rmt.load_note_query(p1)
    q2 = rmt.load_note_query(p2)
    assert (q1.volume, q1.first_page, q1.parse_error) == ("440", "359", "")
    assert (q2.volume, q2.first_page, q2.parse_error) == ("31", "063101", "")


# 6
def test_author_surname_normalization_variants() -> None:
    cases = [
        ("J. M. Acton, H. E. Huppert, M. G. Worster", "acton"),
        ("J. M. Acton, H. E. Huppert, and M. G. Worster", "acton"),
        ("Acton, J. M.", "acton"),
        ("P.-G. de Gennes, F. Brochard-Wyart", "de gennes"),
        ("A. del Valle and B. Smith", "del valle"),
        ("L. van der Zande, A. Smith", "van der zande"),
        ("A. van de Water", "van de water"),
        ("M. von Kármán, J. Doe", "von karman"),
        ("C. Ruyer\u2010Quil, P. Treveleyan", "ruyer-quil"),
        ("F. Giorgiutti-Dauphiné", "giorgiutti-dauphine"),
        ("M. Sørensen", "sorensen"),
        ("K. Süß", "suss"),
        ("Craster & Matar", "craster"),
        ("A. Smith; B. Jones", "smith"),
        ("A. Author (ed.)", "author"),
        ("J. Liv", "liv"),
        ("J. M. Acton et al.", "acton"),
        ("J. Doe Jr., A. Smith", "doe"),
        ("A. van\u00a0der Zande", "van der zande"),
    ]
    for raw, expected in cases:
        assert rmt.extract_note_first_author_surname(raw) == expected, raw


# 7
def test_exact_match_resolves_title_and_doi_with_html_cleanup(tmp_path: Path) -> None:
    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    item = _crossref_item(
        title="<jats:italic>n</jats:italic>-alkane films, CO<jats:sub>2</jats:sub> &ldquo;pinning&rdquo; &#x2013; Part\u20141\nover porous media",
        doi="https://doi.org/10.1017/S0022112001004700",
    )
    res = rmt.evaluate_match(note, [item])
    assert res.status == "matched"
    assert res.confidence == "exact"
    assert res.matched_title == "n-alkane films, CO2 \u201cpinning\u201d \u2013 Part\u20131 over porous media"
    assert "\u2014" not in res.matched_title
    assert res.matched_doi == "10.1017/S0022112001004700"
    assert (
        rmt.format_crossref_title("Stability at Re &lt; 100 and Ma &gt; 0.1")
        == "Stability at Re < 100 and Ma > 0.1"
    )


# 8
def test_exact_match_via_article_number(tmp_path: Path) -> None:
    p = _write_note(
        tmp_path / "Aps 2019.md",
        _sample_note_text(
            author="A. Smith",
            year="2019",
            journal='"Physics of Fluids"',
            bib_line="**A. Smith.** *Phys. Fluids*, 2019, 31, 063101 (title omitted).",
        ),
    )
    note = rmt.load_note_query(p)
    item = _crossref_item(
        family="Smith",
        year_print=2019,
        year_issued=2019,
        volume="31",
        page=None,
        article_number="063101",
    )
    res = rmt.evaluate_match(note, [item])
    assert res.status == "matched"
    assert res.matched_doi == "10.1017/S0022112001004700"


# 9
@pytest.mark.parametrize(
    "override",
    [
        {"family": "Smithson"},
        {"year_print": 2002, "year_issued": 2002},
        {"volume": "441"},
        {"page": "360-374"},
    ],
)
def test_rejects_author_year_volume_page_mismatches(tmp_path: Path, override: dict[str, Any]) -> None:
    p = _write_note(
        tmp_path / "Smith 2001.md",
        _sample_note_text(
            author="J. Smith",
            bib_line="**J. Smith.** *J. Fluid Mech.*, 2001, 440, 359 (title omitted).",
        ),
    )
    note = rmt.load_note_query(p)
    params: dict[str, Any] = {"family": "Smith"}
    params.update(override)
    item = _crossref_item(**params)
    res = rmt.evaluate_match(note, [item])
    assert res.status == "not_found"
    assert res.matched_title == ""


# 10
def test_online_vs_print_year_reported_without_auto_match(tmp_path: Path) -> None:
    p = _write_note(
        tmp_path / "Online 2009.md",
        _sample_note_text(
            year="2009",
            bib_line="**J. M. Acton.** *J. Fluid Mech.*, 2009, 440, 359 (title omitted).",
        ),
    )
    note = rmt.load_note_query(p)
    item = _crossref_item(year_print=2010, year_issued=2010, year_online=2009)
    res = rmt.evaluate_match(note, [item])
    assert res.status == "not_found"
    assert "year_mismatch_print_vs_online" in res.reason


# 11
def test_ambiguous_multiple_dois_rejected(tmp_path: Path) -> None:
    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    items = [
        _crossref_item(doi="10.1017/a", title="Paper A"),
        _crossref_item(doi="10.1017/b", title="Paper B"),
    ]
    res = rmt.evaluate_match(note, items)
    assert res.status == "ambiguous"
    assert "multiple_doi_matches" in res.reason


# 12
def test_duplicate_items_same_doi_collapsed_to_matched(tmp_path: Path) -> None:
    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    ok_items = [
        _crossref_item(doi="10.1017/dup", title="<i>Thin</i>-film flow"),
        _crossref_item(doi="10.1017/DUP", title="Thin\u2013film flow"),
    ]
    res_ok = rmt.evaluate_match(note, ok_items)
    assert res_ok.status == "matched"

    bad_items = [
        _crossref_item(doi="10.1017/dup", title="First paper title"),
        _crossref_item(doi="10.1017/dup", title="Completely different title"),
    ]
    res_bad = rmt.evaluate_match(note, bad_items)
    assert res_bad.status == "ambiguous"
    assert "same_doi_conflicting_titles" in res_bad.reason


# 13
def test_http_404_returns_not_found_without_retry(tmp_path: Path) -> None:
    calls = 0

    def fake_opener(req: Any, timeout: float = 0) -> Any:
        nonlocal calls
        calls += 1
        raise _make_http_error(404)

    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    client = rmt.CrossrefResolverClient(delay=0.0, max_retries=3, opener=fake_opener)
    items, err = client.search_bibliographic(note)
    assert calls == 1
    assert items == [] and err == ""
    assert rmt.evaluate_match(note, items).status == "not_found"


# 14
def test_http_429_retries_with_backoff_then_succeeds(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setattr(time, "sleep", lambda _: None)
    calls = 0

    def fake_opener(req: Any, timeout: float = 0) -> Any:
        nonlocal calls
        calls += 1
        if calls == 1:
            raise _make_http_error(429, retry_after="0")
        return _FakeResponse({"message": {"items": [_crossref_item()]}})

    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    client = rmt.CrossrefResolverClient(delay=0.0, max_retries=2, opener=fake_opener)
    items, err = client.search_bibliographic(note)
    assert calls == 2
    assert err == "" and items is not None
    assert rmt.evaluate_match(note, items).status == "matched"


# 15
def test_network_error_not_cached(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(time, "sleep", lambda _: None)
    cache_path = tmp_path / "cache.json"

    def fake_opener(req: Any, timeout: float = 0) -> Any:
        raise urllib.error.URLError("offline")

    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    client = rmt.CrossrefResolverClient(delay=0.0, max_retries=1, cache_path=cache_path, opener=fake_opener)
    items, err = client.search_bibliographic(note)
    client.save_cache()
    assert items is None
    assert "network_error" in err
    assert not cache_path.exists()


# 16
def test_cache_hits_avoid_second_request(tmp_path: Path) -> None:
    cache_path = tmp_path / "cache.json"
    calls = 0

    def fake_opener(req: Any, timeout: float = 0) -> Any:
        nonlocal calls
        calls += 1
        return _FakeResponse({"message": {"items": [_crossref_item()]}})

    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)

    c1 = rmt.CrossrefResolverClient(delay=0.0, cache_path=cache_path, opener=fake_opener)
    items1, _ = c1.search_bibliographic(note)
    c1.save_cache()
    assert calls == 1 and cache_path.exists() and items1

    c2 = rmt.CrossrefResolverClient(delay=0.0, cache_path=cache_path, opener=fake_opener)
    items2, _ = c2.search_bibliographic(note)
    assert calls == 1
    assert rmt.evaluate_match(note, items2 or []).status == "matched"


# 17
def test_dry_run_never_modifies_files_and_apply_updates_only_matched(tmp_path: Path) -> None:
    # Dry-run через CLI не изменяет файлы
    note_lf = _write_note(tmp_path / "Acton 2001.md", _sample_note_text(), eol="\n")
    raw_before = note_lf.read_bytes()
    orig_opener = rmt.urllib.request.urlopen

    def fake_urlopen(req: Any, timeout: float = 0) -> Any:
        return _FakeResponse({"message": {"items": [_crossref_item()]}})

    rmt.urllib.request.urlopen = fake_urlopen  # type: ignore[assignment]
    try:
        rc = rmt.main(["--note", str(note_lf), "--delay", "0"])
    finally:
        rmt.urllib.request.urlopen = orig_opener  # type: ignore[assignment]
    assert rc == 0
    assert note_lf.read_bytes() == raw_before

    # Apply: заменяет title полностью, добавляет doi и title_verified: true, сохраняет CRLF
    note_crlf = _write_note(
        tmp_path / "Ruyer 2008.md",
        _sample_note_text(
            bib_line="**J. M. Acton.** *J. Fluid Mech.*, 2001, 440, 359 (title omitted; printed as `Treveleyan`).",
            extra_fm="DOI: 10.0000/old\n",
        ),
        eol="\r\n",
    )
    q_crlf = rmt.load_note_query(note_crlf)
    assert rmt.apply_to_note(q_crlf, 'Flow "A" \\ B', "10.1017/S0022112001004700") is True
    updated_bytes = note_crlf.read_bytes()
    assert b"\r\n" in updated_bytes
    updated_text = updated_bytes.decode("utf-8")
    assert 'title: "Flow \\"A\\" \\\\ B"' in updated_text
    assert "Rev. Mod. Phys. 81, 1131" not in updated_text
    assert 'doi: "10.1017/S0022112001004700"' in updated_text
    assert "DOI:" not in updated_text
    assert "title_verified: true" in updated_text
    assert "Treveleyan" in updated_text

    # Повторный вызов идемпотентен
    q_again = rmt.load_note_query(note_crlf)
    assert rmt.apply_to_note(q_again, 'Flow "A" \\ B', "10.1017/S0022112001004700") is False

    # Двухпроходный порядок при doi выше title
    note_reordered = _write_note(
        tmp_path / "Reordered 2001.md",
        "---\nauthor: J. M. Acton\ndoi: \"10.0000/old\"\ntitle: \"Title omitted\"\nstatus: краткая (из контекста)\n---\n\n# H\n",
    )
    q_re = rmt.load_note_query(note_reordered)
    assert rmt.apply_to_note(q_re, "New Title", "10.1017/new") is True
    t_re = note_reordered.read_text(encoding="utf-8")
    assert t_re.index('title: "New Title"') < t_re.index("title_verified: true")

    # Защита расширенной заметки
    note_exp = _write_note(
        tmp_path / "Expanded 2001.md",
        _sample_note_text(status="расширенная"),
    )
    exp_before = note_exp.read_bytes()
    assert rmt.apply_to_note(rmt.load_note_query(note_exp), "New", "10.1017/new") is False
    assert note_exp.read_bytes() == exp_before


# 18
def test_cited_references_removes_prefix_when_present_and_noop_when_absent(tmp_path: Path) -> None:
    cited = _write_note(
        tmp_path / "cited-references.md",
        "| Автор, год | Тема работы | Раздел | Файл заметки |\n"
        "|---|---|---|---|\n"
        "| A, 2001 | [без заглавия] обзор течения | 1 | [[Note A 2001]] |\n"
        "| B, 2002 | [без заглавия] – капиллярный распад | 1 | [[Note B 2002|B 2002]] |\n"
        "| C, 2003 | [без заглавия]: тонкие плёнки \\| обзор | 1 | [[Note C 2003]] |\n"
        "| D, 2004 | без префикса | 2 | [[Note D 2004]] |\n",
        eol="\r\n",
    )
    assert rmt.remove_no_title_prefix_in_cited(cited, "Note A 2001") is True
    assert rmt.remove_no_title_prefix_in_cited(cited, "Note B 2002") is True
    assert rmt.remove_no_title_prefix_in_cited(cited, "Note C 2003") is True
    raw_after = cited.read_bytes()
    assert rmt.remove_no_title_prefix_in_cited(cited, "Note D 2004") is False
    assert cited.read_bytes() == raw_after
    assert b"\r\n" in raw_after
    text = raw_after.decode("utf-8")
    assert "| A, 2001 | обзор течения | 1 | [[Note A 2001]] |" in text
    assert "| B, 2002 | капиллярный распад | 1 | [[Note B 2002|B 2002]] |" in text
    assert "| C, 2003 | тонкие плёнки \\| обзор | 1 | [[Note C 2003]] |" in text
    assert "| D, 2004 | без префикса | 2 | [[Note D 2004]] |" in text


# 19
def test_parse_h1_bib_line_templates_md_format(tmp_path: Path) -> None:
    en_note = _write_note(
        tmp_path / "TplEn 2015.md",
        _sample_note_text(
            author="A. Author",
            year="2015",
            bib_line=(
                "**Note:** *italic warning before bib line.*\n\n"
                "**A. Author.** Title omitted in citing bibliography. *J. Fluid Mech.*, 2015, 770, 123."
            ),
        ),
    )
    ru_note = _write_note(
        tmp_path / "TplRu 2020.md",
        _sample_note_text(
            author="И. И. Иванов",
            year="2020",
            journal='"ЖТФ"',
            bib_line="**И. И. Иванов.** Заглавие опущено. *ЖТФ*, 2020, 90 (3), pp. 359--374.",
        ),
    )
    qe = rmt.load_note_query(en_note)
    qr = rmt.load_note_query(ru_note)
    assert (qe.first_author_norm, qe.year, qe.volume, qe.first_page) == ("author", "2015", "770", "123")
    assert (qr.first_author_norm, qr.year, qr.volume, qr.first_page) == ("иванов", "2020", "90", "359")


# 20
def test_ignores_non_article_crossref_types_and_malformed_payload(tmp_path: Path) -> None:
    p = _write_note(tmp_path / "Acton 2001.md", _sample_note_text())
    note = rmt.load_note_query(p)
    items = [
        _crossref_item(doi="10.1017/issue", item_type="journal-issue", title="Issue 440"),
        _crossref_item(doi="10.1017/comp", item_type="component", title="Dataset"),
        {"title": ["Broken"], "DOI": "10.1017/bad", "author": [None], "volume": "440", "page": "359"},
        _crossref_item(doi="10.1017/real", item_type="journal-article", title="Real Article"),
    ]
    res = rmt.evaluate_match(note, items)
    assert res.status == "matched"
    assert res.matched_doi == "10.1017/real"

    cache_path = tmp_path / "cache.json"
    _write_note(cache_path, "{}")
    mtime_before = cache_path.stat().st_mtime_ns

    def bad_payload_opener(req: Any, timeout: float = 0) -> Any:
        return _FakeResponse({"message": {"items": None}})

    client = rmt.CrossrefResolverClient(delay=0.0, cache_path=cache_path, opener=bad_payload_opener)
    got_items, err = client.search_bibliographic(note)
    assert got_items is None and "invalid_crossref_payload" in err
    client.save_cache()
    assert cache_path.stat().st_mtime_ns == mtime_before
    assert json.loads(cache_path.read_text(encoding="utf-8")) == {}
