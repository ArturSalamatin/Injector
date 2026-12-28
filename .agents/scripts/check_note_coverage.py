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

from typing import Any  # noqa: E402
from extract_structure import analyze_text, build_structure  # noqa: E402
from literature_config import (  # noqa: E402
    EXCLUDED_LIT_FILES as EXCLUDED_NOTES,
    build_anchor_regex,
    find_repo_root,
    get_excluded_lit_files,
    get_literature_paths,
    load_literature_config,
)

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

FM_RE = re.compile(r"\A---\s*\n(.*?)\n---\s*\n", re.DOTALL)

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
    """Делегирует поиск упоминаний опциональному модулю search_project_citations.py."""
    if not surname or not year or not str(year).strip().isdigit():
        return []
    try:
        import search_project_citations as spc  # noqa: PLC0415
    except ImportError:
        print(
            "[INFO] --project-scan пропущен: опциональный модуль search_project_citations.py не установлен",
            file=sys.stderr,
        )
        return []
    report = spc.search_project(
        repo_root=root,
        author=surname,
        year=int(str(year).strip()),
        max_hits_per_file=15,
    )
    by_file: dict[str, list[str]] = {}
    for hit in report.hits:
        loc = str(hit.location).lstrip("L")
        by_file.setdefault(hit.file, [])
        if loc not in by_file[hit.file]:
            by_file[hit.file].append(loc)
    return [{"file": fp, "lines": locs[:15]} for fp, locs in sorted(by_file.items())]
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
    cfg = load_literature_config(root)
    paths = get_literature_paths(root, cfg)
    ft_dir = paths["full_text_dir"] / note_name
    bib_path = paths["bib_path"]
    gloss_path = paths["glossary_path"]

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
        eq_items = struct.get("equations_detailed") or [
            {"id": e, "page": 0} if isinstance(e, str) else e for e in struct.get("equations", [])
        ]
        missing_eqs = [
            f"({e['id']})(p{e['page']})" if e.get("page") else f"({e['id']})"
            for e in eq_items
            if str(e["id"]) not in eq_in_note
        ]
        if missing_eqs:
            add("UNCOVERED_EQ", f"Уравнения из PDF не упомянуты в заметке: {', '.join(missing_eqs[:15])}")

        def _norm_tab(tok: str) -> str:
            n_tab = _table_id_to_int(str(tok))
            return str(n_tab) if n_tab is not None else str(tok).upper()

        tab_pdf = {_norm_tab(str(t["id"])) for t in struct["tables"]}
        tab_note = {_norm_tab(t) for t in collect_numbered_mentions(body, TAB_REF_RE, r"(?:Tables?|Tab\.?|Табл(?:иц[аыеу])?\.?)")}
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

        if struct.get("has_appendix") and not APPENDIX_MENTION_RE.search(body):
            add("UNCOVERED_APPENDIX", f"В PDF есть Appendix (стр. {struct['appendix_pages']}), в заметке он не упомянут")
        if struct.get("has_nomenclature") and not NOMEN_MENTION_RE.search(body):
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
        ref_est = struct.get("references_count_est", 0)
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
            if end_read < struct.get("total_pages", struct.get("meta", {}).get("total_pages", 0)):
                add("READ_PAGES_MISMATCH", f"read: '{read_val}' покрывает {end_read} из {struct['total_pages']} стр.")
        elif read_val == "":
            add("READ_PAGES_MISMATCH", f"Отсутствует поле read: (в PDF {struct['total_pages']} стр.)")

        # 4b. Дифференциальный аудит чисел (обратный дифф Results/Model Parameters против text.txt)
        raw_txt = (ft_dir / "text.txt").read_text(encoding="utf-8-sig", errors="replace")
        diff_res = audit_note_diff(raw, raw_txt, struct)
        for em in diff_res.get("exp_mismatches", [])[:10]:
            add("WARN_EXP_MISMATCH", f"Возможная склейка степени в OCR: в заметке {em['token']}, в text.txt '{em['glued']}'")
        for bare in diff_res.get("bare_eq_refs", [])[:5]:
            add("BARE_EQ_LIST", f"L{bare.get('line', '?')}: перечисление уравнений без формулы рядом")

    # 5. Чистота оценок и стиля
    for idx, line in enumerate(body.splitlines(), start=1):
        if FIG_VAL_LINE_RE.search(line) and not VISUAL_TAG_RE.search(line):
            add("FIG_NUMBER_UNMARKED", f"L{idx}: число рядом с Fig./рис. без пометки визуальной оценки")
        if FLUFF_RE.search(line):
            add("FLUFF_PHRASE", f"L{idx}: обнаружена оценочная/хвалебная формулировка")
        if GOOD_AGREE_RE.search(line) and not NUMBER_RE.search(line):
            add("FLUFF_PHRASE", f"L{idx}: фраза о хорошем согласовании без численной метрики рядом")

    # 6. Единичность глагола в строке привязки
    anchor_re, _ = build_anchor_regex(cfg)
    anchor_line_re = re.compile(rf"(?im)^.*?\b{anchor_re.pattern}.*$")
    for m_anc in anchor_line_re.finditer(body):
        line_low = m_anc.group(0).lower()
        hits = [v for v in VERBS if v in line_low]
        if len(hits) > 1:
            add("DOUBLE_VERB_ANCHOR", f"В строке привязки найдено несколько глаголов ({', '.join(hits)})")

    # 7. bibkey и глоссарий
    bibkey = find_bibkey_in_bib(bib_path, fm)
    if fm.get("bibkey") and not bibkey and cfg.get("require_bibtex", True):
        add("BIBKEY_MISSING_IN_BIB", f"bibkey '{fm['bibkey']}' из frontmatter не найден в {bib_path.name}")
    gloss_terms, gloss_collocs = check_glossary(gloss_path, bibkey)
    if not ru_note and bibkey and gloss_path.is_file() and gloss_terms + gloss_collocs == 0:
        add("GLOSSARY_MISSING", f"Ключ '{bibkey}' отсутствует в {gloss_path.name}")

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
    cfg = load_literature_config(root)
    paths = get_literature_paths(root, cfg)
    lit_dir = paths["lit_dir"]
    excluded = get_excluded_lit_files(cfg)
    if note_arg:
        clean = note_arg.removesuffix(".md")
        p = Path(clean)
        if not p.is_absolute():
            p = lit_dir / f"{clean}.md"
        if not p.exists():
            raise FileNotFoundError(f"Заметка не найдена: {p}")
        return [p]
    if check_all or not note_arg:
        index_text = paths["index_path"].read_text(encoding="utf-8-sig", errors="replace")
        names = []
        for m in re.finditer(r"\[\[([^\|\]]+?)(?:\|[^\]]+)?\]\]", index_text):
            nm = m.group(1).strip()
            if nm not in names and f"{nm}.md" not in excluded:
                names.append(nm)
        return [lit_dir / f"{nm}.md" for nm in names if (lit_dir / f"{nm}.md").exists()]
    return []




