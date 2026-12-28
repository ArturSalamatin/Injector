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
import unicodedata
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
EQ_COLON_DELIM_PAIRS: frozenset[tuple[str, str]] = frozenset(
    {
        ("\u00f0", "\u00de"),  # Arbortext/Royal Society: ð6:14Þ для Eq. (6.14)
    }
)
# Односторонние правые CMap-разделители номера уравнения (Elsevier 3B2 / Acrobat Distiller 4.05: ')' -> \x86)
EQ_RIGHT_ONLY_DELIMS: tuple[str, ...] = (
    "\u0086",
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
    r"^(?:REFERENCES|BIBLIOGRAPHY|LITERATURE\s+CITED|NOTES\s+AND\s+REFERENCES|ЛИТЕРАТУРА|СПИСОК\s+ЛИТЕРАТУРЫ)\s*$",
    re.IGNORECASE,
)
REF_MARKER_PREFIX_RE = re.compile(
    r"^\s*(?:REFERENCES|BIBLIOGRAPHY|LITERATURE\s+CITED|NOTES\s+AND\s+REFERENCES|ЛИТЕРАТУРА|СПИСОК\s+ЛИТЕРАТУРЫ)\b",
    re.IGNORECASE,
)
_RAW_REF_HINT_RE = re.compile(
    r"(?:\b(?:REFERENCES|BIBLIOGRAPHY|LITERATURE\s+CITED|NOTES\s+AND\s+REFERENCES|ЛИТЕРАТУРА|СПИСОК\s+ЛИТЕРАТУРЫ)\b"
    r"|(?m:(?:^[ \t]*|[ \t]{3,})(?:References|Bibliography|Literature[ \t]+cited|Notes[ \t]+and[ \t]+references)(?:[ \t]{3,}|[ \t]*\r?$)))"
)

TABLE_START_RE = re.compile(r"^\s*(?:TABLE\s+([IVXLC\d]+)\b\.?|Table\s+([IVXLC\d]+)\s*[:.])")
TABLE_INLINE_RE = re.compile(r"\bTABLE\s+([IVXLC\d]+)\.")
FIG_START_RE = re.compile(
    r"^\s*(?:(?:FIG|Fig)\.\s*|Figure\s+)(\d+)(?:\s*[\-\u2013](?:\s|$)|[:.])"
)
FIG_INLINE_RE = re.compile(
    r"\b(?:FIG|Fig)\.\s*(\d+)\.|\bFigure\s+(?P<fig_full>\d+)\s*[\-\u2013:](?:\s|$)"
)
FIG_END_SOURCE_RE = re.compile(r"\b(?:From|Adapted\s+from)\s+[A-Z][^.]{1,80}\.$")

