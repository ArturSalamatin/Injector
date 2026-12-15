# Author Guidelines – Physics of Fluids (`pof`)

## 1. Journal Profile
- **Journal:** Physics of Fluids
- **Abbreviation / Slug:** `pof`
- **Publisher:** AIP Publishing
- **Target Audience:** Fluid dynamicists, applied physicists, chemical and mechanical engineers
- **Article Type / Rubric:** Research Article (regular full-length research paper)
- **Submission Portal:** https://www.editorialmanager.com/pof/

## 2. Quantitative Limits (Checked in Section D.1 of `/review-manuscript*`)
- **Abstract length:** <= 250 words (single paragraph, self-contained, no footnotes or literature citations)
- **Keywords:** 3 to 6 keywords (indexing terms)
- **Highlights:** not required by Physics of Fluids
- **Total manuscript length:** unrestricted for regular research articles (typically 8–15 published journal pages, ~6,000–12,000 words)
- **Figures & Tables limit:** unrestricted (all figures must be high-resolution vector or >= 300–600 DPI raster)

## 3. Structure & Mandatory Elements
- **Required sections:** Introduction, Mathematical Formulation (or Governing Equations), Base State, Linear Stability Analysis (or Results and Discussion), Conclusions
- **Nomenclature / Notation table:** optional (all symbols must be defined at first occurrence in text)
- **Cover letter:** not required by Physics of Fluids
- **Declarations required:**
  - Acknowledgments and Funding Statement
  - Conflict of Interest (mandatory AIP statement: "The authors have no conflicts to disclose.")
  - Author Contributions (CRediT taxonomy)
  - Data Availability Statement (mandatory AIP policy: "The data that support the findings of this study are available from the corresponding author upon reasonable request.")

## 4. Formatting & Bibliography Style
- **Language & Spelling:** American English (-ize, -or, modeling)
- **Citation style:** AIP numbered style, sequential in brackets `\cite{}` (e.g., `[1]`, `[1, 2]`)
- **LaTeX class / template:** `revtex4-2` (`[aip,pof,reprint]`) for final camera-ready submission; standard `article` (12pt, a4paper) during drafting and review
- **Figure formats for `Submission/`:** EPS, PDF, TIFF (minimum 300 DPI for color/halftone, 600–1200 DPI for line art)
- **Automated check command:**
  ```powershell
  python .agents/scripts/check_en.py Submissions/<year>/<slug>/Manuscript --abstract-words 250 --keywords 6
  ```

## 5. Решения редакции / Editorial Agreements
*(Items recorded here override general language and formatting rules during `/review-manuscript` and `/review-manuscript-en`. Do not flag agreed conventions as defects.)*

- **Agreed terminology / notation exceptions:**
  - Flat particles: use term "flat particle" or "planar particle geometry" per `vault/knowledge/glossary.md` (never "plain particle" or "plane particle").
  - Viscous fingering: use "viscous fingering" (вязкостное пальцеобразование).
  - Parabolic law: use "parabolic law" or "parabolic rate law" for $x \propto \sqrt{t}$ (never "root law" or "square-root law").
  - Superficial velocity: use "superficial velocity" for Darcy filtration velocity.
- **Agreed formatting conventions:**
  - Typography: only en-dash `–` (U+2013, `--` or `~--` in LaTeX); never em-dash (U+2014 or `---`).
