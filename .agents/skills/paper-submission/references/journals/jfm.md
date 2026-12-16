# Author Guidelines – Journal of Fluid Mechanics (`jfm`)

## 1. Journal Profile
- **Journal:** Journal of Fluid Mechanics
- **Abbreviation / Slug:** `jfm`
- **Publisher:** Cambridge University Press
- **Target Audience:** Fundamental and applied fluid mechanics researchers
- **Article Type / Rubric:** JFM Paper (standard research article) or JFM Rapids
- **Submission Portal:** https://mc.manuscriptcentral.com/jfm

## 2. Quantitative Limits (Checked in `/review-manuscript`)
- **Abstract length:** <= 250 words (single paragraph, self-contained, no equations/citations if avoidable)
- **Keywords:** 3 to 6 keywords selected from the JFM subject index
- **Total manuscript length:** typically 15–35 published pages for standard JFM papers (JFM Rapids: <= 10 printed pages)
- **Figures & Tables limit:** unrestricted for standard JFM papers; every figure must be informative and publication-grade

## 3. Structure & Mandatory Elements
- **Required sections:** Introduction, Mathematical formulation (or Problem formulation / Governing equations), Linear stability analysis / Asymptotic or Numerical results, Discussion, Conclusions, Appendices (for lengthy derivations such as Birkhoff series justification)
- **Nomenclature:** JFM does not normally print a separate nomenclature table; define every symbol in the text at first occurrence
- **Declarations required:**
  - Acknowledgements
  - Funding
  - Declaration of interests ("The authors report no conflict of interest.")
  - Author ORCIDs (recommended)
  - Data availability statement (per Cambridge University Press policy)

## 4. Formatting & Bibliography Style
- **Language & Spelling:** British or American English – **must be strictly consistent** throughout the entire manuscript (follow the convention chosen in the manuscript)
- **Citation style:** Author-year (`jfm.bst`), e.g. `Halpern & Grotberg (2004)`, `(Hammond 1983; Craster & Matar 2009)`
- **LaTeX class / template:** `jfm` class (`\documentclass{jfm}`)
- **Figure formats:** EPS or PDF vector graphics (raster >= 300–600 DPI); axes labeled with variable and units/dimensionless group, no overlapping labels
- **Automated check command:**
  ```powershell
  python .agents/scripts/check_en.py Submissions/<year>/<paper-slug>/Manuscript --abstract-words 250 --keywords 6
  ```

## 5. Решения редакции / Editorial Agreements
*(Items recorded here override general language and formatting rules during `/review-manuscript`. Do not flag agreed conventions as defects.)*

- **Agreed terminology / notation:**
  - Use consistent dimensionless notation per `.agents/project/models-and-notation.md` and `vault/knowledge/glossary.md`: $H = h/h_0$, $H_0 = h_0/R$, $Q$, $P$, $\theta$, $Z$, $L$.
  - Use "liquid plug formation" or "bridging" consistently for lumen occlusion by the unstable film.
  - Use "lateral distributed fluid source" for the wall inflow term $Q$.
- **Agreed formatting conventions:**
  - Typography: only en-dash `–` (U+2013, `--` or `~--` in LaTeX); never em-dash (U+2014 or `---`).
