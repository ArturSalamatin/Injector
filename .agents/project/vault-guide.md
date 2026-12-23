# Obsidian Vault & Knowledge Management Guide

Reference supplement to `AGENTS.md` for `InjectorGPN`. Defines the layout and maintenance rules for `vault/`.

---

## 1. Directory Layout (`vault/`)

```text
vault/
├── 00-home/
│   ├── index.md                    # Main hub linking architecture, physics, decisions, debugging, priorities
│   └── текущие приоритеты.md       # Active focus, task triggers, current phase snapshot
├── atlas/                          # Stable structural reference (Grids, Model, Solvers, Stack, Directories)
├── knowledge/
│   ├── glossary.md                 # 5-column canonical RU <-> EN terminology + symbols + forbidden calques
│   ├── business/                   # Domain & product context
│   ├── debugging/                  # Root-cause analyses for resolved/open bugs
│   ├── decisions/                  # Architectural & numerical decisions
│   ├── integrations/               # Wrapper/GasWrapper & JSON input specs
│   ├── literature/                 # index-literature.md, cited-references.md (for /review-paper, /review-after)
│   ├── math/                       # Mathematical formulations (gp-formulation-notes, lc-formulation-notes)
│   ├── patterns/                   # C++20 patterns (Factory, cptr, conditional_t, Catch2 regions)
│   └── physics-to-code/            # Equation -> discretization -> C++ class mappings
├── roadmap/                        # 6 separate task registries (single source of truth for task IDs)
│   ├── известные баги.md           # BUG-NNN
│   ├── технический долг.md         # DEBT-NNN
│   ├── планируемые фичи.md         # FEAT-NNN
│   ├── валидационные кейсы.md      # VAL-NNN
│   ├── инструменты проекта.md      # TOOL-NNN (AI-agent infrastructure strictly)
│   └── исследования и эксперименты.md  # RES-NNN
├── plans/                          # Detailed task plans (<ID> <slug>.md) + probes/
├── issues/                         # GitHub issue texts (<id>/01-issue-body.md ...) + probes/ + artifacts/
├── reviews/                        # Formal code/math/manuscript reviews (YYYY-MM-DD_<topic>.md)
├── sessions/                       # Session summaries (YYYY-MM-DD – <topic>.md)
└── inbox/                          # Unsorted notes
```

---

## 2. Session Start & End Protocols

- **Session start:** Read `vault/00-home/index.md` and `vault/00-home/текущие приоритеты.md`. When a task touches a solver, well control, or grid module, read the corresponding note in `vault/atlas/` and `vault/knowledge/`.
- **Session end (when requested with "сохрани сессию" or after completing a milestone):**
  1. Create a dated summary note in `vault/sessions/YYYY-MM-DD – <topic>.md`.
  2. Update `vault/00-home/текущие приоритеты.md`.
  3. Record non-trivial architectural/numerical choices in `vault/knowledge/decisions/`.
  4. Record non-trivial bug root causes in `vault/knowledge/debugging/`.

---

## 3. Note Standards & Automatic Harvesting

- **Frontmatter:** Every new note must begin with YAML frontmatter containing `tags: [...]` and `date: YYYY-MM-DD`.
- **Assertion-based naming:** File names state a concrete claim or finding rather than a generic topic (`Баг RFP – пластовая плотность вместо rho_s.md`, not `rfp.md`).
- **Wikilinks & typography:** Connect related math, physics-to-code, decision, and debugging notes with `[[wikilinks]]`. Strictly use the en-dash `–` (U+2013); never use em-dash `—` (U+2014) anywhere in note text or filenames.
- **Task IDs:** Always check all 6 files in `vault/roadmap/` before assigning a new ID. Once an ID (`BUG-NNN`, `DEBT-NNN`, `FEAT-NNN`, `VAL-NNN`, `TOOL-NNN`, `RES-NNN`) is assigned to a branch or plan, it is immutable.