# --- Дифференциальный аудитор чисел (объединён из audit_note_coverage.py) ---

ROMAN_MAP: dict[str, int] = {
    "I": 1,
    "V": 5,
    "X": 10,
    "L": 50,
    "C": 100,
}
INT_TO_ROMAN_PAIRS: list[tuple[int, str]] = [
    (50, "L"),
    (40, "XL"),
    (10, "X"),
    (9, "IX"),
    (5, "V"),
    (4, "IV"),
    (1, "I"),
]
SUPERSCRIPT_DIGITS = str.maketrans("0123456789-", "⁰¹²³⁴⁵⁶⁷⁸⁹⁻")

BIB_SPLIT_RE = re.compile(
    r"^##\s+(?:Cited\s+in|Цитируется\s+в|References|Ссылается\s+на|See\s+also|См\.\s+также)\s*$",
    re.MULTILINE | re.IGNORECASE,
)
TARGET_SECTIONS_RE = re.compile(
    r"^##\s+(?:Results|Результаты|Model\s+Parameters|Параметры\s+модели)\b.*$",
    re.IGNORECASE,
)
ANY_H2_RE = re.compile(r"^##\s+")
OPEN_HEADING_RE = re.compile(
    r"^#{2,3}\s+(?:Open\s+Problems|Future\s+Directions|Открытые\s+проблемы)",
    re.MULTILINE | re.IGNORECASE,
)
TABLE_REF_RE = re.compile(
    r"\b(?:Tables?|Таблиц[аыуе]?)\s+([IVXLC\d]+)(?:\s*[–\-]\s*([IVXLC\d]+))?",
    re.IGNORECASE,
)
APP_REF_TEMPLATE = r"(?:\bAppendix\s+{x}\b|\bПриложени[еяи]\s+{x}\b|\beq\.?\s*{x}\.?\d+)"
REF_STRIP_RE = re.compile(
    r"(?:\b(?:eqs?|equations?|ур)\.?\s*\(?[A-C]?\d+[a-z]?\)?(?:\s*[–\-,]\s*(?:(?:eqs?|equations?|ур)\.?\s*)?\(?[A-C]?\d+[a-z]?\)?)*"
    r"|\bSecs?\.?\s*[\dIVXLC.]+(?:\s*[–\-,]\s*[\dIVXLC.]+)*"
    r"|\bFigs?\.?\s*\d+(?:\s*[–\-,]\s*\d+)*"
    r"|\bTables?\s+[IVXLC\d]+(?:\s*[–\-,]\s*[IVXLC\d]+)*"
    r"|\bpp?\.?\s*\d+(?:\s*[–\-,]\s*\d+)*)",
    re.IGNORECASE,
)
BARE_EQ_RANGE_RE = re.compile(
    r"\b(?:eqs?\.?|equations?|ур\.?)\s*\(?([A-C]?\d+)[a-z]?\)?\s*[–\-]\s*(?:(?:eqs?\.?|equations?|ур\.?)\s*)?\(?([A-C]?\d+)[a-z]?\)?",
    re.IGNORECASE,
)
BARE_EQ_SINGLE_RE = re.compile(
    r"\b(?:eqs?\.?|equations?|ур\.?)\s*\(?([A-C]?\d+)[a-z]?\)?",
    re.IGNORECASE,
)
FORMULA_SIGNAL_RE = re.compile(
    r"(?:\\frac|\\nabla|\\partial|\\int|\\sum|\^|_\{|_[A-Za-z0-9])"
)
INLINE_MATH_RE = re.compile(r"\$([^$\n]+)\$")
WIKILINK_RE = re.compile(r"\[\[[^\]]+\]\]")
MD_LINK_RE = re.compile(r"\[[^\]]+\]\([^)]+\)")
TASK_ID_RE = re.compile(r"\b(?:BUG|DEBT|FEAT|VAL|TOOL|RES|DEC)-\d+\b")
MODEL_REF_RE = re.compile(r"\b[МM]\.\d+")
DIM_TOKEN_RE = re.compile(r"\b[123]D\b", re.IGNORECASE)
EXP_TOKEN_RE = re.compile(r"10\s*\^\s*\{?\s*(-?\d+)\s*\}?")
DEC_TOKEN_RE = re.compile(r"(?<![A-Za-z\d^_{])(\d+\.\d+)(?!\d)")
INT_TOKEN_RE = re.compile(r"(?<![A-Za-z\d.^_{])(\d{2,})(?![A-Za-z\d._}])")
POWER_WRAP_RE = re.compile(r"\^\s*\{[^}]*\}")
YEAR_RE = re.compile(r"^(?:18\d{2}|19\d{2}|20[0-2]\d|2030)$")
SKIP_BARE_LINE_RE = re.compile(
    r"(?:Relation\s+to\s+Project\s+(?:Direction|Priority|Task):|Relevance\s+to\s+Dissertation:|(?:Направление|Приоритет|Положение)\s+\d+\s*:)",
    re.IGNORECASE,
)
OPEN_TERMS = (
    "open problem",
    "poorly understood",
    "remains unclear",
    "still unclear",
)


