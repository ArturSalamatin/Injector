# -*- coding: utf-8 -*-
"""Автономный регрессионный тест скриптов и навыков TOOL-005."""
from __future__ import annotations

import re
import shutil
import subprocess
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = Path(__file__).resolve().parents[4]
SCRIPTS_DIR = ROOT / ".agents" / "scripts"
sys.path.insert(0, str(SCRIPTS_DIR))

from extract_text import detect_ocr_warnings  # noqa: E402
from extract_structure import build_structure  # noqa: E402
from check_note_coverage import audit_note  # noqa: E402

SKILL_FILES = [
    ROOT / ".agents/skills/review-paper/SKILL.md",
    ROOT / ".agents/skills/review-paper/references/checklists.md",
    ROOT / ".agents/skills/review-paper/references/templates.md",
    ROOT / ".agents/skills/review-after/SKILL.md",
    ROOT / ".agents/skills/review-after/references/checklists.md",
]
FORBIDDEN_RE = re.compile(
    r"(?:D_\{eff\}|\bk_f\b|изотерм(?:а|ы|е|у|ой|ами|ах)?\b|кинет|свободной\s+фракц|porous\s+bed|smith2020)",
    re.IGNORECASE,
)


def test_ocr_detection() -> None:
    ft = ROOT / "vault/knowledge/literature/full text"
    expected_warn = {
        "Beggs Brill 1973 – наклон трубы изменяет долю жидкости и градиент давления": True,
        "Colebrook 1939 – turbulent flow transition between smooth and rough pipe laws": True,
        "Colebrook White 1937 – experiments with fluid-friction in roughened pipes": True,
        "Schulkes Rinde Utvik 1999 – pipe flow with radial inflow": True,
        "Gumenyuk 2024 – постановка по усреднению PVT на многопластовых скважинах": False,
        "Haaland 1983 – explicit formulas for friction factor in turbulent pipe flow": False,
    }
    for name, should_warn in expected_warn.items():
        d = ft / name
        meta = (d / "meta.txt").read_text(encoding="utf-8-sig")
        raw_info = meta.split("pdfinfo:", 1)[1] if "pdfinfo:" in meta else meta
        text = (d / "text.txt").read_text(encoding="utf-8-sig")
        pages = re.split(r"(?m)^=== стр\. \d+ ===\s*$", text)[1:]
        warns = detect_ocr_warnings(pages, raw_info)
        assert bool(warns) == should_warn, f"OCR mismatch for {name}: got {warns}"
    print("[PASS] test_ocr_detection (4/4 OCR flagged, 2/2 clean silent)")


def test_structure_schulkes() -> None:
    d = ROOT / "vault/knowledge/literature/full text/Schulkes Rinde Utvik 1999 – pipe flow with radial inflow"
    s = build_structure(d)
    assert s["has_appendix"] is True and s["appendix_pages"] == [6], f"Appendix mismatch: {s['appendix_pages']}"
    assert {"1", "2", "3"} <= {t["id"] for t in s["tables"]}, f"Tables miss: {s['tables']}"
    assert {"1", "2", "3", "4", "5"} <= {f["id"] for f in s["figures"]}, f"Figures miss: {s['figures']}"
    assert 5 in s["references_pages"] and s["references_count_est"] >= 5, f"Refs miss: {s['references_pages']} / {s['references_count_est']}"
    assert len(s["suspect_pages"]) >= 3, f"Too few suspect_pages: {s['suspect_pages']}"
    print(f"[PASS] test_structure_schulkes (eq={len(s['equations'])}, tab={len(s['tables'])}, fig={len(s['figures'])}, suspect={len(s['suspect_pages'])})")


