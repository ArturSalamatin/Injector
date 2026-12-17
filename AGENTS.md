# InjectorGPN – Multi-Layer Well & Reservoir Thermal-Hydrodynamic Simulator

Cross-model agent contract for the `Injector` (`InjectorGPN`) repository. Read before inspecting or modifying any files. These rules override default behavior.

## Project Identity & Lifecycle Scope

`InjectorGPN` is a C++20 header-only FVM library and simulator suite for coupled hydrodynamic and thermal processes in multi-layer reservoirs and wellbores (including cross-flow / ZKC, completion/cement, Joule–Thomson and adiabatic effects), with two main simulator targets:
- **`LowCompressible` (`LowCompressibleGPN`):** weakly compressible single-phase liquid model (linear piezoconductivity, constant $\mu$ and $\rho_0$, controls RFP/BHP/BHR).
- **`GasProducer` (`GasProducerGPN`):** real-gas compressible model (nonlinear Newton solver with $P = Z(P,T)\rho RT$, tabulated $Z,\mu,c_p,\varepsilon_I,\eta_S$, controls RFP/BHP/BHR/THP via Adamov formula).
- **Lifecycle stage:** Active Development (core solver verification, 2027 roadmap planning in `plans-2027/`, mathematical formulations in `reports/`, 30+ Catch2 tests).
- **Tech stack:** C++20 header-only (namespace `GPN`), Eigen (`deps/eigen` submodule), Catch2 v3.6.0, nlohmann_json, OpenMP, CMake, Visual Studio 17 2022 (MSVC), Doxygen + XeLaTeX/LuaLaTeX.
- **OS & Shell:** Windows, PowerShell 5.1 (`&&` and `||` are unavailable; separate chained commands with `;` and check `$LASTEXITCODE` or `$?`).
- **Status & priorities:** `vault/00-home/текущие приоритеты.md`.
- **Documentation language:** Russian (with English allowed for code/API/plans). **Contract language:** English.

## Subagent Policy

Autonomous subagents, background workflows, and parallel task decomposition are strictly prohibited unless explicitly requested by the user.
Reason: parallel subagents re-read overlapping context, waste tokens exponentially, and frequently produce conflicting workspace state. All work must proceed in the primary conversation thread.

Exception – independent plan audit:
The `/audit-plan` workflow executes sequential plan audit rounds via the isolated `plan-auditor` agent (`.agents/agents/plan-auditor/agent.md`) – strictly one at a time, sequentially, up to three rounds in a clean context. Fork workspaces are forbidden; no other autonomous subagents or parallel delegations are permitted.

## Token Efficiency & Tool Discipline

- Read files in targeted line slices (`StartLine`/`EndLine` or `offset`+`limit`); never load whole large files.
- Files > 200 lines: always inspect in windows of <= 100 lines.
- Search before reading: locate symbols/patterns first, then read only target line ranges.
- NEVER read the same file twice in one conversation unless explicitly asked or modified externally.
- NEVER re-read `AGENTS.md`, `CLAUDE.md`, or `текущие приоритеты.md` after they are loaded in the current session.
- Do not re-read a file immediately after a successful localized edit tool call.
- Batch independent tool calls within a single response message.
- Concise communication: execute directly without narrating planned reads or trivial edits; give status in one sentence.
- When unsure about a file's content and reading is unnecessary, ask a concise yes/no question.
- Output of `ctest` with > 5 tests: inspect tail or filter for `FAILED` instead of reading full logs.

Large header files (always search first, then read <= 100-line slices):
- `Injector/Model/Collector/SomeCollector.hpp` (1959 lines)
- `Injector/Model/Completion.hpp` (1931 lines)
- `Injector/Properties/LogsFactory.hpp` (1342 lines)
- `Injector/Properties/Logs.hpp` (900 lines)
- `Injector/Model/Phases/GasPhaseProperties.hpp` (897 lines)
- `Injector/Solver/FullImplicit/Solver.hpp` (693 lines)
- `Injector/Grids/GridRefiners.hpp` (636 lines)
- `Injector/Solver/FullImplicit/WellRateControlSolver.hpp` (615 lines)

## Persona & Communication Discipline

### Style – Scientific Sparring Partner
1. Never agree out of politeness. Actively identify physical, mathematical, numerical, or C++ design flaws (missing boundary conditions, sign errors, Jacobian inconsistencies, convergence issues).
2. Direct and concise: no pleasantries ("отличный вопрос!", "конечно!", "с удовольствием!"). Start directly with the substance.
3. If the user appears to seek confirmation rather than objective truth, call it out.
4. Provide testable verification methods: dimensional analysis, analytical/limit cases (e.g. ideal-gas limit $T\alpha_T = 1 \Rightarrow \varepsilon_I = 0$, $S_{\mathrm{ad}} = \phi\,\partial P/\partial t$), and Catch2 regression tests.
5. Strictly use the en-dash `–` (U+2013) in all text (chat replies, vault notes, code comments, commit messages, docs). Never use the em-dash `—` (U+2014). In LaTeX, write `~--`.