def roman_to_int(s: str) -> int | None:
    s = s.upper()
    if not s or any(ch not in ROMAN_MAP for ch in s):
        return None
    total = 0
    prev = 0
    for ch in reversed(s):
        val = ROMAN_MAP[ch]
        if val < prev:
            total -= val
        else:
            total += val
            prev = val
    return total if total > 0 else None


def int_to_roman(n: int) -> str:
    if n <= 0 or n > 99:
        return str(n)
    out: list[str] = []
    for val, sym in INT_TO_ROMAN_PAIRS:
        while n >= val:
            out.append(sym)
            n -= val
    return "".join(out)


def _table_id_to_int(tok: str) -> int | None:
    if tok.isdigit():
        return int(tok)
    return roman_to_int(tok)


def expand_table_refs(text: str) -> set[str]:
    """Извлекает упомянутые таблицы с раскрытием римских и арабских диапазонов."""
    found: set[str] = set()
    for m in TABLE_REF_RE.finditer(text):
        a_raw = m.group(1).upper()
        b_raw = m.group(2).upper() if m.group(2) else None
        a_int = _table_id_to_int(a_raw)
        if b_raw:
            b_int = _table_id_to_int(b_raw)
            if a_int is not None and b_int is not None and 0 < b_int - a_int <= 20:
                for k in range(a_int, b_int + 1):
                    found.add(str(k))
                    found.add(int_to_roman(k))
                continue
        found.add(a_raw)
        if a_int is not None:
            found.add(str(a_int))
            found.add(int_to_roman(a_int))
    return found


