"""Точечный рендер выбранных страниц PDF в PNG для визуальной сверки формул и таблиц."""
from __future__ import annotations

import argparse
import math
import re
import shutil
import subprocess
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

RANGE_PART_RE = re.compile(r"^(\d+)(?:\s*[\-\u2013]\s*(\d+))?$")
PAGE_SIZE_RE = re.compile(r"Page(?:\s+\d+)?\s+size:\s*([0-9.]+)\s*x\s*([0-9.]+)\s*pts", re.IGNORECASE)
MIN_DPI = 50
MAX_DPI = 600
DEFAULT_DPI = 140
DEFAULT_PAD_PT = 45.0
MAX_EQ_RIGHT_DIST_PT = 70.0
TABLE_FALLBACK_HEIGHT_FRAC = 0.55
FIG_FALLBACK_HEIGHT_FRAC = 0.42
BAND_PRESETS: dict[str, tuple[float, float, float, float]] = {
    "top": (0.0, 0.0, 1.0, 0.38),
    "mid": (0.0, 0.31, 1.0, 0.69),
    "bottom": (0.0, 0.62, 1.0, 1.0),
    "top-half": (0.0, 0.0, 1.0, 0.55),
    "bottom-half": (0.0, 0.45, 1.0, 1.0),
}
EQ_OPEN_CHARS = "(\u00f0\u5171~[\x01"
EQ_CLOSE_CHARS = ")\u00fe\u5172!]\x02"
WS_NORM_RE = re.compile(r"[\s\u00a0\u2009\u202f]+")
PROSE_AFTER_FIG_TAB_RE = re.compile(
    r"^\s*(?:\([a-z0-9]+\)\s*)?(?:shows?|lists?|gives?|presents?|summariz(?:es|ed)|summaris(?:es|ed)|"
    r"illustrates?|compares?|plots?|displays?|reports?|demonstrates?|provides?|is|are|was|were|has|have|can|may|will)\b",
    re.IGNORECASE,
)
STOP_HEADING_RE = re.compile(
    r"^(?:(?:TABLE|Table)\s+(?:\d+|[IVX]+)(?=\s*[.:\-\u2013]|\s|$)(?!\s*\))"
    r"|(?:FIGURE|FIG\.?|Fig(?:ure)?\.?)\s+\d+(?:\([a-z]\))?\s*[.:\-\u2013]"
    r"|(?:APPENDIX|Appendix)\b(?!\s*\))"
    r"|\d+(?:\.\d+)*\.?\s+[A-Z](?:[a-z]{2,}|[A-Z]{2,}))"
)


class AnchorNotFoundError(LookupError):
    """Выбрасывается при --strict-anchor, если якорь не найден на странице."""


def parse_clip_spec(spec: str) -> tuple[float, float, float, float]:
    """Разбирает нормализованный bbox 'x0,y0,x1,y1' в диапазоне [0.0, 1.0]."""
    parts = [p.strip() for p in spec.split(",")]
    if len(parts) != 4:
        raise ValueError(f"Параметр --clip должен содержать 4 числа (x0,y0,x1,y1): {spec!r}")
    try:
        x0, y0, x1, y1 = (float(p) for p in parts)
    except ValueError as exc:
        raise ValueError(f"Нечисловое значение в --clip: {spec!r}") from exc
    if not all(math.isfinite(v) for v in (x0, y0, x1, y1)):
        raise ValueError(f"Неконечные значения в --clip: {spec!r}")
    if not (0.0 <= x0 < x1 <= 1.0 and 0.0 <= y0 < y1 <= 1.0):
        raise ValueError(
            f"Координаты --clip должны удовлетворять 0 <= x0 < x1 <= 1 и 0 <= y0 < y1 <= 1: {spec!r}"
        )
    return (x0, y0, x1, y1)


