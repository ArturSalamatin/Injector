# -*- coding: utf-8 -*-
"""Детерминированная прединдексация структуры первоисточника по text.txt и meta.txt."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

PAGE_SPLIT_RE = re.compile(r"(?m)^=== стр\. (\d+) ===\s*$")
SECTION_RE = re.compile(
    r"(?m)^\s*(?:(\d+(?:\.\d+){0,2})\.?\s+([A-ZА-Я][^\n]{2,80})|"
    r"(Abstract|Introduction|Theory|Method(?:s|ology)?|Experiment(?:al)?|"
    r"Results(?:\s+and\s+Discussion)?|Discussion|Conclusions?|Summary|"
    r"Nomenclature|List\s+of\s+Symbols|Appendix(?:\s+[A-Z0-9]+)?|"
    r"References|Bibliography|Аннотация|Введение|Метод(?:ика)?|"
    r"Результаты|Обсуждение|Выводы|Заключение|Обозначения|"
    r"Приложение(?:\s+[А-ЯA-Z0-9]+)?|Список\s+литературы|Литература))\s*$"
)
EQ_ISOLATED_RE = re.compile(r"^\s*\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
EQ_TRAIL_RE = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
TABLE_CAP_RE = re.compile(
    r"(?im)^\s*(?:Table|Таблица|Tab\.)\s+([IVXLC]+|\d+)(?:(?:\s*[:.\-\u2013\u2014]\s*|\s+)(.*)|\s*)$"
)
FIG_CAP_RE = re.compile(
    r"(?im)^\s*(?:Fig(?:ure)?\.?|Рис(?:унок)?\.?)\s+(\d+)(?:(?:\s*[:.\-\u2013\u2014]\s*|\s+)(.*)|\s*)$"
)
COL_SPLIT_RE = re.compile(r"\s{4,}")
APPENDIX_HDR_RE = re.compile(
    r"(?m)^\s*(?:APPENDIX|Appendix|Приложение|ПРИЛОЖЕНИЕ)"
    r"(?:\s+[A-ZА-Я0-9](?!\w))?"
    r"(?:\s*[:.\-\u2013\u2014]\s+(?!Eq\.)[^\n]{0,60}|\s+[A-ZА-Я][A-Za-zА-Яа-яЁё]{2,}[^\n.]{0,45})?\s*$"
)
NOMEN_RE = re.compile(r"(?im)^\s*(?:Nomenclature|List\s+of\s+Symbols|Обозначения|Список\s+обозначений)\b")
REF_HDR_RE = re.compile(r"(?im)^\s*(?:References|Bibliography|Список\s+литературы|Литература)\s*$")
REF_ENTRY_NUM_RE = re.compile(r"(?m)^\s*(?:\[\d+\]|\d+\.)\s+[A-ZА-Я]")
REF_ENTRY_YEAR_RE = re.compile(r"(?m)^\s*[A-ZА-Я][^\n]{2,60}\b(?:18|19|20)\d{2}[a-z]?\b")
OCR_NOISE_RE = re.compile(r"(?:[A-Za-z]\(|[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00-\x08\x0b\x0c\x0e-\x1f])")


def parse_pages(full_text: str) -> list[tuple[int, str]]:
    chunks = PAGE_SPLIT_RE.split(full_text)
    return [(int(chunks[i]), chunks[i + 1]) for i in range(1, len(chunks), 2)]


def parse_meta(meta_text: str) -> dict[str, str]:
    info: dict[str, str] = {}
    for line in meta_text.splitlines():
        if ":" in line:
            k, v = line.split(":", 1)
            key = k.strip().lower()
            if key in {"source_file", "note", "total_pages", "read_pages", "warnings"}:
                info[key] = v.strip()
    return info


def is_valid_eq_id(eq_id: str) -> bool:
    if re.fullmatch(r"(?:18|19|20)\d{2}[a-z]?", eq_id):
        return False
    return True


def build_structure(full_text_dir: Path) -> dict:
    txt_path = full_text_dir / "text.txt"
    meta_path = full_text_dir / "meta.txt"
    if not txt_path.exists():
        raise FileNotFoundError(f"Не найден файл text.txt: {txt_path}")

    full_text = txt_path.read_text(encoding="utf-8-sig", errors="replace")
    meta_text = meta_path.read_text(encoding="utf-8-sig", errors="replace") if meta_path.exists() else ""
    meta = parse_meta(meta_text)
    pages = parse_pages(full_text)
    total_pages = int(meta["total_pages"]) if meta.get("total_pages", "").isdigit() else len(pages)
    has_pdf_ocr_warn = bool(meta.get("warnings")) or (
        "paper capture" in meta_text.lower() or "acrobat capture" in meta_text.lower()
    )

    sections: list[dict] = []
    equations: list[dict] = []
    seen_eq: set[str] = set()
    tables: list[dict] = []
    seen_tab: set[tuple[str, int]] = set()
    figures: list[dict] = []
    seen_fig: set[tuple[str, int]] = set()
    appendix_pages: list[int] = []
    nomenclature_pages: list[int] = []
    references_pages: list[int] = []
    suspect_map: dict[int, set[str]] = {}

    def mark(pno: int, reason: str) -> None:
        suspect_map.setdefault(pno, set()).add(reason)

    in_references = False
    ref_text_chunks: list[str] = []

    for pno, ptxt in pages:
        lines = ptxt.splitlines()
        page_noise = 0
        if NOMEN_RE.search(ptxt):
            nomenclature_pages.append(pno)

        for line in lines:
            stripped = line.strip()
            if not stripped:
                continue
            if OCR_NOISE_RE.search(line):
                page_noise += 1

            segments = [seg.strip() for seg in COL_SPLIT_RE.split(line) if seg.strip()]
            for seg in segments:
                if REF_HDR_RE.match(seg) and pno >= max(1, total_pages // 2):
                    references_pages.append(pno)
                    in_references = True
                if APPENDIX_HDR_RE.match(seg):
                    appendix_pages.append(pno)
                    mark(pno, "appendix")
                if NOMEN_RE.match(seg):
                    nomenclature_pages.append(pno)

                m_tab = TABLE_CAP_RE.match(seg)
                if m_tab:
                    tid = m_tab.group(1).upper() if m_tab.group(1).isalpha() else m_tab.group(1)
                    if (tid, pno) not in seen_tab:
                        seen_tab.add((tid, pno))
                        tables.append({"id": tid, "page": pno, "caption": (m_tab.group(2) or "").strip()[:100]})
                    mark(pno, "table")

                m_fig = FIG_CAP_RE.match(seg)
                if m_fig:
                    fid = m_fig.group(1)
                    if (fid, pno) not in seen_fig:
                        seen_fig.add((fid, pno))
                        figures.append({"id": fid, "page": pno, "caption": (m_fig.group(2) or "").strip()[:100]})
                    mark(pno, "figure")

            m_sec = SECTION_RE.match(line)
            if m_sec and len(stripped) <= 90:
                title = stripped
                sections.append({"title": title, "page": pno})

            m_iso = EQ_ISOLATED_RE.match(line)
            if m_iso and is_valid_eq_id(m_iso.group(1)):
                eq_id = m_iso.group(1)
                if eq_id not in seen_eq:
                    seen_eq.add(eq_id)
                    equations.append({"id": eq_id, "page": pno, "context": "(изолированный номер)"})
                mark(pno, "equation")
                continue

            m_tr = EQ_TRAIL_RE.search(stripped)
            if m_tr and is_valid_eq_id(m_tr.group(1)) and not in_references:
                eq_id = m_tr.group(1)
                if any(op in stripped for op in ("=", "≈", "≤", "≥", "∝", "→")) or len(stripped) < 90:
                    if len(stripped) >= len(eq_id) + 5:
                        if eq_id not in seen_eq:
                            seen_eq.add(eq_id)
                            equations.append({"id": eq_id, "page": pno, "context": stripped[:100]})
                        mark(pno, "equation")

        if in_references:
            ref_text_chunks.append(ptxt)

        if page_noise >= 2:
            mark(pno, "ocr_noise")

    if has_pdf_ocr_warn:
        for pno, _ in pages:
            if pno in suspect_map or total_pages <= 15:
                mark(pno, "pdf_ocr_warning")

    ref_blob = "\n".join(
        seg.strip()
        for chunk in ref_text_chunks
        for ln in chunk.splitlines()
        for seg in COL_SPLIT_RE.split(ln)
        if seg.strip()
    )
    if ref_blob:
        num_hits = len(REF_ENTRY_NUM_RE.findall(ref_blob))
        yr_hits = len(REF_ENTRY_YEAR_RE.findall(ref_blob))
        references_count_est = num_hits if num_hits >= 3 else yr_hits
    else:
        references_count_est = 0

    suspect_pages = [
        {"page": pno, "reasons": sorted(reasons)}
        for pno, reasons in sorted(suspect_map.items())
    ]

    return {
        "schema_version": 1,
        "note_dir": full_text_dir.name,
        "source_file": meta.get("source_file", ""),
        "total_pages": total_pages,
        "parsed_pages": len(pages),
        "sections": sections,
        "equations": equations,
        "tables": tables,
        "figures": figures,
        "has_appendix": bool(appendix_pages),
        "appendix_pages": sorted(set(appendix_pages)),
        "has_nomenclature": bool(nomenclature_pages),
        "nomenclature_pages": sorted(set(nomenclature_pages)),
        "references_pages": sorted(set(references_pages)),
        "references_count_est": references_count_est,
        "suspect_pages": suspect_pages,
    }


def render_inventory_md(data: dict) -> str:
    lines = [
        f"# Инвентаризация первоисточника: {data['note_dir']}",
        "",
        f"- **Файл:** `{data['source_file'] or 'не указан'}`",
        f"- **Страниц:** {data['total_pages']} (распарсено {data['parsed_pages']})",
        f"- **Разделов найдено:** {len(data['sections'])}",
        f"- **Уравнений найдено:** {len(data['equations'])}",
        f"- **Таблиц найдено:** {len(data['tables'])} (уникальных: {len({t['id'] for t in data['tables']})})",
        f"- **Рисунков найдено:** {len(data['figures'])} (уникальных: {len({f['id'] for f in data['figures']})})",
        f"- **Приложение (Appendix):** {'да (стр. ' + ', '.join(map(str, data['appendix_pages'])) + ')' if data['has_appendix'] else 'нет'}",
        f"- **Обозначения (Nomenclature):** {'да (стр. ' + ', '.join(map(str, data['nomenclature_pages'])) + ')' if data['has_nomenclature'] else 'нет'}",
        f"- **Оценка числа ссылок в References:** {data['references_count_est']}",
        "",
        "## Страницы для обязательного визуального чтения (`suspect_pages`)",
    ]
    if data["suspect_pages"]:
        for item in data["suspect_pages"]:
            lines.append(f"- стр. {item['page']}: {', '.join(item['reasons'])}")
    else:
        lines.append("- не выявлены (для документов <= 15 стр. всё равно читать все страницы `page_image`)")

    if data["equations"]:
        lines.extend(["", "## Уравнения", "| ID | Стр. | Контекст |", "|---|---:|---|"])
        for eq in data["equations"]:
            ctx = eq["context"].replace("|", "\\|")
            lines.append(f"| ({eq['id']}) | {eq['page']} | `{ctx}` |")

    if data["tables"]:
        lines.extend(["", "## Таблицы", "| ID | Стр. | Подпись |", "|---|---:|---|"])
        for t in data["tables"]:
            cap = t["caption"].replace("|", "\\|")
            lines.append(f"| Table {t['id']} | {t['page']} | {cap} |")

    if data["figures"]:
        lines.extend(["", "## Рисунки", "| ID | Стр. | Подпись |", "|---|---:|---|"])
        for f in data["figures"]:
            cap = f["caption"].replace("|", "\\|")
            lines.append(f"| Fig. {f['id']} | {f['page']} | {cap} |")

    if data["sections"]:
        lines.extend(["", "## Заголовки разделов"])
        for sec in data["sections"]:
            lines.append(f"- стр. {sec['page']}: {sec['title']}")

    return "\n".join(lines) + "\n"


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Построение structure.json и inventory.md по text.txt/meta.txt.")
    p.add_argument("--full-text-dir", required=True, type=Path, help="Каталог full text/<Имя заметки>")
    p.add_argument("--out-dir", type=Path, default=None, help="Куда писать structure.json/inventory.md")
    p.add_argument("--no-write", action="store_true", help="Не записывать файлы, только вывести сводку")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    data = build_structure(args.full_text_dir)
    if not args.no_write:
        out_dir = args.out_dir or args.full_text_dir
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / "structure.json").write_text(
            json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        (out_dir / "inventory.md").write_text(render_inventory_md(data), encoding="utf-8")
        print(
            f"OK: structure.json и inventory.md записаны в {out_dir.as_posix()} "
            f"(eq={len(data['equations'])}, tab={len({t['id'] for t in data['tables']})}, "
            f"fig={len({f['id'] for f in data['figures']})}, suspect={len(data['suspect_pages'])})"
        )
    else:
        print(render_inventory_md(data))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
