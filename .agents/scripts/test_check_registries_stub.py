#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Регрессионные unit/integration-тесты проверки заглушек STUB_RE в check_registries.py (TOOL-005)."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

import pytest

SCRIPTS_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPTS_DIR.parent.parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import check_registries as cr  # noqa: E402


def _has_stub(text: str) -> bool:
    return bool(cr.STUB_RE.search(text) or cr.STUB_XXX_RE.search(cr._mask_latex_math(text)))


def _make_expanded_note(
    note_dir: Path,
    body_snippet: str,
    *,
    filename: str = "Demo 2020 – test film stability.md",
    extra_after_refs: str = "",
) -> Path:
    note_path = note_dir / filename
    content = (
        "---\n"
        "author: Alice Demo\n"
        "year: 2020\n"
        "title: Thin liquid film stability with evaporation and capillary forces\n"
        "tags: [literature, stability]\n"
        "date: 2026-12-19\n"
        "status: расширенная\n"
        "read: full\n"
        "topic: stability\n"
        "journal: Journal of Fluid Mechanics\n"
        "---\n\n"
        "## Problem\n"
        "The authors study the linear and nonlinear stability of a thin liquid film on a substrate.\n\n"
        "## Method\n"
        f"Long-wave reduction yields the governing equation (eq. 10): {body_snippet}\n\n"
        "## Results\n"
        "Dimensionless breakup time scales nonlinearly with initial film thickness and Hamaker constant.\n\n"
        "## Remarks\n"
        "The derivation assumes small free-surface slopes and negligible vapor recoil throughout.\n\n"
        "## Relevance to Project\n"
        "Направление 2: уточняет – структуру обобщённого тонкоплёночного уравнения с капиллярным членом.\n"
        f"{extra_after_refs}"
    )
    note_path.write_text(content, encoding="utf-8")
    return note_path


@pytest.mark.parametrize(
    "snippet",
    [
        r"Term $h_{xxx}$ appears in eq. 10.",
        r"$$H_{XXX} + \Phi_H H_X = 0$$",
        "$$\nH_{XXX}\n+ \\Phi_H H_X = 0\n$$",
        r"Third derivative $\phi_{xxx}$ and velocity $u_{xxx}$.",
        r"Inline \(\phi_{xxx}\) and display \[H_{XXX}\].",
        r"Adjacent $a$$h_{xxx}$ and \\$H_{XXX}$.",
        r"Concat X$h_{xxx}$XX stays separated.",
        r"Escaped inside math $a + \$5 + h_{xxx}$.",
        r"Escaped inside display $$a + \$5 + H_{XXX}$$.",
        r"Nested dollar inside display $$a = \text{$h_{xxx}$}$$.",
        "Wrapped inline $h_{xxx}\n+ \\Pi_h h_x$.",
        r"Unclosed $$ followed by $h_{xxx}$ is fine.",
        r"Line break \\($h_{xxx}$) masked cleanly.",
        "```$``` inline triple-backtick\n$h_{xxx}$",
        (
            r"$$3\mu h_t + \frac{3\mu K_g}{\rho}\left[p_0 \exp\left\{-\frac{V_L}{RT}"
            r"(\gamma_f h_{xx} + \Pi)\right\} - p_v\right] + "
            r"\left[h^3\left\{\gamma_f h_{xxx} + \Pi_h h_x\right\}\right]_x = 0.$$"
        ),
        (
            r"$$H_T + C_1 \exp\left[C_2\left(\mathrm{sgn}(S^{\mathrm{LW}}) H_{XX} + \Phi\right)\right]"
            r" - C_1 R_1 + \left[H^3\left(H_{XXX} + \mathrm{sgn}(S^{\mathrm{LW}})\Phi_H H_X\right)\right]_X = 0$$"
        ),
    ],
)
def test_stub_negative_math_expressions(snippet: str) -> None:
    assert _has_stub(snippet) is False


@pytest.mark.parametrize(
    "snippet",
    [
        "TODO: fill equation.",
        "TBD value.",
        "FIXME later.",
        "Placeholder XXX here.",
        "Lowercase xxx in prose.",
        "[XXX]",
        "TODO/XXX",
        r"In math $\text{TODO}$ is still caught.",
        r"In math $\mathrm{TBD}$ is still caught.",
        r"In display $$x = \text{FIXME}$$ caught.",
        r"Prices \$100 ... XXX ... \$200 caught.",
        r"Unescaped $5. XXX is $10.",
        r"Unescaped $5. XXX is $h_{xxx}$.",
        "Price is $5 and XXX is ($10).",
        "[link $5](url) XXX [$10](url2)",
        r"Unclosed $$ bar XXX",
        "Unclosed $5\n\nNext para XXX.",
        r"Unclosed \[ H_{XXX} XXX",
        r"Unclosed \( h_{xxx} XXX",
        "Code `$` then XXX then `$`.",
        "Code `XXX` still caught.",
        "```bash\necho $HOME\n```\nXXX here.",
        "~~~bash\necho $HOME\n~~~\nXXX here.",
        "```python\n# XXX: fill\n```",
        r"Line break \\[2pt] XXX \]",
        r"Line break \\( XXX \)",
        "Multiline $$\nH_{XXX}\n$$\nProse XXX.",
        "Multiline $$H_{XXX}$$\nProse xxx.",
        "Boilerplate [...] text.",
        "Boilerplate ( ... ) text.",
        "Introductory sentence: context of the study",
        "Вводное предложение: направленность работы",
    ],
)
def test_stub_positive_prose_and_math_todo(snippet: str) -> None:
    assert _has_stub(snippet) is True


