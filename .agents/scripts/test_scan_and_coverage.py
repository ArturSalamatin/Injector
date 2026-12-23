"""Тесты для scan_paper_structure.py и audit_note_coverage.py (TOOL-011)."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import check_note_coverage as anc  # noqa: E402
import extract_structure as sps  # noqa: E402

REPO_ROOT = SCRIPTS_DIR.parent.parent
CRASTER_TXT = (
    REPO_ROOT
    / "vault"
    / "knowledge"
    / "literature"
    / "full text"
    / "Craster and Matar 2009 – dynamics and stability of thin liquid films"
    / "text.txt"
)
CRASTER_NOTE = (
    REPO_ROOT
    / "vault"
    / "knowledge"
    / "literature"
    / "Craster and Matar 2009 – dynamics and stability of thin liquid films.md"
)


def _two_col_line(left: str, right: str, gutter_col: int = 68) -> str:
    return f"{left:<{gutter_col}}     {right}"


def test_single_column_not_split() -> None:
    lines = ["=== стр. 1 ==="]
    for i in range(25):
        lines.append(
            f"Single column paragraph line {i} discussing lubrication theory and stability of thin films."
        )
    lines.append("        x + y = z                                       (1)")
    lines.append("        a + b = c                                       (2)")
    inv = sps.analyze_text("\n".join(lines), source_name="single_col")
    assert inv["meta"]["two_column"] is False
    assert inv["meta"]["doc_ratio"] < 0.25


def test_two_column_right_column_appendix_and_fig() -> None:
    lines = ["=== стр. 1 ==="]
    for i in range(18):
        lines.append(
            _two_col_line(
                f"Left column sentence number {i} with steady film flow.",
                f"Right column sentence number {i} with wave dynamics.",
                gutter_col=60,
            )
        )
    lines.append("=== стр. 2 ===")
    lines.append(
        _two_col_line(
            "Concluding discussion on thin liquid layers here.",
            "APPENDIX A: LETTER TO THE EDITOR (1884)",
            gutter_col=60,
        )
    )
    lines.append(
        _two_col_line(
            "Additional text in left column about wetting.",
            "Here we reproduce the historical derivation.",
            gutter_col=60,
        )
    )
    lines.append(
        _two_col_line(
            "Flow down a vertical plane or an incline (Ref).",
            "FIG. 9. Numerical solutions for film thickness.",
            gutter_col=60,
        )
    )
    for i in range(14):
        lines.append(
            _two_col_line(
                f"More left prose line {i} describing capillary forces.",
                f"More right prose line {i} with Re = 10 and peaks.",
                gutter_col=60,
            )
        )

    inv = sps.analyze_text("\n".join(lines), source_name="two_col_app")
    assert inv["meta"]["two_column"] is True
    app_map = {a["id"]: a for a in inv["appendices"]}
    assert "A" in app_map
    assert app_map["A"]["page"] == 2
    assert app_map["A"]["col"] == "R"
    fig_map = {f["id"]: f for f in inv["figures"]}
    assert "9" in fig_map
    assert fig_map["9"]["page"] == 2
    assert fig_map["9"]["col"] == "R"
    assert fig_map["9"]["is_caption"] is True


def test_two_column_full_width_table_preserved() -> None:
    lines = ["=== стр. 1 ==="]
    for i in range(12):
        lines.append(
            _two_col_line(
                f"Top left prose line {i} introducing physical values.",
                f"Top right prose line {i} explaining scaling laws.",
                gutter_col=62,
            )
        )
    lines.extend(
        [
            "",
            "                 TABLE I. Typical values of physical quantities taken from two vastly differing applications:",
            "                 the flow of lava domes and surfactant spreading with slip estimates of 400– 600 nm.",
            "",
            "                                             Viscosity    Density       Height        Length    Aspect",
            "                 Parameter                    (Pa s)      (kg/ m3)      scale         scale     ratio",
            "",
            "                 Silicic lava                   109         2600        160 m         400 m     0.4",
            "                 Surfactant spreading        10−2 – 102     1000        10−4 cm       10−2 cm   0.01",
            "",
            "",
        ]
    )
    for i in range(12):
        lines.append(
            _two_col_line(
                f"Bottom left prose line {i} discussing Table I data.",
                f"Bottom right prose line {i} introducing inertia.",
                gutter_col=62,
            )
        )

    inv = sps.analyze_text("\n".join(lines), source_name="fw_table")
    assert inv["meta"]["two_column"] is True
    assert len(inv["tables"]) == 1
    t = inv["tables"][0]
    assert t["id"] == "I"
    assert t["col"] == "W"
    assert any("Silicic lava" in r and "160 m" in r and "0.4" in r for r in t["rows"])
    assert "109" in t["numbers"]
    assert "2600" in t["numbers"]


def test_two_column_shifted_page_gutter_table_iii() -> None:
    lines = ["=== стр. 1 ==="]
    # Задаём глобальный зазор около 60-64
    for i in range(30):
        lines.append(
            _two_col_line(
                f"Left standard column line {i} with steady flow.",
                f"Right standard column line {i} with capillary waves.",
                gutter_col=58,
            )
        )
    lines.append("=== стр. 2 ===")
    # На стр. 2 локальный зазор смещён к ~72, имитируя TABLE III с t−1/9
    tbl_rows = [
        ("TABLE III. The power-law scalings expected from the", "associated with the motions of the interface"),
        ("similarity solutions for constant mass flux extrusions", "within the fluid layered system. For thin"),
        ("Early times (a = 1)            t1/2       t1/2     t0", "layer flows, early work showed instability"),
        ("Late times (a = 1)             t7/9       t1/3  t\u22121/9", "and nonlinear solutions confirm the bilayer"),
        ("Early times (a = 0)            t1/8       t1/8  t\u22121/4", "scenario. A review of multilayer instability"),
        ("Late times (a = 0)             t1/3        t0   t\u22121/3", "has been provided by several authors in"),
    ]
    for left, right in tbl_rows:
        lines.append(f"{left:<68}        {right}")
    for i in range(12):
        lines.append(f"{f'Shifted left prose line {i} explaining exponents':<68}        {f'Shifted right prose line {i} discussing inertia'}")

    inv = sps.analyze_text("\n".join(lines), source_name="shifted_table")
    assert inv["meta"]["two_column"] is True
    assert len(inv["tables"]) == 1
    t = inv["tables"][0]
    assert t["id"] == "III"
    assert any("t\u22121/9" in r for r in t["rows"])
    assert any("t7/9" in r for r in t["rows"])
    assert not any("associated with" in r for r in t["rows"])


def test_fig_caption_reassembled_across_blank_gap() -> None:
    lines = ["=== стр. 1 ==="]
    for i in range(25):
        lines.append(
            _two_col_line(
                f"Intro left prose line {i} on Marangoni flows.",
                f"Intro right prose line {i} on soluble species.",
                gutter_col=66,
            )
        )
    lines.append("=== стр. 2 ===")
    # Реальный паттерн FIG. 34: разрывы 8 + 1 + 3 + 1 пустых строк в левой колонке
    lines.append(_two_col_line("FIG. 34. Numerical simulations of surfactant-induced fingering", "right equation preamble line", 66))
    for i in range(8):
        lines.append(_two_col_line("", f"   eq line {i} + rhs                              (121)", 66))
    lines.append(_two_col_line("instabilities for insoluble surfactant. A surface plot of the film", "continuation right text", 66))
    lines.append(_two_col_line("", "second equation block line", 66))
    lines.append(_two_col_line("thickness h(x, y, t) showing the fingering patterns, generated", "more right equations", 66))
    for i in range(3):
        lines.append(_two_col_line("", f"   ct = term {i}                                 (122)", 66))
    lines.append(_two_col_line("with Pes = 104, Cm = 10\u22124 after 100 time units starting from an", "more right text", 66))
    lines.append(_two_col_line("initial localized height covered with surfactant and given a", "more right text", 66))
    lines.append(_two_col_line("", "more right text", 66))
    lines.append(_two_col_line("small initial perturbation. From Warner et al., 2004a.", "more right text", 66))
    lines.append(_two_col_line("", "more right text", 66))
    lines.append(_two_col_line("Next unrelated paragraph discussing another experiment.", "more right text", 66))
    for i in range(10):
        lines.append(_two_col_line(f"Regular prose line {i} in left column.", f"Regular prose line {i} in right column.", 66))

    inv = sps.analyze_text("\n".join(lines), source_name="fig34_gap")
    fig_map = {f["id"]: f for f in inv["figures"]}
    assert "34" in fig_map
    cap = fig_map["34"]["caption"]
    assert "Pes = 104" in cap
    assert "Cm = 10\u22124" in cap
    assert "From Warner et al., 2004a." in cap
    assert "(121)" not in cap
    assert "(122)" not in cap
    assert "Next unrelated paragraph" not in cap


def test_bracket_normalization_cjk_and_eth_thorn() -> None:
    text = (
        "=== стр. 1 ===\n"
        "       hx + wz = 0,                                \u517112\u5172\n"
        "       p = 1/R - hxx,                              \u00f06\u00de\n"
        "       ht + (h^3 p_x)_x = 0,                       ~9!\n"
        "       See Eq. (99) for details.\n"
    )
    inv = sps.analyze_text(text, source_name="brackets")
    assert "12" in inv["equations"]
    assert "6" in inv["equations"]
    assert "9" in inv["equations"]
    assert "99" not in inv["equations"]


def test_glyph_diagnostics_control_pictures_and_glued_exp() -> None:
    text = (
        "=== стр. 1 ===\n"
        "Published in 2009.\n"
        "Parameter \u2434 = 10\u22122 and PUA \ue000 marker.\n"
        "Silicic lava viscosity = 109 Pa s, Pes = 106.\n"
    )
    inv = sps.analyze_text(text, source_name="glyphs")
    g = inv["glyphs"]
    assert g["control_pictures_total"] == 1
    assert g["top_control_pictures"][0]["code"] == "U+2434"
    assert g["pua_count"] == 1
    assert g["unicode_minus"] == 1
    tokens = {x["token"] for x in g["glued_exponents"]}
    assert "109" in tokens
    assert "106" in tokens
    assert "2009" not in tokens


def test_inventory_md_no_em_dash() -> None:
    text = "=== стр. 1 ===\nI. INTRODUCTION \u2014 THIN FILMS\nSome text \u2014 with em-dash.\n"
    inv = sps.analyze_text(text, source_name="emdash \u2014 test")
    md = sps.render_inventory_md(inv)
    assert "\u2014" not in md
    assert "\u2013" in md


def test_audit_missing_table_and_appendix_and_open() -> None:
    raw = (
        "=== стр. 1 ===\n"
        "TABLE I. First table\n"
        "Viscosity 109 Pa s\n\n"
        "TABLE II. Second table\n"
        "Re 10\u22122\n\n"
        "TABLE III. Third table\n"
        "Early times t1/2\n\n"
        "APPENDIX A: FIRST DERIVATION\n"
        "APPENDIX B: SECOND DERIVATION\n"
        "VIII. CONCLUDING REMARKS\n"
        "It is still unclear how a droplet superspreads.\n"
    )
    inv = sps.analyze_text(raw, source_name="audit_struct")
    note = (
        "---\ntitle: test\n---\n\n"
        "## Method\nSee Tables I–II and eq. 109 for context. Appendix B gives details.\n\n"
        "## Results\nSummary without third table or concluding remarks.\n"
    )
    res = anc.audit_note_diff(note, raw, inv)
    # Tables I–II раскрыты диапазоном -> не хватает только TABLE III
    assert [t["id"] for t in res["missing_tables"]] == ["III"]
    assert [a["id"] for a in res["missing_appendices"]] == ["A"]
    assert len(res["missing_open_problems"]) >= 1
    # Ссылка eq. 109 НЕ должна маскировать пропущенное значение 109 из TABLE I
    assert any(x["token"].startswith("109") for x in res["missing_table_numbers"])


def test_audit_bare_eq_list_vs_formula_present() -> None:
    note = (
        "---\ntitle: eqtest\n---\n\n"
        "## Method\n"
        "| Section | Equations | Note |\n"
        "|---|---|---|\n"
        "| Sec. II | eq. 1–eq. 10 | table row |\n\n"
        "Fluid motion is governed by Navier–Stokes (eq. 1, eq. 2):\n"
        "$$\\nabla \\cdot \\mathbf{u} = 0.$$\n\n"
        "A short descriptive paragraph separates the displayed equation from the next subsection.\n"
        "No mathematical symbols appear in this transition line either.\n\n"
        "Boundary-layer equations are listed without formulas (eq. 39–eq. 45).\n"
    )
    inv = {"meta": {"source": "eq", "two_column": False}, "tables": [], "appendices": []}
    res = anc.audit_note_diff(note, "raw", inv)
    assert len(res["bare_eq_refs"]) == 1
    assert "eq. 39" in res["bare_eq_refs"][0]["excerpt"]


def test_audit_reverse_diff_exp_mismatch_and_noise_filter() -> None:
    raw = (
        "=== стр. 1 ===\n"
        "Pes = 106 and Re = 10\u22122 in 2009.\n"
    )
    note = (
        "---\ntitle: revdiff\n---\n\n"
        "## Results\n"
        "In 2009 (eq. 12, VAL-004, М.1–М.3), Pes reaches $10^6$ and Re is $10^{-2}$, "
        "whereas the bogus number 987.65 is absent.\n"
    )
    inv = {"meta": {"source": "rev", "two_column": False}, "tables": [], "appendices": []}
    res = anc.audit_note_diff(note, raw, inv)
    assert [x["token"] for x in res["exp_mismatches"]] == ["10^6"]
    assert [x["token"] for x in res["numbers_not_in_text"]] == ["987.65"]


def test_audit_missing_inventory_fallback_and_rc0(tmp_path: Path) -> None:
    note_p = tmp_path / "Sample 2020 – test.md"
    text_p = tmp_path / "text.txt"
    missing_inv = tmp_path / "does_not_exist.md"
    note_p.write_text("---\ntitle: t\n---\n\n## Results\nNo numbers.\n", encoding="utf-8")
    text_p.write_text("=== стр. 1 ===\nSimple text.\n", encoding="utf-8")

    proc = subprocess.run(
        [
            sys.executable,
            str(SCRIPTS_DIR / "check_note_coverage.py"), "--diff",
            "--note",
            str(note_p),
            "--text",
            str(text_p),
            "--inventory",
            str(missing_inv),
        ],
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    assert proc.returncode == 0
    assert "[INFO_NO_INVENTORY]" in proc.stdout


def test_audit_cyrillic_short_note_no_tables(tmp_path: Path) -> None:
    note_p = tmp_path / "Иванов 2021 – тест.md"
    text_p = tmp_path / "text.txt"
    note_p.write_text(
        "---\ntitle: тест\n---\n\n## Задача\nРассматривается тонкая плёнка.\n\n## Результаты\nКачественное описание.\n",
        encoding="utf-8",
    )
    text_p.write_text("=== стр. 1 ===\nТонкая плёнка на внутренней поверхности цилиндра.\n", encoding="utf-8")

    proc = subprocess.run(
        [
            sys.executable,
            str(SCRIPTS_DIR / "check_note_coverage.py"), "--diff",
            "--note",
            str(note_p),
            "--text",
            str(text_p),
        ],
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    assert proc.returncode == 0
    assert "предупреждений=0" in proc.stdout


def test_cli_missing_input_returns_rc2(tmp_path: Path) -> None:
    p1 = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "extract_structure.py"), "--text", str(tmp_path / "no.txt")],
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    assert p1.returncode == 2
    p2 = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_note_coverage.py"), "--diff", "--note", str(tmp_path / "no.md")],
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    assert p2.returncode == 2


@pytest.mark.skipif(not CRASTER_TXT.exists(), reason="Craster and Matar 2009 text.txt отсутствует")
def test_live_craster_2009_structure() -> None:
    raw = CRASTER_TXT.read_text(encoding="utf-8-sig")
    inv = sps.analyze_text(raw, source_name="Craster and Matar 2009", page_offset=1130)
    assert inv["meta"]["two_column"] is True
    assert inv["meta"]["total_pages"] == 68
    tbl_map = {t["id"]: t for t in inv["tables"]}
    assert {"I", "II", "III"}.issubset(tbl_map.keys())
    assert any("Silicic lava" in r for r in tbl_map["I"]["rows"])
    assert any("t\u22121/9" in r for r in tbl_map["III"]["rows"])

    app_ids = {a["id"] for a in inv["appendices"]}
    assert {"A", "B", "C"}.issubset(app_ids)
    assert any("CONCLUDING REMARKS" in c["text"].upper() for c in inv["concluding"])
    open_joined = " ".join(o["text"].lower() for o in inv["open_problems"])
    assert "superspread" in open_joined
    assert "star burst" in open_joined

    fig_map = {f["id"]: f for f in inv["figures"]}
    for fid in ("9", "20", "25", "27", "32", "34", "35"):
        assert fid in fig_map
        assert fig_map[fid]["is_caption"] is True
    assert "Pes = 104" in fig_map["34"]["caption"]
    assert "Cm = 10\u22124" in fig_map["34"]["caption"]

    assert any("trefethen" in p["text"].lower() for p in inv["params"])
    assert any("not be confused" in lm["text"].lower() for lm in inv["limits"])
    assert inv["references_marker"] is not None
    assert inv["references_marker"]["page"] == 59
    assert inv["glyphs"]["control_pictures_total"] > 0

    if CRASTER_NOTE.exists():
        note_txt = CRASTER_NOTE.read_text(encoding="utf-8-sig")
        cov = anc.audit_note_diff(note_txt, raw, inv)
        assert [a["id"] for a in cov["missing_appendices"]] == ["A"]
        assert len(cov["exp_mismatches"]) >= 1
