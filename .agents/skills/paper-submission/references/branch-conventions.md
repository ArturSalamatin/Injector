# Git Branch Conventions for Paper Submissions

## Canonical Branch Pattern

Every paper submission is developed on a dedicated Git branch matching:

```text
paper/<year>/<journal-slug>[-<topic>]
```

Examples:
- `paper/2027/<journal-slug>` – single submission to the target journal in 2027;
- `paper/2027/jfm` – submission to *Journal of Fluid Mechanics* in 2027;
- `paper/2027/pof-wellbore` – submission to *Physics of Fluids* with an explicit topic suffix.

## Normalization Rules

1. **Year (`<year>`):** Four-digit calendar year (`2000`–`2100`).
2. **Slug (`<journal-slug>[-<topic>]`):** Lowercase ASCII letters, digits, and single hyphens (`^[a-z0-9]+(-[a-z0-9]+)*$`). Uppercase characters, spaces, underscores, and leading/trailing hyphens are converted to lowercase kebab-case by `.agents/skills/paper-submission/scripts/init_submission.py`.
3. **Git Ref Validity:** The resulting branch name is validated against Git reference rules (`git check-ref-format --branch`) and checked for collisions against existing local branches (`git branch --list`).
4. **Directory Alignment:** The branch suffix `<year>/<journal-slug>[-<topic>]` matches the relative path under `Submissions/<year>/<journal-slug>[-<topic>]/`.

## Branch Lifecycle

1. **Initialization:** Created from the current `HEAD` commit (current active base branch) by `.agents/skills/paper-submission/scripts/init_submission.py` (pass `--checkout` to switch the working tree to the new branch, or `--no-branch` to skip branch creation during dry-run testing).
2. **Drafting & Review:** All commits for `Manuscript/`, `Figs/`, `guidelines.md`, `prompt-write-<abbr>.md`, and `AI-review/` stay on `paper/<year>/<slug>`.
3. **Packaging & Revision:** When the manuscript is frozen into `Submission/` and submitted, tag or record the submission commit hash in `prompt-write-<abbr>.md`.
4. **Integration:** After acceptance or when transferring results into reports, merge (`--no-ff`) or cherry-pick into the current active base branch following the repository task workflow.
