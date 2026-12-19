# Author Guidelines – The Journal of Supercritical Fluids (`jscf`)

## 1. Journal Profile
- **Journal:** The Journal of Supercritical Fluids
- **Abbreviation / Slug:** `jscf`
- **Publisher:** Elsevier
- **Target Audience:** Chemical engineers, separation scientists, high-pressure processing specialists
- **Article Type / Rubric:** Original Research Paper
- **Submission Portal:** https://www.editorialmanager.com/supflu/

## 2. Quantitative Limits (Checked in Section D.1 of `/review-manuscript*`)
- **Abstract length:** <= 250 words (single paragraph, no citations)
- **Keywords:** 4 to 6 keywords
- **Highlights:** 3 to 5 bullet points, <= 85 characters including spaces per bullet (mandatory in Elsevier)
- **Total manuscript length:** typically <= 8,000 words (excluding references and captions)
- **Figures & Tables limit:** combined total typically <= 12

## 3. Structure & Mandatory Elements
- **Required sections:** Introduction, Materials and Methods (or Mathematical Model), Results and Discussion, Conclusions
- **Highlights file:** standalone `highlights.tex` or `highlights.docx` (3–5 bullets)
- **Graphical Abstract:** required for revised / final upload
- **Declarations required:**
  - CRediT authorship contribution statement
  - Declaration of competing interest
  - Acknowledgements and funding sources
  - Data availability statement

## 4. Formatting & Bibliography Style
- **Language & Spelling:** American English (-ize, -or, modeling) or British English (consistent throughout)
- **Citation style:** Numbered style in square brackets `[1, 2]` (`\cite{}`)
- **LaTeX class / template:** `elsarticle` (`\documentclass[preprint,12pt]{elsarticle}` or standard `article` during draft)
- **Figure formats for `Submission/`:** EPS, PDF, TIFF (minimum 300 DPI for color/halftone, 600–1200 DPI for line art)
- **Automated check command:**
  ```powershell
  python .agents/scripts/check_en.py Submissions/<year>/<slug>/Manuscript --abstract-words 250 --keywords 6 --highlight-chars 85
  ```

## 5. Решения редакции / Editorial Agreements
*(Items recorded here override general language and formatting rules during `/review-manuscript` and `/review-manuscript-en`. Do not flag agreed conventions as defects.)*

- **Agreed terminology / notation exceptions:**
  - Standard SFE terminology per `vault/knowledge/glossary.md` (supercritical fluid extraction, overall extraction curve, shrinking-core model, broken and intact cells). <!-- allow-domain-example -->
- **Agreed formatting conventions:**
  - Typography: only en-dash `–` (U+2013, `--` or `~--` in LaTeX); never em-dash (U+2014 or `---`).
