#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Initialize a standardized paper submission directory and Git branch.

Usage:
    python .agents/skills/paper-submission/scripts/init_submission.py \
        --year 2026 --journal "jscf" [--topic "stability"] [--title "..."] \
        [--lang en|ru] [--root .] [--checkout] [--no-branch]
"""
import argparse
import datetime
import re
import subprocess
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8")

SLUG_RE = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")

MANUSCRIPT_GITIGNORE = """# LaTeX build artifacts inside Manuscript/
*.aux
*.bbl
*.bcf
*.blg
*.fdb_latexmk
*.fls
*.log
*.out
*.run.xml
*.synctex.gz
*.synctex(busy)
*.toc
*.lof
*.lot
*.nav
*.snm
*.vrb
*-blx.bib
"""

FIGS_GITIGNORE = """# Generated figure formats (reproducible from Figs/src/ or Figs/<folder>/)
*.pdf
*.eps
*.emf
*.png
*.svg
!src/
!src/**
!*/README.md
!*/plot_*
!*/data/
!*/data/**
!_common/
!_common/**
!build_all.*
!.gitignore
"""

DRAFTS_GITIGNORE = """# LaTeX build artifacts inside Drafts/
*.aux
*.bbl
*.bcf
*.blg
*.fdb_latexmk
*.fls
*.log
*.out
*.run.xml
*.synctex.gz
*.synctex(busy)
*.toc
*.lof
*.lot
*.nav
*.snm
*.vrb
*-blx.bib
"""

MAIN_TEX_EN = r"""%% Working manuscript for submission: Submissions/{year}/{slug}/
%% Target journal: {journal_upper}
%% Build from Manuscript/: latexmk -pdf main.tex
%% Glossary: vault/knowledge/glossary.md
\documentclass[12pt,a4paper]{{article}}
\usepackage[utf8]{{inputenc}}
\usepackage[T1]{{fontenc}}
\usepackage{{amsmath,amssymb,amsthm}}
\usepackage{{booktabs}}
\usepackage{{microtype}}
\usepackage[margin=25mm]{{geometry}}
\usepackage{{graphicx}}
\graphicspath{{{{../Figs/}}}}
\usepackage[backend=biber,style=numeric-comp,sorting=none]{{biblatex}}
\addbibresource{{../../../../biblio/author.bib}}
\addbibresource{{../../../../biblio/external.bib}}
\usepackage[hidelinks]{{hyperref}}

\DeclareMathOperator{{\Sh}}{{sh}}
\DeclareMathOperator{{\Ch}}{{ch}}
\DeclareMathOperator{{\Th}}{{th}}

\title{{{title}}}
\author{{Author Name}}
\date{{\today}}

\begin{{document}}
\maketitle

\begin{{abstract}}
%% TODO: Write self-contained abstract with main quantitative result.
\end{{abstract}}

\input{{sections/introduction}}

\printbibliography

\end{{document}}
"""

MAIN_TEX_RU = r"""%% Рабочая рукопись для подачи: Submissions/{year}/{slug}/
%% Целевой журнал: {journal_upper}
%% Сборка из папки Manuscript/: latexmk -pdf main.tex
%% Глоссарий: vault/knowledge/glossary.md
\documentclass[12pt,a4paper]{{article}}
\usepackage{{cmap}}
\usepackage[T2A]{{fontenc}}
\usepackage[utf8]{{inputenc}}
\usepackage[english,russian]{{babel}}
\usepackage{{amsmath,amssymb,amsthm}}
\usepackage{{booktabs}}
\usepackage{{microtype}}
\usepackage[margin=25mm]{{geometry}}
\usepackage{{graphicx}}
\graphicspath{{{{../Figs/}}}}
\usepackage[backend=biber,style=gost-numeric,sorting=none]{{biblatex}}
\addbibresource{{../../../../biblio/author.bib}}
\addbibresource{{../../../../biblio/external.bib}}
\usepackage[hidelinks]{{hyperref}}

\DeclareMathOperator{{\Sh}}{{sh}}
\DeclareMathOperator{{\Ch}}{{ch}}
\DeclareMathOperator{{\Th}}{{th}}

\title{{{title}}}
\author{{Имя Автора}}
\date{{\today}}

\begin{{document}}
\maketitle

\begin{{abstract}}
%% TODO: Написать самодостаточную аннотацию с главным количественным результатом.
\end{{abstract}}

\input{{sections/introduction}}

\printbibliography

\end{{document}}
"""

INTRO_TEX_EN = r"""\section{Introduction}
\label{sec:intro}

%% TODO: Draft introduction following the 6-step chain (problem -> existing approaches -> gap -> this work -> contribution -> paper structure).
"""

INTRO_TEX_RU = r"""\section{Введение}
\label{sec:intro}

%% TODO: Написать введение по цепочке из 6 звеньев (проблема -> существующие подходы -> пробел -> что делает работа -> цель и вклад -> структура статьи).
"""


def normalize_kebab(raw_value: str, field_name: str) -> str:
    cleaned = re.sub(r"[^a-z0-9]+", "-", raw_value.strip().lower()).strip("-")
    if not cleaned or not SLUG_RE.match(cleaned):
        raise ValueError(f"Invalid {field_name} '{raw_value}': must contain ASCII letters or digits.")
    return cleaned


def load_reference_template(skill_root: Path, filename: str) -> str:
    p = skill_root / "references" / filename
    if not p.is_file():
        raise FileNotFoundError(f"Missing reference template: {p}")
    return p.read_text(encoding="utf-8-sig").replace("\r\n", "\n")


def write_utf8_lf(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(content)


def ensure_git_branch(repo_root: Path, branch_name: str, checkout: bool) -> str:
    chk = subprocess.run(
        ["git", "-C", str(repo_root), "check-ref-format", "--branch", branch_name],
        capture_output=True,
        encoding="utf-8",
    )
    if chk.returncode != 0:
        raise RuntimeError(f"Invalid Git branch name '{branch_name}': {chk.stderr.strip()}")

    existing = subprocess.run(
        ["git", "-C", str(repo_root), "branch", "--list", branch_name],
        capture_output=True,
        encoding="utf-8",
        check=True,
    ).stdout.strip()
    if existing:
        raise RuntimeError(f"Git branch '{branch_name}' already exists.")

    if checkout:
        subprocess.run(
            ["git", "-C", str(repo_root), "checkout", "-b", branch_name],
            check=True,
            capture_output=True,
            encoding="utf-8",
        )
        return f"created and checked out '{branch_name}'"
    else:
        subprocess.run(
            ["git", "-C", str(repo_root), "branch", branch_name],
            check=True,
            capture_output=True,
            encoding="utf-8",
        )
        return f"created '{branch_name}' (without switching HEAD)"


def main() -> int:
    parser = argparse.ArgumentParser(description="Initialize a paper submission workspace.")
    parser.add_argument("--year", type=int, required=True, help="4-digit submission year (e.g. 2026)")
    parser.add_argument("--journal", required=True, help="Journal abbreviation or slug (e.g. jscf, pof)")
    parser.add_argument("--topic", default="", help="Optional topic suffix to disambiguate same-year submissions")
    parser.add_argument("--title", default="Working Title", help="Initial working title of the paper")
    parser.add_argument("--lang", choices=("en", "ru"), default="en", help="Manuscript language (default: en)")
    parser.add_argument("--root", default=".", help="Repository root directory (default: current directory)")
    parser.add_argument("--checkout", action="store_true", help="Switch working tree to the new paper/* branch")
    parser.add_argument("--no-branch", action="store_true", help="Skip creating the Git branch (folders and templates only)")
    args = parser.parse_args()

    if not (2000 <= args.year <= 2100):
        print(f"Error: --year must be between 2000 and 2100 (got {args.year}).", file=sys.stderr)
        return 1

    try:
        journal_slug = normalize_kebab(args.journal, "journal")
        topic_slug = normalize_kebab(args.topic, "topic") if args.topic.strip() else ""
    except ValueError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    full_slug = f"{journal_slug}-{topic_slug}" if topic_slug else journal_slug
    year_str = str(args.year)
    branch_name = f"paper/{year_str}/{full_slug}"

    repo_root = Path(args.root).resolve()
    skill_root = Path(__file__).resolve().parent.parent
    sub_dir = repo_root / "Submissions" / year_str / full_slug

    if sub_dir.exists() and any(sub_dir.iterdir()):
        print(f"Error: Target submission directory already exists and is non-empty: {sub_dir}", file=sys.stderr)
        return 1

    glossary_path = repo_root / "vault" / "knowledge" / "glossary.md"
    glossary_status = "found" if glossary_path.is_file() else "missing (will need vault/knowledge/glossary.md)"

    branch_status = "skipped (--no-branch)"
    if not args.no_branch:
        try:
            branch_status = ensure_git_branch(repo_root, branch_name, args.checkout)
        except Exception as exc:
            print(f"Error: {exc}", file=sys.stderr)
            return 1

    # Create directory structure
    for rel in ("Figs/src", "Manuscript/sections", "Drafts", "Submission", "AI-review"):
        (sub_dir / rel).mkdir(parents=True, exist_ok=True)
        gitkeep = sub_dir / rel / ".gitkeep"
        if rel in ("Figs/src", "Drafts", "Submission", "AI-review"):
            write_utf8_lf(gitkeep, "")

    # Populate templates
    today = datetime.date.today().isoformat()
    journal_profile = skill_root / "references" / "journals" / f"{journal_slug}.md"
    if journal_profile.is_file():
        guidelines_tpl = journal_profile.read_text(encoding="utf-8-sig").replace("\r\n", "\n")
        print(f"Loaded journal profile: references/journals/{journal_slug}.md")
    else:
        guidelines_tpl = load_reference_template(skill_root, "guidelines-template.md")

    guidelines_text = (
        guidelines_tpl.replace("<Journal Name>", journal_slug.upper())
        .replace("<abbr>", journal_slug)
        .replace("<year>", year_str)
        .replace("<slug>", full_slug)
    )
    write_utf8_lf(sub_dir / "guidelines.md", guidelines_text)

    prompt_tpl = load_reference_template(skill_root, "prompt-write-template.md")
    lang_label = "English" if args.lang == "en" else "Russian"
    prompt_text = (
        prompt_tpl.replace("<abbr>", journal_slug)
        .replace("<year>", year_str)
        .replace("<slug>", full_slug)
        .replace("<Title>", args.title)
        .replace("<Journal Name>", journal_slug.upper())
        .replace("<English | Russian>", lang_label)
        .replace("YYYY-MM-DD", today)
    )
    prompt_filename = f"prompt-write-{journal_slug}.md"
    write_utf8_lf(sub_dir / prompt_filename, prompt_text)

    # Populate Manuscript, Figs, and Drafts starter files
    write_utf8_lf(sub_dir / "Figs" / ".gitignore", FIGS_GITIGNORE)
    write_utf8_lf(sub_dir / "Manuscript" / ".gitignore", MANUSCRIPT_GITIGNORE)
    write_utf8_lf(sub_dir / "Drafts" / ".gitignore", DRAFTS_GITIGNORE)

    # Populate Figs helper utilities and starter plot template
    fig_export_src = skill_root / "resources" / "fig_export.py"
    if fig_export_src.is_file():
        write_utf8_lf(sub_dir / "Figs" / "src" / "fig_export.py", fig_export_src.read_text(encoding="utf-8"))
    plot_template_src = skill_root / "resources" / "plot_template.py"
    if plot_template_src.is_file():
        write_utf8_lf(sub_dir / "Figs" / "src" / "plot_template.py", plot_template_src.read_text(encoding="utf-8"))

    main_tpl = MAIN_TEX_EN if args.lang == "en" else MAIN_TEX_RU
    write_utf8_lf(
        sub_dir / "Manuscript" / "main.tex",
        main_tpl.format(year=year_str, slug=full_slug, journal_upper=journal_slug.upper(), title=args.title),
    )
    intro_tpl = INTRO_TEX_EN if args.lang == "en" else INTRO_TEX_RU
    write_utf8_lf(sub_dir / "Manuscript" / "sections" / "introduction.tex", intro_tpl)

    print(f"Submission initialized: Submissions/{year_str}/{full_slug}")
    print(f"Git branch: {branch_status}")
    print(f"Prompt file: Submissions/{year_str}/{full_slug}/{prompt_filename}")
    print(f"Glossary (vault/knowledge/glossary.md): {glossary_status}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