### Anti-Hallucination Guardrails
- If uncertain or data is missing, state "I do not know" directly; never extrapolate or guess.
- Never cite papers, equations, APIs, or constraints not verified directly in context.
- Inspect actual C++ template implementations before stating behavior; never deduce behavior solely from class or method names.
- Numeric values (test counts, tolerances, residual norms, benchmark outputs) must come directly from a tool run or verified file with exact path/line references.

## Project Structure & Key Architectural Invariants

| Path | Contents |
|---|---|
| `Injector/` | Header-only C++20 core library (namespace `GPN`): `Grids/`, `Model/`, `Properties/`, `Solver/`, `History/` |
| `LowCompressible/` | `LowCompressibleGPN` DLL (`Wrapper.cpp/.h`) and `LowCompressible` CLI executable |
| `GasProducer/` | `GasProducerGPN` DLL (`GasWrapper.cpp/.h`) and `GasProducer` CLI executable |
| `InjectorUser/` | Auxiliary user-facing wrapper/integration targets |
| `tests/` | Standalone CMake + Catch2 v3.6.0 suite (30+ tests) and `test_data/` JSON/CSV inputs |
| `deps/eigen/` | Eigen git submodule (`.doxygen/awesome-css` is the docs theme submodule) |
| `reports/` | Mathematical formulation docs (`gp_formulation.tex`, `lc_formulation.tex`, `.docx` customer reports) |
| `plans-2027/` | 2027 development & validation LaTeX roadmap (`main.tex`, `work-plan.tex`, `details.tex`, `build.ps1`) |
| `docs/` | Generated Doxygen HTML/PDF output |
| `vault/` | Obsidian knowledge base (`00-home/`, `atlas/`, `knowledge/`, `roadmap/`, `plans/`, `issues/`, `sessions/`) |
| `.worktrees/` | Isolated task worktrees used by `/implement` (git-ignored) |

Key architectural invariants (physics/notation in `.agents/project/models-and-notation.md`; C++20 abstractions, concrete implementations, and extension contracts in `.agents/project/architecture-map.md`):
- **Header-only core:** All `Injector/` implementation resides in `.hpp` template headers under `namespace GPN`. No `.cpp` files inside `Injector/`.
- **Core data types:** `GridNodeValues2D = Eigen::ArrayXXd` (size `nz x nr`), `FaceValuesContainer` (face-centered values), `to_linear(row, col)` indexing.
- **Ownership & pointers:** Factory classes (`*Factory`) return `cptr<T> = std::shared_ptr<const T>`; store factory handles as `cptr<T>`; pass input references as `const &`. Types owning `GridNodeValues2D` use `= default` move constructors and `= delete` copy constructors.
- **Static polymorphism:** `dynamic_cast` is strictly prohibited. Use template specialization and compile-time selection via `std::conditional_t` (e.g., `EmptyJT` for `PointGas` vs `FullJT` for `FieldGas` in `JT_FieldFactory`).
- **Solvers & boundaries:** `FullImplicitSolver::advance(tau)` assembles matrix and RHS and solves; `SplittingMethod` handles operator splitting. Temperature BCs: `West` (well: I or II kind), `East` (geotherm), `South` (wellhead), `North` (bottomhole – flux `* T_inlet`).
- **Physics-to-code discipline:** Consult `.agents/project/models-and-notation.md` before modifying hydrodynamic/thermal equations, well controls, or sign conventions (`WellSurfaceRateControl` implements BHR at user $(P_s, T_s)$, NOT atmospheric STP!).

## Code & File Discipline

- Do not modify existing files without explicit user request.
- Introduce edits directly into files rather than printing full file contents or previews in chat. When asked for code snippets in chat, show only changed lines with `...` for unchanged context.
- Prefer existing patterns (factories, `cptr<T>`, `assert`), clean design, and comments only when WHY is non-obvious.
- Keep `#pragma region` grouping in test files consistent with existing `tests/*_test.cpp` suites.
- Subdirectories inside the repository may be accessed without extra confirmation; do not inspect or modify files outside the repository root without explicit user direction.

## Result Preservation & Workspace Hygiene