def strip_frontmatter(note_text: str) -> tuple[str, int]:
    """Удаляет YAML frontmatter и возвращает (body, число смещённых строк)."""
    lines = note_text.splitlines()
    if lines and lines[0].strip() == "---":
        for i in range(1, len(lines)):
            if lines[i].strip() == "---":
                return "\n".join(lines[i + 1 :]), i + 1
    return note_text, 0


def _split_body_and_sections(note_text: str) -> tuple[str, int, str]:
    body, offset = strip_frontmatter(note_text)
    m = BIB_SPLIT_RE.search(body)
    content = body[: m.start()] if m else body

    target_lines: list[str] = []
    in_target = False
    for ln in content.splitlines():
        if ANY_H2_RE.match(ln):
            in_target = bool(TARGET_SECTIONS_RE.match(ln))
            continue
        if in_target:
            target_lines.append(ln)
    return content, offset, "\n".join(target_lines)


def _normalize_for_num_match(text: str) -> str:
    """Нормализует минусы, пробелы и LaTeX-обёртки для сверки чисел таблиц."""
    t = text.replace("\u2212", "-").replace("\u2013", "-").replace("\u2014", "-")
    t = re.sub(r"\\text\{([^}]*)\}", r"\1", t)
    t = re.sub(r"\\mathrm\{([^}]*)\}", r"\1", t)
    t = t.replace("$", "").replace("{", "").replace("}", "")
    t = re.sub(r"\s*/\s*", "/", t)
    t = re.sub(r"\s*-\s*", "-", t)
    return t


def _table_token_variants(tok: str) -> list[str]:
    """Возвращает эквивалентные строковые представления числового токена таблицы."""
    norm = _normalize_for_num_match(tok).strip()
    variants = [norm, norm.replace(" ", "")]
    # Отделяем единицу измерения от числа для гибкого сравнения ("160 m" -> "160m", "160")
    m_unit = re.match(r"^([0-9.\-^]+)\s*(Pa\s*s|kg/m3|dyn/cm|cm2/s|mm/s|nm|µm|μm|Å|cm|m)$", norm, re.I)
    if m_unit:
        num_part, unit_part = m_unit.group(1), re.sub(r"\s+", "", m_unit.group(2))
        variants.append(f"{num_part}{unit_part}")
        variants.append(f"{num_part} {unit_part}")
    # Научная степень 10-2 <-> 10^-2, 109 <-> 10^9
    m_neg = re.match(r"^10-(\d+)$", norm)
    if m_neg:
        k = m_neg.group(1)
        variants.extend([f"10^-{k}", f"10-{k}"])
    m_glued = re.match(r"^10([1-9])$", norm)
    if m_glued:
        k = m_glued.group(1)
        variants.extend([f"10^{k}", f"10{k}"])
    return list(dict.fromkeys(v for v in variants if v))


def _token_present_in_note(tok: str, note_clean_norm: str) -> bool:
    note_compact = re.sub(r"\s+", " ", note_clean_norm)
    note_nospace = note_compact.replace(" ", "")
    # Если токен – диапазон вроде "1 – 106" или "400– 600 nm", проверяем его ключевой конец
    rng_norm = _normalize_for_num_match(tok)
    m_rng = re.match(r"^(\d+(?:\.\d+)?|\^?-?\d+)-(\d+(?:\.\d+)?|10\d+)(.*)$", rng_norm.replace(" ", ""))
    if m_rng and ("10" in m_rng.group(2) or len(m_rng.group(1)) >= 3):
        a, b = m_rng.group(1), m_rng.group(2)
        if _token_present_in_note(a, note_clean_norm) and _token_present_in_note(b, note_clean_norm):
            return True
    for v in _table_token_variants(tok):
        # Для чисто числовых токенов используем границы цифр, чтобы '109' не совпало с '1090'
        if re.match(r"^[\d.\-^]+$", v):
            pat = rf"(?<![\d.]){re.escape(v)}(?![\d])"
            if re.search(pat, note_compact) or re.search(pat, note_nospace):
                return True
        else:
            if v.lower() in note_compact.lower() or v.replace(" ", "").lower() in note_nospace.lower():
                return True
    return False


