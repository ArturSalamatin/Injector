# Author Guidelines – Industrial & Engineering Chemistry Research (`iecr`)

## 1. Journal Profile
- **Journal:** Industrial & Engineering Chemistry Research
- **Abbreviation / Slug:** `iecr`
- **Publisher:** American Chemical Society (ACS)
- **Target Audience:** Applied chemical engineers, industrial process engineers, separation science specialists
- **Article Type / Rubric:** Article (full-length research article)
- **Submission Portal:** https://acsparagonplus.acs.org/

## 2. Quantitative Limits (Checked in Section D.1 of `/review-manuscript*`)
- **Abstract length:** <= 200 words (single paragraph, self-contained, no references)
- **Keywords:** 4 to 6 keywords
- **Highlights:** not required by ACS journals
- **Table of Contents (TOC) Graphic:** mandatory (3.25 in wide by 1.75 in high / ~82 mm x ~44 mm)
- **Total manuscript length:** unrestricted for full articles, typically 8,000–10,000 words
- **Figures & Tables limit:** unrestricted

## 3. Structure & Mandatory Elements
- **Required sections:** Introduction, Mathematical Modeling (or Experimental Section), Results and Discussion, Conclusions
- **Nomenclature:** recommended (placed before References or in an appendix)
- **Declarations required:**
  - Author Information (Corresponding author, ORCID IDs, Author Contributions)
  - Notes / Conflict of Interest ("The authors declare no competing financial interest.")
  - Funding / Acknowledgments

## 4. Formatting & Bibliography Style
- **Language & Spelling:** American English (-ize, -or, modeling)
- **Citation style:** ACS style (numbered superscript or italic numbers in parentheses per ACS guidelines; in LaTeX numbered `\cite{}`)
- **LaTeX class / template:** `achemso` (`\documentclass[journal=iecred,manuscript=article]{achemso}`) or standard `article`
- **Figure formats for `Submission/`:** EPS, PDF, TIFF (minimum 300 DPI for photographic/halftone, 1200 DPI for line art)
- **Automated check command:**
  ```powershell
  python .agents/scripts/check_en.py Submissions/<year>/<slug>/Manuscript --abstract-words 200 --keywords 6
  ```

## 5. Решения редакции / Editorial Agreements
*(Items recorded here override general language and formatting rules during `/review-manuscript` and `/review-manuscript-en`. Do not flag agreed conventions as defects.)*

- **Agreed terminology / notation exceptions:**
  - SFE domain terminology per `vault/knowledge/glossary.md`.
- **Agreed formatting conventions:**
  - Typography: only en-dash `–` (U+2013, `--` or `~--` in LaTeX); never em-dash (U+2014 or `---`).