def get_pdf_page_size_pt(pdf_path: Path, page_num: int) -> tuple[float, float]:
    """Возвращает размер страницы (width_pt, height_pt) через pdfinfo или fitz."""
    if shutil.which("pdfinfo"):
        res = subprocess.run(
            ["pdfinfo", "-f", str(page_num), "-l", str(page_num), str(pdf_path)],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        if res.returncode == 0:
            m = PAGE_SIZE_RE.search(res.stdout)
            if m:
                return float(m.group(1)), float(m.group(2))
    try:
        import fitz

        with fitz.open(str(pdf_path)) as doc:
            r = doc[page_num - 1].rect
            return float(r.width), float(r.height)
    except ImportError as exc:
        raise RuntimeError(
            f"Не удалось определить размер стр. {page_num} PDF для --clip/--band: {pdf_path}"
        ) from exc
    raise RuntimeError(
        f"Не удалось распарсить Page size для стр. {page_num} PDF: {pdf_path}"
    )


def resolve_pdf_path(pdf_path: Path) -> Path:
    if pdf_path.exists():
        return pdf_path
    if not pdf_path.is_absolute():
        cwd = Path.cwd()
        if cwd.parent.name == ".worktrees":
            fallback = cwd.parent.parent / pdf_path
            if fallback.exists():
                return fallback
    return pdf_path


def parse_page_spec(spec: str, total_pages: int | None = None) -> list[int]:
    """Разбирает спецификацию страниц вида '12,46,50' или '12-14,50' (поддерживает '-' и '–')."""
    if not spec or not spec.strip():
        raise ValueError("Параметр --pages не может быть пустым.")
    pages: set[int] = set()
    for raw_part in spec.split(","):
        part = raw_part.strip()
        if not part:
            raise ValueError(f"Пустой элемент в списке страниц: {spec!r}")
        match = RANGE_PART_RE.match(part)
        if not match:
            raise ValueError(f"Некорректный формат страницы или диапазона: {part!r}")
        start = int(match.group(1))
        end = int(match.group(2)) if match.group(2) is not None else start
        if start < 1 or end < 1:
            raise ValueError(f"Номера страниц должны быть >= 1: {part!r}")
        if end < start:
            raise ValueError(f"Начало диапазона больше конца: {part!r}")
        pages.update(range(start, end + 1))

    result = sorted(pages)
    if total_pages is not None:
        invalid = [p for p in result if p > total_pages]
        if invalid:
            raise ValueError(
                f"Страница(ы) {invalid} превышают общее число страниц PDF ({total_pages})."
            )
    return result


def get_total_pages(pdf_path: Path) -> int:
    """Определяет число страниц через pdfinfo, pypdf или PyMuPDF."""
    if shutil.which("pdfinfo"):
        res = subprocess.run(
            ["pdfinfo", str(pdf_path)],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        if res.returncode == 0:
            for line in res.stdout.splitlines():
                if line.startswith("Pages:"):
                    return int(line.split(":", 1)[1].strip())

    try:
        from pypdf import PdfReader

        return len(PdfReader(str(pdf_path)).pages)
    except ImportError:
        pass

    try:
        import fitz

        with fitz.open(str(pdf_path)) as doc:
            return len(doc)
    except ImportError:
        pass

    raise RuntimeError(
        "Не удалось определить число страниц PDF: нет pdfinfo, pypdf или pymupdf (fitz)."
    )


def _extract_page_lines(page: object) -> list[dict[str, object]]:
    """Извлекает горизонтальные строки страницы с размерами шрифта и bbox блоков (fitz.Page)."""
    w = float(page.rect.width)
    items: list[dict[str, object]] = []
    for block in page.get_text("dict").get("blocks", []):
        if block.get("type") != 0:
            continue
        block_bbox = tuple(float(v) for v in block["bbox"])
        for ln in block.get("lines", []):
            dx, _ = ln.get("dir", (1.0, 0.0))
            if abs(float(dx)) < 0.8:
                continue
            bb = tuple(float(v) for v in ln["bbox"])
            if bb[2] < 18.0 or bb[0] > w - 25.0:
                continue
            spans = ln.get("spans", [])
            raw_text = "".join(str(sp.get("text", "")) for sp in spans)
            norm = WS_NORM_RE.sub(" ", raw_text).strip()
            if not norm:
                continue
            max_size = max((float(sp.get("size", 0.0)) for sp in spans), default=0.0)
            items.append(
                {
                    "bbox": bb,
                    "text": raw_text,
                    "norm": norm,
                    "size": max_size,
                    "block_bbox": block_bbox,
                }
            )
    return items


def _detect_gutter_in_lines(lines: list[dict[str, object]], page_w: float) -> float | None:
    lo = int(page_w * 0.38)
    hi = int(page_w * 0.62)
    if hi <= lo + 10:
        return None
    left_count = sum(
        1 for ln in lines if ln["bbox"][2] < page_w * 0.52 and (ln["bbox"][2] - ln["bbox"][0]) >= 60.0
    )
    right_count = sum(
        1 for ln in lines if ln["bbox"][0] > page_w * 0.48 and (ln["bbox"][2] - ln["bbox"][0]) >= 60.0
    )
    if left_count < 3 or right_count < 3:
        return None
    cov = [0] * (hi - lo + 1)
    for ln in lines:
        x0, _, x1, _ = ln["bbox"]
        if x1 - x0 < 50.0:
            continue
        a = max(lo, int(x0))
        b = min(hi, int(x1))
        for x in range(a, b + 1):
            cov[x - lo] += 1
    min_c = min(cov)
    if min_c > 3:
        return None
    best_start, best_len = -1, 0
    cur_start, cur_len = -1, 0
    for i, c in enumerate(cov):
        if c <= min_c:
            if cur_len == 0:
                cur_start = i
            cur_len += 1
            if cur_len > best_len:
                best_start, best_len = cur_start, cur_len
        else:
            cur_len = 0
    if best_len < 8:
        return None
    return float(lo + best_start + best_len / 2.0)


def _detect_page_gutter_pt(
    lines: list[dict[str, object]],
    page_w: float,
    target_y: float | None = None,
) -> float | None:
    if target_y is not None:
        band = [ln for ln in lines if abs((ln["bbox"][1] + ln["bbox"][3]) / 2.0 - target_y) <= 220.0]
        if len(band) >= 8:
            g_band = _detect_gutter_in_lines(band, page_w)
            if g_band is not None:
                return g_band
    return _detect_gutter_in_lines(lines, page_w)


def _page_text_bounds(lines: list[dict[str, object]], page_w: float) -> tuple[float, float]:
    body = [
        ln for ln in lines
        if 20.0 <= ln["bbox"][0] and ln["bbox"][2] <= page_w - 15.0 and (ln["bbox"][2] - ln["bbox"][0]) >= 40.0
    ]
    if not body:
        return 0.0, page_w
    lefts = sorted(float(ln["bbox"][0]) for ln in body)
    rights = sorted(float(ln["bbox"][2]) for ln in body)
    return lefts[max(0, int(0.02 * len(lefts)))], rights[min(len(rights) - 1, int(0.98 * len(rights)))]


def _column_span(
    anchor_x0: float,
    anchor_x1: float,
    page_w: float,
    p_left: float,
    p_right: float,
    gutter: float | None,
    force_full: bool = False,
) -> tuple[float, float, float]:
    """Возвращает (x0, x1, right_edge) области кропа с учётом колонок."""
    if gutter is not None and not force_full:
        if anchor_x1 <= gutter + 12.0:
            return max(0.0, p_left - 16.0), min(page_w, gutter + 4.0), gutter
        if anchor_x0 >= gutter - 8.0:
            return max(0.0, gutter - 4.0), min(page_w, p_right + 16.0), p_right
    return max(0.0, p_left - 16.0), min(page_w, p_right + 16.0), p_right


def _build_eq_regex(label: str) -> re.Pattern[str]:
    clean = label.strip()
    if len(clean) >= 2 and clean[0] in "([{" and clean[-1] in ")]}":
        clean = clean[1:-1].strip()
    if not clean:
        raise ValueError("Пустое значение --eq.")
    esc = re.sub(r"\\\.|:", r"[.:]", re.escape(clean))
    op = "[" + re.escape(EQ_OPEN_CHARS) + "]"
    cl = "[" + re.escape(EQ_CLOSE_CHARS) + "]"
    return re.compile(rf"(?:^|[\s:;,.])((?:{op}\s*{esc}\s*{cl})|(?:Eq\.?\s*{esc}))\s*$", re.IGNORECASE)


def find_eq_rect_pt(
    page: object,
    label: str,
    pad_pt: float = DEFAULT_PAD_PT,
) -> tuple[float, float, float, float] | None:
    """Находит bbox формулы по номеру с учётом колонок и CMap/XPP-скобок."""
    w, h = float(page.rect.width), float(page.rect.height)
    lines = _extract_page_lines(page)
    p_left, p_right = _page_text_bounds(lines, w)
    rx = _build_eq_regex(label)
    cands: list[tuple[int, float, tuple[float, float, float, float]]] = []
    for ln in lines:
        raw_t = str(ln["norm"])
        m = rx.search(raw_t)
        if not m:
            continue
        x0, y0, x1, y1 = ln["bbox"]
        gutter = _detect_page_gutter_pt(lines, w, target_y=(y0 + y1) / 2.0)
        col_x0, col_x1, col_r_edge = _column_span(x0, x1, w, p_left, p_right, gutter)
        dist_r = abs(col_r_edge - x1)
        if dist_r > MAX_EQ_RIGHT_DIST_PT:
            continue
        is_standalone = m.group(1).strip() == raw_t
        rect = (col_x0, max(0.0, y0 - pad_pt), col_x1, min(h, y1 + pad_pt))
        cands.append((0 if is_standalone else 1, dist_r, rect))
    if not cands:
        return None
    cands.sort(key=lambda item: (item[0], item[1]))
    return cands[0][2]


def find_table_rect_pt(page: object, label: str) -> tuple[float, float, float, float] | None:
    """Находит bbox таблицы по заголовку TABLE/Table <label> (с учётом колонок и горизонтальных линий)."""
    clean = label.strip()
    if not clean:
        raise ValueError("Пустое значение --table.")
    w, h = float(page.rect.width), float(page.rect.height)
    lines = _extract_page_lines(page)
    p_left, p_right = _page_text_bounds(lines, w)
    rx = re.compile(rf"^\s*TABLE\s+{re.escape(clean)}(?=\s*[.:\-\u2013]|\s|$)", re.IGNORECASE)
    cap: dict[str, object] | None = None
    for ln in lines:
        m = rx.match(str(ln["norm"]))
        if not m:
            continue
        rest = str(ln["norm"])[m.end():].lstrip(" .:-\u2013")
        if PROSE_AFTER_FIG_TAB_RE.match(rest):
            continue
        cap = ln
        break
    if cap is None:
        return None
    cx0, cy0, cx1, cy1 = cap["bbox"]
    gutter = _detect_page_gutter_pt(lines, w, target_y=(cy0 + cy1) / 2.0)
    drawings = page.get_drawings()
    horiz_rules = [
        d["rect"] for d in drawings if float(d["rect"].height) < 3.0 and float(d["rect"].width) > 80.0
    ]
    is_full = True
    if gutter is not None:
        crosses_cap = cx0 < gutter - 10.0 and cx1 > gutter + 10.0
        crosses_rule = any(
            cy0 - 5.0 <= float(r.y0) <= cy1 + 60.0 and float(r.x0) < gutter - 10.0 and float(r.x1) > gutter + 10.0
            for r in horiz_rules
        )
        is_full = crosses_cap or crosses_rule
    x0, x1, _ = _column_span(cx0, cx1, w, p_left, p_right, gutter, force_full=is_full)
    # Классический стиль JFM/CUP: подпись TABLE расположена ПОД таблицей
    lines_below = [
        ln for ln in lines
        if cy1 + 4.0 <= float(ln["bbox"][1]) <= cy1 + 120.0
        and ln["bbox"][2] > x0 + 10.0 and ln["bbox"][0] < x1 - 10.0
    ]
    if len(lines_below) < 2:
        above_lines = sorted(
            (
                ln for ln in lines
                if float(ln["bbox"][3]) <= cy0 + 4.0
                and float(ln["bbox"][1]) >= max(0.0, cy0 - 320.0)
                and ln["bbox"][2] > x0 + 10.0 and ln["bbox"][0] < x1 - 10.0
            ),
            key=lambda item: float(item["bbox"][1]),
            reverse=True,
        )
        has_above_data = sum(
            1 for ln in above_lines if re.search(r"\d", str(ln["norm"]))
        ) >= 4
        if has_above_data:
            top_y = max(0.0, cy0 - TABLE_FALLBACK_HEIGHT_FRAC * h)
            # Останавливаемся под ближайшим плотным абзацем прозы, предыдущей подписью или колонтитулом
            for ln in above_lines:
                ly0, ly1 = float(ln["bbox"][1]), float(ln["bbox"][3])
                if ly0 < 45.0 or STOP_HEADING_RE.match(str(ln["norm"])):
                    top_y = ly1 + 6.0
                    break
            for block in sorted(
                page.get_text("dict").get("blocks", []),
                key=lambda b: float(b["bbox"][3]),
                reverse=True,
            ):
                if block.get("type") != 0:
                    continue
                bx0, by0, bx1, by1 = (float(v) for v in block["bbox"])
                if by1 >= cy0 - 4.0 or by1 <= top_y:
                    continue
                if bx1 < x0 + 10.0 or bx0 > x1 - 10.0:
                    continue
                b_lines = block.get("lines", [])
                b_text = WS_NORM_RE.sub(
                    " ",
                    " ".join("".join(str(sp.get("text", "")) for sp in ln.get("spans", [])) for ln in b_lines),
                ).strip()
                # Абзац прозы: много слов, мало цифр и не короткие числовые столбцы
                words = b_text.split()
                digit_words = sum(1 for tok in words if re.search(r"\d", tok))
                if (
                    len(words) >= 22
                    and (by1 - by0) >= 30.0
                    and (digit_words / max(1, len(words))) < 0.25
                ):
                    top_y = max(top_y, by1 + 4.0)
                    break
            return (x0, max(0.0, top_y), x1, min(h, cy1 + 10.0))

    y0 = max(0.0, cy0 - 10.0)
    y_stop = min(h, y0 + TABLE_FALLBACK_HEIGHT_FRAC * h)
    y_stop_explicit = False
    # 1. Остановка перед следующим заголовком/подписью
    for ln in sorted(lines, key=lambda item: item["bbox"][1]):
        ly0 = float(ln["bbox"][1])
        if ly0 <= cy1 + 10.0:
            continue
        if ly0 > y_stop:
            break
        if ln["bbox"][2] < x0 + 10.0 or ln["bbox"][0] > x1 - 10.0:
            continue
        if STOP_HEADING_RE.match(str(ln["norm"])):
            y_stop = ly0 - 6.0
            y_stop_explicit = True
            break
    # 2. Уточнение нижней границы по последней линии таблицы перед широким абзацем прозы (D5)
    body_sizes = sorted(float(ln["size"]) for ln in lines if len(str(ln["norm"])) >= 40 and float(ln["size"]) > 0.0)
    body_font = body_sizes[len(body_sizes) // 2] if body_sizes else 0.0
    span_rules = sorted(
        float(r.y1) for r in horiz_rules
        if cy1 + 25.0 <= float(r.y0) <= y_stop and float(r.x1) > x0 + 10.0 and float(r.x0) < x1 - 10.0
    )
    if span_rules:
        # Ищем первый крупный абзац обычного текста ниже хотя бы одной линии таблицы
        prose_y0: float | None = None
        for block in sorted(page.get_text("dict").get("blocks", []), key=lambda b: float(b["bbox"][1])):
            if block.get("type") != 0:
                continue
            bx0, by0, bx1, by1 = (float(v) for v in block["bbox"])
            if by0 <= span_rules[0] + 2.0 or by0 >= y_stop:
                continue
            if bx1 < x0 + 10.0 or bx0 > x1 - 10.0:
                continue
            b_lines = block.get("lines", [])
            b_text = " ".join(
                "".join(str(sp.get("text", "")) for sp in ln.get("spans", [])) for ln in b_lines
            )
            b_norm = WS_NORM_RE.sub(" ", b_text).strip()
            b_size = max(
                (float(sp.get("size", 0.0)) for ln in b_lines for sp in ln.get("spans", [])),
                default=0.0,
            )
            # Сноски таблицы имеют меньший шрифт, чем основной текст – их сохраняем
            is_footnote = body_font > 0.0 and b_size > 0.0 and b_size < body_font - 0.5
            if not is_footnote and (by1 - by0) >= 40.0 and len(b_norm) >= 180 and "\u00b1" not in b_norm:
                prose_y0 = by0
                break
        if prose_y0 is not None:
            rules_before_prose = [ry for ry in span_rules if ry <= prose_y0 + 2.0]
            if rules_before_prose:
                y_stop = min(y_stop, max(rules_before_prose[-1] + 10.0, prose_y0 - 6.0))
                y_stop_explicit = True
    y1 = max(min(h, cy1 + 24.0), y_stop) if y_stop_explicit else max(min(h, cy1 + 80.0), y_stop)
    return (x0, y0, x1, min(h, y1))


def find_fig_rect_pt(page: object, label: str) -> tuple[float, float, float, float] | None:
    """Находит bbox рисунка и подписи (рисунок над подписью FIG./Fig./Figure <label>)."""
    clean = label.strip()
    if not clean:
        raise ValueError("Пустое значение --fig.")
    w, h = float(page.rect.width), float(page.rect.height)
    lines = _extract_page_lines(page)
    p_left, p_right = _page_text_bounds(lines, w)
    rx = re.compile(
        rf"^\s*(?:FIGURE|FIG\.?|Fig(?:ure)?\.?)\s+{re.escape(clean)}(?=\s*[.:\-\u2013(]|\s|$)",
        re.IGNORECASE,
    )
    cap: dict[str, object] | None = None
    for ln in lines:
        m = rx.match(str(ln["norm"]))
        if not m:
            continue
        rest = str(ln["norm"])[m.end():].lstrip(" .:-\u2013")
        if PROSE_AFTER_FIG_TAB_RE.match(rest):
            continue
        cap = ln
        break
    if cap is None:
        return None
    cbx0, cby0, cbx1, cby1 = cap["block_bbox"]
    cap_y0 = float(cap["bbox"][1])
    if cby1 - cby0 > 160.0:
        cby1 = min(cby1, float(cap["bbox"][3]) + 90.0)
    gutter = _detect_page_gutter_pt(lines, w, target_y=cap_y0)
    imgs = [
        tuple(float(v) for v in img["bbox"])
        for img in page.get_image_info()
        if (float(img["bbox"][2]) - float(img["bbox"][0])) >= 15.0
        and (float(img["bbox"][3]) - float(img["bbox"][1])) >= 15.0
        and (float(img["bbox"][3]) - float(img["bbox"][1])) < 0.9 * h
        and float(img["bbox"][3]) <= cap_y0 + 10.0
        and float(img["bbox"][3]) >= cap_y0 - 420.0
    ]
    is_full = True
    if gutter is not None:
        crosses_cap = cbx0 < gutter - 10.0 and cbx1 > gutter + 10.0
        crosses_img = any(bb[0] < gutter - 10.0 and bb[2] > gutter + 10.0 for bb in imgs)
        is_full = crosses_cap or crosses_img
    x0, x1, _ = _column_span(float(cap["bbox"][0]), float(cap["bbox"][2]), w, p_left, p_right, gutter, force_full=is_full)
    stop_y = 0.0
    for ln in lines:
        if float(ln["bbox"][3]) >= cap_y0 - 8.0:
            continue
        if ln["bbox"][2] < x0 + 10.0 or ln["bbox"][0] > x1 - 10.0:
            continue
        if float(ln["bbox"][1]) < 45.0 or STOP_HEADING_RE.match(str(ln["norm"])):
            stop_y = max(stop_y, float(ln["bbox"][3]) + 4.0)
    vis_y0: float | None = None
    col_imgs = [bb for bb in imgs if bb[2] > x0 + 10.0 and bb[0] < x1 - 10.0 and bb[1] >= stop_y - 10.0]
    if col_imgs:
        vis_y0 = min(bb[1] for bb in col_imgs)
    else:
        ds = [
            d["rect"] for d in page.get_drawings()
            if float(d["rect"].y1) <= cap_y0 + 5.0
            and float(d["rect"].y0) >= stop_y - 5.0
            and float(d["rect"].x1) > x0 + 10.0
            and float(d["rect"].x0) < x1 - 10.0
            and float(d["rect"].height) < 0.75 * h
        ]
        if ds:
            vis_y0 = min(float(r.y0) for r in ds)
    if vis_y0 is not None:
        y0 = max(stop_y, vis_y0 - 12.0)
    else:
        y0 = max(stop_y, cap_y0 - FIG_FALLBACK_HEIGHT_FRAC * h)
    return (x0, y0, x1, min(h, cby1 + 8.0))


def find_anchor_rect_pt(
    page: object,
    anchor_kind: str,
    anchor_label: str,
    pad_pt: float = DEFAULT_PAD_PT,
) -> tuple[float, float, float, float] | None:
    if anchor_kind == "eq":
        return find_eq_rect_pt(page, anchor_label, pad_pt=pad_pt)
    if anchor_kind == "table":
        return find_table_rect_pt(page, anchor_label)
    if anchor_kind == "fig":
        return find_fig_rect_pt(page, anchor_label)
    raise ValueError(f"Неизвестный тип якоря: {anchor_kind!r}")


def _rect_pt_to_norm(
    rect_pt: tuple[float, float, float, float],
    page_w: float,
    page_h: float,
) -> tuple[float, float, float, float]:
    if page_w <= 0.0 or page_h <= 0.0:
        raise ValueError(f"Некорректный размер страницы PDF: {page_w}x{page_h}")
    x0 = max(0.0, min(1.0, rect_pt[0] / page_w))
    y0 = max(0.0, min(1.0, rect_pt[1] / page_h))
    x1 = max(0.0, min(1.0, rect_pt[2] / page_w))
    y1 = max(0.0, min(1.0, rect_pt[3] / page_h))
    if not (x0 < x1 and y0 < y1):
        raise ValueError(f"Вырожденный bbox кропа после нормализации: {rect_pt!r}")
    return (x0, y0, x1, y1)


def render_with_pdftoppm(
    pdf_path: Path,
    pages: list[int],
    out_dir: Path,
    dpi: int,
    width: int,
    grayscale: bool = True,
    clip: tuple[float, float, float, float] | None = None,
) -> list[Path]:
    outputs: list[Path] = []
    for page_num in pages:
        prefix = out_dir / f"page_{page_num:0{width}d}"
        out_file = prefix.with_suffix(".png")
        cmd = ["pdftoppm", "-png"]
        if grayscale:
            cmd.append("-gray")
        cmd.extend(["-r", str(dpi), "-f", str(page_num), "-l", str(page_num)])
        if clip is not None:
            w_pt, h_pt = get_pdf_page_size_pt(pdf_path, page_num)
            px_w = max(1, round(w_pt * dpi / 72.0))
            px_h = max(1, round(h_pt * dpi / 72.0))
            x0, y0, x1, y1 = clip
            cx = int(round(x0 * px_w))
            cy = int(round(y0 * px_h))
            cw = max(1, int(round((x1 - x0) * px_w)))
            ch = max(1, int(round((y1 - y0) * px_h)))
            cmd.extend(["-x", str(cx), "-y", str(cy), "-W", str(cw), "-H", str(ch)])
        cmd.extend(["-singlefile", str(pdf_path), str(prefix)])
        res = subprocess.run(
            cmd, capture_output=True, text=True, encoding="utf-8", errors="replace"
        )
        if res.returncode != 0:
            raise RuntimeError(
                f"Ошибка pdftoppm на странице {page_num}: {res.stderr.strip()}"
            )
        if not out_file.is_file() or out_file.stat().st_size == 0:
            raise RuntimeError(
                f"pdftoppm не создал непустой PNG для страницы {page_num}: {out_file}"
            )
        outputs.append(out_file)
    return outputs


def render_with_pymupdf(
    pdf_path: Path,
    pages: list[int],
    out_dir: Path,
    dpi: int,
    width: int,
    grayscale: bool = True,
    clip: tuple[float, float, float, float] | None = None,
    clips_by_page: dict[int, tuple[float, float, float, float]] | None = None,
) -> list[Path]:
    import fitz

    outputs: list[Path] = []
    zoom = dpi / 72.0
    matrix = fitz.Matrix(zoom, zoom)
    colorspace = fitz.csGRAY if grayscale else fitz.csRGB
    with fitz.open(str(pdf_path)) as doc:
        for page_num in pages:
            page = doc[page_num - 1]
            page_clip = clips_by_page.get(page_num, clip) if clips_by_page is not None else clip
            clip_rect = None
            if page_clip is not None:
                r = page.rect
                x0, y0, x1, y1 = page_clip
                clip_rect = fitz.Rect(
                    r.x0 + x0 * r.width,
                    r.y0 + y0 * r.height,
                    r.x0 + x1 * r.width,
                    r.y0 + y1 * r.height,
                )
            out_file = out_dir / f"page_{page_num:0{width}d}.png"
            pix = page.get_pixmap(matrix=matrix, clip=clip_rect, colorspace=colorspace, alpha=False)
            pix.save(str(out_file))
            if not out_file.is_file() or out_file.stat().st_size == 0:
                raise RuntimeError(
                    f"PyMuPDF не создал непустой PNG для страницы {page_num}: {out_file}"
                )
            outputs.append(out_file)
    return outputs


def _resolve_anchor_spec(
    eq: str | None,
    table: str | None,
    fig: str | None,
    clip: tuple[float, float, float, float] | None,
    band: str | None,
) -> tuple[str, str] | None:
    specified = [
        name for name, val in (
            ("--clip", clip),
            ("--band", band),
            ("--eq", eq),
            ("--table", table),
            ("--fig", fig),
        )
        if val is not None
    ]
    if len(specified) > 1:
        raise ValueError(
            f"Параметры {', '.join(specified)} взаимоисключающие; укажите только один."
        )
    if eq is not None:
        return ("eq", eq)
    if table is not None:
        return ("table", table)
    if fig is not None:
        return ("fig", fig)
    return None


def render_pdf_pages(
    pdf_path: Path,
    pages_spec: str,
    out_dir: Path | None = None,
    dpi: int = DEFAULT_DPI,
    backend: str = "auto",
    grayscale: bool = True,
    clip: tuple[float, float, float, float] | None = None,
    band: str | None = None,
    eq: str | None = None,
    table: str | None = None,
    fig: str | None = None,
    pad_pt: float = DEFAULT_PAD_PT,
    strict_anchor: bool = False,
) -> tuple[str, list[Path]]:
    if not (MIN_DPI <= dpi <= MAX_DPI):
        raise ValueError(f"Значение --dpi ({dpi}) должно быть в диапазоне [{MIN_DPI}, {MAX_DPI}].")
    if not math.isfinite(pad_pt) or pad_pt < 0.0:
        raise ValueError(f"Значение --pad-pt ({pad_pt}) должно быть конечным числом >= 0.")
    anchor_spec = _resolve_anchor_spec(eq=eq, table=table, fig=fig, clip=clip, band=band)
    effective_clip = clip
    if band is not None:
        if band not in BAND_PRESETS:
            raise ValueError(f"Неизвестный --band: {band!r}. Допустимые: {sorted(BAND_PRESETS)}.")
        effective_clip = BAND_PRESETS[band]
    if effective_clip is not None:
        x0, y0, x1, y1 = effective_clip
        if not (all(math.isfinite(v) for v in effective_clip) and 0.0 <= x0 < x1 <= 1.0 and 0.0 <= y0 < y1 <= 1.0):
            raise ValueError(f"Некорректный --clip: {effective_clip!r}")

    has_fitz = False
    try:
        import fitz  # noqa: F401

        has_fitz = True
    except ImportError:
        pass
    has_pdftoppm = bool(shutil.which("pdftoppm"))

    if anchor_spec is not None:
        if backend == "pdftoppm":
            raise ValueError(
                "Семантический кроп (--eq/--table/--fig) требует бэкенд pymupdf (fitz), а не pdftoppm."
            )
        if not has_fitz:
            raise RuntimeError(
                "Семантический кроп (--eq/--table/--fig) требует библиотеку PyMuPDF (fitz)."
            )

    resolved_pdf = resolve_pdf_path(pdf_path)
    if not resolved_pdf.is_file():
        raise FileNotFoundError(f"PDF-файл не найден: {pdf_path}")

    total_pages = get_total_pages(resolved_pdf)
    pages = parse_page_spec(pages_spec, total_pages=total_pages)
    target_dir = out_dir if out_dir is not None else (Path("_work") / "pdf_pages" / resolved_pdf.stem)
    width = max(3, len(str(total_pages)))

    selected_backend: str | None = None
    if anchor_spec is not None:
        selected_backend = "pymupdf"
    elif backend == "pdftoppm":
        if not has_pdftoppm:
            raise RuntimeError("Утилита pdftoppm (Poppler) не найдена в PATH.")
        selected_backend = "pdftoppm"
    elif backend == "pymupdf":
        if not has_fitz:
            raise RuntimeError("Библиотека PyMuPDF (fitz) не установлена.")
        selected_backend = "pymupdf"
    elif backend == "auto":
        # Для true 1-channel grayscale PNG на Windows MiKTeX предпочитаем pymupdf (pdftoppm -png -gray пишет RGB).
        if grayscale and has_fitz:
            selected_backend = "pymupdf"
        elif has_pdftoppm:
            selected_backend = "pdftoppm"
        elif has_fitz:
            selected_backend = "pymupdf"
    else:
        raise ValueError(f"Неизвестный backend: {backend!r}")

    if selected_backend is None:
        raise RuntimeError(
            "Не найдены ни утилита pdftoppm (Poppler), ни Python-библиотека pymupdf (fitz)."
        )

    clips_by_page: dict[int, tuple[float, float, float, float]] | None = None
    if anchor_spec is not None:
        import fitz

        anchor_kind, anchor_label = anchor_spec
        clips_by_page = {}
        with fitz.open(str(resolved_pdf)) as doc:
            for page_num in pages:
                page = doc[page_num - 1]
                rect_pt = find_anchor_rect_pt(page, anchor_kind, anchor_label, pad_pt=pad_pt)
                if rect_pt is None:
                    msg = f"[WARN] anchor not found: {anchor_kind}={anchor_label} on page {page_num}"
                    if strict_anchor:
                        raise AnchorNotFoundError(msg)
                    print(f"{msg} (fallback: full page)", file=sys.stderr)
                else:
                    clips_by_page[page_num] = _rect_pt_to_norm(
                        rect_pt, float(page.rect.width), float(page.rect.height)
                    )

    target_dir.mkdir(parents=True, exist_ok=True)
    if selected_backend == "pdftoppm":
        rendered = render_with_pdftoppm(
            resolved_pdf, pages, target_dir, dpi, width, grayscale=grayscale, clip=effective_clip
        )
    else:
        rendered = render_with_pymupdf(
            resolved_pdf,
            pages,
            target_dir,
            dpi,
            width,
            grayscale=grayscale,
            clip=effective_clip,
            clips_by_page=clips_by_page,
        )
    return selected_backend, rendered


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Точечный рендер выбранных страниц PDF в PNG (_work/pdf_pages/)."
    )
    parser.add_argument("--pdf", required=True, type=Path, help="Путь к PDF-файлу")
    parser.add_argument(
        "--pages",
        required=True,
        type=str,
        help="Список страниц или диапазонов, например: '12,46' или '12-14,50'",
    )
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=None,
        help="Выходной каталог PNG (по умолчанию: _work/pdf_pages/<stem>)",
    )
    parser.add_argument(
        "--dpi",
        type=int,
        default=DEFAULT_DPI,
        help=f"Разрешение рендера ({MIN_DPI}–{MAX_DPI}, по умолчанию {DEFAULT_DPI})",
    )
    parser.add_argument(
        "--backend",
        choices=["auto", "pdftoppm", "pymupdf"],
        default="auto",
        help="Бэкенд рендера (по умолчанию auto: pymupdf при grayscale для истинного 1-канального PNG, иначе pdftoppm)",
    )
    parser.add_argument(
        "--color",
        action="store_true",
        help="Рендерить в цветном RGB (по умолчанию включён экономичный grayscale)",
    )
    parser.add_argument(
        "--clip",
        type=str,
        default=None,
        help="Нормализованный кроп 'x0,y0,x1,y1' в [0.0, 1.0] (взаимоисключающе с --band/--eq/--table/--fig)",
    )
    parser.add_argument(
        "--band",
        choices=list(BAND_PRESETS),
        default=None,
        help="Готовая горизонтальная полоса страницы с перекрытием ~10%% (взаимоисключающе с --clip/--eq/--table/--fig)",
    )
    parser.add_argument(
        "--eq",
        type=str,
        default=None,
        help="Семантический автокроп формулы по номеру (напр. '9', 'A1', '6.14', '6:14')",
    )
    parser.add_argument(
        "--table",
        type=str,
        default=None,
        help="Семантический автокроп таблицы по номеру (напр. '1', 'II')",
    )
    parser.add_argument(
        "--fig",
        type=str,
        default=None,
        help="Семантический автокроп рисунка с подписью по номеру (напр. '3', '6', '11')",
    )
    parser.add_argument(
        "--pad-pt",
        type=float,
        default=DEFAULT_PAD_PT,
        help=f"Вертикальный запас вверх и вниз в пунктах для --eq (по умолчанию {DEFAULT_PAD_PT:.0f})",
    )
    parser.add_argument(
        "--strict-anchor",
        action="store_true",
        help="Завершаться с кодом 2, если якорь --eq/--table/--fig не найден на странице",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    clip_tuple = parse_clip_spec(args.clip) if args.clip is not None else None
    grayscale = not args.color
    try:
        used_backend, rendered = render_pdf_pages(
            pdf_path=args.pdf,
            pages_spec=args.pages,
            out_dir=args.out_dir,
            dpi=args.dpi,
            backend=args.backend,
            grayscale=grayscale,
            clip=clip_tuple,
            band=args.band,
            eq=args.eq,
            table=args.table,
            fig=args.fig,
            pad_pt=args.pad_pt,
            strict_anchor=args.strict_anchor,
        )
    except AnchorNotFoundError as exc:
        print(str(exc), file=sys.stderr)
        return 2
    mode_label = "gray" if grayscale else "color"
    if args.band:
        crop_label = f", band={args.band}"
    elif args.clip:
        crop_label = f", clip={args.clip}"
    elif args.eq is not None:
        crop_label = f", eq={args.eq}"
    elif args.table is not None:
        crop_label = f", table={args.table}"
    elif args.fig is not None:
        crop_label = f", fig={args.fig}"
    else:
        crop_label = ""
    print(
        f"OK: отрендерено {len(rendered)} стр. (backend: {used_backend}, dpi: {args.dpi}, mode: {mode_label}{crop_label}):"
    )
    for out_file in rendered:
        print(f"  {out_file.as_posix()} ({out_file.stat().st_size} байт)")
    print(
        'Напоминание: открывайте PNG через read_file с ImageOptions: {"MediaResolution": "medium"}, '
        "формулы сканов кешируйте в ocr_equations.md, временные PNG в _work/pdf_pages/ удаляйте после сверки."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
