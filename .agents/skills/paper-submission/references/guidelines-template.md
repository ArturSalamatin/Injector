# Author Guidelines – <Journal Name> (`<abbr>`)

## 1. Journal Profile
- **Journal:** <Full Journal Name>
- **Abbreviation / Slug:** `<abbr>`
- **Publisher:** <Elsevier / Springer / AIP / Pleiades / etc.>
- **Target Audience:** <Chemical engineers / Fluid mechanics specialists / Applied mathematicians>
- **Article Type / Rubric:** <Full-length research paper / Short communication>
- **Domain Profile:** <profile-slug | none | path to domain-profile.md>
- **Submission Portal:** <URL>

## 2. Quantitative Limits (Checked in Section D.1 of `/review-manuscript*`)
- **Abstract length:** <= <250> words
- **Keywords:** <3> to <6> keywords
- **Highlights:** <3 to 5 bullet points, <= 85 characters including spaces per bullet | not required>
- **Total manuscript length:** <word or character limit, or page limit>
- **Figures & Tables limit:** <max count or unrestricted>

## 3. Structure & Mandatory Elements
- **Required sections:** <Introduction, Mathematical Model / Theory, Results and Discussion, Conclusions>
- **Nomenclature / Notation table:** <required / optional, placement>
- **Cover letter:** <required / not required>
- **Declarations required:**
  - Funding statement
  - Conflict of Interest / Competing Interests
  - Author Contributions (CRediT)
  - Data Availability Statement
  - Generative AI usage disclosure

## 4. Formatting & Bibliography Style
- **Language & Spelling:** <American English (-ize, -or, modeling) | Russian>
- **Citation style:** <Numbered `[1, 2]` (`\cite{}`) | APA author-year (`\citet{}`, `\citep{}`)>
- **LaTeX class / template:** <`elsarticle` / `revtex4-2` / `article`>
- **Figure formats for `Submission/`:** <EPS / PDF / TIFF, minimum DPI>
- **Automated check command:**
  ```powershell
  python .agents/scripts/check_en.py Submissions/<year>/<slug>/Manuscript --abstract-words 250 --keywords 6
  ```

## 5. Решения редакции / Editorial Agreements
*(Items recorded here override general language and formatting rules during `/review-manuscript` and `/review-manuscript-en`. Do not flag agreed conventions as defects.)*

- **Agreed terminology / notation exceptions:** none yet.
- **Agreed formatting conventions:** none yet.
