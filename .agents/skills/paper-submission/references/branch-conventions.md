# Git Branch Conventions for Paper Submissions

## Canonical Branch Pattern

Every paper submission is developed on a dedicated Git branch matching:

```text
paper/<year>/<journal-slug>[-<topic>]
```

Examples:
- `paper/2026/jscf` – single submission to *Journal of Supercritical Fluids* in 2026;
- `paper/2026/<paper-slug>` – submission to *Physics of Fluids* on hydrodynamic stability in 2026;
- `paper/2026/pof-kbm` – second submission to *Physics of Fluids* in the same year on KBM asymptotics.

## Normalization Rules

1. **Year (`<year>`):** Four-digit calendar year (`2000`–`2100`).
2. **Slug (`<journal-slug>[-<topic>]`):** Lowercase ASCII letters, digits, and single hyphens (`^[a-z0-9]+(-[a-z0-9]+)*$`). Uppercase characters, spaces, underscores, and leading/trailing hyphens are converted to lowercase kebab-case by `scripts/init_submission.py`.
3. **Git Ref Validity:** The resulting branch name is validated against Git reference rules (`git check-ref-format --branch`) and checked for collisions against existing local branches (`git branch --list`).
4. **Directory Alignment:** The branch suffix `<year>/<journal-slug>[-<topic>]` matches the relative path under `Submissions/<year>/<journal-slug>[-<topic>]/`.

## Branch Lifecycle

1. **Initialization:** Created from the current `HEAD` commit (current active base branch) by `scripts/init_submission.py` (pass `--checkout` to switch the working tree to the new branch, or `--no-branch` to skip branch creation during dry-run testing).
2. **Drafting & Review:** All commits for `Manuscript/`, `Figs/`, `guidelines.md`, `prompt-write-<abbr>.md`, and `AI-review/` stay on `paper/<year>/<slug>`.
3. **Packaging & Revision:** When the manuscript is frozen into `Submission/` and submitted, tag or record the submission commit hash in `prompt-write-<abbr>.md`.
4. **Integration:** After acceptance or when transferring results into reports, merge (`--no-ff`) or cherry-pick into the current active base branch following the repository task workflow.
