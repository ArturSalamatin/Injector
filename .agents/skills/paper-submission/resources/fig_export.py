#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Standard multi-format figure export utility for paper submissions.

Generates reproducible scientific figures in publication-ready formats:
  - PDF: vector graphics with embedded Type 42 TrueType fonts;
  - EPS: Encapsulated PostScript Level 3 with font embedding and pdftops fallback;
  - EMF: enhanced vector format for Microsoft Word/Office via Inkscape (text as paths);
  - PNG: high-resolution raster (default 600 DPI, lossless compression);
  - SVG: scalable vector graphics with text elements.

Typography rule: only en-dash '–' (U+2013) in comments and annotations.
"""
from pathlib import Path
import os
import shutil
import subprocess
import sys
from typing import Iterable, Optional

import matplotlib as mpl
import matplotlib.pyplot as plt

# -----------------------------------------------------------------------------
# Dimensional Constants
# -----------------------------------------------------------------------------
MM = 1.0 / 25.4  # Conversion factor: millimeters to inches

# Standard journal column widths (in millimeters)
WIDTH_1COL_MM = 85.0   # Single column (AIP, Elsevier, ACS)
WIDTH_1_5COL_MM = 120.0 # 1.5 column / intermediate
WIDTH_2COL_MM = 170.0   # Full page width / double column


def setup_publish_theme(
    font_size: int = 11,
    font_family: str = "serif",
    serif_fonts: Optional[Iterable[str]] = None,
) -> None:
    """Configure matplotlib rcParams for publication-quality output."""
    if serif_fonts is None:
        serif_fonts = [
            "Times New Roman",
            "Liberation Serif",
            "STIX Two Text",
            "DejaVu Serif",
        ]

    mpl.rcParams.update({
        "font.family": font_family,
        "font.serif": list(serif_fonts),
        "mathtext.fontset": "stix",
        "font.size": font_size,
        "axes.titlesize": font_size,
        "axes.labelsize": font_size,
        "xtick.labelsize": font_size - 1,
        "ytick.labelsize": font_size - 1,
        "legend.fontsize": font_size - 1,
        "figure.titlesize": font_size + 1,
        "pdf.fonttype": 42,
        "ps.fonttype": 42,
        "svg.fonttype": "none",
        "figure.autolayout": False,
    })


def find_inkscape() -> Optional[str]:
    """Locate Inkscape CLI executable across Windows, Linux, and macOS."""
    found = shutil.which("inkscape")
    if found:
        return found

    # Standard Windows install locations
    windows_candidates = [
        "C:/Program Files/Inkscape/bin/inkscape.com",
        "C:/Program Files/Inkscape/bin/inkscape.exe",
        "C:/Program Files (x86)/Inkscape/bin/inkscape.com",
        "C:/Program Files (x86)/Inkscape/bin/inkscape.exe",
        os.path.expandvars(r"%LOCALAPPDATA%\Programs\Inkscape\bin\inkscape.com"),
    ]
    for cand in windows_candidates:
        if cand and Path(cand).is_file():
            return cand
    return None


def save_multiformat(
    fig: mpl.figure.Figure,
    name: str,
    out_dir: Optional[Path] = None,
    dpi: int = 600,
    formats: Iterable[str] = ("pdf", "eps", "png", "emf", "svg"),
    close: bool = False,
) -> dict:
    """Export a matplotlib figure into multiple standardized formats.

    Args:
        fig: Matplotlib Figure instance.
        name: Base file name without extension (e.g. 'Fig1' or 'Figure1').
        out_dir: Target directory. If None, resolves to parent directory if
                 called from a 'src/' folder, otherwise the script's directory.
        dpi: DPI resolution for raster formats (PNG).
        formats: Collection of formats to export ('pdf', 'eps', 'png', 'emf', 'svg').
        close: Whether to close the figure after exporting.

    Returns:
        Dictionary mapping format extension to Path of the saved file.
    """
    if out_dir is None:
        # Determine calling directory
        cwd = Path.cwd()
        if cwd.name == "src":
            out_dir = cwd.parent
        else:
            out_dir = cwd
    else:
        out_dir = Path(out_dir).resolve()

    out_dir.mkdir(parents=True, exist_ok=True)
    fmt_set = {f.lower().lstrip(".") for f in formats}
    saved = {}

    pdf_path = out_dir / f"{name}.pdf"
    eps_path = out_dir / f"{name}.eps"
    png_path = out_dir / f"{name}.png"
    svg_path = out_dir / f"{name}.svg"
    emf_path = out_dir / f"{name}.emf"

    # 1. PDF export (primary vector format)
    if "pdf" in fmt_set:
        fig.savefig(pdf_path)
        saved["pdf"] = pdf_path
        print(f"  [PDF] {pdf_path.name} ({pdf_path.stat().st_size:,} bytes)")

    # 2. EPS export (Level 3 Encapsulated PostScript)
    if "eps" in fmt_set:
        try:
            fig.savefig(eps_path)
            saved["eps"] = eps_path
            print(f"  [EPS] {eps_path.name} ({eps_path.stat().st_size:,} bytes, matplotlib)")
        except Exception as exc:
            # Fallback to pdftops if PDF exists
            pdftops = shutil.which("pdftops")
            if pdftops and pdf_path.is_file():
                subprocess.run(
                    [pdftops, "-eps", str(pdf_path), str(eps_path)],
                    check=True,
                    timeout=180,
                )
                saved["eps"] = eps_path
                print(f"  [EPS] {eps_path.name} ({eps_path.stat().st_size:,} bytes, pdftops fallback)")
            else:
                print(f"  [WARNING] EPS export failed: {exc}", file=sys.stderr)

    # 3. SVG export
    if "svg" in fmt_set:
        fig.savefig(svg_path)
        saved["svg"] = svg_path
        print(f"  [SVG] {svg_path.name} ({svg_path.stat().st_size:,} bytes)")

    # 4. PNG export (high-resolution raster)
    if "png" in fmt_set:
        fig.savefig(png_path, dpi=dpi)
        saved["png"] = png_path
        try:
            from PIL import Image
            with Image.open(png_path) as im:
                print(f"  [PNG] {png_path.name} ({im.size[0]}x{im.size[1]} px at {dpi} DPI, {png_path.stat().st_size:,} bytes)")
        except ImportError:
            print(f"  [PNG] {png_path.name} ({png_path.stat().st_size:,} bytes)")

    # 5. EMF export (vector via Inkscape with fonts rendered as paths)
    if "emf" in fmt_set:
        ink = find_inkscape()
        if ink:
            tmp_svg = out_dir / f"_{name}_paths_tmp.svg"
            try:
                with mpl.rc_context({"svg.fonttype": "path"}):
                    fig.savefig(tmp_svg)
                subprocess.run(
                    [ink, str(tmp_svg), "--export-type=emf", f"--export-filename={emf_path}"],
                    check=True,
                    timeout=180,
                    capture_output=True,
                )
                if emf_path.is_file() and emf_path.stat().st_size > 0:
                    saved["emf"] = emf_path
                    print(f"  [EMF] {emf_path.name} ({emf_path.stat().st_size:,} bytes, Inkscape)")
            except Exception as exc:
                print(f"  [WARNING] EMF export failed via Inkscape: {exc}", file=sys.stderr)
            finally:
                tmp_svg.unlink(missing_ok=True)
        else:
            print("  [NOTE] Inkscape not found; skipped EMF export.")

    if close:
        plt.close(fig)

    return saved
