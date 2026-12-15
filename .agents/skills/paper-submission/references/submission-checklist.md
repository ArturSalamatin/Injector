# Pre-Submission Readiness Checklist

Before freezing files into `Submission/`, verify every item below.

## 1. Scientific & Structural Integrity
- [ ] Every claim in the Abstract, Introduction, and Conclusions matches the numerical data in the text, tables, and figures.
- [ ] All percentages explicitly state their reference base; no comparisons mix percentages from different bases.
- [ ] No verbatim overlap or parallel paragraph structure with published papers (`manuscript/`, `Submissions/`) or parallel manuscripts (`Submissions/`).
- [ ] All equations are numbered sequentially where referenced, boundary/initial conditions are complete, and notation matches the mapping in `prompt-write-<abbr>.md`.

## 2. Language, Style, and Glossary Compliance
- [ ] All domain terms and fixed phrases conform to `vault/knowledge/glossary.md` (zero unresolved banned terms).
- [ ] For English manuscripts: `python .agents/scripts/check_en.py Submissions/<year>/<slug>/Manuscript [flags from guidelines.md]` reports `0` items in `ПРОБЛЕМЫ` and all manual candidates have been reviewed.
- [ ] For Russian manuscripts: `python .agents/scripts/text_check.py Submissions/<year>/<slug>/Manuscript/sections/*.tex` has been reviewed and all confirmed defects resolved.
- [ ] Zero em-dashes (`U+2014` or `---`); only en-dashes (`–`, `--`, `~--`) are used.
- [ ] All `%% TODO` placeholders, commented-out draft paragraphs, and internal working comments are removed from `Manuscript/*.tex` and `Manuscript/sections/*.tex`.
- [ ] Highlights character limits verified (`check_en.py --highlight-chars 85`).
- [ ] Full author metadata, affiliations, corresponding author email, ORCID, CRediT statement, Declarations / Competing interests, Funding, and Data availability statements are included in full in the primary manuscript (no fictitious double-blind anonymization).

## 3. Figures & Font Embedding
- [ ] Every figure is vector format (PDF, EPS, EMF). Raster images (PNG, JPG) are avoided.
- [ ] Figure axes follow the "symbol, unit" convention (`t, days`, `P/P0, –` with en-dash for dimensionless); no brackets around units (`t (days)`).
- [ ] All figure fonts are embedded in PDF: verified via `pdffonts` through `python .agents/scripts/check_tex.py --figs-src Figs/`.
- [ ] All figure PDFs are strictly newer than their plotting scripts and source data (`check_tex.py` freshness check).

## 4. Compilation & Bibliography (`Manuscript/`)
- [ ] `latexmk -pdf main.tex` inside `Manuscript/` succeeds cleanly.
- [ ] `Manuscript/main.log` has `0` undefined references (`Reference ... undefined`), `0` undefined citations (`Citation ... undefined`), and `0` multiply-defined labels.
- [ ] Every `.bib` entry cited is present, includes a valid DOI where available, and follows the journal citation style in `guidelines.md`.

## 5. Internal AI Review (`AI-review/`)
- [ ] At least two passes of `/review-manuscript` or `/review-manuscript-en` (`--full` and `--cycle 2`) have been completed and saved in `AI-review/`.
- [ ] Zero unresolved `[БЛОК]` findings remain in the latest review report.

## 6. Frozen Package Assembly (`Submission/`)
- [ ] Flattened manuscript file (single `.tex` with inlined `sections/*.tex` and `.bbl`, or journal `.docx`) copied to `Submission/` and compiles standalone without parent relative paths.
- [ ] Figures copied to `Submission/` and renamed to journal convention (`Fig1.pdf` / `Fig1.eps` / `Fig1.tif`) at required resolution.
- [ ] Companion files required by `guidelines.md` (e.g., `declarations.tex`, and `cover_letter.tex`, `highlights.tex`, graphical abstract only when required by the journal) placed in `Submission/`.
- [ ] Final PDF inspected visually (page breaks, figure placement, equation numbering, author metadata).
