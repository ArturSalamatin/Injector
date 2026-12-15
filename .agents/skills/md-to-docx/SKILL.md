---
name: md-to-docx
description: >-
  Сборка документов Microsoft Word (.docx) из Markdown-файлов (.md) в соответствии с
  авторскими типографическими требованиями и научным стандартом оформления (Times New Roman 14 pt,
  интервал 1.5, абзацный зачин через \t, без отбивок, таблицы без заливки, прямой текст подписей,
  математические минусы и регистровые индексы). Используется по запросу пользователя («собери docx»,
  «сделай word-файл», /docx).
---

# Skill: md-to-docx (Markdown to Word Converter)

Automated toolchain to compile clean, publication-grade Microsoft Word (`.docx`) documents from Markdown (`.md`) sources adhering strictly to the author's academic and monograph typographic standard.

---

## 1. Quick Start / CLI Invocation

The converter script is located in `scripts/md_to_docx.py`:

```bash
# Standard compilation (creates <input>.docx in the same directory):
python .agents/skills/md-to-docx/scripts/md_to_docx.py path/to/document.md

# Explicit output target:
python .agents/skills/md-to-docx/scripts/md_to_docx.py path/to/document.md -o path/to/output.docx
```

---

## 2. Invariant Typographical Rules

Every generated document must strictly enforce these twelve rules:

1. **Uniform Font Family:** Times New Roman across all elements (body, titles, headings, tables, captions, footers).
2. **Uniform Font Size:** Strictly 14 pt everywhere (`run.font.size = Pt(14)`). No smaller or larger fonts.
3. **Line Spacing:** Strictly 1.5 lines throughout the entire document (`paragraph_format.line_spacing = 1.5`).
4. **Zero Extra Spacing:** `space_before = Pt(0)` and `space_after = Pt(0)` everywhere. **No extra spacing** between paragraphs, before/after headings, tables, or figures.
5. **Paragraph Indent:** Body paragraphs begin strictly with a horizontal tab character (`\t`, `U+0009`), with `first_line_indent = Cm(0)`.
6. **Alignment:** Body paragraphs are justified (`WD_ALIGN_PARAGRAPH.JUSTIFY`).
7. **Headings:** Bold 14 pt. Top-level title is centered (`WD_ALIGN_PARAGRAPH.CENTER`), section headings are left-aligned. Headings have `keep_with_next = True`.
8. **Mathematical Minus:** The true minus sign (`−`, `U+2212`) is used for all negative numbers (`−56.6`, `−50`), subtraction operations, and exponents (`10` with superscript `−9`). Plain hyphens (`-`, `U+002D`) in math positions are strictly forbidden.
9. **Dashes:** En-dash (`–`, `U+2013`) is used for all text dashes and numeric ranges (`10–25 °C`, `15–35 МПа`). Em-dash (`–`, `U+2014`) is strictly forbidden.
10. **Subscripts and Superscripts:** Native Word formatting (`run.font.subscript = True`, `run.font.superscript = True`). LaTeX syntax (`_` and `^`), HTML tags (`<sub>`, `<sup>`), and bare chemical formulas (`H_0`) are automatically converted. Unicode sub/superscript characters (`₂`, `³`, `₁`, `₀`, `⁻`) are strictly forbidden.
11. **Tables:** Centered, thin single borders (`sz="4"`), 14 pt font, 1.5 line spacing, 0 pt extra spacing. **Strictly NO cell shading or background fill** (`w:shd` is omitted).
12. **Figure & Table Captions:** Aligned to both margins (`JUSTIFY`), plain regular text (no italics, no bold), 14 pt, 0 pt extra spacing.
13. **Page Numbering:** Dynamic Word XML field (`PAGE`) centered in the bottom footer, 14 pt Times New Roman.
14. **File Safety:** If the destination file is open and locked by another application (e.g. Word), the script must **NOT** create alternative files with new names (such as `*_new.docx`). It reports the error cleanly and terminates with code 1.

---

## 3. Inline Syntax & Formula Translation

The parser handles:
* **LaTeX math blocks (`$...$`):**
  * Greek letters: `\mu` → μ, `\rho` → ρ, `\sigma` → σ, `\kappa` → κ, `\Delta` → Δ.
  * Relations: `\approx` → ≈, `\le` → ≤, `\ge` → ≥, `\to` → →, `\infty` → ∞.
  * Operators: `\sim` → ~, `\cdot` → ·.
  * Temperatures: `^\circ\text{C}`, `^\circ C`, `^\circ` → °C / °.
* **Bare text formulas:**
  * Subscripts: `H_0` → `H` + subscript `0`, `h_0` → `h` + subscript `0`, `Phi_n` → `Phi` + subscript `n`.
  * Superscripts: `кг/м^3` → `кг/м` + superscript `3`, `м^2/с` → `м` + superscript `2` + `/с`.
* **Markdown markup:**
  * `**bold**` → bold run.
  * `*italic*` → italic run.
  * `![Caption](image.png)` → centered image (width 15.5 cm) + plain text caption.
  * Markdown tables (`| ... | ... |`) → OpenXML table.

---

## 4. Verification Checklist

Before delivering any Word file:
- [ ] Has the document been checked for exclusive 14 pt Times New Roman font?
- [ ] Do all body paragraphs start with `\t` and have `first_line_indent == 0`?
- [ ] Are all `space_before` and `space_after` values strictly `0`?
- [ ] Is line spacing strictly 1.5 everywhere?
- [ ] Are all minus signs true mathematical minus (`−`, `U+2212`) rather than hyphens?
- [ ] Are all ranges using en-dash (`–`, `U+2013`)?
- [ ] Are tables completely free of background shading?
- [ ] Is the figure caption in plain upright text?
- [ ] Does the footer show centered page numbers?
- [ ] Was the file written directly without generating stray duplicate files?
