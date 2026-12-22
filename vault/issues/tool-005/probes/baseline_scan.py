"""Baseline-сканирование 6 расширенных заметок и извлечённых текстов из full text/."""
import re
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = Path(__file__).resolve().parents[4]
LIT_DIR = ROOT / "vault" / "knowledge" / "literature"
FT_DIR = LIT_DIR / "full text"
BIB_PATH = ROOT / "biblio" / "external.bib"
GLOSS_PATH = ROOT / "vault" / "knowledge" / "glossary.md"

EQ_ISOLATED_RE = re.compile(r"^\s*\([0-9]+(\.[0-9]+[a-z]?|[a-z])?\)\s*$")
EQ_INLINE_TRAIL_RE = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
TABLE_RE = re.compile(r"(?im)^\s*(?:Table|Таблица|Tab\.)\s+([IVXLC]+|\d+)\b")
FIG_RE = re.compile(r"(?im)^\s*(?:Fig(?:ure)?\.?|Рис(?:унок)?\.?)\s+(\d+)\b")
APP_RE = re.compile(r"(?im)^\s*(?:Appendix|Приложение)\b")
REF_HDR_RE = re.compile(r"(?im)^\s*(?:References|Bibliography|Список\s+литературы|Литература)\s*$")
OCR_NOISE_RE = re.compile(r"(?:[A-Za-z]\(|[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00-\x08\x0b\x0c\x0e-\x1f])")


def parse_pages(full_text: str) -> list[tuple[int, str]]:
    chunks = re.split(r"(?m)^=== стр\. (\d+) ===\s*$", full_text)
    pages = []
    for i in range(1, len(chunks), 2):
        pages.append((int(chunks[i]), chunks[i + 1]))
    return pages


def main() -> int:
    print(f"ROOT: {ROOT}")
    print(f"AGENTS.md bytes: {(ROOT / 'AGENTS.md').stat().st_size}")

    bib_text = BIB_PATH.read_text(encoding="utf-8-sig")
    bib_keys = re.findall(r"(?m)^@\w+\{([^,\s]+),", bib_text)
    print(f"BibKeys ({len(bib_keys)}): {', '.join(bib_keys)}")

    gloss_text = GLOSS_PATH.read_text(encoding="utf-8-sig")
    gloss_headings = re.findall(r"(?m)^#{1,3}\s+.+$", gloss_text)
    print("Glossary headings:")
    for h in gloss_headings:
        print(f"  {h}")
    print("Glossary hits per BibKey:")
    for k in bib_keys:
        print(f"  {k}: {len(re.findall(re.escape(k), gloss_text))}")

    print("\n--- FULL TEXT BASELINE ---")
    for d in sorted(FT_DIR.iterdir()):
        if not d.is_dir():
            continue
        txt_path = d / "text.txt"
        meta_path = d / "meta.txt"
        note_path = LIT_DIR / f"{d.name}.md"
        meta = meta_path.read_text(encoding="utf-8-sig") if meta_path.exists() else ""
        text = txt_path.read_text(encoding="utf-8-sig") if txt_path.exists() else ""
        pages = parse_pages(text)
        m_tot = re.search(r"(?m)^total_pages:\s*(\d+)", meta)
        m_warn = re.search(r"(?m)^warnings:\s*(.+)$", meta)
        m_src = re.search(r"(?m)^source_file:\s*(.+)$", meta)
        m_prod = re.search(r"(?m)^Producer:\s*(.+)$", meta)
        m_creat = re.search(r"(?m)^Creator:\s*(.+)$", meta)

        iso_eq = 0
        trail_eq_no_op = 0
        tables = []
        figs = []
        app_pages = []
        ref_pages = []
        ocr_lines = 0
        for pno, ptxt in pages:
            for line in ptxt.splitlines():
                if EQ_ISOLATED_RE.match(line):
                    iso_eq += 1
                elif EQ_INLINE_TRAIL_RE.search(line.rstrip()):
                    stripped = line.strip()
                    if len(stripped) < 120 and "=" not in stripped and "+" not in stripped and "-" not in stripped and "−" not in stripped:
                        trail_eq_no_op += 1
                if OCR_NOISE_RE.search(line):
                    ocr_lines += 1
            for m in TABLE_RE.finditer(ptxt):
                tables.append(f"{m.group(1)}(p{pno})")
            for m in FIG_RE.finditer(ptxt):
                figs.append(f"{m.group(1)}(p{pno})")
            if APP_RE.search(ptxt):
                app_pages.append(pno)
            if REF_HDR_RE.search(ptxt):
                ref_pages.append(pno)

        note_fm_keys = []
        if note_path.exists():
            ntxt = note_path.read_text(encoding="utf-8-sig")
            if ntxt.startswith("---"):
                end = ntxt.find("\n---", 3)
                if end != -1:
                    fm = ntxt[3:end]
                    note_fm_keys = re.findall(r"(?m)^([a-zA-Z_]+):", fm)

        print(f"\n[{d.name}]")
        print(f"  source: {m_src.group(1) if m_src else 'N/A'} | total_pages: {m_tot.group(1) if m_tot else len(pages)} | parsed_pages: {len(pages)}")
        print(f"  warnings: {m_warn.group(1) if m_warn else 'NONE'}")
        print(f"  Producer: {m_prod.group(1) if m_prod else 'N/A'} | Creator: {m_creat.group(1) if m_creat else 'N/A'}")
        print(f"  iso_eq={iso_eq} | trail_eq_no_op={trail_eq_no_op} | ocr_noise_lines={ocr_lines}")
        print(f"  tables={sorted(set(tables))[:10]} | figs={sorted(set(figs))[:12]} | app_pages={app_pages} | ref_pages={ref_pages}")
        print(f"  note_exists={note_path.exists()} | fm_keys={note_fm_keys}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
