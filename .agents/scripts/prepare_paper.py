#!/usr/bin/env python3
"""Единый stdlib-диспетчер подготовки статьи для навыка review-paper.

За один вызов выполняет:
  1. поиск PDF в refs/** и Submissions/**/refs/** (--pdf или --query);
  2. проверку дублей в vault/knowledge/literature/*.md без диакритики
     (Случай 1: new, Случай 2: promote, Случай 3: exists, ambiguous, unknown);
  3. при необходимости вызов extract_text.py (с сохранением ocr_layer:),
     чтение page_offset из meta.txt и вызов extract_structure.py
     --json --write-read-text --cite-freq --parse-refs [--page-offset <offset>];
  4. однократный read-only вызов search_project_citations.py;
  5. компактный текстовый дайджест (~25-40 строк) либо --json.

Только Python 3 stdlib; вызовы подпроцессов работают строго в UTF-8 (без shell=True).
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8")

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

import extract_text as et  # noqa: E402
import extract_structure as sps  # noqa: E402
import search_project_citations as spc  # noqa: E402

PAGE_SPLIT_RE = re.compile(r"(?=^=== стр\. \d+ ===\s*$)", re.MULTILINE)
YEAR_STEM_RE = re.compile(r"(1[89]\d{2}|20\d{2})(?:([a-z])(?![A-Za-z0-9]))?(?!\d)")
COLON_EQ_RE = re.compile(r"\u00f0\d+:\d+[a-z]?\u00de")
RAW_REF_HEADING_RE = re.compile(
    r"^\s*(?:References|Notes\s+and\s+references|Bibliography|Literature\s+Cited|Список\s+литературы)\s*$",
    re.IGNORECASE | re.MULTILINE,
)
RAW_NUMERIC_REF_RE = re.compile(r"(?:^|\s{2,})(\d{1,3})\.\s+[A-ZА-ЯЁ]", re.MULTILINE)
STOP_TOKENS = frozenset(
    {"the", "and", "for", "with", "from", "paper", "article", "pdf", "vol", "part", "rev"}
)


def _clean_dash(text: str) -> str:
    return text.replace("\u2014", "\u2013")


def _rel_posix(path: Path, repo_root: Path) -> str:
    try:
        return path.resolve().relative_to(repo_root.resolve()).as_posix()
    except ValueError:
        return path.as_posix()


def _parse_int_pages(spec: str) -> list[int]:
    """Разбирает '5, 7-8' или 'none' в отсортированный список int."""
    s = (spec or "").strip().lower()
    if not s or s == "none":
        return []
    out: set[int] = set()
    for part in re.split(r"[,;\s]+", s):
        if not part:
            continue
        m = re.match(r"^(\d+)[-\u2013](\d+)$", part)
        if m:
            a, b = int(m.group(1)), int(m.group(2))
            if a <= b:
                out.update(range(a, b + 1))
        elif part.isdigit():
            out.add(int(part))
    return sorted(out)


def _collect_searchable_pdfs(repo_root: Path) -> list[Path]:
    """Возвращает отсортированный список уникальных *.pdf в refs/** и Submissions/**/refs/**."""
    found: dict[str, Path] = {}
    refs_dir = repo_root / "refs"
    if refs_dir.is_dir():
        for p in sorted(refs_dir.rglob("*.pdf")):
            if p.is_file():
                found[str(p.resolve()).lower()] = p
    subs_dir = repo_root / "Submissions"
    if subs_dir.is_dir():
        for p in sorted(subs_dir.rglob("*.pdf")):
            if p.is_file() and "refs" in {part.lower() for part in p.relative_to(subs_dir).parts[:-1]}:
                found[str(p.resolve()).lower()] = p
    return sorted(found.values(), key=lambda p: _rel_posix(p, repo_root).lower())


def resolve_target_pdf(
    repo_root: Path,
    pdf_arg: str | None,
    query_arg: str | None,
) -> tuple[Path | None, list[str], str | None]:
    """Разрешает целевой PDF. Возвращает (path, candidates, error_message)."""
    if pdf_arg:
        raw = Path(pdf_arg)
        if raw.is_absolute():
            cand = raw
        else:
            cand = repo_root / raw
            if not cand.exists() and repo_root.parent.name == ".worktrees":
                cand = repo_root.parent.parent / raw
        if not cand.exists():
            return None, [], f"PDF не найден: {pdf_arg}"
        if not cand.is_file():
            return None, [], f"Указанный путь не является файлом: {pdf_arg}"
        return cand.resolve(), [], None

    if not query_arg or not query_arg.strip():
        return None, [], "Укажите --pdf <путь> либо --query <фрагмент>."

    q_norm = sps.strip_diacritics_and_ligatures(query_arg).strip().lower()
    all_pdfs = _collect_searchable_pdfs(repo_root)
    matches = [
        p
        for p in all_pdfs
        if q_norm in sps.strip_diacritics_and_ligatures(_rel_posix(p, repo_root)).lower()
    ]
    if not matches:
        return None, [], f"По запросу '{query_arg}' PDF в refs/** и Submissions/**/refs/** не найден."
    if len(matches) > 1:
        cands = [_rel_posix(p, repo_root) for p in matches]
        return None, cands, f"Неоднозначный запрос '{query_arg}': найдено {len(cands)} PDF."
    return matches[0].resolve(), [], None


def parse_meta_file(meta_path: Path) -> dict[str, Any]:
    """Разбирает meta.txt (ключи до pdfinfo: и блок raw_info после pdfinfo:)."""
    data: dict[str, Any] = {
        "source_file": "",
        "note": "",
        "total_pages": None,
        "read_pages": "",
        "page_offset": 0,
        "two_column": "unknown",
        "glyph_issues_pages": "none",
        "glyph_issues_summary": "",
        "cmap_math_pages": "none",
        "cmap_math_summary": "",
        "long_doc_flag": False,
        "ocr_layer": None,
        "warnings": [],
        "raw_info": "",
    }
    if not meta_path.is_file():
        return data
    text = meta_path.read_text(encoding="utf-8-sig", errors="replace")
    lines = text.splitlines()
    in_pdfinfo = False
    raw_lines: list[str] = []
    ocr_layers: list[str] = []
    for line in lines:
        stripped = line.strip()
        if not in_pdfinfo and stripped.lower() == "pdfinfo:":
            in_pdfinfo = True
            continue
        if in_pdfinfo:
            raw_lines.append(line)
            continue
        if ":" not in line:
            continue
        key, val = line.split(":", 1)
        k = key.strip().lower()
        v = val.strip()
        if k == "source_file":
            data["source_file"] = v.replace("\\", "/")
        elif k == "note":
            data["note"] = v.replace("\\", "/")
        elif k == "total_pages":
            data["total_pages"] = int(v) if v.isdigit() else None
        elif k == "read_pages":
            data["read_pages"] = v
        elif k == "page_offset":
            try:
                data["page_offset"] = int(v)
            except ValueError:
                data["page_offset"] = 0
        elif k == "two_column":
            data["two_column"] = v.lower() or "unknown"
        elif k == "glyph_issues_pages":
            data["glyph_issues_pages"] = v or "none"
        elif k == "glyph_issues_summary":
            data["glyph_issues_summary"] = v
        elif k == "cmap_math_pages":
            data["cmap_math_pages"] = v or "none"
        elif k == "cmap_math_summary":
            data["cmap_math_summary"] = v
        elif k == "long_doc_flag":
            data["long_doc_flag"] = v.lower() == "true"
        elif k == "ocr_layer":
            ocr_layers.append(v)
        elif k == "warnings" and v:
            data["warnings"].extend(w.strip() for w in v.split(";") if w.strip())
    if ocr_layers:
        data["ocr_layer"] = "; ".join(ocr_layers)
    data["raw_info"] = "\n".join(raw_lines).strip()
    return data


def find_existing_meta_by_pdf(
    lit_dir: Path,
    repo_root: Path,
    pdf_path: Path,
) -> tuple[Path | None, dict[str, Any]]:
    """Ищет папку в full text/*/meta.txt с точным совпадением source_file."""
    ft_dir = lit_dir / "full text"
    if not ft_dir.is_dir():
        return None, {}
    target_rel = _rel_posix(pdf_path, repo_root).lower()
    target_abs = pdf_path.resolve().as_posix().lower()
    for meta_file in sorted(ft_dir.glob("*/meta.txt")):
        meta = parse_meta_file(meta_file)
        sf = meta.get("source_file", "").lower()
        if not sf:
            continue
        if sf == target_rel or sf == target_abs:
            return meta_file.parent, meta
    return None, {}


def infer_author_year_candidates(pdf_stem: str) -> tuple[list[str], int | None, str]:
    """Извлекает (кандидаты_фамилий_от_последнего_к_первому, год, буквенный_суффикс) из имени PDF."""
    cleaned = sps.strip_diacritics_and_ligatures(pdf_stem)
    matches = list(YEAR_STEM_RE.finditer(cleaned))
    if not matches:
        return [], None, ""
    ym = matches[-1]
    year = int(ym.group(1))
    year_suffix = (ym.group(2) or "").lower()
    prefix = cleaned[: ym.start()]
    tokens = [
        t
        for t in re.split(r"[_\-\s]+", prefix)
        if len(t) >= 2 and re.search(r"[A-Za-zА-Яа-яЁё]", t) and t.lower() not in STOP_TOKENS
    ]
    # В именах вида author_coauthor2020 первый автор чаще всего стоит перед годом.
    candidates = list(dict.fromkeys(sps.normalize_author_key(t) for t in reversed(tokens)))
    return [c for c in candidates if c], year, year_suffix


def _classify_status(status_str: str) -> str:
    low = (status_str or "").strip().lower()
    if low.startswith("расширенная"):
        return "exists"
    if low.startswith("краткая"):
        return "promote"
    return "exists"


def check_duplicate_in_vault(
    repo_root: Path,
    lit_dir: Path,
    pdf_path: Path,
    author_override: str | None,
    year_override: int | None,
    meta_dir: Path | None,
    meta_data: dict[str, Any],
) -> dict[str, Any]:
    """Классифицирует дубль: new | promote | exists | ambiguous | unknown."""
    result: dict[str, Any] = {
        "dup_case": "unknown",
        "existing_note": None,
        "existing_note_stem": None,
        "duplicate_candidates": [],
        "author_query": None,
        "year_query": None,
    }

    # 1. Прямая привязка через meta.txt (наиболее надёжна, включая author_coauthor2020.pdf).
    note_rel = meta_data.get("note", "") if meta_data else ""
    if note_rel:
        note_path = repo_root / note_rel
        if note_path.is_file():
            content = note_path.read_text(encoding="utf-8-sig", errors="replace")
            fm = sps._parse_vault_frontmatter_lite(content)
            dup_case = _classify_status(fm.get("status", ""))
            result["dup_case"] = dup_case
            result["existing_note"] = _rel_posix(note_path, repo_root)
            result["existing_note_stem"] = note_path.stem
            if author_override:
                result["author_query"] = spc.extract_first_surname(author_override)
            elif fm.get("author"):
                result["author_query"] = spc.extract_first_surname(fm["author"])
            if year_override is not None:
                result["year_query"] = year_override
            else:
                try:
                    _, n_year, _ = spc.parse_note_metadata(repo_root, result["existing_note"])
                    result["year_query"] = n_year
                except (FileNotFoundError, ValueError):
                    ym = YEAR_STEM_RE.search(fm.get("year", ""))
                    result["year_query"] = int(ym.group(1)) if ym else None
            return result

    # 2. Определение (author, year, year_suffix) из явных флагов или имени PDF.
    inferred_cands, inferred_year, inferred_suffix = infer_author_year_candidates(pdf_path.stem)
    if author_override:
        cands = [sps.normalize_author_key(spc.extract_first_surname(author_override))]
        display_author = spc.extract_first_surname(author_override)
    else:
        cands = inferred_cands
        display_author = inferred_cands[0] if inferred_cands else None
    year = year_override if year_override is not None else inferred_year
    year_suffix = "" if year_override is not None else inferred_suffix

    result["author_query"] = display_author
    result["year_query"] = year

    if not cands or year is None:
        return result

    # 3. Поиск без диакритики среди заметок vault/knowledge/literature/*.md.
    index = sps.scan_vault_notes_index(lit_dir, repo_root=repo_root)
    year_str = str(year)
    for cand in cands:
        hits = [
            entry
            for entry in index
            if entry["year_digits"] == year_str
            and (
                entry["surname_norm"] == cand
                or (entry["surname_norm"].split() and entry["surname_norm"].split()[0] == cand)
            )
        ]
        if len(hits) > 1 and year_suffix:
            suffix_hits = [h for h in hits if h.get("year_suffix", "").lower() == year_suffix]
            if suffix_hits:
                hits = suffix_hits
        if len(hits) == 1:
            hit = hits[0]
            result["dup_case"] = _classify_status(hit["status"])
            result["existing_note"] = hit["rel_path"]
            result["existing_note_stem"] = hit["stem"]
            result["author_query"] = spc.extract_first_surname(author_override) if author_override else cand
            return result
        if len(hits) > 1:
            result["dup_case"] = "ambiguous"
            result["duplicate_candidates"] = [h["rel_path"] for h in hits]
            result["author_query"] = spc.extract_first_surname(author_override) if author_override else cand
            return result

    result["dup_case"] = "new"
    return result


def _run_subprocess(cmd: list[str], cwd: Path) -> subprocess.CompletedProcess[str]:
    env = dict(os.environ)
    env["PYTHONUTF8"] = "1"
    return subprocess.run(
        cmd,
        cwd=str(cwd),
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        env=env,
        check=False,
    )


def _compute_eq_verify_pages(text_path: Path, raw_info: str) -> tuple[list[str], str]:
    if not text_path.is_file():
        return [], "none"
    raw_text = text_path.read_text(encoding="utf-8-sig", errors="replace")
    chunks = [c for c in PAGE_SPLIT_RE.split(raw_text) if c.strip()]
    if not chunks:
        return [], "none"
    warns, eq_pages = et._analyze_ocr_diagnostics(chunks, raw_info)
    return warns, et.format_page_ranges(eq_pages)


def _inspect_extra_warnings(
    text_path: Path,
    inv_data: dict[str, Any],
    refs_data: dict[str, Any] | None,
) -> list[str]:
    warns: list[str] = []
    rs = inv_data.get("refs_summary") or {}
    for w in rs.get("warnings") or []:
        if w not in warns:
            warns.append(_clean_dash(str(w)))

    raw_text = text_path.read_text(encoding="utf-8-sig", errors="replace") if text_path.is_file() else ""

    if refs_data and refs_data.get("style") == "numeric":
        for w in refs_data.get("warnings") or []:
            cw = _clean_dash(str(w))
            if cw not in warns:
                warns.append(cw)
        entries = refs_data.get("entries") or []
        nums = sorted(
            {
                int(e["ref_num"])
                for e in entries
                if e.get("ref_num") is not None and str(e["ref_num"]).isdigit()
            }
        )
        raw_max = 0
        if raw_text:
            matches = list(RAW_REF_HEADING_RE.finditer(raw_text))
            if matches:
                tail = raw_text[matches[-1].start() :]
                raw_nums = [int(n) for n in RAW_NUMERIC_REF_RE.findall(tail)]
                if raw_nums:
                    raw_max = max(raw_nums)
        if nums:
            missing = sorted(set(range(1, max(nums) + 1)) - set(nums))
            if missing or raw_max > len(nums):
                miss_txt = str(missing[:12]) + ("..." if len(missing) > 12 else "")
                warns.append(
                    f"[WARN_REFS_GAP] Неполный разбор нумерованного списка литературы: "
                    f"found={len(nums)}, max_in_index={max(nums)}, raw_max={raw_max}, missing={miss_txt}"
                )

    eqs = inv_data.get("equations") or []
    if len(eqs) == 0 and raw_text:
        colon_hits = COLON_EQ_RE.findall(raw_text)
        if colon_hits:
            warns.append(
                f"[WARN_EQS_COLON_UNPARSED] inventory.json содержит eqs=0, "
                f"но в raw text.txt найдено {len(colon_hits)} номеров уравнений вида ðM:NÞ"
            )
    return warns


def _format_digest(payload: dict[str, Any]) -> str:
    dup_labels = {
        "new": "Случай 1 – новая работа",
        "promote": "Случай 2 – повышение краткой заметки (имя файла сохранить!)",
        "exists": "Случай 3 – расширенная заметка уже существует",
        "ambiguous": "Неоднозначность – несколько заметок с тем же автором и годом",
        "unknown": "Автор/год не определены автоматически",
    }
    inv = payload["inventory_summary"]
    refs_desc = "none"
    if inv["refs_total"] is not None:
        refs_desc = (
            f"style={inv['refs_style']}, total={inv['refs_total']}, "
            f"matched={inv['refs_matched_in_vault']}, unmatched_freq={inv['refs_unmatched_frequent']}"
        )
    by_area = payload["project_citations_by_area"]
    area_str = ", ".join(f"{k}={v}" for k, v in by_area.items()) if by_area else "none"
    lines = [
        f"PDF: {payload['pdf_path']}",
        f"dup_case: {payload['dup_case']} ({dup_labels.get(payload['dup_case'], payload['dup_case'])})",
        f"existing_note: {payload['existing_note'] or 'none'}",
        f"out_dir: {payload['out_dir'] or 'none'}",
        f"extracted: {str(payload['extracted']).lower()}",
        f"action: {payload['action_hint']}",
    ]
    if payload["duplicate_candidates"]:
        lines.append("duplicate_candidates:")
        for c in payload["duplicate_candidates"]:
            lines.append(f"  - {c}")
    lines.extend(
        [
            (
                f"pages: total={payload['total_pages']} | page_offset={payload['page_offset']} | "
                f"two_column={payload['two_column']} | long_doc_flag={str(payload['long_doc_flag']).lower()}"
            ),
            (
                f"visual_check_pages: {payload['visual_check_pages']} "
                f"(required={str(payload['visual_check_required']).lower()}) | "
                f"glyph_issues={payload['glyph_issues_pages']} | eq_verify={payload['eq_verify_pages']}"
            ),
            f"cmap_math_pages: {payload['cmap_math_pages']} (info only – mass PNG render NOT required)",
        ]
    )
    if payload["ocr_layer"]:
        lines.append(f"ocr_layer: {payload['ocr_layer']}")
    lines.append(
        f"inventory: eqs={inv['equations']} | secs={inv['sections']} | "
        f"figs={inv['figures']} | tables={inv['tables']} | refs=({refs_desc})"
    )
    if payload["project_citations_count"] is None:
        lines.append("project_citations: skipped (author/year unknown)")
    else:
        lines.append(f"project_citations: total={payload['project_citations_count']} ({area_str})")
        for item in payload["project_citations_preview"]:
            lines.append(f"  - {item}")
    if payload["warnings"]:
        lines.append("warnings:")
        for w in payload["warnings"]:
            lines.append(f"  - {w}")
    else:
        lines.append("warnings: none")
    return _clean_dash("\n".join(lines))


def build_arg_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Единый скрипт-диспетчер подготовки статьи для /review-paper."
    )
    src = parser.add_mutually_exclusive_group(required=True)
    src.add_argument("--pdf", help="Путь к файлу PDF (относительный или абсолютный).")
    src.add_argument("--query", help="Подстрока для поиска PDF в refs/** и Submissions/**/refs/**.")
    parser.add_argument("--author", help="Явная фамилия первого автора (без диакритики).")
    parser.add_argument("--year", type=int, help="Явный год публикации (YYYY).")
    parser.add_argument("--note-name", help="Имя будущей заметки без .md (для Случая 1).")
    parser.add_argument("--force", action="store_true", help="Переизвлечь text.txt/meta.txt даже в Случае 3.")
    parser.add_argument("--dry-run", action="store_true", help="Read-only режим без записи файлов.")
    parser.add_argument("--json", action="store_true", help="Вывести результат в формате JSON.")
    parser.add_argument("--repo-root", default=".", help="Корень репозитория (по умолчанию '.').")
    parser.add_argument("--max-cite-preview", type=int, default=5, help="Максимум строк превью цитирований.")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_arg_parser().parse_args(argv)
    if args.year is not None and not (1800 <= args.year <= 2100):
        print(f"Ошибка: некорректный год публикации {args.year}.", file=sys.stderr)
        return 2

    repo_root = Path(args.repo_root).resolve()
    lit_dir = repo_root / "vault" / "knowledge" / "literature"

    pdf_path, query_candidates, err = resolve_target_pdf(repo_root, args.pdf, args.query)
    if err or pdf_path is None:
        if args.json:
            print(
                json.dumps(
                    {
                        "error": _clean_dash(err or "PDF не найден"),
                        "candidates": query_candidates,
                    },
                    ensure_ascii=False,
                    indent=2,
                )
            )
        else:
            print(_clean_dash(err or "PDF не найден"), file=sys.stderr)
            for c in query_candidates:
                print(f"  - {c}", file=sys.stderr)
        return 2

    meta_dir, existing_meta = find_existing_meta_by_pdf(lit_dir, repo_root, pdf_path)
    dup = check_duplicate_in_vault(
        repo_root=repo_root,
        lit_dir=lit_dir,
        pdf_path=pdf_path,
        author_override=args.author,
        year_override=args.year,
        meta_dir=meta_dir,
        meta_data=existing_meta,
    )
    dup_case = dup["dup_case"]
    warnings: list[str] = []

    if dup_case == "ambiguous":
        msg = "Найдено несколько заметок с одинаковыми (author, year); уточните --note-name/--author или разрешите вручную."
        payload_err = {
            "pdf_path": _rel_posix(pdf_path, repo_root),
            "dup_case": "ambiguous",
            "duplicate_candidates": dup["duplicate_candidates"],
            "error": msg,
        }
        if args.json:
            print(json.dumps(payload_err, ensure_ascii=False, indent=2))
        else:
            print(msg, file=sys.stderr)
            for c in dup["duplicate_candidates"]:
                print(f"  - {c}", file=sys.stderr)
        return 2

    # Определение целевого каталога full text
    if dup_case in ("promote", "exists") and dup["existing_note_stem"]:
        out_dir: Path | None = meta_dir if meta_dir is not None else (lit_dir / "full text" / dup["existing_note_stem"])
        note_arg = dup["existing_note"] or ""
    elif args.note_name:
        clean_name = args.note_name.strip().removesuffix(".md")
        out_dir = lit_dir / "full text" / clean_name
        note_arg = f"vault/knowledge/literature/{clean_name}.md"
    elif meta_dir is not None:
        out_dir = meta_dir
        note_arg = existing_meta.get("note", "")
    else:
        out_dir = repo_root / "_work" / "prepare_paper" / pdf_path.stem
        note_arg = ""
        warnings.append(
            "[WARN_TEMP_OUT_DIR] --note-name не задан: временный каталог _work/prepare_paper/"
            f"{pdf_path.stem} (перед Фазой 4 повторите с --note-name \"<Author Year – topic>\")"
        )

    if dup_case == "unknown":
        warnings.append(
            "[WARN_AUTHOR_YEAR_UNKNOWN] Не удалось вывести (author, year) из имени PDF/meta.txt; "
            "передайте --author и --year для проверки дублей и поиска цитирований"
        )

    # Решение об извлечении
    should_extract = not args.dry_run and (dup_case != "exists" or args.force)
    extracted = False

    if should_extract and out_dir is not None:
        pdf_arg_for_extract = _rel_posix(pdf_path, repo_root)
        extract_cmd = [
            sys.executable,
            str(SCRIPTS_DIR / "extract_text.py"),
            "--pdf",
            pdf_arg_for_extract,
            "--out-dir",
            str(out_dir),
        ]
        if note_arg:
            extract_cmd.extend(["--note", note_arg])
        res_ext = _run_subprocess(extract_cmd, cwd=repo_root)
        if res_ext.returncode != 0:
            print(
                _clean_dash(f"[ERROR] extract_text.py завершился с кодом {res_ext.returncode}: {res_ext.stderr or res_ext.stdout}"),
                file=sys.stderr,
            )
            return 1
        meta_after = parse_meta_file(out_dir / "meta.txt")
        scan_cmd = [
            sys.executable,
            str(SCRIPTS_DIR / "extract_structure.py"),
            "--text",
            str(out_dir / "text.txt"),
            "--json",
            "--write-read-text",
            "--cite-freq",
            "--parse-refs",
            "--lit-dir",
            str(lit_dir),
        ]
        if meta_after["page_offset"] != 0:
            scan_cmd.extend(["--page-offset", str(meta_after["page_offset"])])
        res_scan = _run_subprocess(scan_cmd, cwd=repo_root)
        if res_scan.returncode != 0:
            print(
                _clean_dash(f"[ERROR] extract_structure.py завершился с кодом {res_scan.returncode}: {res_scan.stderr or res_scan.stdout}"),
                file=sys.stderr,
            )
            return 1
        extracted = True

    # Чтение метаданных, структуры и eq_verify_pages (read-only)
    meta = parse_meta_file(out_dir / "meta.txt") if out_dir is not None else parse_meta_file(Path("__missing__"))
    text_path = out_dir / "text.txt" if out_dir is not None else Path("__missing__")
    inv_json_path = out_dir / "inventory.json" if out_dir is not None else Path("__missing__")
    refs_json_path = out_dir / "refs_index.json" if out_dir is not None else Path("__missing__")

    inv_data: dict[str, Any] = {}
    if inv_json_path.is_file():
        inv_data = json.loads(inv_json_path.read_text(encoding="utf-8-sig"))
    refs_data: dict[str, Any] | None = None
    if refs_json_path.is_file():
        refs_data = json.loads(refs_json_path.read_text(encoding="utf-8-sig"))

    diag_warnings, eq_verify_str = _compute_eq_verify_pages(text_path, meta["raw_info"])
    for w in meta["warnings"]:
        cw = _clean_dash(w)
        if cw not in warnings:
            warnings.append(cw)
    if not meta["warnings"] and diag_warnings:
        for w in diag_warnings:
            cw = _clean_dash(w)
            if cw not in warnings:
                warnings.append(cw)

    warnings.extend(_inspect_extra_warnings(text_path, inv_data, refs_data))

    # Согласование с extract_text.py:434-442 – eq_verify_pages поднимается только при сработавшем пороге warnings.
    has_ocr_warning = bool(meta["warnings"] or diag_warnings)
    if not has_ocr_warning:
        eq_verify_str = "none"

    glyph_nums = _parse_int_pages(meta["glyph_issues_pages"])
    eq_verify_nums = _parse_int_pages(eq_verify_str)
    visual_nums = sorted(set(glyph_nums) | set(eq_verify_nums))
    visual_str = et.format_page_ranges(visual_nums) if visual_nums else "none"
    visual_required = bool(visual_nums or has_ocr_warning)

    # Однократный поиск цитирований в проекте
    cite_count: int | None = None
    cite_by_area: dict[str, int] = {}
    cite_preview: list[str] = []
    if dup["author_query"] and dup["year_query"] is not None:
        skip_note_path = (repo_root / dup["existing_note"]) if dup["existing_note"] else None
        report = spc.search_project(
            repo_root=repo_root,
            author=str(dup["author_query"]),
            year=int(dup["year_query"]),
            skip_note_path=skip_note_path,
            max_hits_per_file=20,
        )
        cite_count = len(report.hits)
        for area, stats in report.summary.items():
            h_cnt = int(stats.get("hits", 0))
            if h_cnt > 0:
                cite_by_area[area] = h_cnt
        limit = max(0, args.max_cite_preview)
        for hit in report.hits[:limit]:
            snippet = _clean_dash(re.sub(r"\s+", " ", hit.context).strip())
            if len(snippet) > 100:
                snippet = snippet[:97] + "..."
            cite_preview.append(f"[{hit.area}] {hit.file} ({hit.confidence}): {snippet}")
        for w in report.warnings:
            cw = _clean_dash(w)
            if cw not in warnings:
                warnings.append(cw)

    if dup_case == "exists" and not args.force:
        action_hint = "STOP: extended note exists; ask user to supplement or cancel (use --force to re-extract)"
    elif dup_case == "promote":
        action_hint = "PROMOTE: rewrite brief note in place without renaming file; read text_read.txt"
    elif args.dry_run:
        action_hint = "DRY-RUN: no files written; re-run without --dry-run to extract"
    elif dup_case == "new":
        action_hint = "NEW: read text_read.txt and create extended note (reuse project_citations in Phase 5)"
    else:
        action_hint = "REVIEW: inspect warnings and pass --author/--year/--note-name if needed"

    rs = inv_data.get("refs_summary") or {}
    payload: dict[str, Any] = {
        "pdf_path": _rel_posix(pdf_path, repo_root),
        "dup_case": dup_case,
        "existing_note": dup["existing_note"],
        "duplicate_candidates": dup["duplicate_candidates"],
        "author_query": dup["author_query"],
        "year_query": dup["year_query"],
        "out_dir": _rel_posix(out_dir, repo_root) if out_dir is not None else None,
        "extracted": extracted,
        "action_hint": action_hint,
        "total_pages": meta["total_pages"],
        "page_offset": meta["page_offset"],
        "two_column": meta["two_column"],
        "long_doc_flag": meta["long_doc_flag"],
        "glyph_issues_pages": meta["glyph_issues_pages"],
        "cmap_math_pages": meta["cmap_math_pages"],
        "eq_verify_pages": eq_verify_str,
        "visual_check_pages": visual_str,
        "visual_check_required": visual_required,
        "ocr_layer": meta["ocr_layer"],
        "inventory_summary": {
            "equations": len(inv_data.get("equations") or []),
            "sections": len(inv_data.get("sections") or []),
            "figures": len(inv_data.get("figures") or []),
            "tables": len(inv_data.get("tables") or []),
            "refs_style": rs.get("style") or (refs_data.get("style") if refs_data else None),
            "refs_total": rs.get("total_entries") if rs else (refs_data.get("total_entries") if refs_data else None),
            "refs_matched_in_vault": rs.get("matched_in_vault") if rs else (refs_data.get("matched_in_vault") if refs_data else None),
            "refs_unmatched_frequent": rs.get("unmatched_frequent_count") if rs else (refs_data.get("unmatched_frequent_count") if refs_data else None),
        },
        "project_citations_count": cite_count,
        "project_citations_by_area": cite_by_area,
        "project_citations_preview": cite_preview,
        "warnings": warnings,
        "artifacts": {
            "text": _rel_posix(text_path, repo_root) if text_path.is_file() else None,
            "text_read": _rel_posix(out_dir / "text_read.txt", repo_root) if out_dir and (out_dir / "text_read.txt").is_file() else None,
            "meta": _rel_posix(out_dir / "meta.txt", repo_root) if out_dir and (out_dir / "meta.txt").is_file() else None,
            "inventory_md": _rel_posix(out_dir / "inventory.md", repo_root) if out_dir and (out_dir / "inventory.md").is_file() else None,
            "inventory_json": _rel_posix(inv_json_path, repo_root) if inv_json_path.is_file() else None,
            "refs_index_json": _rel_posix(refs_json_path, repo_root) if refs_json_path.is_file() else None,
        },
    }

    if args.json:
        print(json.dumps(payload, ensure_ascii=False, indent=2))
    else:
        print(_format_digest(payload))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
