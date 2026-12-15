#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Starter template for reproducible paper figures.

Usage:
    python Figs/src/plot_fig1.py

Outputs are saved automatically into Figs/ in multiple formats (PDF, EPS, PNG, EMF, SVG).
Typography rule: only en-dash '–' (U+2013) in comments and annotations.
Graphical standard:
- Monochrome black lines (color='black'), differentiated by linestyle ('-', '--', '-.').
- Axis format: $<variable>$, <unit> (dimensionless: '–' U+2013). No verbal words on axes.
- Non-negative physical quantities start at zero (xlim/ylim).
- No in-plot legend: line styles, markers, and curves are described in LaTeX caption.
- Mirrored Latin panel labels: (a) at x=0.04, (b) at x=0.96 (ha='right').
- Clean white background without shading.
"""
from pathlib import Path
import matplotlib.pyplot as plt
import numpy as np

# Import multi-format export utility from local directory or skill resources
try:
    from fig_export import (
        MM,
        WIDTH_1COL_MM,
        WIDTH_1_5COL_MM,
        WIDTH_2COL_MM,
        save_multiformat,
        setup_publish_theme,
    )
except ImportError:
    import sys
    sys.path.append(str(Path(__file__).resolve().parent))
    from fig_export import (
        MM,
        WIDTH_1COL_MM,
        WIDTH_1_5COL_MM,
        WIDTH_2COL_MM,
        save_multiformat,
        setup_publish_theme,
    )

NAME = "Fig1_example"


def main():
    setup_publish_theme(font_size=10)

    # Standard single-column width (85 mm) with 4:3 aspect ratio
    fig_width = WIDTH_1COL_MM * MM
    fig_height = fig_width * 0.75
    fig, ax = plt.subplots(figsize=(fig_width, fig_height))

    # Example data: monochrome curves differentiated by linestyle
    x = np.linspace(0.0, 1.0, 200)
    y1 = np.sqrt(x)
    y2 = x**2

    # Black lines only; linestyles: '-' solid, '--' dashed, '-.' dash-dot
    ax.plot(x, y1, linestyle="-", color="black", lw=1.2)
    ax.plot(x, y2, linestyle="--", color="black", lw=1.2)

    # Characteristic marker: exactly one marker per pair/family at key point
    idx_cross = 100
    ax.plot(x[idx_cross], y1[idx_cross], marker="o", markersize=4.5, color="black")

    # Axes start from zero for non-negative quantities
    ax.set_xlim(0.0, 1.0)
    ax.set_ylim(0.0, 1.0)

    # Axis labels: $<variable>$, <unit> (dimensionless unit: '–')
    ax.set_xlabel(r"$\tau$, –")
    ax.set_ylabel(r"$A(\tau)$, –")

    # Lowercase Latin panel label
    ax.text(0.04, 0.92, "(a)", transform=ax.transAxes, fontsize=11, fontweight="bold")

    fig.tight_layout(pad=0.5)

    # Export to Figs/
    out_dir = Path(__file__).resolve().parent.parent
    save_multiformat(fig, NAME, out_dir=out_dir, dpi=600, formats=("pdf", "eps", "png", "emf", "svg"))


if __name__ == "__main__":
    main()