APPENDIX_RE = re.compile(
    r"\bAPPENDIX\s+([A-Z])\b(?:\s*[:.]\s*([^\n]*))?"
    r"|\bAppendix\s+([A-Z])\s*[:.]\s*([^\n]*)"
)
CONCLUDING_RE = re.compile(
    r"\b(?:CONCLUDING\s+REMARKS|CONCLUSIONS?|FUTURE\s+DIRECTIONS?)\b",
    re.IGNORECASE,
)
_ROMAN_TOP_SEC_RE = (
    r"(?:I|II|III|IV|V|VI|VII|VIII|IX|X|XI|XII|XIII|XIV|XV|XVI|XVII|XVIII|XIX|XX)"
)
_SPLIT_TOP_SEC_RE = re.compile(
    rf"^(?:"
    rf"(?P<roman>{_ROMAN_TOP_SEC_RE})\.\s+[A-Z][A-Za-z0-9\s,:\-/–()]{{2,80}}$"
    rf"|(?P<num>\d+)\.\s+(?![a-z])[A-Z][A-Za-z0-9\s,:\-/–()]{{2,80}}$"
    rf"|(?P<app>(?:APPENDIX|Appendix)(?:\s+[A-Z])?(?:\s*[:.\-\u2013]\s*.{{0,80}}|\s*)$)"
    rf"|(?P<ack>(?:ACKNOWLEDGMENTS?|Acknowledgments?)\s*$)"
    rf"|(?P<conc>(?:CONCLUDING\s+REMARKS|CONCLUSIONS?|Concluding\s+remarks|Conclusions?)\s*$)"
    rf"|(?P<refs>(?:REFERENCES|References|BIBLIOGRAPHY|Bibliography|LITERATURE\s+CITED|Literature\s+cited|NOTES\s+AND\s+REFERENCES|Notes\s+and\s+references)\s*$)"
    rf")"
)
_SPLIT_UNIT_GUARD_RE = re.compile(r"^\d+\.\d+\s+[A-Za-z]")
_APS_REF_ITEM_RE = re.compile(r"^\[(\d+)\]\s+[A-Z]")
_SPLIT_SENT_END_RE = re.compile(r"[.?!,;]\s*$")
_SPLIT_PREV_WRAP_RE = re.compile(
    r"(?:\b(?:Sec|Secs|Fig|Figs|Eq|Eqs|Ref|Refs|Vol|No|pp?|cf)\.$"
    r"|\b(?:in|of|by|see|from|and|the|with|for|as|to|at|or|shown|into)$)",
    re.IGNORECASE,
)
_SPLIT_LEAD_PREFIX_RE = re.compile(
    r"^(?:(?:I|II|III|IV|V|VI|VII|VIII|IX|X|XI|XII|XIII|XIV|XV|XVI|XVII|XVIII|XIX|XX|\d+)\.\s*"
    r"|(?:APPENDIX|Appendix)(?:\s+[A-Z])?\s*[:.\-\u2013]?\s*)"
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
_EQ_NUM_COLON_INNER = r"([A-C]?\d{1,3}(?:[:.]\d{1,2})?[a-z]?)"
EQ_TRAIL_RES: tuple[re.Pattern[str], ...] = tuple(
    re.compile(
        rf"(?:^|\s){re.escape(op)}\s*"
        rf"{_EQ_NUM_COLON_INNER if (op, cl) in EQ_COLON_DELIM_PAIRS else _EQ_NUM_INNER}"
        rf"\s*{re.escape(cl)}\s*$"
    )
    for op, cl in EQ_DELIM_PAIRS
)
# Захват утёкшего в начало правой колонки номера уравнения ðM:NÞ (например, 'ð6:6Þ   entire')
_EQ_LEAD_COLON_RES: tuple[re.Pattern[str], ...] = tuple(
    re.compile(
        rf"^\s*{re.escape(op)}\s*([A-C]?\d{{1,3}}[:.]\d{{1,2}}[a-z]?)\s*{re.escape(cl)}\s{{3,}}\S"
    )
    for op, cl in EQ_DELIM_PAIRS
    if (op, cl) in EQ_COLON_DELIM_PAIRS
)
# Заякоренный захват одностороннего правого разделителя (напр. 18\x86, ;   5\x86   текст)
EQ_RIGHT_ONLY_RES: tuple[re.Pattern[str], ...] = tuple(
    re.compile(
        rf"(?:^[ \t]*{_EQ_NUM_INNER}[ \t]*{re.escape(rd)}[ \t]*$"
        rf"|(?:^|[ \t]{{2,}}){_EQ_NUM_INNER}[ \t]*{re.escape(rd)}(?:[ \t]*$|[ \t]{{2,}}))"
    )
    for rd in EQ_RIGHT_ONLY_DELIMS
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


def _longest_plateau_mid(tied: list[int]) -> int:
    """Возвращает середину самого длинного непрерывного плато в отсортированном списке столбцов."""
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


def detect_page_gutter(
    rows: list[tuple[int, str]],
    doc_gutter: int,
    page_w: int,
) -> int:
    """Уточняет столбец межколоночного зазора на странице (середина длиннейшего плато)."""
    ne_all = [(pos, ln) for pos, (_, ln) in enumerate(rows) if ln.strip()]
    if len(ne_all) < 8 or page_w < 90:
        return doc_gutter

    total_ne = len(ne_all)
    ne = [
        ln
        for pos, ln in ne_all
        if not is_running_header_or_footer(ln, pos, total_ne)
    ]
    if len(ne) < 6:
        ne = [ln for _, ln in ne_all]

    lo = max(20, doc_gutter - 5)
    hi = min(page_w - 20, doc_gutter + 15)
    if lo > hi:
        return doc_gutter

    def _col_stats(x: int) -> tuple[int, int]:
        hits = 0
        c = 0
        for ln in ne:
            if len(ln) > x + 1:
                seg = ln[x - 1 : x + 2]
                if seg == "   ":
                    if ln[:x].strip() and ln[x:].strip():
                        hits += 1
                elif seg.strip() != "":
                    c += 1
        return hits, c

    scores: dict[int, int] = {}
    cross: dict[int, int] = {}
    for x in range(lo, hi + 1):
        scores[x], cross[x] = _col_stats(x)

    best_c = max(scores.values(), default=0)
    if best_c / len(ne) < 0.25:
        return doc_gutter

    # Собираем все столбцы на пике и выбираем середину самого длинного непрерывного плато
    tied = sorted(x for x, v in scores.items() if v == best_c)
    cand = _longest_plateau_mid(tied)

    # Защита от уезда внутрь висячего отступа (например, списка литературы):
    # если кандидат увеличивает число пересечений относительно doc_gutter при достаточном пике doc_gutter,
    # перевыбираем плато среди столбцов с числом пересечений не выше cross[doc_gutter].
    if (
        doc_gutter in scores
        and cross[cand] > cross[doc_gutter]
        and scores[doc_gutter] / len(ne) >= 0.25
    ):
        ok = {x: v for x, v in scores.items() if cross[x] <= cross[doc_gutter]}
        if ok:
            ok_best = max(ok.values())
            if ok_best / len(ne) >= 0.25:
                return _longest_plateau_mid(
                    sorted(x for x, v in ok.items() if v == ok_best)
                )
        return doc_gutter

    # Адаптивное расширение границы окна: если пик упёрся в hi или lo
    # при ненулевых пересечениях, продолжаем скан по монотонному росту попаданий
    # до чистого межколоночного коридора (cross == 0), не перепрыгивая через текст.
    max_ext = 15
    if cross[cand] > 0:
        ext_hits: list[tuple[int, int]] = []
        if hi in tied:
            ext_best = best_c
            for x in range(hi + 1, min(page_w - 20, hi + max_ext) + 1):
                h, c = _col_stats(x)
                if h < ext_best:
                    break
                ext_best = h
                if c == 0:
                    ext_hits.append((x, h))
        if lo in tied and not ext_hits:
            ext_best = best_c
            for x in range(lo - 1, max(20, lo - max_ext) - 1, -1):
                h, c = _col_stats(x)
                if h < ext_best:
                    break
                ext_best = h
                if c == 0:
                    ext_hits.append((x, h))
        if ext_hits:
            peak_h = max(h for _, h in ext_hits)
            return _longest_plateau_mid(
                sorted(x for x, h in ext_hits if h == peak_h)
            )
    return cand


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


def _is_ref_heading_line(stripped: str) -> bool:
    """Распознаёт заголовок секции списка литературы (в пределах 35 символов)."""
    return bool(
        REF_MARKER_RE.match(stripped)
        or (REF_MARKER_PREFIX_RE.match(stripped) and len(stripped) <= 35)
    )


def _is_margin_watermark(ln: str, med_w: int) -> bool:
    """Отсекает вертикальные колонтитулы правого поля (например, rsif.royalsocietypublishing.org)."""
    st = ln.strip()
    if not st or med_w <= 0:
        return False
    lead = len(ln) - len(ln.lstrip())
    return lead > 0.90 * med_w and len(st) <= 45


def _page_edge_line_nos(rows: list[tuple[int, str]], med_w: int) -> set[int]:
    """Возвращает line_no первых 2 и последних 2 непустых не-водяных строк страницы."""
    ne_nos = [lno for lno, ln in rows if ln.strip() and not _is_margin_watermark(ln, med_w)]
    if len(ne_nos) <= 4:
        return set(ne_nos)
    return set(ne_nos[:2]) | set(ne_nos[-2:])


def detect_three_col_gutters(
    rows: list[tuple[int, str]],
) -> tuple[int, int, int] | None:
    """Определяет два устойчивых вертикальных зазора (g1, g2, med_w) для 3-колоночного References."""
    all_ne = [ln for _, ln in rows if ln.strip()]
    if len(all_ne) < 4:
        return None
    lens = sorted(len(ln) for ln in all_ne)
    med_w = lens[len(lens) // 2]
    ne = [ln for ln in all_ne if not _is_margin_watermark(ln, med_w)]
    if len(ne) < 4:
        return None
    max_w = max(len(ln) for ln in ne)
    if max_w < 90:
        return None
    n = len(ne)
    good: list[int] = []
    for x in range(25, max_w - 25):
        cross = sum(1 for ln in ne if len(ln) > x and ln[x] != " ")
        between = sum(
            1 for ln in ne if len(ln) > x and ln[x] == " " and ln[:x].strip() and ln[x:].strip()
        )
        if cross / n <= 0.05 and between / n >= 0.40:
            good.append(x)
    runs: list[list[int]] = []
    for x in good:
        if not runs or x > runs[-1][-1] + 5:
            runs.append([x])
        else:
            runs[-1].append(x)
    runs = [r for r in runs if len(r) >= 2]
    if len(runs) != 2:
        return None
    g1 = _longest_plateau_mid(runs[0])
    g2 = _longest_plateau_mid(runs[1])
    if g1 < 30 or g2 - g1 < 30:
        return None
    for slice_fn in (
        lambda ln: ln[:g1].strip(),
        lambda ln: ln[g1:g2].strip(),
        lambda ln: ln[g2:].strip(),
    ):
        vals = [len(slice_fn(ln)) for ln in ne if slice_fn(ln)]
        if len(vals) / n < 0.30 or sorted(vals)[len(vals) // 2] < 20:
            return None
    return (g1, g2, med_w)


def _split_three_col_rows(
    page_no: int,
    rows: list[tuple[int, str]],
    g1: int,
    g2: int,
    med_w: int,
    edge_line_nos: set[int],
) -> list[dict[str, Any]]:
    """Нарезает 3-колоночные строки в порядок чтения C1 -> C2 -> C3 без водяных знаков."""
    cols: tuple[list[dict[str, Any]], list[dict[str, Any]], list[dict[str, Any]]] = ([], [], [])
    for lno, ln in rows:
        if not ln.strip() or _is_margin_watermark(ln, med_w):
            continue
        t1 = normalize_brackets(ln[:g1]).strip()
        t2 = normalize_brackets(ln[g1:g2]).strip() if len(ln) > g1 else ""
        t3 = normalize_brackets(ln[g2:]).strip() if len(ln) > g2 else ""
        if t3 and lno in edge_line_nos:
            t3 = re.sub(r"\s{6,}\d{1,5}\s*$", "", t3).strip()
        if t1:
            cols[0].append({"page": page_no, "line_no": lno, "col": "C1", "text": t1})
        if t2:
            cols[1].append({"page": page_no, "line_no": lno, "col": "C2", "text": t2})
        if t3:
            cols[2].append({"page": page_no, "line_no": lno, "col": "C3", "text": t3})
    out: list[dict[str, Any]] = []
    for col_items in cols:
        if col_items:
            out.extend(col_items)
            out.append({"page": page_no, "line_no": col_items[-1]["line_no"], "col": col_items[0]["col"], "text": ""})
    return out


def split_page_blocks(
    page_no: int,
    rows: list[tuple[int, str]],
    doc_gutter: int | None,
    two_col: bool,
    in_references: bool = False,
) -> tuple[list[dict[str, Any]], int]:
    """Разбивает страницу на логические строки в порядке чтения (с защитой TABLE/FIG. и 3-колоночного References)."""
    all_ne_lens = sorted(len(ln) for _, ln in rows if ln.strip())
    page_med_w = all_ne_lens[len(all_ne_lens) // 2] if all_ne_lens else 0
    edge_line_nos = _page_edge_line_nos(rows, page_med_w)

    if in_references:
        page_3col = detect_three_col_gutters(rows)
        if page_3col is not None:
            return _split_three_col_rows(page_no, rows, *page_3col, edge_line_nos), 0

    if not two_col or doc_gutter is None:
        out: list[dict[str, Any]] = []
        i = 0
        while i < len(rows):
            lno, ln = rows[i]
            if not in_references and _is_ref_heading_line(ln.strip()):
                tail_rows = rows[i + 1 :]
                cand_3col = detect_three_col_gutters(tail_rows)
                if cand_3col is not None:
                    out.append({"page": page_no, "line_no": lno, "col": "W", "text": normalize_brackets(ln).rstrip()})
                    out.append({"page": page_no, "line_no": lno, "col": "W", "text": ""})
                    out.extend(_split_three_col_rows(page_no, tail_rows, *cand_3col, edge_line_nos))
                    return out, 0
            out.append(
                {
                    "page": page_no,
                    "line_no": lno,
                    "col": "S",
                    "text": normalize_brackets(ln).rstrip(),
                }
            )
            i += 1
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

    local_three_col: tuple[int, int, int] | None = None
    deferred_three_col_rows: list[tuple[int, str]] = []

    def emit_normal_block(b_kind: str, b_rows: list[tuple[int, str]]) -> None:
        if b_kind == "W":
            flush_lr()
            for lno, ln in b_rows:
                out.append(
                    {
                        "page": page_no,
                        "line_no": lno,
                        "col": "W",
                        "text": normalize_brackets(ln).rstrip(),
                    }
                )
            out.append({"page": page_no, "line_no": b_rows[-1][0], "col": "W", "text": ""})
        else:
            for lno, ln in b_rows:
                left = normalize_brackets(ln[:page_gutter]).rstrip()
                right = normalize_brackets(ln[page_gutter:]).rstrip() if len(ln) > page_gutter else ""
                lr_left.append({"page": page_no, "line_no": lno, "col": "L", "text": left})
                lr_right.append({"page": page_no, "line_no": lno, "col": "R", "text": right})
            if lr_left:
                lr_left.append({"page": page_no, "line_no": b_rows[-1][0], "col": "L", "text": ""})
            if lr_right:
                lr_right.append({"page": page_no, "line_no": b_rows[-1][0], "col": "R", "text": ""})

    for b_idx, (kind, body_block) in enumerate(classified):
        if local_three_col is not None:
            deferred_three_col_rows.extend(body_block)
            continue
        if not in_references:
            ref_k = next(
                (idx for idx, (_, ln) in enumerate(body_block) if _is_ref_heading_line(ln.strip())),
                None,
            )
            if ref_k is not None:
                rem_rows = list(body_block[ref_k + 1 :])
                for _, later_block in classified[b_idx + 1 :]:
                    rem_rows.extend(later_block)
                cand_3col = detect_three_col_gutters(rem_rows)
                if cand_3col is not None:
                    if ref_k > 0:
                        emit_normal_block(kind, body_block[:ref_k])
                    flush_lr()
                    h_lno, h_ln = body_block[ref_k]
                    out.append(
                        {
                            "page": page_no,
                            "line_no": h_lno,
                            "col": "W",
                            "text": normalize_brackets(h_ln).rstrip(),
                        }
                    )
                    out.append({"page": page_no, "line_no": h_lno, "col": "W", "text": ""})
                    local_three_col = cand_3col
                    deferred_three_col_rows.extend(body_block[ref_k + 1 :])
                    continue
        emit_normal_block(kind, body_block)
    flush_lr()
    if local_three_col is not None and deferred_three_col_rows:
        out.extend(_split_three_col_rows(page_no, deferred_three_col_rows, *local_three_col, edge_line_nos))
    return out, full_width_count


_READ_MULTI_SPACE_RE = re.compile(r"[ \t]{2,}")
_TABLE_COL_GAP_RE = re.compile(r" {3,}")
_READ_TABLE_START_RE = re.compile(r"^\s*(?:TABLE|Table)\s+[IVXLC\d]+(?:\s*[:.]|\s*$)")
_NUM_REF_ENTRY_RE = re.compile(r"^\s*(?:\[(\d{1,4})\]|(\d{1,4})\.)\s+\S")
_NUM_CITE_BRACKET_RE = re.compile(r"\[(\d{1,4}(?:\s*[,;\-\u2013]\s*\d{1,4})*)\]")
_AY_REF_ENTRY_RE = re.compile(
    r"^\s*([A-Z][A-Za-z'\u2019\-]{2,})[^\n]{0,120}?[\s,(]\(?((?:1[89]\d{2}|20[0-2]\d))[a-z]?\)?(?=[\s,.;:]|$)",
    re.IGNORECASE,
)
_REF_STOPWORDS = frozenset(
    {
        "The", "And", "For", "From", "With", "Rev", "Mod", "Phys", "Fluid", "Mech",
        "Proc", "Natl", "Acad", "Sci", "Vol", "New", "York", "London", "Press",
        "Cambridge", "Oxford", "See", "Also", "Table", "Fig", "Appendix", "Annual",
        "Notes", "References", "Published", "Downloaded", "Online", "University",
    }
)

_REF_FOOTER_RE = re.compile(
    r"^(?:"
    r"Nanoscale,\s*\d{4}.*"
    r"|Published\s+on\s+\d+.*"
    r"|Downloaded\s+by\s+.*"
    r"|https?://doi\.org/\S+\s+Published\s+online.*"
    r"|This\s+journal\s+is\s+.*Royal\s+Society\s+of\s+Chemistry.*"
    r"|Rev\.\s+Mod\.\s+Phys\.,?\s+Vol\..*"
    r"|J\.\s+Fluid\s+Mech\.\s*(?:\(\d{4}\)|vol\.|\d+\s*$).*"
    r"|Author\s+Manuscript\s*$"
    r"|.+\bAuthor\s+manuscript;\s+available\s+in\s+PMC\b.*"
    r"|[A-Za-z][A-Za-z\s.\-]+\bet\s+al\.\s+Page\s+\d+\s*$"
    r"|\d{6}-\d{1,3}\s*$"
    r"|\d{1,5}\s*$"
    r")",
    re.IGNORECASE,
)
_REF_RUNNING_HEADER_CASE_RE = re.compile(
    r"^(?:[A-Z][A-Z\s.,\-]+)?PHYSICAL\s+REVIEW\s+[A-Z]\s+\d+,\s+\d{6}\s+\(\d{4}\)\s*$"
)
_REF_ALLCAPS_HEADER_RE = re.compile(r"^[A-Z][A-Z\s.,\-]{5,}$")
_REF_END_MARKER_RE = re.compile(
    r"^(?:(?:Figure|Table)\s+(?:1|I)|FIG\.\s*1|TABLE\s+I)\.?\s*$"
)
_SURNAME_PARTICLES = frozenset(
    {"de", "van", "von", "der", "den", "la", "le", "del", "di", "du", "da"}
)
_TITLE_STOPWORDS = frozenset(
    {
        "with", "from", "that", "this", "into", "over", "under", "their", "about",
        "thin", "film", "films", "flow", "flows", "fluid", "liquid", "effect",
        "effects", "study", "model", "models", "note", "notes", "title", "omitted",
        "citing", "bibliography",
    }
)
_THIS_DIR = str(Path(__file__).resolve().parent)
if _THIS_DIR not in sys.path:
    sys.path.insert(0, _THIS_DIR)

from literature_config import (  # noqa: E402
    EXCLUDED_LIT_FILES as _LIT_EXCLUDED,
    find_repo_root,
    get_literature_paths,
)
_SMALLCAPS_JOIN_RE = re.compile(
    r"(?<![A-Za-zÀ-ÖØ-Þ.])([A-ZÀ-ÖØ-Þ])\s+([A-ZÀ-ÖØ-Þ]{2,})(?![a-zà-öø-þ])"
)
_SMALLCAPS_TWO_RE = re.compile(
    r"(?<![A-Za-zÀ-ÖØ-Þ.])([A-ZÀ-ÖØ-Þ])\s+([A-ZÀ-ÖØ-Þ])(?=\s*[,&])"
)
_SMALLCAPS_HYPHEN_RE = re.compile(r"([A-ZÀ-ÖØ-Þ]{2,})\s*-\s*([A-ZÀ-ÖØ-Þ])\s+([A-ZÀ-ÖØ-Þ]{2,})")
_VAULT_YEAR_RE = re.compile(r"\b(1[89]\d{2}|20[0-2]\d)([a-z])?\b")


def strip_diacritics_and_ligatures(text: str) -> str:
    """Нормализует лигатуры NFKC, типографские апострофы/тире, удаляет control chars и диакритику."""
    s = unicodedata.normalize("NFKC", text)
    s = s.replace("\u2019", "'").replace("\u2018", "'")
    s = re.sub(r"[\u2010-\u2015]", "-", s)
    s = re.sub(r"[\x00-\x1f\x7f]", "", s)
    decomposed = unicodedata.normalize("NFD", s)
    return "".join(ch for ch in decomposed if unicodedata.category(ch) != "Mn")


def normalize_author_key(name: str) -> str:
    """Возвращает нормализованный ключ фамилии/автора без диакритики и пунктуации."""
    s = strip_diacritics_and_ligatures(name).lower()
    s = re.sub(r"[^a-zа-яё0-9\s\-']", " ", s)
    s = re.sub(r"\s+", " ", s).strip(" -'")
    return s


def collapse_small_caps(line: str) -> str:
    """Склеивает PDF-артефакты small-caps (например, 'B ERGEMANN , N.' -> 'BERGEMANN, N.')."""
    s = _SMALLCAPS_HYPHEN_RE.sub(r"\1-\2\3", line)
    for _ in range(4):
        new_s = _SMALLCAPS_JOIN_RE.sub(r"\1\2", s)
        new_s = _SMALLCAPS_TWO_RE.sub(r"\1\2", new_s)
        if new_s == s:
            break
        s = new_s
    s = re.sub(r"\s+,", ",", s)
    return s


def _extract_title_words(text: str) -> set[str]:
    norm = strip_diacritics_and_ligatures(text).lower()
    words = re.findall(r"[a-zа-яё]{4,}", norm)
    return {w for w in words if w not in _TITLE_STOPWORDS}


def _extract_initials_token(author_part: str) -> str:
    """Извлекает первые инициалы первого автора из 'A. B. Author', 'First M. Last' или 'A.B.'."""
    cleaned = strip_diacritics_and_ligatures(author_part).strip(" ,;:")
    if not cleaned:
        return ""
    words = [w for w in re.split(r"[\s\-]+", cleaned) if w]
    # Для формы 'First [M.] Last' (последнее слово > 1 буквы без точки) берём первые буквы первых слов
    if len(words) >= 2 and len(words[-1].strip(".")) > 1 and re.match(r"^[A-Za-zА-Яа-яЁё]", words[-1]):
        inits = [
            w[0].upper()
            for w in words[:-1]
            if re.match(r"^[A-Za-zА-Яа-яЁё]", w) and w.lower() not in _SURNAME_PARTICLES
        ]
        if inits:
            return "".join(inits[:2])
    tokens = re.findall(r"\b([A-Za-zА-Яа-яЁё])\.", cleaned)
    return "".join(t.upper() for t in tokens[:2])


def _parse_vault_frontmatter_lite(text: str) -> dict[str, str]:
    m = re.match(r"^---\s*\n(.*?)\n---\s*(?:\n|$)", text, flags=re.DOTALL)
    if not m:
        return {}
    out: dict[str, str] = {}
    for ln in m.group(1).splitlines():
        if ":" not in ln or ln.lstrip().startswith("#"):
            continue
        k, v = ln.split(":", 1)
        out[k.strip()] = v.strip().strip('"').strip("'")
    return out


def _extract_author_year_from_stem(stem: str) -> tuple[str, str, str]:
    """Разбирает имя файла заметки на (surname_norm, year_digits, year_suffix)."""
    prefix = re.split(r"\s+[\u2013\u2014\-]\s+", stem, maxsplit=1)[0].strip()
    ym = _VAULT_YEAR_RE.search(prefix)
    if not ym:
        return normalize_author_key(prefix), "", ""
    year_digits = ym.group(1)
    year_suffix = ym.group(2) or ""
    auth_chunk = prefix[: ym.start()].strip(" ,")
    # Берём первого автора до ',', ' and ', ' et al', ' и '
    first = re.split(r"\s+et\s+al\.?|\s+and\s+|\s+и\s+|,", auth_chunk, maxsplit=1, flags=re.IGNORECASE)[0]
    return normalize_author_key(first), year_digits, year_suffix


def scan_vault_notes_index(
    lit_dir: Path,
    repo_root: Path | None = None,
) -> list[dict[str, Any]]:
    """Индексирует расширенные и краткие заметки vault/knowledge/literature/*.md."""
    if not lit_dir.exists():
        return []
    base = repo_root if repo_root is not None else lit_dir.parent.parent.parent
    index: list[dict[str, Any]] = []
    for md_path in sorted(lit_dir.glob("*.md")):
        if md_path.name in _LIT_EXCLUDED or md_path.name.startswith("verified-"):
            continue
        stem = md_path.stem
        surname_norm, year_digits, year_suffix = _extract_author_year_from_stem(stem)
        try:
            content = md_path.read_text(encoding="utf-8-sig")
        except OSError:
            content = ""
        fm = _parse_vault_frontmatter_lite(content)
        fm_author = fm.get("author", "")
        fm_title = fm.get("title", "")
        fm_first_author = re.split(r",|;|\band\b", fm_author, maxsplit=1, flags=re.IGNORECASE)[0] if fm_author else ""
        # Для 'M. M. Alimov' первые инициалы находятся до фамилии
        initials = _extract_initials_token(fm_first_author)
        try:
            rel_path = md_path.resolve().relative_to(base.resolve()).as_posix()
        except ValueError:
            rel_path = md_path.as_posix()
        index.append(
            {
                "stem": stem,
                "rel_path": rel_path,
                "surname_norm": surname_norm,
                "initials": initials,
                "year_digits": year_digits or re.sub(r"\D", "", fm.get("year", ""))[:4],
                "year_suffix": year_suffix or (re.search(r"([a-z])$", fm.get("year", "").strip()).group(1) if re.search(r"([a-z])$", fm.get("year", "").strip()) else ""),
                "title_words": _extract_title_words(f"{fm_title} {stem}"),
                "status": fm.get("status", ""),
            }
        )
    return index


def build_read_text(raw_text: str, columns: str = "auto") -> str:
    """Строит компактный линейный text_read.txt поверх split_page_blocks() без изменения text.txt."""
    pages = parse_pages(raw_text)
    doc_gutter, doc_ratio, med_w = detect_doc_gutter(pages)
    if columns == "1":
        two_col = False
    elif columns == "2":
        two_col = True
        if doc_gutter is None and med_w > 0:
            doc_gutter = med_w // 2
    else:
        two_col = doc_gutter is not None and doc_ratio >= 0.30

    out_lines: list[str] = []
    in_refs_zone = False
    for page_no, rows in pages:
        out_lines.append(f"=== стр. {page_no} ===")
        logical, _ = split_page_blocks(page_no, rows, doc_gutter, two_col, in_references=in_refs_zone)
        if not in_refs_zone and any(_is_ref_heading_line(item["text"].strip()) for item in logical):
            in_refs_zone = True
        ne_total = sum(1 for item in logical if item["text"].strip())
        ne_idx = 0
        in_table_block = False
        blanks = 0
        for item in logical:
            raw_ln = item["text"]
            stripped = raw_ln.strip()
            if not stripped:
                if blanks == 0 and out_lines and not out_lines[-1].startswith("=== стр."):
                    out_lines.append("")
                blanks += 1
                if blanks >= 2:
                    in_table_block = False
                continue

            cur_ne = ne_idx
            ne_idx += 1
            if (
                is_running_header_or_footer(raw_ln, cur_ne, ne_total)
                and "=" not in stripped
                and not _READ_TABLE_START_RE.match(stripped)
                and not FIG_START_RE.match(stripped)
                and _extract_equation_number(raw_ln) is None
            ):
                continue

            if _READ_TABLE_START_RE.match(stripped):
                in_table_block = True
            elif FIG_START_RE.match(stripped) or SECTION_RE.match(stripped):
                in_table_block = False

            if in_table_block:
                compact = _TABLE_COL_GAP_RE.sub(" | ", stripped)
                compact = _READ_MULTI_SPACE_RE.sub(" ", compact)
            else:
                compact = _READ_MULTI_SPACE_RE.sub(" ", stripped)
            out_lines.append(compact)
            blanks = 0
        if out_lines and out_lines[-1] != "":
            out_lines.append("")

    while out_lines and out_lines[-1] == "":
        out_lines.pop()
    return "\n".join(out_lines) + "\n"


def _expand_num_cite_list(expr: str) -> list[int]:
    result: list[int] = []
    for part in re.split(r"[,;]", expr):
        tok = part.strip()
        m = re.match(r"^(\d{1,4})\s*[\-\u2013]\s*(\d{1,4})$", tok)
        if m:
            a, b = int(m.group(1)), int(m.group(2))
            if 0 < a <= b and (b - a) <= 50:
                result.extend(range(a, b + 1))
        elif tok.isdigit():
            result.append(int(tok))
    return result


def estimate_reference_frequency(
    raw_text: str, columns: str = "auto", min_count: int = 2
) -> dict[str, Any]:
    """Эвристически оценивает частоту цитирований источников из References в теле статьи."""
    pages = parse_pages(raw_text)
    doc_gutter, doc_ratio, med_w = detect_doc_gutter(pages)
    if columns == "1":
        two_col = False
    elif columns == "2":
        two_col = True
        if doc_gutter is None and med_w > 0:
            doc_gutter = med_w // 2
    else:
        two_col = doc_gutter is not None and doc_ratio >= 0.30

    body_lines: list[str] = []
    ref_lines: list[str] = []
    in_refs = False
    for page_no, rows in pages:
        logical, _ = split_page_blocks(page_no, rows, doc_gutter, two_col, in_references=in_refs)
        for item in logical:
            s = item["text"].strip()
            if not in_refs and (REF_MARKER_RE.match(s) or (REF_MARKER_PREFIX_RE.match(s) and len(s) <= 30)):
                in_refs = True
                continue
            if in_refs:
                ref_lines.append(s)
            else:
                body_lines.append(s)

    if not ref_lines:
        return {"style": "none", "min_count": min_count, "items": []}

    num_entries: dict[int, str] = {}
    for ln in ref_lines:
        m = _NUM_REF_ENTRY_RE.match(ln)
        if m:
            num = int(m.group(1) or m.group(2))
            num_entries.setdefault(num, ln[:90])

    body_text = " ".join(body_lines)
    if len(num_entries) >= 5:
        counts: Counter[int] = Counter()
        for m in _NUM_CITE_BRACKET_RE.finditer(body_text):
            for num in _expand_num_cite_list(m.group(1)):
                if num in num_entries:
                    counts[num] += 1
        items = [
            {"key": f"[{n}]", "count": c, "sample": num_entries[n]}
            for n, c in counts.most_common()
            if c >= min_count
        ]
        return {"style": "numeric", "min_count": min_count, "items": items[:40]}

    # Author-year fallback (JFM, Rev. Mod. Phys. и др.)
    ay_entries: dict[tuple[str, str], str] = {}
    for ln in ref_lines:
        m = _AY_REF_ENTRY_RE.match(ln)
        if not m:
            continue
        surname = m.group(1).title()
        year = m.group(2)
        if surname in _REF_STOPWORDS:
            continue
        ay_entries.setdefault((surname, year), ln[:90])

    ay_counts: list[dict[str, Any]] = []
    for (surname, year), sample in ay_entries.items():
        pat = re.compile(rf"\b{re.escape(surname)}\b[^.\n]{{0,30}}\b{re.escape(year)}[a-z]?\b", re.IGNORECASE)
        c = len(pat.findall(body_text))
        if c >= min_count:
            ay_counts.append({"key": f"{surname} ({year})", "count": c, "sample": sample})
    ay_counts.sort(key=lambda x: (-x["count"], x["key"]))
    return {"style": "author-year", "min_count": min_count, "items": ay_counts[:40]}


_NUM_REF_STRICT_RE = re.compile(r"^\s*(?:\[(\d{1,4})\]|(\d{1,4})\.)\s+(\S.*)$")
_NUM_REF_BARE_RE = re.compile(r"^\s*(\d{1,3})\s+([A-ZÀ-ÖØ-Þ].+)$")
_SUPERSCRIPT_CITE_RE = re.compile(
    r"(?<=[A-Za-z)\u201d\"'][.,;])(\d{1,3}(?:(?:\s*,\s*|\s*[\-\u2013]\s*)\d{1,3})*)(?=\s|$|[.,;:])"
)
_SUPERSCRIPT_UNIT_AFTER_RE = re.compile(r"^\s*(?:%|nm|mm|cm|μm|µm|m/s|Pa|kg|K|°C)\b", re.IGNORECASE)
_AY_START_RE = re.compile(
    r"^(?:(?:de|van|von|der|den|la|le|del|di|du|da)\s+)?"
    r"[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,}(?:\s+[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,})?"
    r",\s*[A-ZÀ-ÖØ-Þ]\."
)
_AY_YEAR_RE = re.compile(r"(?:^|[\s,(])((?:1[89]\d{2}|20[0-2]\d))([a-z])?(?=[\s,.;:)]|$)")
_AY_PMC_YEAR_RE = re.compile(r"\(((?:1[89]\d{2}|20[0-2]\d))([a-z])?\)")
_AY_PMC_SKIP_PREFIX_RE = re.compile(
    r"^(?:Lab\s+On|Proceedings|Journal|Annual|Review|Reviews|International|"
    r"Physics|Physical|Biomedical|Science|Nature|IEEE|Symposium|Author\s+Manuscript)\b"
)
_AY_PMC_START_RE = re.compile(
    r"^(?:"
    r"(?:(?:de|van|von|der|den|la|le|del|di|du|da|De|Van|Von|Di)\s+)?"
    r"[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,}(?:\s+[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,})?"
    r"\s+[A-Z](?:-?[A-Z]){0,2}(?:,|\s+(?:and|[A-Z]))"
    r"|[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,},\s+[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,}\s+[A-Z](?:-?[A-Z]){0,2}(?:,|\s+(?:and|[A-Z]))"
    r")"
)
_AY_PMC_HEAD_RE = re.compile(
    r"^(?:"
    r"(?P<sur>(?:(?:de|van|von|der|den|la|le|del|di|du|da|De|Van|Von|Di)\s+)?"
    r"[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,}(?:\s+[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,})?)"
    r"\s+(?P<init>[A-Z](?:-?[A-Z]){0,2})(?=[,\s])"
    r"|(?P<sur_noinit>[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-\u2019]{1,}),\s+[A-ZÀ-ÖØ-Þ]"
    r")"
)
_JOURNAL_ABBR_AFTER_YEAR_RE = re.compile(
    r"(?:1[89]\d{2}|20[0-2]\d)[a-z]?[,.\s]+(?:In:\s*)?"
    r"(?:J\.|Phys\.|Rev\.|Chem\.|Langmuir|Science|Nature|Appl\.|Adv\.|Polym\.|"
    r"Europhys\.|Ann\.|Annu\.|Philos\.|Proc\.|AIChE|Comput\.|Ind\.|Int\.|"
    r"Mater\.|Macromol\.|Fibres|Eur\.|ACS|Soft\s+Matter|Nano\s+Lett\.|Arch\.|"
    r"Z\.\s+Angew\.|SIAM|Q\.\s+J\.|C\.\s+R\.|Dokl\.|Zh\.|Pisma|Izv\.|Uspekhi)"
)
_NUM_SURNAME_RE = re.compile(
    r"^(?:(?:[A-ZÀ-ÖØ-Þ]\.\s*)+(?:-?[A-ZÀ-ÖØ-Þ]\.\s*)*)"
    r"((?:(?:de|van|von|der|den|la|le|del|di|du|da)\s+)?[A-ZÀ-ÖØ-Þ][A-Za-zÀ-ÖØ-Þ'\-]{1,})",
)
_NUM_LEAD_INITIALS_RE = re.compile(r"^((?:[A-ZÀ-ÖØ-Þ]\.\s*){1,3})")


def _join_wrapped_lines(parts: list[str]) -> str:
    """Склеивает многострочную запись библиографии, убирая переносы вида 'Khar-' + 'lamov' и управляющие символы."""
    out = ""
    for raw in parts:
        chunk = re.sub(r"[\x00-\x1f\x7f]", "", raw)
        chunk = re.sub(r"\s+", " ", chunk).strip()
        if not chunk:
            continue
        if not out:
            out = chunk
            continue
        if out.endswith("-") and len(out) >= 2 and out[-2].isalpha() and chunk[0].islower():
            out = out[:-1] + chunk
        elif out.endswith("\u2013") and chunk[0].isdigit():
            out = out + chunk
        else:
            out = out + " " + chunk
    return out.replace("\u2014", "\u2013").strip()


def _is_ref_noise_line(s: str, is_cont_top: bool = False) -> bool:
    """Отсекает колонтитулы и водяные знаки внутри секции References."""
    if _REF_FOOTER_RE.match(s) or _REF_RUNNING_HEADER_CASE_RE.match(s):
        return True
    if is_cont_top and _REF_ALLCAPS_HEADER_RE.match(s):
        return True
    return False


def _extract_ref_stream(
    raw_text: str, columns: str = "auto"
) -> tuple[str, dict[str, Any] | None, list[tuple[int, str]]]:
    """Разделяет text.txt на текст статьи и очищенные строки секции References."""
    pages = parse_pages(raw_text)
    doc_gutter, doc_ratio, med_w = detect_doc_gutter(pages)
    if columns == "1":
        two_col = False
    elif columns == "2":
        two_col = True
        if doc_gutter is None and med_w > 0:
            doc_gutter = med_w // 2
    else:
        two_col = doc_gutter is not None and doc_ratio >= 0.30

    body_lines: list[str] = []
    ref_lines: list[tuple[int, str]] = []
    header_info: dict[str, Any] | None = None
    in_refs = False
    stop_refs = False
    page_blocks_cache: list[tuple[int, list[dict[str, Any]]]] = []

    for page_no, rows in pages:
        logical, _ = split_page_blocks(page_no, rows, doc_gutter, two_col, in_references=in_refs)
        if not in_refs:
            page_blocks_cache.append((page_no, logical))
        for item in logical:
            s = item["text"].strip()
            if not in_refs:
                if REF_MARKER_RE.match(s) or (REF_MARKER_PREFIX_RE.match(s) and len(s) <= 35):
                    in_refs = True
                    header_info = {"header": s, "page": page_no}
                    continue
                if s:
                    body_lines.append(s.translate(BRACKET_TRANS))
            else:
                if not s:
                    continue
                if ref_lines and _REF_END_MARKER_RE.match(s):
                    stop_refs = True
                    break
                if _is_ref_noise_line(s):
                    continue
                ref_lines.append((page_no, s))
        if stop_refs:
            break

    # Проход 2: APS [1]-fallback при отсутствии явного заголовка References
    if not ref_lines and header_info is None and pages:
        min_page = max(1, len(pages) // 2)
        rows_by_page = dict(pages)
        tail_items: list[tuple[int, dict[str, Any]]] = []
        for pno, logical in page_blocks_cache:
            if pno < min_page:
                continue
            for item in logical:
                if item["text"].strip():
                    tail_items.append((pno, item))
        tail_texts = [it["text"].strip() for _, it in tail_items]

        for idx in range(len(tail_texts)):
            if not _is_aps_refs_start(tail_texts, idx):
                continue
            start_page, start_it = tail_items[idx]
            start_lno = start_it["line_no"]
            start_col = start_it.get("col", "S")

            cand_body: list[str] = []
            cand_refs: list[tuple[int, str]] = []
            cand_stop = False
            for pno, logical in page_blocks_cache:
                if pno < start_page:
                    for item in logical:
                        s = item["text"].strip()
                        if s:
                            cand_body.append(s.translate(BRACKET_TRANS))
                elif pno == start_page:
                    right_ref_lno: int | None = None
                    if start_col == "L":
                        for r_it in logical:
                            if r_it.get("col") == "R" and _APS_REF_ITEM_RE.match(r_it["text"].strip()):
                                right_ref_lno = r_it["line_no"]
                                break
                    for item in logical:
                        s = item["text"].strip()
                        if not s:
                            continue
                        col = item.get("col", "S")
                        if start_col == "R":
                            in_ref_item = col == "R" and item["line_no"] >= start_lno
                        elif start_col == "L":
                            if col == "L":
                                in_ref_item = item["line_no"] >= start_lno
                            elif col == "R":
                                in_ref_item = (
                                    right_ref_lno is not None and item["line_no"] >= right_ref_lno
                                )
                            else:
                                in_ref_item = item["line_no"] >= start_lno
                        else:
                            in_ref_item = item["line_no"] >= start_lno
                        if in_ref_item:
                            if cand_refs and _REF_END_MARKER_RE.match(s):
                                cand_stop = True
                                break
                            if _is_ref_noise_line(s):
                                continue
                            cand_refs.append((pno, s))
                        else:
                            cand_body.append(s.translate(BRACKET_TRANS))
                else:
                    ref_logical, _ = split_page_blocks(
                        pno, rows_by_page[pno], doc_gutter, two_col, in_references=True
                    )
                    top_lno = min(
                        (it["line_no"] for it in ref_logical if it["text"].strip()),
                        default=None,
                    )
                    for item in ref_logical:
                        s = item["text"].strip()
                        if not s:
                            continue
                        if cand_refs and _REF_END_MARKER_RE.match(s):
                            cand_stop = True
                            break
                        if _is_ref_noise_line(s, is_cont_top=(item["line_no"] == top_lno)):
                            continue
                        cand_refs.append((pno, s))
                if cand_stop:
                    break

            cand_entries = _split_numeric_entries(cand_refs)
            years_in_head = sum(
                1
                for _, txt in cand_entries[:5]
                if _AY_YEAR_RE.search(strip_diacritics_and_ligatures(txt))
            )
            if len(cand_entries) >= 5 and years_in_head >= 3:
                body_lines = cand_body
                ref_lines = cand_refs
                header_info = {"header": "References (APS [1] fallback)", "page": start_page}
                break

    return " ".join(body_lines), header_info, ref_lines


def _split_numeric_entries(ref_lines: list[tuple[int, str]]) -> list[tuple[int, str]]:
    """Группирует числовые записи ([1], 1., или монотонные голые номера RSC '1 Author...')."""
    strict_hits = sum(1 for _, ln in ref_lines if _NUM_REF_STRICT_RE.match(ln))
    use_bare = strict_hits < 5
    entries: list[tuple[int, list[str]]] = []
    last_num = 0
    for _, ln in ref_lines:
        m_s = _NUM_REF_STRICT_RE.match(ln)
        if m_s and not use_bare:
            num = int(m_s.group(1) or m_s.group(2))
            entries.append((num, [m_s.group(3)]))
            last_num = num
            continue
        if use_bare:
            m_b = _NUM_REF_BARE_RE.match(ln)
            if m_b:
                num = int(m_b.group(1))
                rest = m_b.group(2)
                if num > last_num and (last_num == 0 or num <= last_num + 5):
                    entries.append((num, [rest]))
                    last_num = num
                    continue
        if entries:
            entries[-1][1].append(ln)
    return [(num, _join_wrapped_lines(parts)) for num, parts in entries]


def _is_pmc_ay_style(ref_lines: list[tuple[int, str]]) -> bool:
    """Определяет стиль PMC ('Surname AB ... (YYYY).'), если стандартный 'Surname, I.' не совпал."""
    std_hits = 0
    pmc_hits = 0
    for _, raw_ln in ref_lines:
        ln_norm = strip_diacritics_and_ligatures(collapse_small_caps(raw_ln))
        if _AY_START_RE.match(ln_norm):
            std_hits += 1
        elif not _AY_PMC_SKIP_PREFIX_RE.match(ln_norm) and _AY_PMC_START_RE.match(ln_norm):
            pmc_hits += 1
    return std_hits < 3 and pmc_hits >= 3


def _split_author_year_entries(
    ref_lines: list[tuple[int, str]], pmc_mode: bool = False
) -> list[str]:
    """Группирует author-year записи с поддержкой JFM small-caps, переносов фамилий и PMC."""
    groups: list[list[str]] = []
    for _, raw_ln in ref_lines:
        ln = collapse_small_caps(raw_ln)
        ln_norm = strip_diacritics_and_ligatures(ln)
        if pmc_mode:
            is_start = not _AY_PMC_SKIP_PREFIX_RE.match(ln_norm) and bool(
                _AY_PMC_START_RE.match(ln_norm)
            )
        else:
            is_start = bool(_AY_START_RE.match(ln_norm))
        if is_start and groups:
            prev_joined = _join_wrapped_lines(groups[-1])
            prev_has_year = bool(_AY_YEAR_RE.search(strip_diacritics_and_ligatures(prev_joined)))
            if prev_has_year:
                groups.append([ln])
            else:
                groups[-1].append(ln)
        elif not groups:
            groups.append([ln])
        else:
            groups[-1].append(ln)
    return [_join_wrapped_lines(g) for g in groups if _join_wrapped_lines(g)]


def _parse_numeric_entry_meta(num: int, text: str) -> dict[str, Any]:
    norm = strip_diacritics_and_ligatures(text)
    ym = _AY_YEAR_RE.search(norm)
    year_digits = ym.group(1) if ym else ""
    year_suffix = (ym.group(2) or "") if ym else ""
    first_chunk = norm.split(",", 1)[0]
    first_chunk = re.split(r"\band\b|&", first_chunk, maxsplit=1)[0].strip()
    m_init = _NUM_LEAD_INITIALS_RE.match(first_chunk)
    initials = re.sub(r"[^A-Z]", "", m_init.group(1))[:2] if m_init else ""
    m_sur = _NUM_SURNAME_RE.match(first_chunk)
    if m_sur:
        surname = m_sur.group(1).strip()
    else:
        toks = [t for t in first_chunk.split() if not re.match(r"^[A-Z]\.?$", t)]
        surname = toks[-1].strip(".,;:") if toks else f"Ref{num}"
    # В RSC заглавие обычно отсутствует, если перед годом не было длинной фразы со строчными словами
    before_year = norm[: ym.start()] if ym else norm
    title_omitted = len(re.findall(r"\b[a-z]{4,}\b", before_year)) < 2
    if "DOI:" in text and len(re.findall(r"\b[a-z]{4,}\b", before_year)) >= 4:
        title_omitted = False
    year_str = f"{year_digits}{year_suffix}" if year_digits else ""
    return {
        "id": f"[{num}]",
        "ref_num": num,
        "first_author": surname,
        "initials": initials,
        "year": year_str,
        "year_digits": year_digits,
        "year_suffix": year_suffix,
        "title_omitted_hint": title_omitted,
        "raw": text[:300],
    }


def _parse_ay_entry_meta(text: str, pmc_mode: bool = False) -> dict[str, Any] | None:
    norm = strip_diacritics_and_ligatures(text)
    if pmc_mode:
        pmc_years = list(_AY_PMC_YEAR_RE.finditer(norm))
        ym = pmc_years[-1] if pmc_years else _AY_YEAR_RE.search(norm)
        if not ym:
            return None
        year_digits = ym.group(1)
        year_suffix = ym.group(2) or ""
        year_str = f"{year_digits}{year_suffix}"
        hm = _AY_PMC_HEAD_RE.match(norm)
        if not hm:
            return None
        surname = (hm.group("sur") or hm.group("sur_noinit") or "").strip(" .")
        if surname in _REF_STOPWORDS or len(surname) < 2:
            return None
        initials = (hm.group("init") or "").replace("-", "")[:2]
        return {
            "id": f"{surname} {year_str}",
            "ref_num": None,
            "first_author": surname,
            "initials": initials,
            "year": year_str,
            "year_digits": year_digits,
            "year_suffix": year_suffix,
            "title_omitted_hint": False,
            "raw": text[:300],
        }
    ym = _AY_YEAR_RE.search(norm)
    if not ym:
        return None
    year_digits = ym.group(1)
    year_suffix = ym.group(2) or ""
    year_str = f"{year_digits}{year_suffix}"
    if "," not in norm[: ym.start() + 1]:
        return None
    surname_raw = norm.split(",", 1)[0].strip(" .")
    if surname_raw in _REF_STOPWORDS or len(surname_raw) < 2:
        return None
    if surname_raw.isupper():
        parts = []
        for w in surname_raw.split():
            if w.lower() in _SURNAME_PARTICLES:
                parts.append(w.lower())
            elif "-" in w:
                parts.append("-".join(p.title() for p in w.split("-")))
            else:
                parts.append(w.title())
        surname = " ".join(parts)
    else:
        surname = surname_raw
    after_comma = re.split(r",|&|\band\b", norm.split(",", 1)[1], maxsplit=1)[0][:30]
    initials = _extract_initials_token(after_comma)[:2]
    # APS/RMP без заглавий: сразу после года идёт сокращённое название журнала (ym.start(1) пропускает пробел/разделитель)
    tail_after_year = norm[ym.start(1) :]
    title_omitted = bool(_JOURNAL_ABBR_AFTER_YEAR_RE.match(tail_after_year))
    if re.search(r"(?:1[89]\d{2}|20[0-2]\d)[a-z]?[.,]\s+[A-Z][a-z]+\s+[a-z]{3,}", tail_after_year[:80]):
        title_omitted = False
    return {
        "id": f"{surname} {year_str}",
        "ref_num": None,
        "first_author": surname,
        "initials": initials,
        "year": year_str,
        "year_digits": year_digits,
        "year_suffix": year_suffix,
        "title_omitted_hint": title_omitted,
        "raw": text[:300],
    }


def _count_numeric_citations(body_text: str, max_num: int) -> Counter[int]:
    counts: Counter[int] = Counter()
    for m in _NUM_CITE_BRACKET_RE.finditer(body_text):
        for n in _expand_num_cite_list(m.group(1)):
            if 1 <= n <= max_num:
                counts[n] += 1
    if sum(counts.values()) > 0:
        return counts
    # Fallback на надстрочные RSC-ссылки ('proboscis,1', 'law.45,46', 'electrospun.2–6')
    for m in _SUPERSCRIPT_CITE_RE.finditer(body_text):
        after = body_text[m.end() : m.end() + 8]
        if _SUPERSCRIPT_UNIT_AFTER_RE.match(after):
            continue
        expanded = _expand_num_cite_list(m.group(1))
        if expanded and all(1 <= n <= max_num for n in expanded):
            for n in expanded:
                counts[n] += 1
    return counts


def _count_ay_citation(body_norm: str, surname: str, year_digits: str, year_suffix: str) -> int:
    sur_norm = normalize_author_key(surname)
    if not sur_norm or not year_digits:
        return 0
    yr_pat = re.escape(year_digits) + (re.escape(year_suffix) if year_suffix else r"[a-z]?")
    pat = re.compile(
        rf"\b{re.escape(sur_norm)}\b(?:et\s+al\.|[^.;\n]){{0,65}}\b{yr_pat}\b",
        re.IGNORECASE,
    )
    return len(pat.findall(body_norm))


def _surname_keys(surname_norm: str) -> set[str]:
    keys = {surname_norm}
    parts = surname_norm.split()
    if len(parts) >= 2 and parts[0] in _SURNAME_PARTICLES:
        keys.add(" ".join(parts[1:]))
    return keys


def match_ref_to_vault(
    entry: dict[str, Any],
    vault_index: list[dict[str, Any]],
) -> tuple[str | None, str, list[str]]:
    """Сопоставляет запись References с vault без схлопывания однофамильцев."""
    year_d = entry.get("year_digits", "")
    year_s = entry.get("year_suffix", "")
    sur_keys = _surname_keys(normalize_author_key(entry.get("first_author", "")))
    if not sur_keys or not year_d:
        return None, "none", []

    cands: list[dict[str, Any]] = []
    for rec in vault_index:
        if rec["year_digits"] != year_d:
            continue
        rec_keys = _surname_keys(rec["surname_norm"])
        if not (sur_keys & rec_keys):
            continue
        if year_s and rec["year_suffix"] and year_s != rec["year_suffix"]:
            continue
        cands.append(rec)

    if not cands:
        return None, "none", []

    entry_init = entry.get("initials", "")
    entry_words = _extract_title_words(entry.get("raw", ""))

    # Фильтр по инициалам, если известны у обоих
    if len(cands) == 1:
        c = cands[0]
        if entry_init and c["initials"] and entry_init[0] != c["initials"][0]:
            return None, "ambiguous", [c["rel_path"]]
        if (
            not entry.get("title_omitted_hint")
            and len(entry_words) >= 3
            and len(c["title_words"]) >= 3
            and not (entry_words & c["title_words"])
        ):
            if not (entry_init and c["initials"] and entry_init[0] == c["initials"][0]):
                return None, "ambiguous", [c["rel_path"]]
        return c["rel_path"], "exact", []

    init_filtered = [c for c in cands if not entry_init or not c["initials"] or c["initials"][0] == entry_init[0]]
    pool = init_filtered if init_filtered else cands
    if len(pool) == 1 and init_filtered:
        return pool[0]["rel_path"], "exact", []

    scored = sorted(
        ((len(entry_words & c["title_words"]), c) for c in pool),
        key=lambda x: -x[0],
    )
    if scored and scored[0][0] >= 2 and (len(scored) == 1 or scored[0][0] > scored[1][0]):
        return scored[0][1]["rel_path"], "exact", []
    return None, "ambiguous", [c["rel_path"] for c in pool]


def build_refs_index(
    raw_text: str,
    source_name: str = "<text>",
    columns: str = "auto",
    lit_dir: Path | None = None,
    repo_root: Path | None = None,
) -> dict[str, Any]:
    """Строит полный индекс списка литературы refs_index.json со связкой частот и vault."""
    body_text, header_info, ref_lines = _extract_ref_stream(raw_text, columns=columns)
    warn_msg = (
        "[WARN_REFS_EMPTY] В сыром text.txt найден маркер списка литературы "
        "(REFERENCES/BIBLIOGRAPHY/LITERATURE CITED/NOTES AND REFERENCES), "
        "но refs_index.json пуст – проверьте doc_gutter/page_gutter."
    )
    if not ref_lines:
        empty_res: dict[str, Any] = {
            "source": source_name,
            "style": "none",
            "header": header_info["header"] if header_info else None,
            "header_page": header_info["page"] if header_info else None,
            "total_entries": 0,
            "matched_in_vault": 0,
            "unmatched_count": 0,
            "unmatched_frequent_count": 0,
            "entries": [],
        }
        if _RAW_REF_HINT_RE.search(raw_text):
            empty_res["warnings"] = [warn_msg]
        return empty_res

    vault_index = scan_vault_notes_index(lit_dir, repo_root=repo_root) if lit_dir is not None else []
    num_groups = _split_numeric_entries(ref_lines)
    entries: list[dict[str, Any]] = []

    if len(num_groups) >= 5:
        style = "numeric"
        max_num = max(num for num, _ in num_groups)
        counts = _count_numeric_citations(body_text, max_num)
        for num, txt in num_groups:
            meta = _parse_numeric_entry_meta(num, txt)
            meta["cite_count"] = int(counts.get(num, 0))
            entries.append(meta)
    else:
        style = "author-year"
        body_norm = strip_diacritics_and_ligatures(body_text).lower()
        pmc_mode = _is_pmc_ay_style(ref_lines)
        ay_groups = _split_author_year_entries(ref_lines, pmc_mode=pmc_mode)
        for txt in ay_groups:
            meta = _parse_ay_entry_meta(txt, pmc_mode=pmc_mode)
            if meta is None:
                continue
            meta["cite_count"] = _count_ay_citation(
                body_norm, meta["first_author"], meta["year_digits"], meta["year_suffix"]
            )
            entries.append(meta)

    matched = 0
    unmatched = 0
    unmatched_freq = 0
    out_entries: list[dict[str, Any]] = []
    for e in entries:
        v_match, m_status, v_cands = match_ref_to_vault(e, vault_index)
        if m_status == "exact":
            matched += 1
        else:
            unmatched += 1
            if e["cite_count"] >= 2:
                unmatched_freq += 1
        rec: dict[str, Any] = {
            "id": e["id"],
            "ref_num": e["ref_num"],
            "first_author": e["first_author"],
            "initials": e["initials"],
            "year": e["year"],
            "cite_count": e["cite_count"],
            "title_omitted_hint": e["title_omitted_hint"],
            "vault_match": v_match,
            "match_status": m_status,
            "raw": e["raw"],
        }
        if v_cands:
            rec["vault_candidates"] = v_cands
        out_entries.append(rec)

    res: dict[str, Any] = {
        "source": source_name,
        "style": style,
        "header": header_info["header"] if header_info else None,
        "header_page": header_info["page"] if header_info else None,
        "total_entries": len(out_entries),
        "matched_in_vault": matched,
        "unmatched_count": unmatched,
        "unmatched_frequent_count": unmatched_freq,
        "entries": out_entries,
    }
    if not out_entries and _RAW_REF_HINT_RE.search(raw_text):
        res["warnings"] = [warn_msg]
    return res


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


def _equation_sort_key(eq: str) -> tuple[int, int, int, str]:
    """Естественный ключ сортировки номеров уравнений: целые, затем M.N[a-z]?, затем прочие."""
    if eq.isdigit():
        return (0, int(eq), 0, "")
    m = re.match(r"^(\d+)\.(\d+)([a-z]?)$", eq)
    if m:
        return (1, int(m.group(1)), int(m.group(2)), m.group(3))
    return (2, 0, 0, eq)


def _extract_equation_number(line: str) -> str | None:
    stripped = line.strip()
    if not stripped:
        return None
    for (op, cl), rx in zip(EQ_DELIM_PAIRS, EQ_TRAIL_RES):
        m = rx.search(stripped)
        if m:
            raw_num = m.group(1)
            num = raw_num.replace(":", ".") if (op, cl) in EQ_COLON_DELIM_PAIRS else raw_num
            if YEAR_RE.match(num):
                return None
            prefix = stripped[: m.start()]
            if EQ_INLINE_REF_PREFIX_RE.search(prefix):
                return None
            # Отбрасываем одиночные (a), (1) в списках без формульных признаков,
            # кроме строк, где (N) стоит после пробельного отступа (>= 2 пробелов) или '='
            if stripped == m.group(0).strip():
                return num
            if (op, cl) in EQ_COLON_DELIM_PAIRS and ":" in raw_num:
                gap_before = stripped[max(0, m.start() - 2) : m.start() + 2]
                if "  " in gap_before or any(ch in prefix for ch in "=+-*/∂∇\u00bc"):
                    return num
            else:
                gap_before = line[max(0, m.start() - 2) : m.start() + 2]
                if "  " in gap_before or any(ch in prefix for ch in "=+-*/∂∇"):
                    return num
    for rx_lead in _EQ_LEAD_COLON_RES:
        m_lead = rx_lead.search(stripped)
        if m_lead:
            return m_lead.group(1).replace(":", ".")
    raw = line.rstrip("\r\n")
    for rx_ro in EQ_RIGHT_ONLY_RES:
        m_ro = rx_ro.search(raw)
        if m_ro:
            num = m_ro.group(1) or m_ro.group(2)
            if YEAR_RE.match(num):
                continue
            prefix = raw[: m_ro.start()]
            if EQ_INLINE_REF_PREFIX_RE.search(prefix.strip()):
                continue
            return num
    return None


def _compact_equation_list(eqs: list[str]) -> str:
    """Форматирует список уникальных номеров уравнений компактными диапазонами."""
    pure_ints = sorted({int(e) for e in eqs if e.isdigit()})
    others = sorted({e for e in eqs if not e.isdigit()}, key=_equation_sort_key)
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
    in_refs_zone = False
    for page_no, rows in pages:
        page_items, fw_cnt = split_page_blocks(
            page_no, rows, doc_gutter, two_col, in_references=in_refs_zone
        )
        if not in_refs_zone and any(_is_ref_heading_line(item["text"].strip()) for item in page_items):
            in_refs_zone = True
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
            m_fig = m_start or m_inline
            fig_num = m_fig.group(1) if m_fig.group(1) is not None else m_fig.group("fig_full")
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
    equations_sorted = sorted(equations_set, key=_equation_sort_key)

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
    """Публичный алиас для переиспользования из check_note_coverage.py и тестов."""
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

    if "reference_frequency" in inv:
        rf = inv["reference_frequency"]
        lines.extend(
            [
                "",
                f"## 12. Частота цитирований (эвристика, стиль={rf['style']}, count >= {rf['min_count']})",
                "",
            ]
        )
        if rf["items"]:
            lines.append(
                "> Подсказка для предфильтрации категории A; однократные ссылки B/C и смежные ссылки под целевые модели проекта проверяются отдельно."
            )
            lines.append("")
            for row in rf["items"]:
                lines.append(f"- `{row['key']}` (x{row['count']}): {_clean_md(row['sample'])}")
        else:
            lines.append("- Совпадений с порогом не найдено.")

    if "refs_summary" in inv:
        rs = inv["refs_summary"]
        lines.extend(
            [
                "",
                f"## 13. Кандидаты из списка литературы (--parse-refs, стиль={rs['style']})",
                "",
                f"- **Всего записей:** `{rs['total_entries']}` | **В vault:** `{rs['matched_in_vault']}` | "
                f"**Отсутствуют/неоднозначны:** `{rs['unmatched_count']}` (из них `x>=2`: `{rs['unmatched_frequent_count']}`)",
                f"- **Полный индекс:** `{rs['refs_json_name']}`",
                "",
            ]
        )
        for w in rs.get("warnings", []):
            lines.append(f"> **Предупреждение:** {_clean_md(w)}")
        if rs.get("warnings"):
            lines.append("")
        cands = rs["top_unmatched"]
        if cands:
            lines.append("> Топ отсутствующих или неоднозначных кандидатов (сортировка по частоте; однократные B/C смотреть в `refs_index.json`):")
            lines.append("")
            for c in cands:
                flags = []
                if c.get("title_omitted_hint"):
                    flags.append("[без заглавия?]")
                if c.get("match_status") == "ambiguous":
                    flags.append("[неоднозначно]")
                flag_str = (" " + " ".join(flags)) if flags else ""
                lines.append(
                    f"- `{c['id']}` (x{c['cite_count']}){flag_str}: {_clean_md(c['raw'][:140])}"
                )
        else:
            lines.append("- Отсутствующих кандидатов не найдено.")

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


def _slugify_section(title: str, max_len: int = 36) -> str:
    """Строит ASCII-безопасный slug для имени файла чанка раздела."""
    s = unicodedata.normalize("NFKD", title)
    s = "".join(ch for ch in s if unicodedata.category(ch) != "Mn")
    s = _SPLIT_LEAD_PREFIX_RE.sub("", s.strip())
    s = re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")
    if len(s) > max_len:
        s = s[:max_len].rstrip("_")
    return s or "section"


def _is_aps_refs_start(lines: list[str], idx: int) -> bool:
    """Проверяет старт нумерованной APS-библиографии [1] ... [2] ... без слова References."""
    m1 = _APS_REF_ITEM_RE.match(lines[idx].strip())
    if not m1 or m1.group(1) != "1":
        return False
    upper = min(idx + 10, len(lines))
    for j in range(idx + 1, upper):
        mj = _APS_REF_ITEM_RE.match(lines[j].strip())
        if mj and mj.group(1) == "2":
            return True
    return False


def detect_section_splits(read_text: str) -> list[dict[str, Any]]:
    """Определяет верхнеуровневые границы разделов в компактном text_read.txt."""
    lines = read_text.splitlines(keepends=True)
    current_page = 0
    total_pages = 0
    page_of_line: list[int] = []
    for ln in lines:
        mp = PAGE_MARKER_RE.match(ln.strip())
        if mp:
            current_page = int(mp.group(1))
            total_pages = max(total_pages, current_page)
        page_of_line.append(current_page)

    candidates: list[dict[str, Any]] = []
    found_refs = False
    last_nonempty = ""

    for idx, raw_ln in enumerate(lines):
        stripped = raw_ln.strip()
        if not stripped:
            continue
        if PAGE_MARKER_RE.match(stripped):
            continue

        prev = last_nonempty
        last_nonempty = stripped

        if len(stripped) > 90:
            continue
        lead_spaces = len(raw_ln) - len(raw_ln.lstrip(" "))
        m = _SPLIT_TOP_SEC_RE.match(stripped)
        if not m:
            continue

        page_no = page_of_line[idx]
        if m.group("refs"):
            candidates.append(
                {
                    "line_idx": idx,
                    "page": page_no,
                    "kind": "references",
                    "title": stripped,
                    "sys_tok": "",
                }
            )
            found_refs = True
            break

        if m.group("app"):
            if _SPLIT_SENT_END_RE.search(stripped):
                continue
            if prev and _SPLIT_PREV_WRAP_RE.search(prev):
                continue
            candidates.append(
                {
                    "line_idx": idx,
                    "page": page_no,
                    "kind": "appendix",
                    "title": stripped,
                    "sys_tok": "",
                }
            )
            continue

        if m.group("ack"):
            candidates.append(
                {
                    "line_idx": idx,
                    "page": page_no,
                    "kind": "acknowledgment",
                    "title": stripped,
                    "sys_tok": "",
                }
            )
            continue

        if m.group("conc"):
            candidates.append(
                {
                    "line_idx": idx,
                    "page": page_no,
                    "kind": "conclusion",
                    "title": stripped,
                    "sys_tok": "",
                }
            )
            continue

        # Обычные верхнеуровневые разделы (roman / num)
        if lead_spaces >= 6:
            continue
        if _SPLIT_UNIT_GUARD_RE.match(stripped):
            continue
        if _SPLIT_SENT_END_RE.search(stripped):
            continue
        if prev and _SPLIT_PREV_WRAP_RE.search(prev):
            continue

        roman = m.group("roman")
        num = m.group("num")
        if num is not None:
            try:
                num_val = int(num)
            except ValueError:
                continue
            if num_val <= 0 or num_val > 20:
                continue
            if "=" in stripped:
                continue
            after_num = stripped.split(".", 1)[1].strip()
            first_word = after_num.split()[0] if after_num else ""
            if len(re.sub(r"[^A-Za-z]", "", first_word)) < 2:
                continue
            sys_tok = f"num:{num_val}"
        else:
            sys_tok = f"roman:{roman}"

        # Фильтр оглавления (TOC) на стр. 1-2: сброс при повторе той же системы нумерации
        if page_no <= 2 and sys_tok in {"roman:I", "num:1"}:
            sys_prefix = sys_tok.split(":", 1)[0] + ":"
            if any(c["sys_tok"].startswith(sys_prefix) for c in candidates):
                candidates = []

        candidates.append(
            {
                "line_idx": idx,
                "page": page_no,
                "kind": "section",
                "title": stripped,
                "sys_tok": sys_tok,
            }
        )

    # APS [1]-fallback: список литературы без заголовка References
    if not found_refs:
        tail_anchors = [
            c["line_idx"]
            for c in candidates
            if c["kind"] in {"appendix", "acknowledgment", "conclusion"}
        ]
        if tail_anchors:
            start_idx = max(tail_anchors) + 1
        else:
            min_page = max(1, total_pages // 2) if total_pages else 0
            start_idx = next(
                (i for i, p in enumerate(page_of_line) if p >= min_page),
                0,
            )
            if candidates:
                late_cands = [c["line_idx"] for c in candidates if c["page"] >= min_page]
                if late_cands:
                    start_idx = max(start_idx, late_cands[-1] + 1)
        for i in range(start_idx, len(lines)):
            if _is_aps_refs_start(lines, i):
                candidates.append(
                    {
                        "line_idx": i,
                        "page": page_of_line[i],
                        "kind": "references",
                        "title": "References (APS [1] fallback)",
                        "sys_tok": "",
                    }
                )
                break

    return candidates


def split_read_text_sections(read_text: str) -> list[dict[str, Any]]:
    """Нарезает text_read.txt строго по индексам строк с сохранением байт-в-байт конкатенации."""
    lines = read_text.splitlines(keepends=True)
    if not lines:
        return [
            {
                "index": 0,
                "filename": "sec_00_full_text.txt",
                "kind": "full_text",
                "title": "(empty)",
                "is_references": False,
                "page_start": 0,
                "page_end": 0,
                "chars": 0,
                "lines": 0,
                "page_markers": 0,
                "text": "",
            }
        ]

    page_of_line: list[int] = []
    cur_p = 0
    for ln in lines:
        mp = PAGE_MARKER_RE.match(ln.strip())
        if mp:
            cur_p = int(mp.group(1))
        page_of_line.append(cur_p)

    splits = detect_section_splits(read_text)
    if not splits:
        marker_cnt = sum(1 for ln in lines if PAGE_MARKER_RE.match(ln.strip()))
        return [
            {
                "index": 0,
                "filename": "sec_00_full_text.txt",
                "kind": "full_text",
                "title": "(full text)",
                "is_references": False,
                "page_start": next((p for p in page_of_line if p > 0), 0),
                "page_end": max(page_of_line, default=0),
                "chars": len(read_text),
                "lines": len(lines),
                "page_markers": marker_cnt,
                "text": read_text,
            }
        ]

    chunks: list[dict[str, Any]] = []

    def _build_chunk(
        idx_num: int,
        start: int,
        end: int,
        kind: str,
        title: str,
        is_refs: bool,
    ) -> dict[str, Any]:
        seg = lines[start:end]
        txt = "".join(seg)
        p_start = page_of_line[start] if start < len(page_of_line) else 0
        p_end = max(page_of_line[start:end], default=p_start) if end > start else p_start
        if p_start == 0:
            p_start = next((p for p in page_of_line[start:end] if p > 0), 0)
        marker_cnt = sum(1 for ln in seg if PAGE_MARKER_RE.match(ln.strip()))
        if kind == "front_matter":
            fname = "sec_00_front_matter.txt"
        elif is_refs:
            fname = f"sec_{idx_num:02d}_references.txt"
        else:
            fname = f"sec_{idx_num:02d}_{_slugify_section(title)}.txt"
        return {
            "index": idx_num,
            "filename": fname,
            "kind": kind,
            "title": title,
            "is_references": is_refs,
            "page_start": p_start,
            "page_end": p_end,
            "chars": len(txt),
            "lines": len(seg),
            "page_markers": marker_cnt,
            "text": txt,
        }

    first_idx = splits[0]["line_idx"]
    seq_no = 0
    if first_idx > 0:
        chunks.append(
            _build_chunk(0, 0, first_idx, "front_matter", "Front matter", False)
        )
        seq_no = 1

    for pos, sp in enumerate(splits):
        start = sp["line_idx"]
        end = splits[pos + 1]["line_idx"] if pos + 1 < len(splits) else len(lines)
        is_refs = sp["kind"] == "references"
        chunks.append(
            _build_chunk(seq_no, start, end, sp["kind"], sp["title"], is_refs)
        )
        seq_no += 1

    return chunks


def write_section_chunks(chunks: list[dict[str, Any]], chunks_dir: Path) -> list[Path]:
    """Удаляет устаревшие sec_*.txt в chunks_dir и записывает новые чанки в UTF-8."""
    chunks_dir.mkdir(parents=True, exist_ok=True)
    for stale in chunks_dir.glob("sec_*.txt"):
        stale.unlink(missing_ok=True)
    written: list[Path] = []
    for chunk in chunks:
        out_file = chunks_dir / chunk["filename"]
        with out_file.open("w", encoding="utf-8", newline="") as fh:
            fh.write(chunk["text"])
        written.append(out_file)
    return written


def format_chunks_toc(chunks: list[dict[str, Any]], total_chars: int) -> str:
    """Форматирует компактное оглавление чанков без U+2014."""
    lines = ["=== Оглавление чанков (--split-sections) ==="]
    sum_chars = 0
    sum_markers = 0
    for ch in chunks:
        sum_chars += ch["chars"]
        sum_markers += ch["page_markers"]
        prange = (
            f"p. {ch['page_start']}"
            if ch["page_start"] == ch["page_end"]
            else f"p. {ch['page_start']}\u2013{ch['page_end']}"
        )
        tag = " [REFERENCES \u2013 не читать без необходимости]" if ch["is_references"] else ""
        lines.append(
            f"- {ch['filename']} | {prange} | chars={ch['chars']} | markers={ch['page_markers']}{tag}"
        )
    lines.append(
        f"Итого: chunks={len(chunks)} | sum_chars={sum_chars} (expected={total_chars}) | sum_markers={sum_markers}"
    )
    return "\n".join(lines).replace("\u2014", "\u2013")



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
    eq_ids = [eq for eq in inv["equations"] if is_valid_eq_id(eq)]
    inv["equations"] = eq_ids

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
        description="Детерминированный сканер структуры text.txt -> inventory.md / JSON."
    )
    parser.add_argument(
        "--full-text-dir",
        type=Path,
        default=None,
        help="Каталог full text/<Имя заметки> (режим structure.json + inventory.md)",
    )
    parser.add_argument(
        "--text",
        type=Path,
        default=None,
        help="Путь к файлу text.txt (обязателен без --text-read)",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=None,
        help="Путь к выходному inventory.md (по умолчанию: <text_dir>/inventory.md)",
    )
    parser.add_argument("--out-dir", type=Path, default=None, help="Каталог для structure.json и inventory.md (для режима --full-text-dir)")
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
    parser.add_argument(
        "--write-read-text",
        action="store_true",
        help="Записать компактный линейный text_read.txt рядом с --out/text.txt (не изменяет text.txt)",
    )
    parser.add_argument(
        "--read-text-out",
        type=Path,
        default=None,
        help="Явный путь для компактного text_read.txt (подразумевает запись при отсутствии --no-write)",
    )
    parser.add_argument(
        "--cite-freq",
        action="store_true",
        help="Добавить эвристический рейтинг частоты цитирований (count >= 2) в inventory.md / JSON",
    )
    parser.add_argument(
        "--parse-refs",
        action="store_true",
        help="Разобрать список литературы, связать с частотами и vault -> refs_index.json и секция 13 inventory.md",
    )
    parser.add_argument(
        "--refs-out",
        type=Path,
        default=None,
        help="Явный путь для refs_index.json (по умолчанию: <out_dir>/refs_index.json)",
    )
    parser.add_argument(
        "--lit-dir",
        type=Path,
        default=None,
        help="Путь к каталогу заметок литературы vault (по умолчанию: vault/knowledge/literature)",
    )
    parser.add_argument(
        "--split-sections",
        action="store_true",
        help="Нарезать text_read.txt по верхнеуровневым разделам с отделением References",
    )
    parser.add_argument(
        "--chunks-dir",
        type=Path,
        default=None,
        help="Каталог для чанков (по умолчанию: _work/<slug>_chunks)",
    )
    parser.add_argument(
        "--text-read",
        type=Path,
        default=None,
        help="Явный путь к text_read.txt (для --split-sections без пересборки из text.txt)",
    )
    parser.add_argument(
        "--stdout",
        action="store_true",
        help="Вывести краткую сводку в stdout",
    )
    parser.add_argument(
        "--no-write",
        action="store_true",
        help="Только проанализировать без записи файлов на диск",
    )
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if getattr(args, "full_text_dir", None) is not None:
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

    default_repo_root = find_repo_root(Path(__file__).resolve().parent)

    if args.text is None and not (args.split_sections and args.text_read is not None):
        print(
            "[ERROR] Укажите --text <text.txt> (либо --text-read <text_read.txt> --split-sections).",
            file=sys.stderr,
        )
        return 2

    if args.split_sections and args.text_read is not None:
        if not args.text_read.exists():
            print(f"[ERROR] Файл text_read.txt не найден: {args.text_read}", file=sys.stderr)
            return 2
        rt_direct = args.text_read.read_text(encoding="utf-8-sig", errors="replace")
        doc_name = (
            args.text_read.parent.name
            if args.text_read.name == "text_read.txt"
            else args.text_read.stem
        )
        slug_direct = _slugify_section(doc_name)
        chunks_direct = split_read_text_sections(rt_direct)
        if not args.no_write:
            chunks_dir = (
                args.chunks_dir
                if args.chunks_dir is not None
                else default_repo_root / "_work" / f"{slug_direct}_chunks"
            )
            write_section_chunks(chunks_direct, chunks_dir)
        print(format_chunks_toc(chunks_direct, len(rt_direct)))
        if args.text is None:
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
    if args.cite_freq:
        inv["reference_frequency"] = estimate_reference_frequency(raw_text, columns=args.columns)

    out_path = args.out if args.out is not None else args.text.parent / "inventory.md"
    refs_data: dict[str, Any] | None = None
    refs_out_path = (
        args.refs_out if args.refs_out is not None else out_path.parent / "refs_index.json"
    )
    if args.parse_refs:
        lit_dir = (
            args.lit_dir
            if args.lit_dir is not None
            else get_literature_paths(default_repo_root)["lit_dir"]
        )
        repo_root = default_repo_root if args.lit_dir is None else lit_dir.parent.parent.parent
        refs_data = build_refs_index(
            raw_text,
            source_name=source_name,
            columns=args.columns,
            lit_dir=lit_dir,
            repo_root=repo_root,
        )
        unmatched_sorted = sorted(
            (e for e in refs_data["entries"] if e["match_status"] != "exact"),
            key=lambda x: (-x["cite_count"], x["first_author"].lower(), x["year"]),
        )
        refs_summary: dict[str, Any] = {
            "style": refs_data["style"],
            "total_entries": refs_data["total_entries"],
            "matched_in_vault": refs_data["matched_in_vault"],
            "unmatched_count": refs_data["unmatched_count"],
            "unmatched_frequent_count": refs_data["unmatched_frequent_count"],
            "refs_json_name": refs_out_path.name,
            "top_unmatched": unmatched_sorted[:40],
        }
        if refs_data.get("warnings"):
            refs_summary["warnings"] = list(refs_data["warnings"])
        inv["refs_summary"] = refs_summary

    if not args.no_write:
        out_path.parent.mkdir(parents=True, exist_ok=True)
        md_content = render_inventory_md(inv)
        out_path.write_text(md_content, encoding="utf-8", newline="\n")
        if args.json is not None:
            json_path = (
                out_path.with_suffix(".json")
                if args.json == "__AUTO__"
                else Path(args.json)
            )
            json_path.parent.mkdir(parents=True, exist_ok=True)
            json_path.write_text(
                json.dumps(inv, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8",
                newline="\n",
            )
        if refs_data is not None:
            refs_out_path.parent.mkdir(parents=True, exist_ok=True)
            refs_out_path.write_text(
                json.dumps(refs_data, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8",
                newline="\n",
            )
        if args.write_read_text or args.read_text_out is not None:
            rt_path = (
                args.read_text_out
                if args.read_text_out is not None
                else out_path.parent / "text_read.txt"
            )
            rt_path.parent.mkdir(parents=True, exist_ok=True)
            rt_content = build_read_text(raw_text, columns=args.columns)
            rt_path.write_text(rt_content, encoding="utf-8", newline="\n")

    if args.stdout or args.no_write:
        print(_format_summary(inv))
        if refs_data is not None:
            print(
                f"[REFS] style={refs_data['style']} total={refs_data['total_entries']} "
                f"matched={refs_data['matched_in_vault']} unmatched={refs_data['unmatched_count']} "
                f"frequent={refs_data['unmatched_frequent_count']}"
            )
    if refs_data is not None:
        for w in refs_data.get("warnings", []):
            print(w)
    if args.split_sections and args.text_read is None:
        rt_split = build_read_text(raw_text, columns=args.columns)
        slug_split = _slugify_section(source_name)
        chunks_split = split_read_text_sections(rt_split)
        if not args.no_write:
            chunks_dir = (
                args.chunks_dir
                if args.chunks_dir is not None
                else default_repo_root / "_work" / f"{slug_split}_chunks"
            )
            write_section_chunks(chunks_split, chunks_dir)
        print(format_chunks_toc(chunks_split, len(rt_split)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