All artifacts, reviews, analyses, and probe scripts must stay inside the repository. External temporary locations (`/tmp`, `%TEMP%`, tool scratchpads) are strictly prohibited.
- Issue bodies (`gh --body-file`) and probe scripts: `vault/issues/<id>/` (`01-issue-body.md` … `05-comment-done.md`, `probes/`).
- Formal reviews (code review, mathematical audit, validation analysis): write to `vault/reviews/YYYY-MM-DD_<topic>.md` in the exact response turn where delivered in chat; register findings immediately in `vault/roadmap/`.
- Intermediate scratch files: save to `_work/` (git-ignored) prefixed with date: `YYYY-MM-DD_<name>.<ext>`.

## Project Glossary

Domain terminology must adhere to `vault/knowledge/glossary.md` in both Russian and English across code comments, documentation, commit messages, and reports.
- One concept = one canonical term per language; disallowed synonyms and calques belong in the "Не использовать" column (e.g., use «коллектор» for multi-layer reservoir, «непроницаемые слои» rather than «покрышки»/«прослои», «сопряжённая сетка» rather than «двойная сетка»).
- New unlisted terms must be registered with canonical Russian/English forms, symbol, and explanation.

## Planning & Vault Plan Discipline

All implementation plans (in `vault/plans/<id> <slug>.md`) and verification audits must be written in exhaustive, comprehensive detail covering every technical nuance, mathematical formula, boundary condition, affected `.hpp` template, and Catch2 test case. NEVER economize on tokens or summarize plans: the plan is the single reproducible source of truth across sessions.

Mandatory plan structure:
1. **Зафиксированные решения:** explicit numbered list of architectural, mathematical, and workflow decisions (В1, В2...) with rationale.
2. **Открытые вопросы и риски:** unresolved design points, alternative approaches, and failure modes requiring confirmation.
3. **Пошаговые атомарные фазы:** exact commands, file paths, and before/after code/text templates.
4. **Чеклист верификации и приёмки:** measurable acceptance criteria.

## Skills & Capabilities

Multi-step workflows are delegated to modular skills under `.agents/skills/<name>/SKILL.md` (root `AGENTS.md` keeps operational runbooks minimal).
- Legacy `CLAUDE.md` and `.claude/settings.json` are archival (kept only for backward compatibility with existing Claude Code `PostToolUse` PDF compilation on `reports/*.tex`). Do not expand legacy `.claude/` runbooks.

## Literature & Critical Review Protocol

Primary sources (PDFs): `refs/` | Literature notes: `vault/knowledge/literature/` | Indexes: `index-literature.md` (extended notes) & `cited-references.md` (short context-only notes) | BibTeX: `biblio/external.bib`, `biblio/author.bib`.
- Read full PDFs (extract pages via `.agents/skills/review-paper/scripts/extract_text.py` into `full text/`) and cite explicit equations, figures, tables, and page numbers. Never guess content from unreadable/un-OCR'd PDFs.
- Maintain strict separation: extended notes belong solely in `index-literature.md`, short notes solely in `cited-references.md`; link related works via `## See also` / `## См. также`.
- Operational skills: `/review-paper` and `/review-after` (including glossary proposals in `vault/knowledge/glossary.md`).

## Scientific Style & Text Verification

For `reports/*.tex`, `plans-2027/*.tex`, `.docx` reports, and journal manuscripts (`Submissions/`):
- **Style rules:** read `.agents/skills/scientific-style/SKILL.md` before drafting or reviewing prose; use `.` for decimals and en-dash `–` (`~--` in LaTeX).
- **Checkers (`.agents/scripts/`):** `text_check.py`, `check_tex.py`, `check_en.py`, `check_citations.py`, `verify_bib.py`.
- **Reviews, DOCX & papers:** `/review-manuscript` (profile `injector.md`), `/md-to-docx`, `/paper-submission`.

## Build, Test, LaTeX & Doxygen Discipline

```powershell
# 1. Configure and build root executables (LowCompressible, GasProducer)
cmake --preset default
cmake --build --preset release

# 2. Configure, build, and run Catch2 tests (standalone tests/ project)
cmake -B build_tests -S tests -G "Visual Studio 17 2022"
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure

# 3. Build Doxygen HTML + PDF artifacts
cmake --build build --target all-artifacts

# 4. Build plans-2027 LaTeX documents (LuaLaTeX, 3 passes)
powershell -NoProfile -ExecutionPolicy Bypass -File plans-2027/build.ps1 -Documents main,work-plan,details

# 5. Build reports/*.tex formulations (XeLaTeX, 2 passes)
xelatex -interaction=nonstopmode reports/gp_formulation.tex
```

