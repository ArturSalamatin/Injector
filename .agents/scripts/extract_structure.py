"""Детерминированный сканер структуры PDF-текста (text.txt -> inventory.md / JSON).

Поддерживает автоматическое определение двухколоночного макета pdftotext -layout
с постраничным уточнением межколоночного зазора (середина длиннейшего плато),
защитой полноширинных таблиц (TABLE) и транзитивной связностью шапки/данных,
пересборкой многострочных подписей FIG. через разрывы рисунков, нормализацией
CJK/fullwidth-скобок и диагностикой кодировки/глифов.

Только Python 3 stdlib; не изменяет meta.txt и extract_text.py.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path
from typing import Any

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

# Согласовано с validate_paper_match.py (строки 47-50 и 63-67)
BRACKET_TRANS = str.maketrans(
    {
        "\u5171": "(",  # AIP/APS TeX font '(' -> 共
        "\u5172": ")",  # AIP/APS TeX font ')' -> 兲
        "\uff08": "(",  # Fullwidth '('
        "\uff09": ")",  # Fullwidth ')'
    }
)

EQ_DELIM_PAIRS: tuple[tuple[str, str], ...] = (
    ("(", ")"),
    ("~", "!"),
    ("\u00f0", "\u00de"),  # Acrobat Distiller 4.05: '(' -> ð, ')' -> Þ
)

PAGE_MARKER_RE = re.compile(r"^===\s*стр\.\s*(\d+)\s*===$")
GUTTER_GAP_RE = re.compile(r"(?<=\S) {3,}(?=\S)")

HEADER_FOOTER_RE = re.compile(
    r"^\s*(?:Rev\.\s+Mod\.\s+Phys\.|Vol\.\s*\d+|Phys\.\s+Rev\.|J\.\s+Fluid\s+Mech\.|\d+\s*$)",
    re.IGNORECASE,
)
PAGE_NUM_TITLE_RE = re.compile(r"^\s*\d{1,5}\s{6,}\S|\S\s{6,}\d{1,5}\s*$")

SECTION_RE = re.compile(
    r"^(?:"
    r"[IVXLC]+\.\s+[A-Z][A-Z0-9\s,:\-/–()]{2,}"
    r"|[A-Z]\.\s+[A-Z][A-Za-z0-9\s,:\-/–()]{2,}"
    r"|\d+(?:\.\d+)*\.?\s+[A-Z][A-Za-z0-9\s,:\-/–()]{2,}"
    r"|ACKNOWLEDGMENTS?\b"
    r"|REFERENCES\b"
    r"|BIBLIOGRAPHY\b"
    r"|LITERATURE\s+CITED\b"
    r")"
)
REF_MARKER_RE = re.compile(
    r"^(?:REFERENCES|BIBLIOGRAPHY|LITERATURE\s+CITED)\s*$",
    re.IGNORECASE,
)
REF_MARKER_PREFIX_RE = re.compile(
    r"^\s*(?:REFERENCES|BIBLIOGRAPHY|LITERATURE\s+CITED)\b",
    re.IGNORECASE,
)

TABLE_START_RE = re.compile(r"^\s*(?:TABLE\s+([IVXLC\d]+)\b\.?|Table\s+([IVXLC\d]+)\s*[:.])")
TABLE_INLINE_RE = re.compile(r"\bTABLE\s+([IVXLC\d]+)\.")
FIG_START_RE = re.compile(r"^\s*(?:FIG|Fig)\.\s*(\d+)\.")
FIG_INLINE_RE = re.compile(r"\b(?:FIG|Fig)\.\s*(\d+)\.")
FIG_END_SOURCE_RE = re.compile(r"\b(?:From|Adapted\s+from)\s+[A-Z][^.]{1,80}\.$")

APPENDIX_RE = re.compile(
    r"\bAPPENDIX\s+([A-Z])\b(?:\s*[:.]\s*([^\n]*))?"
    r"|\bAppendix\s+([A-Z])\s*[:.]\s*([^\n]*)"
)
CONCLUDING_RE = re.compile(
    r"\b(?:CONCLUDING\s+REMARKS|CONCLUSIONS?|FUTURE\s+DIRECTIONS?)\b",
    re.IGNORECASE,
)
OPEN_PROBLEMS_RE = re.compile(
    r"\b(?:superspreads?|star\s+bursts?|open\s+problems?|poorly\s+understood|remains?\s+unclear|still\s+unclear)\b",
    re.IGNORECASE,
)
QUANT_MARKER_RE = re.compile(
    r"(?:\bRe\b|\bPe[s\d]?\s*=|\bCm\s*=|\bhp\s*=|\bnm\b|µm|μm|±|%|\bcm\b|mm/s|\bM\s+and\s+R\b|10\^|10\u2212|10-\d|\b=\s*\d)"
)
PARAMS_RE = re.compile(
    r"(?:\b(?:Pe[s\d]?|Cm|hp)\s*=|±|\btransient\s+growth\b|\bTrefethen\b"
    r"|\bPa\s*s\b|\bkg/\s*m3\b|\bdyn/\s*cm\b|\bcm2\s*/\s*s\b|\bmm/s\b"
    r"|\d+\s*(?:nm|µm|μm|Å)|\b\d{2,}\s*m\b)",
    re.IGNORECASE,
)
LIMITS_RE = re.compile(
    r"\b(?:not\s+reviewed|neglected|invalid|breaks?\s+down|discrepanc\w*"
    r"|not\s+be\s+confused|beyond\s+the\s+scope|deferred\s+to)\b",
    re.IGNORECASE,
)
TABLE_DATA_HINT_RE = re.compile(
    r"(?:Pa\s*s|kg/\s*m|dyn/\s*cm|cm2\s*/\s*s|mm/s|\bnm\b|µm|μm|10\u2212|10\^|\b10[1-9]\b|t\u2212?\d/\d|t\d/\d|\bEstimate\b|\bForm\b|\bEarly\s+times\b|\bLate\s+times\b| {2,}\d)",
    re.IGNORECASE,
)
TABLE_NUM_RE = re.compile(
    r"(?:10\s*(?:\^\{?-?\d+\}?|\u2212\s*\d+|-\s*\d+)"
    r"|\d+(?:\.\d+)?\s*[\u2013\-]\s*(?:10\s*(?:\^\{?-?\d+\}?|\u2212\s*\d+|-\s*\d+)|\d+(?:\.\d+)?)(?:\s*(?:nm|µm|μm|cm|mm|m|Pa\s*s|kg/\s*m3|dyn/\s*cm|cm2\s*/\s*s|mm/s))?"
    r"|\d+(?:\.\d+)?\s*(?:Pa\s*s|kg/\s*m3|dyn/\s*cm|cm2\s*/\s*s|mm/s|nm|µm|μm|Å|cm|m\b)"
    r"|\b\d{3,}\b"
    r"|\b\d+\.\d+\b"
    r"|\bt\s*(?:\u2212|-)?\s*\d+(?:/\d+)?\b)"
)
GLUED_EXP_RE = re.compile(r"(?<!\d)(10[1-9]|101[0-9])(?!\d)")
GLUED_CONTEXT_RE = re.compile(
    r"(?:=|Pa\s*s|kg/\s*m|dyn/\s*cm|cm2|mm/s|\bPe[s\d]?\b|\bRe\b|\bCm\b|\bSilicic\b|\blava\b)",
    re.IGNORECASE,
)

# Построение паттерна парных разделителей для номеров уравнений в конце строки
_EQ_NUM_INNER = r"([A-C]?\d{1,3}(?:\.\d{1,2})?[a-z]?)"
EQ_TRAIL_RES: tuple[re.Pattern[str], ...] = tuple(
    re.compile(rf"(?:^|\s){re.escape(op)}\s*{_EQ_NUM_INNER}\s*{re.escape(cl)}\s*$")
    for op, cl in EQ_DELIM_PAIRS
)
EQ_INLINE_REF_PREFIX_RE = re.compile(
    r"(?:\bEqs?\.?|\bEquations?|\bSec\.|\bSecs\.|\bRef\.|\bFig\.|\bFigs\.|\bTable|\bTables)\s*$",
    re.IGNORECASE,
)
YEAR_RE = re.compile(r"^(?:1[89]\d{2}|20[0-2]\d|2030)$")


def _clean_md(text: str) -> str:
    """Убирает длинные тире U+2014 и схлопывает переводы строк для Markdown-вывода."""
    return text.replace("\u2014", "\u2013").replace("\r", "").strip()


def _fmt_page(pdf_page: int, page_offset: int = 0) -> str:
    if page_offset:
        return f"p.{pdf_page} [j.{pdf_page + page_offset}]"
    return f"p.{pdf_page}"


def normalize_brackets(line: str) -> str:
    """Нормализует CJK/fullwidth скобки в ASCII '(' и ')'."""
    return line.translate(BRACKET_TRANS)


def parse_pages(text: str) -> list[tuple[int, list[tuple[int, str]]]]:
    """Разбивает text.txt по маркерам '=== стр. N ===', сохраняя 1-based номера строк."""
    pages: list[tuple[int, list[tuple[int, str]]]] = []
    cur_page: int | None = None
    cur_rows: list[tuple[int, str]] = []

    for line_no, raw_ln in enumerate(text.splitlines(), 1):
        m = PAGE_MARKER_RE.match(raw_ln.strip())
        if m:
            if cur_page is not None:
                pages.append((cur_page, cur_rows))
            cur_page = int(m.group(1))
            cur_rows = []
        else:
            if cur_page is None:
                cur_page = 1
            cur_rows.append((line_no, raw_ln.rstrip("\r\n")))

    if cur_page is not None:
        pages.append((cur_page, cur_rows))
    return pages


def detect_doc_gutter(
    pages: list[tuple[int, list[tuple[int, str]]]],
) -> tuple[int | None, float, int]:
    """Определяет глобальный межколоночный зазор по гистограмме пробельных разрывов."""
    widths = [
        max((len(ln) for _, ln in rows if ln.strip()), default=0)
        for _, rows in pages
    ]
    widths = [w for w in widths if w >= 90]
    if not widths:
        return None, 0.0, 0
    widths_sorted = sorted(widths)
    med_w = widths_sorted[len(widths_sorted) // 2]
    lo = int(med_w * 0.35)
    hi = int(med_w * 0.65)

    col_hits: Counter[int] = Counter()
    total_lines = 0
    for _, rows in pages:
        ne = [ln for _, ln in rows if ln.strip()]
        if len(ne) < 10:
            continue
        for ln in ne:
            total_lines += 1
            for m in GUTTER_GAP_RE.finditer(ln):
                start = max(lo, m.start() + 1)
                end = min(hi + 1, m.end())
                for x in range(start, end):
                    col_hits[x] += 1

    if not col_hits or total_lines == 0:
        return None, 0.0, med_w
    best_x, best_cnt = max(col_hits.items(), key=lambda kv: (kv[1], -kv[0]))
    return best_x, best_cnt / total_lines, med_w


def detect_page_gutter(
    rows: list[tuple[int, str]],
    doc_gutter: int,
    page_w: int,
) -> int:
    """Уточняет столбец межколоночного зазора на странице (середина длиннейшего плато)."""
    ne = [ln for _, ln in rows if ln.strip()]
    if len(ne) < 8 or page_w < 90:
        return doc_gutter

    lo = max(20, doc_gutter - 5)
    hi = min(page_w - 20, doc_gutter + 15)
    if lo > hi:
        return doc_gutter

    scores: dict[int, int] = {}
    for x in range(lo, hi + 1):
        hits = 0
        for ln in ne:
            if len(ln) > x + 1 and ln[x - 1 : x + 2] == "   ":
                if ln[:x].strip() and ln[x:].strip():
                    hits += 1
        scores[x] = hits

    best_c = max(scores.values(), default=0)
    if best_c / len(ne) < 0.25:
        return doc_gutter

    # Собираем все столбцы на пике и выбираем середину самого длинного непрерывного плато
    tied = sorted(x for x, c in scores.items() if c == best_c)
    best_run: list[int] = []
    cur_run: list[int] = []
    for x in tied:
        if not cur_run or x == cur_run[-1] + 1:
            cur_run.append(x)
        else:
            if len(cur_run) > len(best_run):
                best_run = cur_run
            cur_run = [x]
    if len(cur_run) > len(best_run):
        best_run = cur_run
    return best_run[len(best_run) // 2]


def is_running_header_or_footer(ln: str, pos_idx: int, total_nonempty: int) -> bool:
    """Определяет колонтитул или номер страницы в первой/последней непустой строке."""
    if total_nonempty == 0:
        return False
    is_edge = pos_idx <= 1 or pos_idx >= total_nonempty - 2
    if not is_edge:
        return False
    stripped = ln.strip()
    if HEADER_FOOTER_RE.match(stripped):
        return True
    if PAGE_NUM_TITLE_RE.search(ln):
        return True
    return False


def _looks_like_two_col_prose(block: list[tuple[int, str]], g: int) -> bool:
    """Отличает обычную двухколоночную прозу от продолжения полноширинной таблицы."""
    ne = [ln for _, ln in block if ln.strip()]
    if not ne:
        return False
    prose_like = 0
    for ln in ne:
        if TABLE_DATA_HINT_RE.search(ln):
            continue
        left = ln[:g].strip()
        right = ln[g:].strip()
        clear = len(ln) <= g + 1 or ln[g - 1 : g + 2].strip() == ""
        if clear and len(left) >= 30 and len(right) >= 25:
            prose_like += 1
    return (prose_like / len(ne)) >= 0.80


def split_page_blocks(
    page_no: int,
    rows: list[tuple[int, str]],
    doc_gutter: int | None,
    two_col: bool,
) -> tuple[list[dict[str, Any]], int]:
    """Разбивает страницу на логические строки в порядке чтения (с защитой TABLE/FIG.)."""
    if not two_col or doc_gutter is None:
        out = [
            {
                "page": page_no,
                "line_no": line_no,
                "col": "S",
                "text": normalize_brackets(ln).rstrip(),
            }
            for line_no, ln in rows
        ]
        return out, 0

    nonempty_positions: dict[int, int] = {}
    ne_idx = 0
    for idx, (_, ln) in enumerate(rows):
        if ln.strip():
            nonempty_positions[idx] = ne_idx
            ne_idx += 1
    total_ne = ne_idx
    page_w = max((len(ln) for _, ln in rows if ln.strip()), default=0)
    page_gutter = detect_page_gutter(rows, doc_gutter, page_w)

    # Группируем строки в вертикальные блоки, разделённые пустыми строками
    blocks: list[tuple[int, list[tuple[int, int, str]]]] = []
    cur_block: list[tuple[int, int, str]] = []
    blanks_before = 0
    cur_blanks_before = 0
    for idx, (line_no, ln) in enumerate(rows):
        if ln.strip():
            if not cur_block:
                cur_blanks_before = blanks_before
                blanks_before = 0
            cur_block.append((idx, line_no, ln))
        else:
            if cur_block:
                blocks.append((cur_blanks_before, cur_block))
                cur_block = []
                blanks_before = 1
            else:
                blanks_before += 1
    if cur_block:
        blocks.append((cur_blanks_before, cur_block))

    # Классификация блоков: полноширинный ("W") или двухколоночный ("LR")
    classified: list[tuple[str, list[tuple[int, str]]]] = []
    table_cont_remaining = 0
    prev_was_full = False
    full_width_count = 0

    for sep_blanks, raw_block in blocks:
        body_block = [(lno, ln) for _, lno, ln in raw_block]
        non_header_lines = [
            ln
            for idx, _, ln in raw_block
            if not is_running_header_or_footer(ln, nonempty_positions[idx], total_ne)
        ]
        # Проницает ли зазор хотя бы одна содержательная строка блока
        crosses_gutter = any(
            len(ln) > page_gutter + 1
            and ln[page_gutter - 1 : page_gutter + 2].strip() != ""
            for ln in non_header_lines
        )
        # Если весь блок состоит из колонтитула/номера страницы – оставляем full_width
        is_header_only = len(non_header_lines) == 0
        first_txt = non_header_lines[0].lstrip() if non_header_lines else ""

        is_full = crosses_gutter or is_header_only
        if not is_full and prev_was_full and sep_blanks == 1 and table_cont_remaining > 0:
            if len(non_header_lines) <= 8 and not _looks_like_two_col_prose(
                [(0, ln) for ln in non_header_lines], page_gutter
            ):
                is_full = True
                table_cont_remaining -= 1
            else:
                table_cont_remaining = 0
        elif is_full:
            if TABLE_START_RE.match(first_txt):
                table_cont_remaining = 2
            elif FIG_START_RE.match(first_txt):
                table_cont_remaining = 1
            elif not is_header_only and prev_was_full and sep_blanks == 1 and table_cont_remaining > 0:
                table_cont_remaining -= 1
            else:
                table_cont_remaining = 0
        else:
            table_cont_remaining = 0

        if is_full:
            classified.append(("W", body_block))
            if not is_header_only:
                full_width_count += 1
            prev_was_full = True
        else:
            classified.append(("LR", body_block))
            prev_was_full = False

    # Выгружаем горизонтальные полосы: "W" сразу, последовательности "LR" -> L целиком, затем R целиком
    out: list[dict[str, Any]] = []
    lr_left: list[dict[str, Any]] = []
    lr_right: list[dict[str, Any]] = []

    def flush_lr() -> None:
        nonlocal lr_left, lr_right
        if lr_left:
            out.extend(lr_left)
            out.append({"page": page_no, "line_no": lr_left[-1]["line_no"], "col": "L", "text": ""})
        if lr_right:
            out.extend(lr_right)
            out.append({"page": page_no, "line_no": lr_right[-1]["line_no"], "col": "R", "text": ""})
        lr_left = []
        lr_right = []

    for kind, body_block in classified:
        if kind == "W":
            flush_lr()
            for lno, ln in body_block:
                out.append(
                    {
                        "page": page_no,
                        "line_no": lno,
                        "col": "W",
                        "text": normalize_brackets(ln).rstrip(),
                    }
                )
            out.append({"page": page_no, "line_no": body_block[-1][0], "col": "W", "text": ""})
        else:
            for lno, ln in body_block:
                left = normalize_brackets(ln[:page_gutter]).rstrip()
                right = normalize_brackets(ln[page_gutter:]).rstrip() if len(ln) > page_gutter else ""
                lr_left.append({"page": page_no, "line_no": lno, "col": "L", "text": left})
                lr_right.append({"page": page_no, "line_no": lno, "col": "R", "text": right})
            if lr_left:
                lr_left.append({"page": page_no, "line_no": body_block[-1][0], "col": "L", "text": ""})
            if lr_right:
                lr_right.append({"page": page_no, "line_no": body_block[-1][0], "col": "R", "text": ""})
    flush_lr()
    return out, full_width_count


def _group_by_column_streams(logical_lines: list[dict[str, Any]]) -> list[list[dict[str, Any]]]:
    """Группирует последовательные строки одной страницы и колонки в непрерывные потоки."""
    streams: list[list[dict[str, Any]]] = []
    cur: list[dict[str, Any]] = []
    for item in logical_lines:
        if not cur:
            cur = [item]
        elif item["page"] == cur[-1]["page"] and item["col"] == cur[-1]["col"]:
            cur.append(item)
        else:
            streams.append(cur)
            cur = [item]
    if cur:
        streams.append(cur)
    return streams


def _is_boundary_line(stripped: str) -> bool:
    if not stripped:
        return False
    if TABLE_START_RE.match(stripped) or FIG_START_RE.match(stripped):
        return True
    if APPENDIX_RE.search(stripped) and stripped.lstrip().upper().startswith("APPENDIX"):
        return True
    if SECTION_RE.match(stripped) and len(stripped) <= 90:
        return True
    return False


def _extract_fig_caption(
    stream: list[dict[str, Any]],
    start_idx: int,
) -> str:
    """Собирает подпись FIG. внутри одного колонного потока (до 10 пустых строк внутри)."""
    parts: list[str] = []
    nonempty_count = 0
    consecutive_blanks = 0
    saw_end_punct = False

    for idx in range(start_idx, len(stream)):
        txt = stream[idx]["text"].strip()
        if not txt:
            if idx == start_idx:
                continue
            consecutive_blanks += 1
            if consecutive_blanks > 10:
                break
            # Если предыдущая строка уже закончилась точкой источника – останавливаемся сразу
            if saw_end_punct:
                break
            continue

        # Пропускаем служебные номера уравнений или новые структурные блоки после начала
        if idx > start_idx:
            if _is_boundary_line(txt):
                break
            if consecutive_blanks >= 2 and saw_end_punct:
                break
            # После одиночной пустой строки и завершённого предложения с точкой
            # проверяем, похоже ли продолжение на новый абзац прозы
            if consecutive_blanks >= 1 and parts and parts[-1].endswith("."):
                if not txt[:1].islower() and not txt.startswith(("(", "with ", "From ", "Adapted ")):
                    if consecutive_blanks >= 2:
                        break
            if any(rx.search(txt) for rx in EQ_TRAIL_RES) and "=" in txt and len(txt) < 70:
                break

        parts.append(txt)
        nonempty_count += 1
        consecutive_blanks = 0
        if FIG_END_SOURCE_RE.search(txt):
            saw_end_punct = True
            break
        saw_end_punct = txt.endswith(".") and len(parts) >= 2
        if nonempty_count >= 16:
            break

    return re.sub(r"\s+", " ", " ".join(parts)).strip()


def _extract_table_window(
    logical_lines: list[dict[str, Any]],
    start_idx: int,
) -> tuple[str, list[str], list[str]]:
    """Извлекает заголовок, строки окна (до 25 непустых строк) и числовые токены TABLE."""
    start_item = logical_lines[start_idx]
    start_page = start_item["page"]
    start_col = start_item["col"]

    raw_rows: list[str] = []
    nonempty_count = 0
    consecutive_blanks = 0
    for idx in range(start_idx, len(logical_lines)):
        it = logical_lines[idx]
        if it["page"] != start_page:
            break
        # Для полноширинной таблицы остаёмся в "W"; для колонной – в той же колонке
        if it["col"] != start_col:
            break
        txt = it["text"].strip()
        if not txt:
            consecutive_blanks += 1
            if consecutive_blanks >= 3 and nonempty_count >= 3:
                break
            continue
        if idx > start_idx:
            if TABLE_START_RE.match(txt) or FIG_START_RE.match(txt):
                break
            if SECTION_RE.match(txt) and len(txt) <= 80 and nonempty_count >= 3:
                break
            # Останавливаемся, если встретили длинное предложение прозы после данных таблицы
            if consecutive_blanks >= 2 and len(txt) > 65 and not TABLE_DATA_HINT_RE.search(txt):
                break
        raw_rows.append(re.sub(r"\s+", " ", txt))
        nonempty_count += 1
        consecutive_blanks = 0
        if nonempty_count >= 25:
            break

    caption = raw_rows[0] if raw_rows else ""
    if len(raw_rows) > 1 and not TABLE_DATA_HINT_RE.search(raw_rows[1]):
        cap_parts = [raw_rows[0]]
        for r in raw_rows[1:5]:
            if TABLE_DATA_HINT_RE.search(r) and len(r) < 100 and not r.endswith("."):
                break
            cap_parts.append(r)
            if r.endswith("."):
                break
        caption = " ".join(cap_parts)

    numbers: list[str] = []
    seen_num: set[str] = set()
    # Ищем числа прежде всего в строках после подписи (данные таблицы)
    for r in raw_rows:
        for m in TABLE_NUM_RE.finditer(r):
            tok = re.sub(r"\s+", " ", m.group(0)).strip()
            # Отсеиваем чистые годы и слишком короткие числа
            if YEAR_RE.match(tok):
                continue
            if tok not in seen_num:
                seen_num.add(tok)
                numbers.append(tok)

    return caption[:400], raw_rows, numbers


def _extract_equation_number(line: str) -> str | None:
    stripped = line.strip()
    if not stripped:
        return None
    for rx in EQ_TRAIL_RES:
        m = rx.search(stripped)
        if m:
            num = m.group(1)
            if YEAR_RE.match(num):
                return None
            prefix = stripped[: m.start()]
            if EQ_INLINE_REF_PREFIX_RE.search(prefix):
                return None
            # Отбрасываем одиночные (a), (1) в списках без формульных признаков,
            # кроме строк, где (N) стоит после пробельного отступа (>= 2 пробелов) или '='
            if stripped == m.group(0).strip():
                return num
            gap_before = line[max(0, m.start() - 2) : m.start() + 2]
            if "  " in gap_before or any(ch in prefix for ch in "=+-*/∂∇"):
                return num
    return None


def _compact_equation_list(eqs: list[str]) -> str:
    """Форматирует список уникальных номеров уравнений компактными диапазонами."""
    pure_ints = sorted({int(e) for e in eqs if e.isdigit()})
    others = sorted({e for e in eqs if not e.isdigit()})
    ranges: list[str] = []
    for n in pure_ints:
        if not ranges:
            ranges.append(f"{n}")
        else:
            last = ranges[-1]
            if "–" in last:
                a, b = last.split("–", 1)
                if n == int(b) + 1:
                    ranges[-1] = f"{a}–{n}"
                else:
                    ranges.append(f"{n}")
            else:
                if n == int(last) + 1:
                    ranges[-1] = f"{last}–{n}"
                else:
                    ranges.append(f"{n}")
    if others:
        ranges.extend(others)
    return ", ".join(ranges)


def extract_inventory(
    text: str,
    source_name: str = "<text>",
    columns: str = "auto",
    page_offset: int = 0,
) -> dict[str, Any]:
    """Строит полный структурный инвентарь text.txt."""
    pages = parse_pages(text)
    doc_gutter, doc_ratio, med_w = detect_doc_gutter(pages)
    if columns == "1":
        two_col = False
    elif columns == "2":
        two_col = True
        if doc_gutter is None and med_w > 0:
            doc_gutter = med_w // 2
    else:
        two_col = doc_gutter is not None and doc_ratio >= 0.30

    logical_lines: list[dict[str, Any]] = []
    total_fw_blocks = 0
    for page_no, rows in pages:
        page_items, fw_cnt = split_page_blocks(page_no, rows, doc_gutter, two_col)
        logical_lines.extend(page_items)
        total_fw_blocks += fw_cnt

    # Диагностика глифов по сырому тексту (до нормализации скобок)
    cp_counter = Counter(c for c in text if 0x2400 <= ord(c) <= 0x243F)
    pua_count = sum(1 for c in text if 0xE000 <= ord(c) <= 0xF8FF)
    cjk_open = text.count("\u5171")
    cjk_close = text.count("\u5172")
    unicode_minus = text.count("\u2212")

    sections: list[dict[str, Any]] = []
    tables: list[dict[str, Any]] = []
    seen_tables: set[str] = set()
    fig_candidates: dict[str, tuple[int, dict[str, Any]]] = {}  # num -> (priority, record)
    appendices_cand: dict[str, tuple[int, dict[str, Any]]] = {}
    concluding: list[dict[str, Any]] = []
    open_problems: list[dict[str, Any]] = []
    equations_set: set[str] = set()
    params: list[dict[str, Any]] = []
    limits: list[dict[str, Any]] = []
    glued_exponents: list[dict[str, Any]] = []
    seen_glued: set[tuple[str, int]] = set()
    references_marker: dict[str, Any] | None = None
    in_references = False

    # 1. Проход по логическим строкам (разделы, TABLE, APPENDIX, заключение, уравнения, параметры)
    for idx, item in enumerate(logical_lines):
        txt = item["text"]
        stripped = txt.strip()
        if not stripped:
            continue
        page_no = item["page"]
        line_no = item["line_no"]
        col = item["col"]

        if references_marker is None and (
            REF_MARKER_RE.match(stripped)
            or (REF_MARKER_PREFIX_RE.match(stripped) and len(stripped) <= 25)
        ):
            sample = [
                re.sub(r"\s+", " ", logical_lines[j]["text"]).strip()
                for j in range(idx + 1, min(idx + 12, len(logical_lines)))
                if logical_lines[j]["text"].strip()
            ][:3]
            references_marker = {
                "page": page_no,
                "line_no": line_no,
                "col": col,
                "sample": sample,
            }
            in_references = True

        if not in_references:
            if SECTION_RE.match(stripped) and len(stripped) <= 95:
                sections.append(
                    {"page": page_no, "line_no": line_no, "col": col, "text": stripped}
                )

        tm = TABLE_START_RE.match(stripped) or (
            TABLE_INLINE_RE.search(stripped) if not in_references else None
        )
        if tm and not in_references:
            tnum = (tm.group(1) or (tm.group(2) if tm.lastindex and tm.lastindex >= 2 else "")).upper()
            # Приоритет заголовку таблицы в начале строки (uppercase TABLE или Table N:)
            is_header = bool(TABLE_START_RE.match(stripped))
            if tnum and tnum not in seen_tables and is_header:
                seen_tables.add(tnum)
                cap, rows_win, nums = _extract_table_window(logical_lines, idx)
                tables.append(
                    {
                        "id": tnum,
                        "page": page_no,
                        "line_no": line_no,
                        "col": col,
                        "caption": cap,
                        "rows": rows_win,
                        "numbers": nums,
                    }
                )

        am = APPENDIX_RE.search(stripped)
        if am and not in_references:
            is_upper = bool(am.group(1))
            letter = (am.group(1) or am.group(3)).upper()
            title = (am.group(2) or am.group(4) or "").strip()
            prefix = stripped[: am.start()].strip()
            if not prefix.lower().endswith(("see", "in", "of", "from", "and")):
                # Приоритет реальному заголовку приложения (uppercase, page > 1, начало строки)
                # над оглавлением на первой странице
                if is_upper and page_no > 1 and am.start() == 0:
                    prio = 3
                elif is_upper and page_no > 1:
                    prio = 2
                elif is_upper:
                    prio = 1
                else:
                    prio = 0
                prev_a = appendices_cand.get(letter)
                if prev_a is None or prio > prev_a[0]:
                    appendices_cand[letter] = (
                        prio,
                        {
                            "id": letter,
                            "page": page_no,
                            "line_no": line_no,
                            "col": col,
                            "title": title,
                            "text": re.sub(r"\s+", " ", stripped),
                        },
                    )

        if not in_references and CONCLUDING_RE.search(stripped):
            concluding.append(
                {
                    "page": page_no,
                    "line_no": line_no,
                    "col": col,
                    "text": re.sub(r"\s+", " ", stripped),
                }
            )

        if not in_references and OPEN_PROBLEMS_RE.search(stripped):
            open_problems.append(
                {
                    "page": page_no,
                    "line_no": line_no,
                    "col": col,
                    "text": re.sub(r"\s+", " ", stripped),
                }
            )

        if not in_references:
            eq_num = _extract_equation_number(txt)
            if eq_num:
                equations_set.add(eq_num)

        if not in_references and PARAMS_RE.search(stripped):
            params.append(
                {
                    "page": page_no,
                    "line_no": line_no,
                    "col": col,
                    "text": re.sub(r"\s+", " ", stripped),
                }
            )

        if not in_references and LIMITS_RE.search(stripped):
            limits.append(
                {
                    "page": page_no,
                    "line_no": line_no,
                    "col": col,
                    "text": re.sub(r"\s+", " ", stripped),
                }
            )

        # Поиск подозрительных склеенных степеней (109, 106, 104) в контексте параметров/таблиц
        if not in_references and GLUED_CONTEXT_RE.search(stripped):
            for gm in GLUED_EXP_RE.finditer(stripped):
                tok = gm.group(1)
                key = (tok, line_no)
                if key not in seen_glued:
                    seen_glued.add(key)
                    glued_exponents.append(
                        {
                            "token": tok,
                            "page": page_no,
                            "line_no": line_no,
                            "col": col,
                            "context": re.sub(r"\s+", " ", stripped)[:180],
                        }
                    )

    # 2. Проход по колонным потокам для сборки подписей FIG. с приоритетом начала строки
    streams = _group_by_column_streams(logical_lines)
    for stream in streams:
        for s_idx, item in enumerate(stream):
            stripped = item["text"].strip()
            if not stripped:
                continue
            m_start = FIG_START_RE.match(stripped)
            m_inline = None if m_start else FIG_INLINE_RE.search(stripped)
            if not (m_start or m_inline):
                continue
            fig_num = (m_start or m_inline).group(1)
            priority = 2 if m_start else 1
            prev_rec = fig_candidates.get(fig_num)
            if prev_rec is not None and prev_rec[0] >= priority:
                continue
            caption = (
                _extract_fig_caption(stream, s_idx)
                if m_start
                else re.sub(r"\s+", " ", stripped)
            )
            markers = sorted(set(QUANT_MARKER_RE.findall(caption)))
            fig_candidates[fig_num] = (
                priority,
                {
                    "id": fig_num,
                    "page": item["page"],
                    "line_no": item["line_no"],
                    "col": item["col"],
                    "is_caption": bool(m_start),
                    "is_quant": bool(markers),
                    "markers": markers,
                    "caption": caption[:600],
                },
            )

    appendices = [
        appendices_cand[k][1] for k in sorted(appendices_cand.keys())
    ]
    figures = [
        fig_candidates[k][1]
        for k in sorted(fig_candidates.keys(), key=lambda x: int(x))
    ]
    equations_sorted = sorted(equations_set, key=lambda x: (not x.isdigit(), int(x) if x.isdigit() else 9999, x))

    return {
        "meta": {
            "source": source_name,
            "total_pages": len(pages),
            "columns_mode": columns,
            "two_column": two_col,
            "doc_gutter": doc_gutter,
            "doc_ratio": round(doc_ratio, 3),
            "median_width": med_w,
            "full_width_blocks": total_fw_blocks,
            "page_offset": page_offset,
        },
        "sections": sections,
        "tables": tables,
        "figures": figures,
        "appendices": appendices,
        "concluding": concluding,
        "open_problems": open_problems,
        "equations": equations_sorted,
        "equations_compact": _compact_equation_list(equations_sorted),
        "params": params,
        "limits": limits,
        "glyphs": {
            "control_pictures_total": sum(cp_counter.values()),
            "control_pictures_types": len(cp_counter),
            "top_control_pictures": [
                {"code": f"U+{ord(ch):04X}", "count": cnt}
                for ch, cnt in cp_counter.most_common(5)
            ],
            "pua_count": pua_count,
            "cjk_paren_open": cjk_open,
            "cjk_paren_close": cjk_close,
            "unicode_minus": unicode_minus,
            "glued_exponents": glued_exponents,
        },
        "references_marker": references_marker,
    }


def analyze_text(
    text: str,
    source_name: str = "<text>",
    columns: str = "auto",
    page_offset: int = 0,
) -> dict[str, Any]:
    """Публичный алиас для переиспользования из audit_note_coverage.py и тестов."""
    return extract_inventory(text, source_name=source_name, columns=columns, page_offset=page_offset)


def render_inventory_md(inv: dict[str, Any]) -> str:
    """Рендерит структурированный inventory.md без длинных тире U+2014."""
    meta = inv["meta"]
    off = meta["page_offset"]
    lines: list[str] = [
        f"# Инвентарь структуры: {_clean_md(meta['source'])}",
        "",
        "## 1. Метаданные и раскладка",
        "",
        f"- **Страниц:** `{meta['total_pages']}`",
        f"- **Режим колонок:** `{meta['columns_mode']}` → `two_column: {meta['two_column']}`",
        f"- **Межколоночный зазор:** `doc_gutter={meta['doc_gutter']}`, `doc_ratio={meta['doc_ratio']}`, `median_width={meta['median_width']}`",
        f"- **Полноширинных блоков:** `{meta['full_width_blocks']}`",
        f"- **Сдвиг пагинации (`page_offset`):** `{off}`",
        "",
        f"## 2. Оглавление и разделы ({len(inv['sections'])})",
        "",
    ]

    if inv["sections"]:
        for s in inv["sections"]:
            lines.append(
                f"- {_fmt_page(s['page'], off)} L{s['line_no']} [{s['col']}]: {_clean_md(s['text'])}"
            )
    else:
        lines.append("- Не обнаружены.")

    lines.extend(["", f"## 3. Таблицы (TABLE: {len(inv['tables'])})", ""])
    if inv["tables"]:
        for t in inv["tables"]:
            lines.append(
                f"### TABLE {t['id']} ({_fmt_page(t['page'], off)} L{t['line_no']} [{t['col']}])"
            )
            lines.append("")
            lines.append(f"**Подпись:** {_clean_md(t['caption'])}")
            if t["numbers"]:
                lines.append(f"**Числа/единицы:** `{'`, `'.join(_clean_md(n) for n in t['numbers'][:30])}`")
            lines.append("")
            lines.append("```text")
            for r in t["rows"][:25]:
                lines.append(r.replace("\u2014", "\u2013"))
            lines.append("```")
            lines.append("")
    else:
        lines.append("- Не обнаружены.")

    quant_figs = sum(1 for f in inv["figures"] if f["is_quant"])
    lines.extend(["", f"## 4. Рисунки (FIG.: {len(inv['figures'])}, QUANT: {quant_figs})", ""])
    if inv["figures"]:
        for f in inv["figures"]:
            tag = " [QUANT]" if f["is_quant"] else ""
            cap_tag = "" if f["is_caption"] else " [ref]"
            lines.append(
                f"- **FIG. {f['id']}**{tag}{cap_tag} ({_fmt_page(f['page'], off)} L{f['line_no']} [{f['col']}]): {_clean_md(f['caption'])}"
            )
    else:
        lines.append("- Не обнаружены.")

    lines.extend(["", f"## 5. Приложения (APPENDIX: {len(inv['appendices'])})", ""])
    if inv["appendices"]:
        for a in inv["appendices"]:
            lines.append(
                f"- **APPENDIX {a['id']}** ({_fmt_page(a['page'], off)} L{a['line_no']} [{a['col']}]): {_clean_md(a['text'])}"
            )
    else:
        lines.append("- Не обнаружены.")

    lines.extend(
        [
            "",
            f"## 6. Заключение и открытые проблемы (concluding: {len(inv['concluding'])}, open: {len(inv['open_problems'])})",
            "",
        ]
    )
    if inv["concluding"]:
        lines.append("### Заключение")
        for c in inv["concluding"]:
            lines.append(f"- {_fmt_page(c['page'], off)} L{c['line_no']} [{c['col']}]: {_clean_md(c['text'])}")
        lines.append("")
    if inv["open_problems"]:
        lines.append("### Открытые проблемы и маркеры")
        for o in inv["open_problems"]:
            lines.append(f"- {_fmt_page(o['page'], off)} L{o['line_no']} [{o['col']}]: {_clean_md(o['text'])}")
    if not inv["concluding"] and not inv["open_problems"]:
        lines.append("- Не обнаружены.")

    lines.extend(["", f"## 7. Номера уравнений ({len(inv['equations'])})", ""])
    if inv["equations"]:
        lines.append(f"- **Компактный список:** {inv['equations_compact']}")
    else:
        lines.append("- Не обнаружены.")

    lines.extend(["", f"## 8. Строки параметров, единиц и transient growth ({len(inv['params'])})", ""])
    if inv["params"]:
        for p in inv["params"][:120]:
            lines.append(f"- {_fmt_page(p['page'], off)} L{p['line_no']} [{p['col']}]: {_clean_md(p['text'])}")
        if len(inv["params"]) > 120:
            lines.append(f"- *(показаны первые 120 из {len(inv['params'])}; полный список в --json)*")
    else:
        lines.append("- Не обнаружены.")

    lines.extend(["", f"## 9. Маркеры границ, ограничений и коллизий ({len(inv['limits'])})", ""])
    if inv["limits"]:
        for lm in inv["limits"]:
            lines.append(f"- {_fmt_page(lm['page'], off)} L{lm['line_no']} [{lm['col']}]: {_clean_md(lm['text'])}")
    else:
        lines.append("- Не обнаружены.")

    g = inv["glyphs"]
    lines.extend(
        [
            "",
            "## 10. Диагностика кодировки и глифов",
            "",
            f"- **Control Pictures (`U+2400–U+243F`):** `{g['control_pictures_total']}` (`{g['control_pictures_types']}` видов)",
        ]
    )
    if g["top_control_pictures"]:
        top_str = ", ".join(f"{x['code']}: {x['count']}" for x in g["top_control_pictures"])
        lines.append(f"- **Топ Control Pictures:** {top_str}")
    lines.extend(
        [
            f"- **PUA (`U+E000–U+F8FF`):** `{g['pua_count']}`",
            f"- **CJK-скобки (`U+5171`/`U+5172`):** `{g['cjk_paren_open']}` / `{g['cjk_paren_close']}`",
            f"- **Unicode-минус (`U+2212`):** `{g['unicode_minus']}`",
            f"- **Подозрительные склеенные степени (`10^k → 10k`):** `{len(g['glued_exponents'])}`",
        ]
    )
    for ge in g["glued_exponents"][:30]:
        lines.append(
            f"  - `{ge['token']}` ({_fmt_page(ge['page'], off)} L{ge['line_no']} [{ge['col']}]): {_clean_md(ge['context'])}"
        )

    lines.extend(["", "## 11. Список литературы (маркер References)", ""])
    rm = inv["references_marker"]
    if rm:
        lines.append(f"- **Маркер:** {_fmt_page(rm['page'], off)} L{rm['line_no']} [{rm['col']}]")
        for s in rm["sample"]:
            lines.append(f"  - {_clean_md(s)}")
    else:
        lines.append("- Не обнаружен.")

    return "\n".join(lines).replace("\u2014", "\u2013") + "\n"


def _format_summary(inv: dict[str, Any]) -> str:
    m = inv["meta"]
    g = inv["glyphs"]
    quant_figs = sum(1 for f in inv["figures"] if f["is_quant"])
    ref_pg = inv["references_marker"]["page"] if inv["references_marker"] else None
    return (
        f"[SCAN] {m['source']}: pages={m['total_pages']} two_column={m['two_column']} "
        f"gutter={m['doc_gutter']} ratio={m['doc_ratio']} fw_blocks={m['full_width_blocks']}\n"
        f"[SCAN] sections={len(inv['sections'])} tables={len(inv['tables'])} "
        f"figures={len(inv['figures'])} (quant={quant_figs}) "
        f"appendices={len(inv['appendices'])} concluding={len(inv['concluding'])} "
        f"open={len(inv['open_problems'])} equations={len(inv['equations'])} "
        f"params={len(inv['params'])} limits={len(inv['limits'])} ref_page={ref_pg}\n"
        f"[SCAN] glyphs: cp={g['control_pictures_total']} ({g['control_pictures_types']} types) "
        f"pua={g['pua_count']} cjk=({g['cjk_paren_open']}/{g['cjk_paren_close']}) "
        f"minus={g['unicode_minus']} glued_exp={len(g['glued_exponents'])}"
    )



META_KEYS = {"source_file", "note", "total_pages", "read_pages", "warnings"}
NOMEN_HDR_RE = re.compile(
    r"(?im)^\s*(?:Nomenclature|List\s+of\s+Symbols|Обозначения|Список\s+обозначений)\b"
)
REF_ENTRY_NUM_RE = re.compile(r"(?m)^\s*(?:\[\d+\]|\d+\.)\s+[A-ZА-Я]")
REF_ENTRY_YEAR_RE = re.compile(r"(?m)^\s*[A-ZА-Я][^\n]{2,60}\b(?:18|19|20)\d{2}[a-z]?\b")


def is_valid_eq_id(eq_id: str) -> bool:
    """Отсеивает годы публикации (1998, 2020a), ошибочно принятые за номер уравнения."""
    return not re.fullmatch(r"(?:18|19|20)\d{2}[a-z]?", str(eq_id))


def parse_meta(meta_text: str) -> dict[str, str]:
    info: dict[str, str] = {}
    for line in meta_text.splitlines():
        if ":" in line:
            k, v = line.split(":", 1)
            key = k.strip().lower()
            if key in META_KEYS:
                info[key] = v.strip()
    return info


def build_structure(full_text_dir: Path, columns: str = "auto", page_offset: int = 0) -> dict[str, Any]:
    """Единый интерфейс построения structure.json / inventory.md по каталогу full text/<Заметка>/."""
    txt_path = full_text_dir / "text.txt"
    meta_path = full_text_dir / "meta.txt"
    if not txt_path.exists():
        raise FileNotFoundError(f"Не найден файл text.txt: {txt_path}")

    raw_text = txt_path.read_text(encoding="utf-8-sig", errors="replace")
    meta_text = meta_path.read_text(encoding="utf-8-sig", errors="replace") if meta_path.exists() else ""
    meta = parse_meta(meta_text)
    inv = extract_inventory(
        raw_text,
        source_name=full_text_dir.name,
        columns=columns,
        page_offset=page_offset,
    )

    # Filter out year-like false equation IDs
    eq_ids = [eq for eq in inv["equations"] if is_valid_eq_id(eq)]
    inv["equations"] = eq_ids

    # Build suspect_pages combining OCR metadata, tables, figures, appendices, glued exponents
    pages_parsed = parse_pages(raw_text)
    total_pages = int(meta["total_pages"]) if meta.get("total_pages", "").isdigit() else inv["meta"]["total_pages"]
    suspect_map: dict[int, set[str]] = {}

    def mark(pno: int, reason: str) -> None:
        if pno >= 1:
            suspect_map.setdefault(pno, set()).add(reason)

    for t in inv["tables"]:
        mark(int(t["page"]), "table")
    for f in inv["figures"]:
        mark(int(f["page"]), "figure")
    for a in inv["appendices"]:
        mark(int(a["page"]), "appendix")
    for ge in inv["glyphs"].get("glued_exponents", []):
        mark(int(ge["page"]), "glued_exponent")

    has_pdf_ocr_warn = bool(meta.get("warnings")) or (
        "paper capture" in meta_text.lower() or "acrobat capture" in meta_text.lower()
    )
    if has_pdf_ocr_warn:
        for pno, _ in pages_parsed:
            if pno in suspect_map or total_pages <= 15:
                mark(pno, "pdf_ocr_warning")

    appendix_pages = sorted({int(a["page"]) for a in inv["appendices"]})
    nomenclature_pages: list[int] = []
    references_pages: list[int] = []
    ref_chunks: list[str] = []
    rm = inv.get("references_marker")
    ref_start = int(rm["page"]) if rm else None
    if ref_start is not None:
        references_pages.append(ref_start)

    for pno, plines in pages_parsed:
        ptxt = "\n".join(txt for _, txt in plines)
        if NOMEN_HDR_RE.search(ptxt):
            nomenclature_pages.append(pno)
        if ref_start is not None and pno >= ref_start:
            ref_chunks.append(ptxt)

    ref_blob = "\n".join(ref_chunks)
    if ref_blob:
        num_hits = len(REF_ENTRY_NUM_RE.findall(ref_blob))
        yr_hits = len(REF_ENTRY_YEAR_RE.findall(ref_blob))
        references_count_est = num_hits if num_hits >= 3 else yr_hits
    else:
        references_count_est = 0

    inv["schema_version"] = 2
    inv["note_dir"] = full_text_dir.name
    inv["source_file"] = meta.get("source_file", "")
    inv["total_pages"] = total_pages
    inv["parsed_pages"] = len(pages_parsed)
    inv["equations_detailed"] = [{"id": eq, "page": 0, "context": ""} for eq in eq_ids]
    inv["has_appendix"] = bool(appendix_pages)
    inv["appendix_pages"] = appendix_pages
    inv["has_nomenclature"] = bool(nomenclature_pages)
    inv["nomenclature_pages"] = sorted(set(nomenclature_pages))
    inv["references_pages"] = sorted(set(references_pages))
    inv["references_count_est"] = references_count_est
    inv["suspect_pages"] = [
        {"page": pno, "reasons": sorted(reasons)}
        for pno, reasons in sorted(suspect_map.items())
    ]
    return inv


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Единый детерминированный сканер структуры первоисточника "
            "(text.txt / meta.txt -> structure.json и inventory.md)."
        )
    )
    src = parser.add_mutually_exclusive_group(required=True)
    src.add_argument("--full-text-dir", type=Path, help="Каталог full text/<Имя заметки>")
    src.add_argument("--text", type=Path, help="Прямой путь к файлу text.txt")
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=None,
        help="Каталог для structure.json и inventory.md (для режима --full-text-dir)",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=None,
        help="Путь к выходному inventory.md (для режима --text)",
    )
    parser.add_argument(
        "--json",
        nargs="?",
        const="__AUTO__",
        default=None,
        help="Записать JSON-инвентарь (рядом с --out или по указанному пути)",
    )
    parser.add_argument(
        "--columns",
        choices=("auto", "1", "2"),
        default="auto",
        help="Режим колонок (по умолчанию: auto)",
    )
    parser.add_argument(
        "--page-offset",
        type=int,
        default=0,
        help="Сдвиг журнальной пагинации: journal_page = pdf_page + page_offset",
    )
    parser.add_argument("--stdout", action="store_true", help="Вывести краткую сводку в stdout")
    parser.add_argument("--no-write", action="store_true", help="Только проанализировать без записи")
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if args.full_text_dir is not None:
        if not (args.full_text_dir / "text.txt").exists():
            print(f"[ERROR] Файл text.txt не найден: {args.full_text_dir / 'text.txt'}", file=sys.stderr)
            return 2
        inv = build_structure(args.full_text_dir, columns=args.columns, page_offset=args.page_offset)
        if not args.no_write:
            out_dir = args.out_dir or args.full_text_dir
            out_dir.mkdir(parents=True, exist_ok=True)
            (out_dir / "structure.json").write_text(
                json.dumps(inv, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8",
                newline="\n",
            )
            (out_dir / "inventory.md").write_text(
                render_inventory_md(inv),
                encoding="utf-8",
                newline="\n",
            )
            print(
                f"OK: structure.json и inventory.md записаны в {out_dir.as_posix()} "
                f"(eq={len(inv['equations'])}, tab={len({t['id'] for t in inv['tables']})}, "
                f"fig={len({f['id'] for f in inv['figures']})}, suspect={len(inv['suspect_pages'])})"
            )
        if args.stdout or args.no_write:
            print(_format_summary(inv))
        return 0

    if not args.text.exists():
        print(f"[ERROR] Файл text.txt не найден: {args.text}", file=sys.stderr)
        return 2

    raw_text = args.text.read_text(encoding="utf-8-sig", errors="replace")
    source_name = args.text.parent.name if args.text.name == "text.txt" else args.text.name
    inv = extract_inventory(
        raw_text,
        source_name=source_name,
        columns=args.columns,
        page_offset=args.page_offset,
    )
    inv["equations"] = [eq for eq in inv["equations"] if is_valid_eq_id(eq)]

    out_path = args.out if args.out is not None else args.text.parent / "inventory.md"
    if not args.no_write:
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(render_inventory_md(inv), encoding="utf-8", newline="\n")
        if args.json is not None:
            json_path = out_path.with_suffix(".json") if args.json == "__AUTO__" else Path(args.json)
            json_path.parent.mkdir(parents=True, exist_ok=True)
            json_path.write_text(
                json.dumps(inv, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8",
                newline="\n",
            )

    if args.stdout or args.no_write:
        print(_format_summary(inv))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
