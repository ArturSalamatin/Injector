#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Детерминированный пересчёт и обновление строки «Литература» в vault/00-home/текущие приоритеты.md (TOOL-009).

Стандарт: Python 3 stdlib (без внешних зависимостей).
Режимы:
  - по умолчанию (apply): обновляет строку «Литература» (и date:/заголовок Snapshot только при изменении строки).
  - --check: проверяет актуальность без записи (код 0 – актуально, 1 – расхождение, 2 – ошибка формата/путей).
"""
from __future__ import annotations

import argparse
import datetime
import json
import re
import sys
from dataclasses import asdict, dataclass
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8")

_THIS_DIR = str(Path(__file__).resolve().parent)
if _THIS_DIR not in sys.path:
    sys.path.insert(0, _THIS_DIR)

from literature_config import (  # noqa: E402
    find_repo_root,
    get_literature_paths,
    load_literature_config,
)

PRIORITIES_REL = Path("vault") / "00-home" / "текущие приоритеты.md"
INDEX_LIT_REL = Path("vault") / "knowledge" / "literature" / "index-literature.md"
CITED_REF_REL = Path("vault") / "knowledge" / "literature" / "cited-references.md"
REFS_REL = Path("refs")
INCOMING_REL = Path("refs") / "incoming"

SECTION_HEADING_RE = re.compile(r"^##\s+(\d+)\.")
EXPANDED_ROW_RE = re.compile(r"^\|\s*\[\[[^\]]+\]\]")
LIT_TABLE_ROW_RE = re.compile(r"^(\|\s*Литература\b[^|]*\|)\s*(.*?)\s*(\|)\s*$")
SNAPSHOT_HEADING_RE = re.compile(r"^(##\s+Snapshot проекта\s*\()\d{4}-\d{2}-\d{2}(\)\s*)$")
FM_DATE_RE = re.compile(r"^(date\s*:\s*)\d{4}-\d{2}-\d{2}(\s*)$")
DATE_ARG_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")


class SnapshotFormatError(ValueError):
    """Ошибка отсутствия требуемых каталогов/реестров или нарушения формата таблицы Snapshot проекта."""


@dataclass(frozen=True)
class LiteratureCounts:
    refs_pdfs: int
    incoming_pdfs: int
    incoming_non_pdf: int
    expanded_total: int
    expanded_by_section: dict[int, int]
    expanded_unsectioned: int
    brief_total: int


@dataclass(frozen=True)
class SnapshotResult:
    status: str  # "ok" | "stale" | "updated"
    changed: bool
    priorities_path: str
    old_value: str
    new_value: str
    date_used: str
    counts: LiteratureCounts


def _resolve_snapshot_paths(repo_root: Path) -> dict[str, Path]:
    """Возвращает пути реестров и PDF из passport.json (с дефолтами literature_config.py)."""
    cfg = load_literature_config(repo_root)
    lp = get_literature_paths(repo_root, cfg)
    priorities_path = repo_root / PRIORITIES_REL
    passport_path = repo_root / ".agents" / "project" / "passport.json"
    if passport_path.is_file():
        try:
            raw = json.loads(passport_path.read_text(encoding="utf-8-sig"))
            prio_rel = ((raw.get("vault_profile") or {}).get("priorities_path") or "").strip()
            if prio_rel:
                priorities_path = repo_root / Path(prio_rel)
        except Exception:
            pass
    return {
        "priorities": priorities_path,
        "refs": lp["archive_dir"],
        "incoming": lp["incoming_dir"],
        "index": lp["index_path"],
        "cited": lp["cited_path"],
    }


def _plural_service_files(n: int) -> str:
    """Склонение словосочетания «служебный файл» в родительном падеже после числа n."""
    mod100 = n % 100
    mod10 = n % 10
    if 11 <= mod100 <= 14:
        return "служебных файлов"
    if mod10 == 1:
        return "служебного файла"
    if 2 <= mod10 <= 4:
        return "служебных файла"
    return "служебных файлов"


def collect_literature_counts(repo_root: Path) -> LiteratureCounts:
    """Считает PDF/служебные файлы (без рекурсии) и записи в реестрах литературы."""
    paths = _resolve_snapshot_paths(repo_root)
    refs_dir = paths["refs"]
    incoming_dir = paths["incoming"]
    idx_path = paths["index"]
    cited_path = paths["cited"]

    for req_dir in (refs_dir, incoming_dir):
        if not req_dir.is_dir():
            raise SnapshotFormatError(f"Каталог не найден: {req_dir}")
    for req_file in (idx_path, cited_path):
        if not req_file.is_file():
            raise SnapshotFormatError(f"Файл реестра не найден: {req_file}")

    refs_pdfs = sum(1 for p in refs_dir.iterdir() if p.is_file() and p.suffix.lower() == ".pdf")
    incoming_pdfs = 0
    incoming_non_pdf = 0
    for p in incoming_dir.iterdir():
        if not p.is_file():
            continue
        if p.suffix.lower() == ".pdf":
            incoming_pdfs += 1
        else:
            incoming_non_pdf += 1

    idx_text = idx_path.read_text(encoding="utf-8-sig")
    current_sec: int | None = None
    by_section: dict[int, int] = {}
    expanded_total = 0
    expanded_unsectioned = 0

    for line in idx_text.splitlines():
        m_sec = SECTION_HEADING_RE.match(line)
        if m_sec:
            current_sec = int(m_sec.group(1))
            by_section.setdefault(current_sec, 0)
            continue
        if EXPANDED_ROW_RE.match(line):
            expanded_total += 1
            if current_sec is not None:
                by_section[current_sec] = by_section.get(current_sec, 0) + 1
            else:
                expanded_unsectioned += 1

    cited_text = cited_path.read_text(encoding="utf-8-sig")
    brief_total = sum(
        1
        for line in cited_text.splitlines()
        if line.startswith("|") and "[[" in line and not line.startswith("|---")
    )

    return LiteratureCounts(
        refs_pdfs=refs_pdfs,
        incoming_pdfs=incoming_pdfs,
        incoming_non_pdf=incoming_non_pdf,
        expanded_total=expanded_total,
        expanded_by_section=by_section,
        expanded_unsectioned=expanded_unsectioned,
        brief_total=brief_total,
    )


def format_literature_value(counts: LiteratureCounts) -> str:
    """Формирует каноническую строку ячейки «Значение» для строки «Литература»."""
    sec_part = ""
    if counts.expanded_by_section:
        keys = sorted(counts.expanded_by_section)
        if keys == list(range(1, len(keys) + 1)):
            vals = "/".join(str(counts.expanded_by_section[k]) for k in keys)
            if len(keys) == 1:
                sec_part = f", раздел 1: {vals}"
            else:
                sec_part = f", разделы 1\u2013{len(keys)}: {vals}"
        else:
            pairs = ", ".join(f"{k}:{counts.expanded_by_section[k]}" for k in keys)
            sec_part = f", разделы {pairs}"

    non_pdf_part = ""
    if counts.incoming_non_pdf > 0:
        non_pdf_part = f" (+ `{counts.incoming_non_pdf}` {_plural_service_files(counts.incoming_non_pdf)})"

    return (
        f"`{counts.refs_pdfs}` PDF в `refs/` "
        f"(`{counts.expanded_total}` расширенных заметок в `index-literature.md`{sec_part}; "
        f"`{counts.brief_total}` кратких в `cited-references.md`), "
        f"`{counts.incoming_pdfs}` PDF{non_pdf_part} в `refs/incoming/`"
    )


def _split_line_eol(raw_line: str) -> tuple[str, str]:
    if raw_line.endswith("\r\n"):
        return raw_line[:-2], "\r\n"
    if raw_line.endswith("\n"):
        return raw_line[:-1], "\n"
    return raw_line, ""


def _find_frontmatter_bounds(lines_no_eol: list[str]) -> tuple[int, int] | None:
    if not lines_no_eol or lines_no_eol[0].strip() != "---":
        return None
    for idx in range(1, len(lines_no_eol)):
        if lines_no_eol[idx].strip() == "---":
            return (1, idx)
    return None


def update_snapshot_content(text: str, new_value: str, date_str: str) -> tuple[str, str, bool]:
    """Точечно обновляет строку «Литература» (и date:/заголовок Snapshot только при её изменении).

    Сохраняет окончания строк каждой неизменённой и изменённой строки.
    При нарушении структуры бросает SnapshotFormatError без частичных правок.
    """
    if not DATE_ARG_RE.match(date_str):
        raise SnapshotFormatError(f"Некорректный формат даты (ожидается YYYY-MM-DD): {date_str!r}")

    raw_lines = text.splitlines(keepends=True)
    parts = [_split_line_eol(rl) for rl in raw_lines]
    lines_no_eol = [body for body, _ in parts]

    lit_matches: list[tuple[int, re.Match[str]]] = []
    for idx, body in enumerate(lines_no_eol):
        m = LIT_TABLE_ROW_RE.match(body)
        if m:
            lit_matches.append((idx, m))

    if len(lit_matches) != 1:
        raise SnapshotFormatError(
            f"Ожидалась ровно 1 строка '| Литература ... | ... |' в таблице Snapshot проекта, найдено: {len(lit_matches)}"
        )

    lit_idx, lit_m = lit_matches[0]
    old_value = lit_m.group(2).strip()

    if old_value == new_value:
        return text, old_value, False

    fm_bounds = _find_frontmatter_bounds(lines_no_eol)
    if fm_bounds is None:
        raise SnapshotFormatError("Не найден YAML frontmatter ('--- ... ---') в файле приоритетов")
    fm_start, fm_end = fm_bounds

    date_matches: list[tuple[int, re.Match[str]]] = []
    for idx in range(fm_start, fm_end):
        m = FM_DATE_RE.match(lines_no_eol[idx])
        if m:
            date_matches.append((idx, m))
    if len(date_matches) != 1:
        raise SnapshotFormatError(
            f"Ожидалось ровно 1 поле 'date: YYYY-MM-DD' в YAML frontmatter, найдено: {len(date_matches)}"
        )

    heading_matches: list[tuple[int, re.Match[str]]] = []
    for idx, body in enumerate(lines_no_eol):
        m = SNAPSHOT_HEADING_RE.match(body)
        if m:
            heading_matches.append((idx, m))
    if len(heading_matches) != 1:
        raise SnapshotFormatError(
            f"Ожидался ровно 1 заголовок '## Snapshot проекта (YYYY-MM-DD)', найдено: {len(heading_matches)}"
        )

    updated = list(raw_lines)

    lit_eol = parts[lit_idx][1]
    updated[lit_idx] = f"{lit_m.group(1)} {new_value} {lit_m.group(3)}{lit_eol}"

    date_idx, date_m = date_matches[0]
    date_eol = parts[date_idx][1]
    updated[date_idx] = f"{date_m.group(1)}{date_str}{date_m.group(2)}{date_eol}"

    h_idx, h_m = heading_matches[0]
    h_eol = parts[h_idx][1]
    updated[h_idx] = f"{h_m.group(1)}{date_str}{h_m.group(2)}{h_eol}"

    return "".join(updated), old_value, True


def _validate_date_arg(date_str: str) -> str:
    if not DATE_ARG_RE.match(date_str):
        raise SnapshotFormatError(f"Некорректный формат даты (ожидается YYYY-MM-DD): {date_str!r}")
    try:
        datetime.date.fromisoformat(date_str)
    except ValueError as exc:
        raise SnapshotFormatError(f"Несуществующая календарная дата: {date_str!r}") from exc
    return date_str


def _read_text_preserving_bom(path: Path) -> tuple[str, bool]:
    raw = path.read_bytes()
    has_bom = raw.startswith(b"\xef\xbb\xbf")
    text = raw[3:].decode("utf-8") if has_bom else raw.decode("utf-8")
    return text, has_bom


def _write_text_preserving_bom(path: Path, text: str, has_bom: bool) -> None:
    payload = (b"\xef\xbb\xbf" if has_bom else b"") + text.encode("utf-8")
    path.write_bytes(payload)


def check_literature_snapshot(repo_root: Path, date_str: str | None = None) -> SnapshotResult:
    """Проверяет совпадение строки «Литература» с диском без изменения файлов."""
    target_date = _validate_date_arg(date_str or datetime.date.today().isoformat())
    priorities_path = _resolve_snapshot_paths(repo_root)["priorities"]
    if not priorities_path.is_file():
        raise SnapshotFormatError(f"Файл приоритетов не найден: {priorities_path}")

    counts = collect_literature_counts(repo_root)
    new_value = format_literature_value(counts)
    text, _ = _read_text_preserving_bom(priorities_path)
    _, old_value, changed = update_snapshot_content(text, new_value, target_date)

    return SnapshotResult(
        status="stale" if changed else "ok",
        changed=changed,
        priorities_path=str(priorities_path),
        old_value=old_value,
        new_value=new_value,
        date_used=target_date,
        counts=counts,
    )


def apply_literature_snapshot(repo_root: Path, date_str: str | None = None) -> SnapshotResult:
    """Обновляет строку «Литература» (и даты при изменении строки), сохраняя UTF-8 и EOL."""
    target_date = _validate_date_arg(date_str or datetime.date.today().isoformat())
    priorities_path = _resolve_snapshot_paths(repo_root)["priorities"]
    if not priorities_path.is_file():
        raise SnapshotFormatError(f"Файл приоритетов не найден: {priorities_path}")

    counts = collect_literature_counts(repo_root)
    new_value = format_literature_value(counts)
    text, has_bom = _read_text_preserving_bom(priorities_path)
    new_text, old_value, changed = update_snapshot_content(text, new_value, target_date)

    if changed:
        _write_text_preserving_bom(priorities_path, new_text, has_bom)

    return SnapshotResult(
        status="updated" if changed else "ok",
        changed=changed,
        priorities_path=str(priorities_path),
        old_value=old_value,
        new_value=new_value,
        date_used=target_date,
        counts=counts,
    )


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Детерминированное обновление строки «Литература» в vault/00-home/текущие приоритеты.md."
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Только проверить актуальность snapshot без записи (RC=1 при расхождении).",
    )
    parser.add_argument(
        "--date",
        dest="date_str",
        type=str,
        default="",
        help="Явная дата YYYY-MM-DD (по умолчанию сегодняшняя; применяется только при изменении строки «Литература»).",
    )
    parser.add_argument(
        "--repo-root",
        "--root",
        dest="repo_root",
        type=str,
        default="",
        help="Путь к корню репозитория (по умолчанию определяется автоматически).",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Вывести структурированный JSON вместо текстовой сводки.",
    )
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    repo_root = (
        Path(args.repo_root).resolve()
        if args.repo_root
        else find_repo_root(Path(__file__).resolve().parent)
    )
    date_arg = args.date_str.strip() or None

    try:
        res = (
            check_literature_snapshot(repo_root, date_str=date_arg)
            if args.check
            else apply_literature_snapshot(repo_root, date_str=date_arg)
        )
    except SnapshotFormatError as exc:
        if args.json:
            print(json.dumps({"status": "error", "error": str(exc)}, ensure_ascii=False))
        else:
            print(f"[ERROR_SNAPSHOT_FORMAT] {exc}", file=sys.stderr)
        return 2

    if args.json:
        print(json.dumps(asdict(res), ensure_ascii=False, indent=2))
    elif res.status == "ok":
        print(f"[SNAPSHOT_OK] Строка «Литература» актуальна: {res.new_value}")
    elif res.status == "stale":
        print("[SNAPSHOT_STALE] Строка «Литература» в vault/00-home/текущие приоритеты.md устарела:")
        print(f"  Было:  {res.old_value}")
        print(f"  Стало: {res.new_value}")
    else:
        print(f"[SNAPSHOT_UPDATED] Обновлена строка «Литература» (дата: {res.date_used}):")
        print(f"  Было:  {res.old_value}")
        print(f"  Стало: {res.new_value}")

    if res.counts.expanded_unsectioned > 0 and not args.json:
        print(
            f"[WARN] В index-literature.md найдено расширенных заметок вне нумерованных разделов: "
            f"{res.counts.expanded_unsectioned}",
            file=sys.stderr,
        )

    return 1 if (args.check and res.changed) else 0


if __name__ == "__main__":
    raise SystemExit(main())
