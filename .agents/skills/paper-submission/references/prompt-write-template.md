# Orchestrator Prompt & Context Memory – `<abbr>` (<year>)

## 1. Submission Metadata
- **Working Title:** <Title>
- **Target Journal:** <Journal Name> (`<abbr>`)
- **Submission Path:** `Submissions/<year>/<slug>/`
- **Git Branch:** `paper/<year>/<slug>`
- **Language:** <English | Russian>
- **Glossary Source:** `vault/knowledge/glossary.md`

## 2. Core Research Questions & Contributions
- **Problem & Gap:** <What existing studies miss>
- **Main Result:** <What this paper establishes and how it closes the gap>
- **Scope Boundary vs Parallel Papers / Thesis Chapters:**
  - Related project modules or sources: <e.g., Module 2 / Section 4 / prior publications>
  - What belongs strictly to this paper: <...>
  - What is left out or cited as prior work: <...>

## 3. Manuscript Structure (`Manuscript/main.tex`)
| Section File | Title / Role | Status | Source Material / Equations |
|---|---|---|---|
| `sections/introduction.tex` | 1. Introduction | planned | – |
| `sections/model.tex` | 2. Mathematical Formulation | planned | – |
| `sections/results.tex` | 3. Results and Discussion | planned | – |
| `sections/conclusion.tex` | 4. Conclusions | planned | – |

## 4. Notation Mapping (Paper vs Thesis / Source Notes)
| Quantity | Symbol in Paper | Symbol in Thesis / Source | Notes |
|---|---|---|---|
| Porosity | $\varepsilon$ | $e$ or $\varepsilon$ | Check consistency across sections |

## 5. Figures & Tables Plan (`Figs/` & `Figs/src/`)
| ID | Output File(s) in `Figs/` | Generator Script in `Figs/src/` | Target Formats | Key Message / Parameters | Status |
|---|---|---|---|---|---|
| Fig. 1 | `fig1_regime_map.pdf` | `Figs/src/plot_regimes.py` | PDF, EPS, PNG, EMF | – | planned |

## 6. Author Decisions & Review Constraints
- **Verify as requirement (must hold in all written sections):**
  - Terminology strictly follows `vault/knowledge/glossary.md`.
  - Specific domain terminology pairs checked: `multi-layer reservoir` vs `permeable layer`, `sandface`, `conjugate grid`, `behind-casing cross-flow`, `Joule–Thomson coefficient`.
  - No first-person pronouns (`we`, `our`, `us` / `мы`, `наш`) outside standard derivation transitions.
  - Only en-dash `–` (`U+2013` in Markdown, `--` or `~--` in LaTeX); never em-dash (`U+2014` or `---`).
  - All figures generated in `Figs/` are multi-format (PDF for LaTeX, EPS for journal portal, 600 DPI PNG, EMF) and excluded from Git via `Figs/.gitignore`.
- **Do not raise in `/review-manuscript*` (deferred by author):**
  - None yet.

## 7. Progress & Decision Log
- **YYYY-MM-DD:** Initialized submission workspace via `init_submission.py`.