def test_mask_latex_math_preserves_newlines_and_code() -> None:
    raw = "A\n$$\nH_{XXX}\n$$\nB `echo $HOME` XXX"
    masked = cr._mask_latex_math(raw)
    assert masked.count("\n") == raw.count("\n")
    assert "H_{XXX}" not in masked
    assert "`echo $HOME`" in masked
    assert "XXX" in masked


def test_mask_latex_math_adjacent_concat_guard() -> None:
    assert cr._mask_latex_math("X$h_{xxx}$XX") == "X XX"
    assert cr._mask_latex_math("X$$H_{XXX}$$XX") == "X XX"


@pytest.mark.parametrize(
    "body_snippet",
    [
        r"$h_{xxx} + \Pi_h h_x = 0$",
        "$$\nH_{XXX} + \\Phi_H H_X = 0\n$$",
        r"$\phi_{xxx}$ and \[u_{xxx}\]",
        r"$$h_{xxx} + \gamma_f H_{XXX}$$",
    ],
)
def test_validate_note_completeness_negative_clean(tmp_path: Path, body_snippet: str) -> None:
    cfg = cr.load_literature_config(REPO_ROOT)
    note_path = _make_expanded_note(tmp_path, body_snippet)
    errors, _ = cr.validate_note_completeness(note_path, cfg, is_expanded=True)
    assert errors == []


@pytest.mark.parametrize(
    ("body_snippet", "expected_token"),
    [
        (r"$h_{xxx}$ and TODO: finish", "TODO"),
        (r"$h_{xxx}$ and XXX placeholder", "XXX"),
        (r"$h_{xxx}$ and lowercase xxx marker", "xxx"),
        (r"$h_{xxx}$ and [XXX]", "XXX"),
        (r"$\text{TODO}$ and $H_{XXX}$", "TODO"),
        ("Prices \\$100 ... XXX ... \\$200 and $h_{xxx}$", "XXX"),
        ("$$\nH_{XXX}\n$$\nNext line TBD.", "TBD"),
    ],
)
def test_validate_note_completeness_positive_stub(
    tmp_path: Path,
    body_snippet: str,
    expected_token: str,
) -> None:
    cfg = cr.load_literature_config(REPO_ROOT)
    note_path = _make_expanded_note(tmp_path, body_snippet)
    errors, _ = cr.validate_note_completeness(note_path, cfg, is_expanded=True)
    stub_errors = [e for e in errors if "[STUB_DETECTED]" in e]
    assert len(stub_errors) == 1
    assert f"('{expected_token}')" in stub_errors[0]


def test_validate_note_completeness_bib_section_ignored(tmp_path: Path) -> None:
    cfg = cr.load_literature_config(REPO_ROOT)
    note_path = _make_expanded_note(
        tmp_path,
        r"$h_{xxx}$",
        extra_after_refs="\n## References\n\nPlaceholder XXX after References split.\n",
    )
    errors, _ = cr.validate_note_completeness(note_path, cfg, is_expanded=True)
    assert errors == []


def test_cli_note_mode_h_xxx(tmp_path: Path) -> None:
    lit_dir = tmp_path / "vault" / "knowledge" / "literature"
    lit_dir.mkdir(parents=True)
    bib_dir = tmp_path / "biblio"
    bib_dir.mkdir()
    (bib_dir / "external.bib").write_text(
        "@article{Demo2020,\n  author = {Demo, Alice},\n  year = {2020},\n  title = {Thin film}\n}\n",
        encoding="utf-8",
    )
    note_stem = "Demo 2020 – test film stability"
    _make_expanded_note(lit_dir, r"$$H_{XXX} + h_{xxx} = 0$$", filename=f"{note_stem}.md")
    (lit_dir / "index-literature.md").write_text(
        f"# Index\n\n| Note |\n|---|\n| [[{note_stem}]] |\n",
        encoding="utf-8",
    )
    (lit_dir / "cited-references.md").write_text("# Cited\n", encoding="utf-8")

    ok_res = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py"), "--root", str(tmp_path), "--note", note_stem],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert ok_res.returncode == 0, ok_res.stdout + ok_res.stderr
    assert "[STUB_DETECTED]" not in ok_res.stdout

    _make_expanded_note(lit_dir, r"$$H_{XXX}$$ and XXX placeholder", filename=f"{note_stem}.md")
    fail_res = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "check_registries.py"), "--root", str(tmp_path), "--note", note_stem],
        capture_output=True,
        text=True,
        encoding="utf-8",
        check=False,
    )
    assert fail_res.returncode == 1
    assert "[STUB_DETECTED]" in fail_res.stdout