def _has_formula_in_window(lines: list[str], idx: int) -> bool:
    """Проверяет наличие выключной $$ или содержательного inline-равенства в окне +-2."""
    lo = max(0, idx - 2)
    hi = min(len(lines), idx + 3)
    for j in range(lo, hi):
        ln = lines[j]
        if j != idx and ANY_H2_RE.match(ln):
            continue
        if "$$" in ln:
            return True
        for m in INLINE_MATH_RE.finditer(ln):
            expr = m.group(1)
            if "=" in expr and len(expr) >= 5 and (
                FORMULA_SIGNAL_RE.search(expr) or sum(expr.count(op) for op in "+-/") >= 2
            ):
                return True
    return False


def _check_reverse_diff(target_text: str, raw_text: str) -> list[dict[str, Any]]:
    norm_pdf = raw_text.replace("\u2212", "-").replace("\u2013", "-").replace("\u2014", "-")
    norm_pdf = re.sub(r"-\r?\n", "", norm_pdf)
    norm_pdf_spaces = re.sub(r"\s+", " ", norm_pdf)
    norm_pdf_no_thousands = re.sub(r"(?<=\d) (?=\d{3}(?!\d))", "", norm_pdf_spaces)
    norm_pdf_tight = re.sub(r"\s*-\s*", "-", norm_pdf_spaces)

    findings: list[dict[str, Any]] = []
    seen: set[tuple[str, str]] = set()

    for line_idx, raw_ln in enumerate(target_text.splitlines(), 1):
        ln = raw_ln
        # Очищаем служебные конструкции, которые дают ложный шум
        cleaned = WIKILINK_RE.sub(" ", ln)
        cleaned = MD_LINK_RE.sub(" ", cleaned)
        cleaned = TASK_ID_RE.sub(" ", cleaned)
        cleaned = MODEL_REF_RE.sub(" ", cleaned)
        cleaned = DIM_TOKEN_RE.sub(" ", cleaned)
        cleaned = REF_STRIP_RE.sub(" ", cleaned)

        # 1. Научные степени 10^{k} / 10^{-k}
        exp_spans: list[tuple[int, int]] = []
        for em in EXP_TOKEN_RE.finditer(cleaned):
            exp_spans.append((em.start(), em.end()))
            k_str = em.group(1)
            token = f"10^{k_str}"
            if ("EXP", token) in seen or ("MISS", token) in seen:
                continue
            if k_str.startswith("-"):
                k_pos = k_str[1:]
                found = bool(
                    re.search(rf"(?<!\d)10\s*-\s*{re.escape(k_pos)}(?!\d)", norm_pdf_spaces)
                    or re.search(rf"(?<!\d)10\^\{{\s*-{re.escape(k_pos)}\s*\}}", raw_text)
                    or re.search(rf"(?<!\d)10\^-{re.escape(k_pos)}(?!\d)", raw_text)
                )
                if not found:
                    seen.add(("MISS", token))
                    findings.append(
                        {
                            "code": "WARN_NUM_NOT_IN_TEXT",
                            "token": token,
                            "line": line_idx,
                            "context": raw_ln.strip()[:140],
                        }
                    )
            else:
                k_val = int(k_str)
                if k_val < 1:
                    continue
                sup_k = k_str.translate(SUPERSCRIPT_DIGITS)
                exact_found = bool(
                    re.search(rf"(?<!\d)10\s*\^\s*\{{?{re.escape(k_str)}\}}?(?!\d)", raw_text)
                    or f"10{sup_k}" in raw_text
                )
                if exact_found:
                    continue
                glued = f"10{k_str}"
                glued_found = bool(re.search(rf"(?<!\d){re.escape(glued)}(?!\d)", norm_pdf_tight))
                if glued_found:
                    seen.add(("EXP", token))
                    findings.append(
                        {
                            "code": "WARN_EXP_MISMATCH",
                            "token": token,
                            "glued": glued,
                            "line": line_idx,
                            "context": raw_ln.strip()[:140],
                        }
                    )
                else:
                    seen.add(("MISS", token))
                    findings.append(
                        {
                            "code": "WARN_NUM_NOT_IN_TEXT",
                            "token": token,
                            "line": line_idx,
                            "context": raw_ln.strip()[:140],
                        }
                    )

        # Вырезаем уже обработанные 10^{...} и прочие степени ^{...} (например t^{-1/5})
        cleaned_no_exp = cleaned
        for a, b in reversed(exp_spans):
            cleaned_no_exp = cleaned_no_exp[:a] + " " + cleaned_no_exp[b:]
        cleaned_no_exp = POWER_WRAP_RE.sub(" ", cleaned_no_exp)

        # 2. Десятичные числа
        for dm in DEC_TOKEN_RE.finditer(cleaned_no_exp):
            tok = dm.group(1)
            if ("MISS", tok) in seen:
                continue
            alt = tok.replace(".", ",")
            found = bool(
                re.search(rf"(?<!\d){re.escape(tok)}(?!\d)", norm_pdf_no_thousands)
                or re.search(rf"(?<!\d){re.escape(alt)}(?!\d)", norm_pdf_no_thousands)
            )
            if not found:
                seen.add(("MISS", tok))
                findings.append(
                    {
                        "code": "WARN_NUM_NOT_IN_TEXT",
                        "token": tok,
                        "line": line_idx,
                        "context": raw_ln.strip()[:140],
                    }
                )

        # 3. Целые числа >= 20 (исключая годы 1800-2030)
        for im in INT_TOKEN_RE.finditer(cleaned_no_exp):
            tok = im.group(1)
            if YEAR_RE.match(tok):
                continue
            val = int(tok)
            if val < 20:
                continue
            if ("MISS", tok) in seen:
                continue
            found = bool(
                re.search(rf"(?<!\d){re.escape(tok)}(?!\d)", norm_pdf_no_thousands)
            )
            if not found:
                seen.add(("MISS", tok))
                findings.append(
                    {
                        "code": "WARN_NUM_NOT_IN_TEXT",
                        "token": tok,
                        "line": line_idx,
                        "context": raw_ln.strip()[:140],
                    }
                )

    return findings


