# -*- coding: utf-8 -*-
"""Детерминированный аудит полноты, ссылок, стиля и проектных пересечений заметок литературы."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from extract_structure import build_structure  # noqa: E402

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

FM_RE = re.compile(r"\A---\s*\n(.*?)\n---\s*\n", re.DOTALL)
EXCLUDED_NOTES = {"index-literature.md", "cited-references.md"}

RANGE_NUM_RE = re.compile(r"\b(\d+)\s*[–\-]\s*(\d+)\b")
EQ_RANGE_RE = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?)\)\s*[–\-]\s*\(([A-Z]?\d+(?:\.\d+)?)\)")
EQ_REF_RE = re.compile(
    r"(?:Eqs?\.?|Equations?|уравнени[еяй]|формул[аые])\s*\(?([A-Z]?\d+(?:\.\d+)?[a-z]?)\)?|"
    r"\(([A-Z]?\d+\.\d+[a-z]?)\)",
    re.IGNORECASE,
)
TAB_REF_RE = re.compile(r"\b(?:Tables?|Tab\.?|Табл(?:иц[аыеу])?\.?)\s+([IVXLC]+|\d+)\b", re.IGNORECASE)
FIG_REF_RE = re.compile(r"\b(?:Figs?\.?|Figures?|Рис(?:унок|унке|унка)?\.?)\s+(\d+)\b", re.IGNORECASE)
APPENDIX_MENTION_RE = re.compile(r"\b(?:Appendix|Приложение|приложени[иея])\b", re.IGNORECASE)
NOMEN_MENTION_RE = re.compile(r"\b(?:Nomenclature|List\s+of\s+Symbols|Обозначени[яй]|Notation\s+conflicts)\b", re.IGNORECASE)

READ_RE = re.compile(r"(\d+)\s*[–\-]\s*(\d+)")
ANCHOR_LINE_RE = re.compile(r"(?im)^.*?\b(?:Направление|Приоритет|Положение)\s+\d+.*$")
VERBS = ("подтверждает", "уточняет", "ставит под вопрос")

FIG_VAL_LINE_RE = re.compile(
    r"(?i)(?:Fig(?:ure)?\.?|рис\.?)\s*\d+[^\n.]{0,60}(?:≈|~|\b\d+(?:\.\d+)?\s*(?:%|m|mm|cm|Pa|bar|MPa|K|s|hr|м|мм|Па|бар|МПа|К|с|ч)\b)"
)
VISUAL_TAG_RE = re.compile(
    r"(?i)(?:visual\s+estimate|read\s+from\s+(?:fig|plot|graph)|оценено\s+по\s+рис|снято\s+с\s+график|оценка\s+по\s+рис|по\s+графику)"
)
FLUFF_RE = re.compile(
    r"(?i)\b(?:отличная\s+статья|блестящ\w+|превосходн\w+|весьма\s+важн\w+|"
    r"excellent\s+paper|remarkably|comprehensive\s+and\s+rigorous|groundbreaking)\b"
)
GOOD_AGREE_RE = re.compile(r"(?i)\b(?:good\s+agreement|хорошее\s+согласование|отлично\s+согласуется)\b")
NUMBER_RE = re.compile(r"\d+(?:\.\d+)?\s*%|\±|\b(?:RMSE|MAE|AAD|R\^2|error|погрешност)", re.IGNORECASE)

REF_SEC_RE = re.compile(r"(?ms)^##\s+(?:References|Ссылается на)\s*\n(.*?)(?=^##\s|\Z)")
EXCL_SEC_RE = re.compile(r"(?ms)^##\s+(?:Excluded\s+references|Исключённые\s+ссылки)\s*\n(.*?)(?=^##\s|\Z)")
WIKILINK_RE = re.compile(r"\[\[([^\]]+)\]\]")
COLLOC_MARKER_RE = re.compile(r"(?i)(?:оборот|collocation)")

STRICT_CODES = {
    "UNCOVERED_EQ",
    "UNCOVERED_TABLE",
    "UNCOVERED_FIG",
    "UNCOVERED_APPENDIX",
    "UNCOVERED_NOMENCLATURE",
    "PHANTOM_TABLE",
    "PHANTOM_FIG",
    "READ_PAGES_MISMATCH",
    "DOUBLE_VERB_ANCHOR",
}


def find_repo_root(start: Path) -> Path:
    cur = start.resolve()
    for p in (cur, *cur.parents):
        if (p / "vault" / "knowledge" / "literature").exists() and (p / "biblio" / "external.bib").exists():
            return p
    raise FileNotFoundError("Не найден корень репозитория (vault/knowledge/literature и biblio/external.bib)")


def parse_frontmatter(raw: str) -> tuple[dict[str, str], str]:
    m = FM_RE.match(raw)
    if not m:
        return {}, raw
    fm: dict[str, str] = {}
    for line in m.group(1).splitlines():
        if ":" in line and not line.lstrip().startswith("#"):
            k, v = line.split(":", 1)
            fm[k.strip().lower()] = v.strip().strip('"').strip("'")
    return fm, raw[m.end():]


def is_russian_note(body: str) -> bool:
    return bool(re.search(r"(?m)^##\s+(?:Задача|Метод|Результаты|Замечания)\s*$", body))


def collect_eq_mentions(body: str) -> set[str]:
    found: set[str] = set()
    for m in EQ_RANGE_RE.finditer(body):
        a, b = m.group(1), m.group(2)
        if "." in a and "." in b and a.split(".")[0] == b.split(".")[0]:
            prefix = a.split(".")[0]
            try:
                lo, hi = int(a.split(".")[1]), int(b.split(".")[1])
                if 0 <= hi - lo <= 50:
                    for k in range(lo, hi + 1):
                        found.add(f"{prefix}.{k}")
                    continue
            except ValueError:
                pass
        elif a.isdigit() and b.isdigit():
            lo, hi = int(a), int(b)
            if 0 <= hi - lo <= 50:
                for k in range(lo, hi + 1):
                    found.add(str(k))
                continue
        found.add(a)
        found.add(b)
    for m in EQ_REF_RE.finditer(body):
        val = m.group(1) or m.group(2)
        if val:
            found.add(val)
    # Разбор LaTeX \tag{...}, включая диапазоны вроде \tag{2.3–2.4} и \tag{A.2–A.3}
    for m in re.finditer(r"\\tag\{([^}]+)\}", body):
        raw_tag = m.group(1).strip()
        mr = re.fullmatch(
            r"([A-Z]\.\d+|[A-Z]?\d+(?:\.\d+)?)\s*[–\-]\s*([A-Z]\.\d+|[A-Z]?\d+(?:\.\d+)?)",
            raw_tag,
        )
        if mr:
            a, b = mr.group(1), mr.group(2)
            if "." in a and "." in b and a.split(".")[0] == b.split(".")[0]:
                prefix = a.split(".")[0]
                try:
                    lo, hi = int(a.split(".")[1]), int(b.split(".")[1])
                    if 0 <= hi - lo <= 50:
                        for k in range(lo, hi + 1):
                            found.add(f"{prefix}.{k}")
                        continue
                except ValueError:
                    pass
            elif a.isdigit() and b.isdigit():
                lo, hi = int(a), int(b)
                if 0 <= hi - lo <= 50:
                    for k in range(lo, hi + 1):
                        found.add(str(k))
                    continue
            found.add(a)
            found.add(b)
        else:
            for part in re.split(r"[,;\s]+", raw_tag):
                if part:
                    found.add(part)
    # Также учитывать явное перечисление номеров в блоке ## Coverage / ## Verification Pages
    for m in re.finditer(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)", body):
        found.add(m.group(1))
    return found


def collect_numbered_mentions(body: str, pattern: re.Pattern[str], label_re: str) -> set[str]:
    found = {m.group(1).upper() if m.group(1).isalpha() else m.group(1) for m in pattern.finditer(body)}
    for m in re.finditer(rf"(?i){label_re}\s+(\d+)\s*[–\-]\s*(\d+)", body):
        lo, hi = int(m.group(1)), int(m.group(2))
        if 0 <= hi - lo <= 50:
            for k in range(lo, hi + 1):
                found.add(str(k))
    return found


def check_glossary(gloss_path: Path, bibkey: str) -> tuple[int, int]:
    if not gloss_path.exists() or not bibkey:
        return 0, 0
    text = gloss_path.read_text(encoding="utf-8-sig", errors="replace")
    terms = 0
    collocs = 0
    in_colloc_sec = False
    for line in text.splitlines():
        if line.startswith("## "):
            in_colloc_sec = bool(COLLOC_MARKER_RE.search(line))
            continue
        if line.startswith("|") and re.search(rf"\b{re.escape(bibkey)}\b", line):
            cols = line.split("|")
            desc = cols[5] if len(cols) > 5 else line
            if in_colloc_sec or COLLOC_MARKER_RE.search(desc):
                collocs += 1
            else:
                terms += 1
    return terms, collocs


def scan_project_hits(root: Path, bibkey: str, doi: str, surname: str, year: str) -> list[dict]:
    patterns: list[str] = []
    if bibkey:
        patterns.append(re.escape(bibkey))
    if doi:
        patterns.append(re.escape(doi))
    if surname and year:
        patterns.append(rf"{re.escape(surname)}[^\n]{{0,30}}\b{re.escape(year)}\b")
    if not patterns:
        return []
    combo = re.compile("|".join(patterns), re.IGNORECASE)

    candidates: list[Path] = []
    for glob_pat in (
        "reports/**/*.tex",
        "plans-2027/**/*.tex",
        "vault/knowledge/math/*.md",
        "vault/knowledge/physics-to-code/*.md",
        "vault/issues/*/00-draft.md",
    ):
        candidates.extend(sorted(root.glob(glob_pat)))

    hits: list[dict] = []
    for path in candidates:
        try:
            text = path.read_text(encoding="utf-8-sig", errors="replace")
        except OSError:
            continue
        matched_lines = [
            idx + 1 for idx, line in enumerate(text.splitlines()) if combo.search(line)
        ]
        if matched_lines:
            hits.append(
                {"file": path.relative_to(root).as_posix(), "lines": matched_lines[:15]}
            )
    return hits


def find_bibkey_in_bib(bib_path: Path, fm: dict[str, str]) -> str:
    if not bib_path.exists():
        return fm.get("bibkey", "")
    bib_text = bib_path.read_text(encoding="utf-8-sig", errors="replace")
    if fm.get("bibkey"):
        key = fm["bibkey"]
        return key if re.search(rf"(?m)^@\w+\{{{re.escape(key)},", bib_text) else ""
    doi = fm.get("doi", "").lower()
    if doi:
        for block in re.split(r"(?m)(?=^@\w+\{)", bib_text):
            if doi in block.lower():
                m = re.match(r"^@\w+\{([^,\s]+),", block)
                if m:
                    return m.group(1)
    author = fm.get("author", "")
    year = fm.get("year", "")
    tokens = re.findall(r"[A-Za-z]{3,}", author)
    if tokens and year:
        for m in re.finditer(r"(?m)^@\w+\{([^,\s]+),", bib_text):
            k = m.group(1)
            kl = k.lower()
            if year in k and any(tok.lower() in kl for tok in tokens):
                return k
    return ""


def audit_note(root: Path, note_path: Path, strict: bool, project_scan: bool) -> dict:
    note_name = note_path.stem
    raw = note_path.read_text(encoding="utf-8-sig", errors="replace")
    fm, body = parse_frontmatter(raw)
    ru_note = is_russian_note(body)
    ft_dir = root / "vault" / "knowledge" / "literature" / "full text" / note_name
    bib_path = root / "biblio" / "external.bib"
    gloss_path = root / "vault" / "knowledge" / "glossary.md"

    findings: list[dict] = []

    def add(code: str, msg: str) -> None:
        level = "ERROR" if (strict and code in STRICT_CODES) else "WARN"
        findings.append({"code": code, "level": level, "message": msg})

    if not (ft_dir / "text.txt").exists():
        add("MISSING_FULL_TEXT", f"Нет каталога full text/{note_name}/text.txt")
        struct = None
    else:
        struct_path = ft_dir / "structure.json"
        if struct_path.exists():
            struct = json.loads(struct_path.read_text(encoding="utf-8-sig"))
        else:
            struct = build_structure(ft_dir)

    # 1. Обратная полнота PDF -> заметка и 2. Фантомные ссылки заметка -> PDF
    if struct is not None:
        eq_in_note = collect_eq_mentions(body)
        missing_eqs = [
            f"({e['id']})(p{e['page']})" for e in struct["equations"] if e["id"] not in eq_in_note
        ]
        if missing_eqs:
            add("UNCOVERED_EQ", f"Уравнения из PDF не упомянуты в заметке: {', '.join(missing_eqs[:15])}")

        tab_pdf = {str(t["id"]) for t in struct["tables"]}
        tab_note = collect_numbered_mentions(body, TAB_REF_RE, r"(?:Tables?|Tab\.?|Табл(?:иц[аыеу])?\.?)")
        missing_tabs = sorted(tab_pdf - tab_note)
        phantom_tabs = sorted(tab_note - tab_pdf)
        if missing_tabs:
            add("UNCOVERED_TABLE", f"Таблицы из PDF не упомянуты в заметке: {', '.join(missing_tabs)}")
        if phantom_tabs:
            add("PHANTOM_TABLE", f"В заметке указаны таблицы, отсутствующие в PDF: {', '.join(phantom_tabs)}")

        fig_pdf = {str(f["id"]) for f in struct["figures"]}
        fig_note = collect_numbered_mentions(body, FIG_REF_RE, r"(?:Figs?\.?|Figures?|Рис(?:унок|унке|унка)?\.?)")
        missing_figs = sorted(fig_pdf - fig_note)
        phantom_figs = sorted(fig_note - fig_pdf)
        if missing_figs:
            add("UNCOVERED_FIG", f"Рисунки из PDF не упомянуты в заметке: {', '.join(missing_figs)}")
        if phantom_figs:
            add("PHANTOM_FIG", f"В заметке указаны рисунки, отсутствующие в PDF: {', '.join(phantom_figs)}")

        if struct["has_appendix"] and not APPENDIX_MENTION_RE.search(body):
            add("UNCOVERED_APPENDIX", f"В PDF есть Appendix (стр. {struct['appendix_pages']}), в заметке он не упомянут")
        if struct["has_nomenclature"] and not NOMEN_MENTION_RE.search(body):
            add("UNCOVERED_NOMENCLATURE", f"В PDF есть Nomenclature (стр. {struct['nomenclature_pages']}), в заметке он не упомянут")

        # 3. Учёт списка литературы
        m_ref = REF_SEC_RE.search(body)
        ref_links = len(WIKILINK_RE.findall(m_ref.group(1))) if m_ref else 0
        m_excl = EXCL_SEC_RE.search(body)
        excl_rows = (
            sum(1 for ln in m_excl.group(1).splitlines() if ln.strip().startswith(("-", "|")) and not ln.strip().startswith("|---"))
            if m_excl
            else 0
        )
        ref_est = struct["references_count_est"]
        if ref_est >= 5 and (ref_links + excl_rows) < max(1, int(ref_est * 0.5)):
            add(
                "REF_COUNT_GAP",
                f"В PDF ~{ref_est} ссылок, в заметке учтено {ref_links} wiki-ссылок + {excl_rows} исключений",
            )

        # 4. read: vs total_pages
        read_val = fm.get("read", "")
        m_read = READ_RE.search(read_val)
        if m_read:
            end_read = int(m_read.group(2))
            if end_read < struct["total_pages"]:
                add("READ_PAGES_MISMATCH", f"read: '{read_val}' покрывает {end_read} из {struct['total_pages']} стр.")
        elif read_val == "":
            add("READ_PAGES_MISMATCH", f"Отсутствует поле read: (в PDF {struct['total_pages']} стр.)")

    # 5. Чистота оценок и стиля
    for idx, line in enumerate(body.splitlines(), start=1):
        if FIG_VAL_LINE_RE.search(line) and not VISUAL_TAG_RE.search(line):
            add("FIG_NUMBER_UNMARKED", f"L{idx}: число рядом с Fig./рис. без пометки визуальной оценки")
        if FLUFF_RE.search(line):
            add("FLUFF_PHRASE", f"L{idx}: обнаружена оценочная/хвалебная формулировка")
        if GOOD_AGREE_RE.search(line) and not NUMBER_RE.search(line):
            add("FLUFF_PHRASE", f"L{idx}: фраза о хорошем согласовании без численной метрики рядом")

    # 6. Единичность глагола в строке привязки
    for m_anc in ANCHOR_LINE_RE.finditer(body):
        line_low = m_anc.group(0).lower()
        hits = [v for v in VERBS if v in line_low]
        if len(hits) > 1:
            add("DOUBLE_VERB_ANCHOR", f"В строке привязки найдено несколько глаголов ({', '.join(hits)})")

    # 7. bibkey и глоссарий
    bibkey = find_bibkey_in_bib(bib_path, fm)
    if fm.get("bibkey") and not bibkey:
        add("BIBKEY_MISSING_IN_BIB", f"bibkey '{fm['bibkey']}' из frontmatter не найден в biblio/external.bib")
    gloss_terms, gloss_collocs = check_glossary(gloss_path, bibkey)
    if not ru_note and bibkey and gloss_terms + gloss_collocs == 0:
        add("GLOSSARY_MISSING", f"Ключ '{bibkey}' отсутствует в vault/knowledge/glossary.md")

    # 8. Опциональные новые поля frontmatter (предупреждение без ошибки)
    for opt in ("bibkey", "source_type", "depth", "val_ready"):
        if opt not in fm:
            findings.append({"code": "MISSING_OPT_FM", "level": "INFO", "message": f"Не задано опциональное поле '{opt}'"})

    proj_hits: list[dict] = []
    if project_scan:
        surname_m = re.findall(r"[A-Za-zА-Яа-яЁё]+", fm.get("author", ""))
        surname = surname_m[0] if surname_m else ""
        proj_hits = scan_project_hits(root, bibkey, fm.get("doi", ""), surname, fm.get("year", ""))

    return {
        "note": note_name,
        "bibkey": bibkey,
        "glossary": {"terms": gloss_terms, "collocations": gloss_collocs},
        "findings": findings,
        "errors": sum(1 for f in findings if f["level"] == "ERROR"),
        "warnings": sum(1 for f in findings if f["level"] == "WARN"),
        "project_hits": proj_hits,
    }


def collect_target_notes(root: Path, note_arg: str, check_all: bool) -> list[Path]:
    lit_dir = root / "vault" / "knowledge" / "literature"
    if note_arg:
        clean = note_arg.removesuffix(".md")
        p = Path(clean)
        if not p.is_absolute():
            p = lit_dir / f"{clean}.md"
        if not p.exists():
            raise FileNotFoundError(f"Заметка не найдена: {p}")
        return [p]
    if check_all or not note_arg:
        index_text = (lit_dir / "index-literature.md").read_text(encoding="utf-8-sig", errors="replace")
        names = []
        for m in re.finditer(r"\[\[([^\|\]]+?)(?:\|[^\]]+)?\]\]", index_text):
            nm = m.group(1).strip()
            if nm not in names and f"{nm}.md" not in EXCLUDED_NOTES:
                names.append(nm)
        return [lit_dir / f"{nm}.md" for nm in names if (lit_dir / f"{nm}.md").exists()]
    return []


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Аудит полноты, ссылок, чистоты оценок и проектных пересечений.")
    p.add_argument("--note", default="", help="Имя расширенной заметки (без .md)")
    p.add_argument("--all", action="store_true", help="Проверить все расширенные заметки из index-literature.md")
    p.add_argument("--strict", action="store_true", help="Возвращать код 1 при структурных нарушениях")
    p.add_argument("--project-scan", action="store_true", help="Искать упоминания в reports/, plans-2027/, math/, 00-draft.md")
    p.add_argument("--json", action="store_true", help="Вывод отчёта в JSON")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    root = find_repo_root(Path.cwd())
    notes = collect_target_notes(root, args.note, args.all)
    results = [audit_note(root, n, args.strict, args.project_scan) for n in notes]

    if args.json:
        print(json.dumps(results, ensure_ascii=False, indent=2))
    else:
        for res in results:
            print(
                f"\n=== {res['note']} (bibkey={res['bibkey'] or 'N/A'}, "
                f"glossary={res['glossary']['terms']}t/{res['glossary']['collocations']}c) ==="
            )
            for f in res["findings"]:
                if f["level"] == "INFO":
                    continue
                print(f"  [{f['level']}] [{f['code']}] {f['message']}")
            if args.project_scan and res["project_hits"]:
                print("  Проектные упоминания:")
                for h in res["project_hits"]:
                    print(f"    - {h['file']}: L{', L'.join(map(str, h['lines']))}")
            if res["errors"] == 0 and res["warnings"] == 0:
                print("  OK: замечаний нет")

    total_errors = sum(r["errors"] for r in results)
    total_warnings = sum(r["warnings"] for r in results)
    if not args.json:
        print(f"\nИТОГО: заметок={len(results)}, ошибок={total_errors}, предупреждений={total_warnings}")
    return 1 if (args.strict and total_errors > 0) else 0


if __name__ == "__main__":
    raise SystemExit(main())
