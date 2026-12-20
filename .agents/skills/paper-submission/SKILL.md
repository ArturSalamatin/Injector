---
name: paper-submission
description: >-
  Portable workflow and directory infrastructure for preparing, reviewing, and packaging
  scientific manuscripts for journal submission under Submissions/<year>/<journal-slug>[-<topic>]/.
  Use when initializing a new paper submission, organizing manuscript files and figures,
  configuring journal guidelines and orchestrator prompts, running pre-submission AI reviews,
  or assembling the frozen submission package.
---

# Paper Submission Skill

This skill provides a standardized, portable workflow for managing scientific manuscripts from initial setup to final journal submission. Every submission is isolated in `Submissions/<year>/<journal-slug>[-<topic>]/` on a dedicated Git branch `paper/<year>/<journal-slug>[-<topic>]`.

## Reference Manuals & Templates

- Directory structure & separation of working vs frozen files: [references/directory-layout.md](./references/directory-layout.md)
- Git branch naming, kebab-case normalization, and lifecycle: [references/branch-conventions.md](./references/branch-conventions.md)
- Target journal guidelines template & pre-configured profiles: [references/guidelines-template.md](./references/guidelines-template.md) and [references/journals/](./references/journals/) (`pof.md`, `jfm.md` – selected per `project_meta.target_journals`)
- Orchestrator prompt & living context memory template: [references/prompt-write-template.md](./references/prompt-write-template.md)
- Pre-submission readiness checklist: [references/submission-checklist.md](./references/submission-checklist.md)
- Multi-format figure export utility & starter template: [resources/fig_export.py](./resources/fig_export.py) and [resources/plot_template.py](./resources/plot_template.py)
- Workspace initializer CLI script: [scripts/init_submission.py](./scripts/init_submission.py)

---

## Core Invariants

1. **Lowercase Kebab-Case Normalization:** All `<journal-slug>` and `<topic>` segments in `Submissions/<year>/<journal-slug>[-<topic>]/` and `paper/<year>/<journal-slug>[-<topic>]` must be lowercase ASCII kebab-case (`^[a-z0-9]+(-[a-z0-9]+)*$`) to prevent case-sensitivity collisions on Windows (NTFS) and macOS.
2. **Fixed Glossary Path:** Domain terminology and banned calques are governed strictly by `vault/knowledge/glossary.md` at the repository root across all projects. Never invent fallback glossary paths.
3. **Three-Tier Separation (Drafts vs Manuscript vs Submission):**
   - `Drafts/` holds raw draft materials, preliminary notes, and derivations as read-only inputs for authoring.
   - Drafting and compilation happen exclusively in `Manuscript/` (`main.tex`, `sections/*.tex`) and `Figs/` (`Figs/src/` for generator scripts).
   - `Submission/` holds only the frozen package prepared for upload to the publisher portal during Phase 4.
4. **Greenfield Initialization & Migration:** `scripts/init_submission.py` initializes a clean submission workspace with `Drafts/`, `Figs/`, `Manuscript/`, `Submission/`, and `AI-review/`. Preliminary notes and draft texts are placed in `Drafts/` as needed.
5. **Typography:** Use only the en-dash `–` (`U+2013` in Markdown, `--` or `~--` in LaTeX). Never use the em-dash (`U+2014` or `---`).
6. **Figure Generation & Management:** New figure scripts and prompts are authored and maintained strictly in `Submissions/<year>/<slug>/Figs/src/`. Use `save_multiformat(...)` from `fig_export.py` to generate required vector and raster formats.

---

## Workflow Stages

### Stage 1: Initialize Submission (`Init`)

1. Run [scripts/init_submission.py](./scripts/init_submission.py) from the repository root:
   ```powershell
   python .agents/skills/paper-submission/scripts/init_submission.py `
       --year 2026 --journal "<journal-abbr>" [--topic "<topic>"] `
       --title "<Working Title>" --lang en --checkout
   ```
   *(Omit `--checkout` if you want to create the branch `paper/<year>/<slug>` without switching HEAD, or pass `--no-branch` during dry-run testing).*