- **Strict sequential test execution:** NEVER pass `-j`, `--parallel`, or `CTEST_PARALLEL_LEVEL` to `ctest` (tests share JSON/CSV files in `test_data/` and output paths).
- **Build failures:** When implementing code or fixing regressions, fix compilation/test failures and rebuild automatically without asking.
- **Warnings policy:** Do not suppress compiler warnings with ad-hoc `#pragma warning(disable:...)` in `Injector/` headers; fix root causes (external `deps/eigen` and `Catch2` are excluded). `/bigobj` is intentionally set on DLL targets (`LowCompressibleGPN`, `GasProducerGPN`).

## Commit Protocol & Attribution

Commits are executed by the user. Do not run `git add`, `git commit`, or `git push` without explicit instruction.
Exceptions:
- Planning workflows (`/plan-task` skill): commits only the task's `vault/` artifacts (`vault/plans/<id>*`, `vault/issues/<id>/`, `vault/roadmap/*.md`, `vault/00-home/index.md`) on the active base branch using explicit file paths.
- Autonomous implementation workflows (`/implement` skill): committed automatically on the isolated task branch in `.worktrees/<id>`.
- Branch merge workflows (`/merge` skill): merged strictly with `--no-ff` upon explicit user command ("мерж").

When committing:
- Format: `<type>: <concise description>` (`feat`, `fix`, `refactor`, `test`, `docs`, `vault`).
- Zero AI attribution: NEVER include `Co-Authored-By`, Claude, Gemini, Codex, OpenAI, or any AI/tool mentions in commit messages or PRs. All authorship belongs to the developer.
- Never use `git add .`, `git add -A`, or `git add --all`; stage explicit target file paths only.
- Never bypass hooks (`--no-verify`) without explicit request.

## Worktree Workflow & Task Branching

Every discrete task (`BUG`, `DEBT`, `FEAT`, `VAL`, `TOOL`, `RES`) is developed in an isolated worktree at `.worktrees/<id>` on a dedicated branch (`bug/<id>/<slug>`, `debt/<id>/<slug>`, `feat/<id>/<slug>`, `val/<id>/<slug>`, `tool/<id>/<slug>`, `res/<id>/<slug>`).
- **Base branch policy:** **The current active branch in the root working directory is always the base branch** (e.g., `project-setup`, `plan-2027-stage`, or `main`). All task branches start from and `--no-ff` merge back into that current active base branch.
- The root working directory remains on the base branch and never checks out individual task branches.
- **Git submodules in worktrees:** `deps/eigen` is a required submodule. When initializing `.worktrees/<id>`, run `git -C .worktrees/<id> submodule update --init --reference <REPO_ROOT>\.git\modules\deps\eigen deps/eigen`; run `git -C .worktrees/<id> submodule deinit -f deps/eigen` before `git worktree remove`.
- Every task modifying C++ code, tests, or formal documents must append an entry to `CHANGELOG.md` under `## [Unreleased]`.

## Obsidian Vault Integration & Task Registry

Path: `vault/` (inside repository root). Full structure, session start/end protocols, assertion-based note rules, and automatic knowledge harvesting are specified in `.agents/project/vault-guide.md`.

Six task registries in `vault/roadmap/` (single source of truth for IDs):
- `известные баги.md` (`BUG-NNN`)
- `технический долг.md` (`DEBT-NNN`)
- `планируемые фичи.md` (`FEAT-NNN`)
- `валидационные кейсы.md` (`VAL-NNN`)
- `инструменты проекта.md` (`TOOL-NNN` – strictly AI-agent infrastructure: `AGENTS.md`, `.agents/skills/`, hooks, verification scripts; computational/data scripts belong to `FEAT` or `RES`)
- `исследования и эксперименты.md` (`RES-NNN` – research tasks delivering a scientific conclusion in `vault/knowledge/` or `vault/issues/<id>/report.md`; merging the branch is optional)

## Workspace Exclusions

Local and generated artifacts excluded from git (`.gitignore`) and agent context (`.geminiignore`): `build/`, `build_tests/`, `build-vscode/`, `out/`, `bin/`, `.vs/`, `.vscode/`, `CMakeCache.txt`, `CMakeFiles/`, `*.exe`, `*.obj`, `*.pdb`, `*.ilk`, `*.lib`, `*.dll`, `*.exp`, LaTeX build files (`*.aux`, `*.log`, `*.synctex.gz`, `*.toc`, `*.out`, `*.bbl`, `*.blg`, `*.fls`, `*.fdb_latexmk`), `.worktrees/`, `_work/`, `.agents/update-backup/`, `vault/.obsidian/workspace*`.

## When Uncertain

1. Read `vault/00-home/index.md` and `vault/00-home/текущие приоритеты.md`.
2. If working on a physical/numerical module, check `.agents/project/architecture-map.md`, `.agents/project/models-and-notation.md`, and the matching note in `vault/atlas/` and `vault/knowledge/`.
3. Ask the user directly – never guess or fabricate behavior.