def audit_note_diff(note_text: str, raw_text: str, inv: dict[str, Any]) -> dict[str, Any]:
    """Выполняет 4 неблокирующих дифференциальных проверки покрытия заметки."""
    content, fm_offset, target_text = _split_body_and_sections(note_text)
    content_lines = content.splitlines()

    # Проверка 1: непокрытые TABLE, APPENDIX, CONCLUDING / OPEN
    mentioned_tables = expand_table_refs(content)
    missing_tables: list[dict[str, Any]] = []
    for t in inv.get("tables", []):
        tid = str(t["id"]).upper()
        tint = _table_id_to_int(tid)
        if tid not in mentioned_tables and (tint is None or str(tint) not in mentioned_tables):
            missing_tables.append(
                {"id": tid, "page": t["page"], "line_no": t["line_no"]}
            )

    missing_appendices: list[dict[str, Any]] = []
    for a in inv.get("appendices", []):
        aid = re.escape(str(a["id"]).upper())
        if not re.search(APP_REF_TEMPLATE.format(x=aid), content, re.IGNORECASE):
            missing_appendices.append(
                {"id": a["id"], "page": a["page"], "line_no": a["line_no"]}
            )

    missing_open_problems: list[str] = []
    if inv.get("concluding") and inv.get("open_problems"):
        content_lower = content.lower()
        has_heading = bool(OPEN_HEADING_RE.search(content))
        has_marker = any(term in content_lower for term in OPEN_TERMS)
        if not (has_heading or has_marker):
            inv_open_txt = " ".join(o["text"].lower() for o in inv["open_problems"])
            missing_open_problems = [
                term for term in OPEN_TERMS if term in inv_open_txt
            ] or ["open problems"]

    # Проверка 2: пропущенные числа из таблиц TABLE (с очисткой ссылочных номеров eq./Sec./Fig./p.)
    note_no_refs = REF_STRIP_RE.sub(" ", content)
    note_no_refs_norm = _normalize_for_num_match(note_no_refs)
    missing_table_numbers: list[dict[str, Any]] = []
    for t in inv.get("tables", []):
        tid = str(t["id"]).upper()
        for tok in t.get("numbers", []):
            # Пропускаем чистые символические скейлинги вроде "t7/9" без явного числа в таблице
            if tok.startswith("t") and "/" in tok:
                continue
            if re.match(r"^t\d$", tok):
                continue
            if not _token_present_in_note(tok, note_no_refs_norm):
                missing_table_numbers.append(
                    {"table": tid, "token": tok, "page": t["page"], "line_no": t["line_no"]}
                )

    # Проверка 3: «голые» перечисления/диапазоны уравнений eq. без соседней формулы
    bare_eq_refs: list[dict[str, Any]] = []
    for idx, ln in enumerate(content_lines):
        stripped = ln.strip()
        if not stripped or stripped.startswith(("|", "#")) or SKIP_BARE_LINE_RE.search(stripped):
            continue
        is_range = False
        for rm in BARE_EQ_RANGE_RE.finditer(stripped):
            a_s = re.sub(r"^[A-C]", "", rm.group(1))
            b_s = re.sub(r"^[A-C]", "", rm.group(2))
            if a_s.isdigit() and b_s.isdigit() and abs(int(b_s) - int(a_s)) >= 1:
                is_range = True
                break
        single_hits = BARE_EQ_SINGLE_RE.findall(stripped)
        if not (is_range or len(single_hits) >= 2):
            continue
        if _has_formula_in_window(content_lines, idx):
            continue
        bare_eq_refs.append(
            {
                "line": fm_offset + idx + 1,
                "excerpt": stripped.replace("\u2014", "\u2013")[:160],
            }
        )

    # Проверка 4: обратный дифф чисел из Results / Model Parameters против text.txt
    reverse_diff = _check_reverse_diff(target_text, raw_text)
    exp_mismatches = [x for x in reverse_diff if x["code"] == "WARN_EXP_MISMATCH"]
    not_in_text = [x for x in reverse_diff if x["code"] == "WARN_NUM_NOT_IN_TEXT"]

    return {
        "meta": {
            "source": inv.get("meta", {}).get("source", "<text>"),
            "two_column": inv.get("meta", {}).get("two_column", False),
            "tables_total": len(inv.get("tables", [])),
            "appendices_total": len(inv.get("appendices", [])),
        },
        "missing_tables": missing_tables,
        "missing_appendices": missing_appendices,
        "missing_open_problems": missing_open_problems,
        "missing_table_numbers": missing_table_numbers,
        "bare_eq_refs": bare_eq_refs,
        "exp_mismatches": exp_mismatches,
        "numbers_not_in_text": not_in_text,
    }