def test_synthetic_coverage_defects() -> None:
    tmp_root = ROOT / "_work" / "tool005_synthetic"
    try:
        shutil.rmtree(tmp_root, ignore_errors=True)
        lit = tmp_root / "vault/knowledge/literature"
        ft = lit / "full text/Dummy 2025 – test"
        ft.mkdir(parents=True)
        (tmp_root / "biblio").mkdir(parents=True)
        (tmp_root / "vault/knowledge").mkdir(parents=True, exist_ok=True)
        (tmp_root / "biblio/external.bib").write_text("@article{Dummy2025,\n  author={Dummy},\n  year={2025}\n}\n", encoding="utf-8")
        (tmp_root / "vault/knowledge/glossary.md").write_text("# Glossary\n", encoding="utf-8")
        (ft / "meta.txt").write_text("total_pages: 5\n", encoding="utf-8")
        (ft / "text.txt").write_text(
            "=== стр. 1 ===\n1. Introduction\n=== стр. 2 ===\nTable 1 Data summary\nFig. 2 Curve\nFig. 3 Plot\n"
            "x = y + 1 (1.1)\n=== стр. 5 ===\nAppendix A Derivation\n",
            encoding="utf-8",
        )
        note = lit / "Dummy 2025 – test.md"
        note.write_text(
            "---\nbibkey: Dummy2025\nauthor: Dummy A.\nyear: 2025\ntitle: Test\nread: 1–3 of 5\n---\n\n"
            "## Problem\nTest\n## Method\nTest\n## Results\nAs shown in Fig. 2 the value is 12.5 m.\n"
            "See Table 99 for reference. Excellent paper with good agreement.\n"
            "## Remarks\nNone\n## Relevance to Project\n"
            "- Направление 1: уточняет – ставит под вопрос – тест.\n",
            encoding="utf-8",
        )
        res = audit_note(tmp_root, note, strict=True, project_scan=False)
        codes = {f["code"] for f in res["findings"]}
        expected = {
            "UNCOVERED_EQ",
            "UNCOVERED_TABLE",
            "UNCOVERED_FIG",
            "UNCOVERED_APPENDIX",
            "PHANTOM_TABLE",
            "READ_PAGES_MISMATCH",
            "FIG_NUMBER_UNMARKED",
            "FLUFF_PHRASE",
            "DOUBLE_VERB_ANCHOR",
            "GLOSSARY_MISSING",
        }
        missing = expected - codes
        assert not missing, f"Missed defect codes: {missing}; got {codes}"
        assert res["errors"] >= 6, f"Expected strict errors, got {res['errors']}"
        print(f"[PASS] test_synthetic_coverage_defects (caught all {len(expected)} codes)")
    finally:
        shutil.rmtree(tmp_root, ignore_errors=True)


def test_skill_files_hygiene() -> None:
    for p in SKILL_FILES:
        txt = p.read_text(encoding="utf-8-sig")
        assert "\u2014" not in txt, f"Found U+2014 in {p}"
        m = FORBIDDEN_RE.search(txt)
        assert not m, f"Found stale term '{m.group(0)}' in {p}"
    print("[PASS] test_skill_files_hygiene (0 U+2014, 0 stale domain terms)")


def test_existing_notes_backward_compat() -> None:
    for cmd in (
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py")],
        [sys.executable, str(SCRIPTS_DIR / "validate_paper_match.py"), "--all"],
        [sys.executable, str(SCRIPTS_DIR / "check_note_coverage.py"), "--all"],
    ):
        proc = subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, encoding="utf-8", errors="replace")
        assert proc.returncode == 0, f"Command failed ({proc.returncode}): {cmd}\n{proc.stdout}\n{proc.stderr}"
    print("[PASS] test_existing_notes_backward_compat (all 3 validators rc=0)")


def test_py_compile() -> None:
    targets = [
        SCRIPTS_DIR / "extract_text.py",
        SCRIPTS_DIR / "extract_structure.py",
        SCRIPTS_DIR / "check_note_coverage.py",
    ]
    proc = subprocess.run([sys.executable, "-m", "py_compile", *map(str, targets)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stderr
    print("[PASS] test_py_compile")


def main() -> int:
    test_py_compile()
    test_ocr_detection()
    test_structure_schulkes()
    test_synthetic_coverage_defects()
    test_skill_files_hygiene()
    test_existing_notes_backward_compat()
    print("\nALL TOOL-005 CHECKS PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