2. Verify that the script created:
   - `Submissions/<year>/<slug>/Figs/` (`.gitignore`, `src/fig_export.py`, `src/plot_template.py`)
   - `Submissions/<year>/<slug>/Manuscript/` (`.gitignore`, `main.tex` with biblatex, `sections/introduction.tex`)
   - `Submissions/<year>/<slug>/Drafts/` (`.gitignore`, `.gitkeep`)
   - `Submissions/<year>/<slug>/Submission/`
   - `Submissions/<year>/<slug>/AI-review/`
   - `Submissions/<year>/<slug>/guidelines.md` (automatically populated from `references/journals/<abbr>.md` if available, or `guidelines-template.md`)
   - `Submissions/<year>/<slug>/prompt-write-<abbr>.md`
3. If no pre-configured journal profile was found, fill out `guidelines.md` with the target journal's quantitative limits (abstract words, keywords, highlights, citation format) and any editorial agreements.
4. Fill out `prompt-write-<abbr>.md` with the core research questions, scope boundary relative to parallel papers or thesis chapters, section plan, and notation mapping.

### Stage 2: Draft Manuscript & Figures (`Write`)

1. **Read Context First:** Before drafting or editing any section in `Manuscript/sections/*.tex`, read:
   - `Submissions/<year>/<slug>/guidelines.md`
   - `Submissions/<year>/<slug>/prompt-write-<abbr>.md`
   - `Submissions/<year>/<slug>/Drafts/` (relevant source text, derivations, or legacy draft notes)
   - `vault/knowledge/glossary.md`
   - `.agents/skills/scientific-style/SKILL.md` (and its `references/` files)
2. **Figures:** Place plotting scripts in `Figs/src/` and output figures into `Figs/`. Use the bundled `fig_export.py` (`save_multiformat(...)`) to generate all required publication formats (PDF for LaTeX, EPS for publisher portal, 600 DPI PNG, EMF, and SVG). All generated figure files in `Figs/` are excluded from Git via `Figs/.gitignore`. Include figures in `Manuscript/` only when the file physically exists in `Figs/`.
3. **Compile & Check Locally:**
   - Build PDF from `Manuscript/` (`latexmk -pdf main.tex` for English manuscripts; `xelatex` / `lualatex` 2–3 passes for Russian Unicode/fontspec manuscripts):
     ```powershell
     Push-Location Submissions/<year>/<slug>/Manuscript; latexmk -pdf main.tex; Pop-Location
     ```
   - For English manuscripts, run the static language and glossary checker from the repository root:
     ```powershell
     python .agents/scripts/check_en.py Submissions/<year>/<slug>/Manuscript
     ```
   - For Russian manuscripts, run the Russian style checker:
     ```powershell
     python .agents/scripts/text_check.py Submissions/<year>/<slug>/Manuscript/sections/*.tex
     ```

### Stage 3: Pre-Submission AI Review (`Review`)

1. Run the appropriate review command:
   - Russian manuscript: `/review-manuscript Submissions/<year>/<slug>`
   - English manuscript: `/review-manuscript-en Submissions/<year>/<slug>`
2. The review command reads `Submissions/<year>/<slug>/guidelines.md`, `prompt-write-<abbr>.md`, `vault/knowledge/glossary.md`, and `Manuscript/main.tex` + `sections/*.tex`, and writes its report to:
   ```text
   Submissions/<year>/<slug>/AI-review/review-YYYY-MM-DD[-<mode>][-cycle<N>].md
   ```
3. Resolve all `[БЛОК]` and confirmed `[БАЛЛ]` / language findings in `Manuscript/`, then run a second verification cycle (`--cycle 2`).

### Stage 4: Assemble Frozen Upload Package (`Package`)

1. Walk through every item in [references/submission-checklist.md](./references/submission-checklist.md).
2. Populate `Submissions/<year>/<slug>/Submission/` with:
   - Standalone flattened `.tex` (or `.docx`) with `.bbl` inlined or attached per journal rules;
   - Figures renamed to journal conventions (`Fig1.eps`, `Fig2.tif`, etc.);
   - Required companion files per `guidelines.md` (e.g., `declarations.tex`, and `cover_letter.tex` / `highlights.tex` only if required by the journal).
3. Verify that the flattened manuscript in `Submission/` compiles without depending on `../Figs/` or parent directories, and record the submission date and commit hash in `prompt-write-<abbr>.md`.