def format_diff_report(res: dict[str, Any], info_notes: list[str] | None = None) -> str:
    """Форматирует человекочитаемый неблокирующий отчёт [INFO]/[WARN]."""
    out: list[str] = []
    for note in info_notes or []:
        out.append(note)

    m = res["meta"]
    out.append(
        f"[INFO] аудит покрытия: source='{m['source']}' two_column={m['two_column']} "
        f"tables={m['tables_total']} appendices={m['appendices_total']}"
    )

    for t in res["missing_tables"]:
        out.append(
            f"[WARN_MISSING_TABLE] TABLE {t['id']} (p.{t['page']} L{t['line_no']}) не упомянута в заметке"
        )
    for a in res["missing_appendices"]:
        out.append(
            f"[WARN_MISSING_APPENDIX] APPENDIX {a['id']} (p.{a['page']} L{a['line_no']}) не упомянуто в заметке"
        )
    if res["missing_open_problems"]:
        out.append(
            f"[WARN_MISSING_OPEN_PROBLEMS] в тексте найдены Concluding/open-маркеры "
            f"{res['missing_open_problems']}, но в заметке нет секции Open Problems / этих маркеров"
        )
    for tn in res["missing_table_numbers"]:
        out.append(
            f"[WARN_MISSING_TABLE_NUM] TABLE {tn['table']} (p.{tn['page']} L{tn['line_no']}): "
            f"число '{tn['token']}' не найдено в заметке"
        )
    for br in res["bare_eq_refs"]:
        out.append(
            f"[WARN_BARE_EQ_LIST] L{br['line']}: перечисление/диапазон eq. без соседней формулы: {br['excerpt']}"
        )
    for em in res["exp_mismatches"]:
        out.append(
            f"[WARN_EXP_MISMATCH] '{em['token']}' в заметке найдено в text.txt только как склеенное '{em['glued']}' "
            f"(возможна склейка степени PDF; проверьте визуально через page_image или render_pdf_pages.py): {em['context']}"
        )
    for nm in res["numbers_not_in_text"]:
        out.append(
            f"[WARN_NUM_NOT_IN_TEXT] число '{nm['token']}' из Results/Model Parameters не найдено в text.txt: {nm['context']}"
        )

    total_warns = (
        len(res["missing_tables"])
        + len(res["missing_appendices"])
        + (1 if res["missing_open_problems"] else 0)
        + len(res["missing_table_numbers"])
        + len(res["bare_eq_refs"])
        + len(res["exp_mismatches"])
        + len(res["numbers_not_in_text"])
    )
    out.append(
        f"[INFO] итог (неблокирующий, rc=0): предупреждений={total_warns} "
        f"(tables={len(res['missing_tables'])}, appendices={len(res['missing_appendices'])}, "
        f"open={1 if res['missing_open_problems'] else 0}, table_nums={len(res['missing_table_numbers'])}, "
        f"bare_eq={len(res['bare_eq_refs'])}, exp_mismatch={len(res['exp_mismatches'])}, "
        f"num_not_in_text={len(res['numbers_not_in_text'])})"
    )
    return "\n".join(out).replace("\u2014", "\u2013")




def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(
        description="Единый аудит полноты, ссылок, чистоты оценок, обратного диффа чисел и проектных пересечений."
    )
    p.add_argument("--note", default="", help="Имя расширенной заметки (без .md) или путь к .md (для --diff)")
    p.add_argument("--all", action="store_true", help="Проверить все расширенные заметки из index-literature.md")
    p.add_argument("--strict", action="store_true", help="Возвращать код 1 при структурных нарушениях")
    p.add_argument("--project-scan", action="store_true", help="Искать упоминания через search_project_citations.py")
    p.add_argument("--diff", action="store_true", help="Режим дифференциального аудита одной заметки против text.txt/inventory")
    p.add_argument("--text", type=Path, default=None, help="Путь к text.txt (включает режим --diff)")
    p.add_argument("--inventory", type=Path, default=None, help="Путь к inventory.json/inventory.md (включает режим --diff)")
    p.add_argument(
        "--json",
        nargs="?",
        const="__AUTO__",
        default=None,
        help="Вывести отчёт в JSON (stdout или файл в режиме --diff)",
    )
    return p.parse_args(argv)


def _run_diff_cli(args: argparse.Namespace) -> int:
    if not args.note:
        print("[ERROR] В режиме --diff требуется --note <путь_к_заметке.md>", file=sys.stderr)
        return 2
    note_path = Path(args.note)
    if not note_path.exists():
        print(f"[ERROR] Заметка не найдена: {note_path}", file=sys.stderr)
        return 2
    _cfg_diff = load_literature_config(find_repo_root(note_path.parent))
    _ft_name = Path(str(_cfg_diff.get("full_text_dir") or "full text")).name
    text_path = (
        args.text
        if args.text is not None
        else note_path.parent / _ft_name / note_path.stem / "text.txt"
    )
    if not text_path.exists():
        print(f"[ERROR] Файл text.txt не найден: {text_path}", file=sys.stderr)
        return 2

    note_text = note_path.read_text(encoding="utf-8-sig", errors="replace")
    raw_text = text_path.read_text(encoding="utf-8-sig", errors="replace")
    info_notes: list[str] = []
    inv_path = args.inventory if args.inventory is not None else text_path.parent / "inventory.md"
    if inv_path.exists() and inv_path.suffix.lower() == ".json":
        inv = json.loads(inv_path.read_text(encoding="utf-8-sig"))
    elif inv_path.exists():
        info_notes.append(
            "[INFO] пересчёт структуры в памяти (для прямого чтения используйте extract_structure.py --json)"
        )
        inv = analyze_text(raw_text, source_name=text_path.parent.name)
    else:
        info_notes.append(
            f"[INFO_NO_INVENTORY] файл инвентаря отсутствует ({inv_path}); пересчёт структуры в памяти"
        )
        inv = analyze_text(raw_text, source_name=text_path.parent.name)

    res = audit_note_diff(note_text, raw_text, inv)
    if args.json == "__AUTO__":
        print(json.dumps(res, ensure_ascii=False, indent=2))
    else:
        if args.json is not None:
            jpath = Path(args.json)
            jpath.parent.mkdir(parents=True, exist_ok=True)
            jpath.write_text(json.dumps(res, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
        print(format_diff_report(res, info_notes=info_notes))
    return 0


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if args.diff or args.text is not None or args.inventory is not None:
        return _run_diff_cli(args)

    root = find_repo_root(Path.cwd())
    notes = collect_target_notes(root, args.note, args.all)
    results = [audit_note(root, n, args.strict, args.project_scan) for n in notes]

    if args.json is not None:
        out_str = json.dumps(results, ensure_ascii=False, indent=2)
        if args.json == "__AUTO__":
            print(out_str)
        else:
            Path(args.json).write_text(out_str + "\n", encoding="utf-8", newline="\n")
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
    if args.json is None:
        print(f"\nИТОГО: заметок={len(results)}, ошибок={total_errors}, предупреждений={total_warnings}")
    return 1 if (args.strict and total_errors > 0) else 0


if __name__ == "__main__":
    raise SystemExit(main())
