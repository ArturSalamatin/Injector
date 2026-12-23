"""Скрипт автоматического извлечения текста и метаданных из PDF-первоисточников."""
import argparse
import re
import shutil
import subprocess
import sys
from datetime import date
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")


GUTTER_GAP_RE = re.compile(r"(?<=\S) {3,}(?=\S)")
TWO_COL_RATIO_THRESHOLD = 0.30
LONG_DOC_PAGE_THRESHOLD = 20
PAGE_NUM_TOKEN_RE = re.compile(r"(?:^|(?<=\s))(\d{1,5})(?=\s|$)")
PAGE_NUM_SKIP_PREFIX_RE = re.compile(
    r"(?:vol\.?|no\.?|pp\.?|p\.?|fig\.?|figs\.?|table|eq\.?|eqs\.?|sec\.?|secs\.?|section|chapter|ch\.?|copyright|©|issn|isbn|doi:?|art\.?)\s*$",
    re.IGNORECASE,
)
RANGE_BEFORE_RE = re.compile(r"[\u2013\u2014\-]\s*$")
RANGE_AFTER_RE = re.compile(r"^\s*[\u2013\u2014\-]\s*\d")
CJK_BRACKET_CHARS = frozenset({"\u5171", "\u5172"})


def format_page_ranges(pages: list[int]) -> str:
    """Сжимает отсортированный список страниц в компактные диапазоны (напр. '1-3, 5, 7-8')."""
    if not pages:
        return "none"
    sorted_pages = sorted(set(pages))
    ranges: list[str] = []
    start = prev = sorted_pages[0]
    for p in sorted_pages[1:]:
        if p == prev + 1:
            prev = p
            continue
        ranges.append(f"{start}-{prev}" if start != prev else str(start))
        start = prev = p
    ranges.append(f"{start}-{prev}" if start != prev else str(start))
    return ", ".join(ranges)


def _max_consecutive_streak(nums: set[int]) -> int:
    if not nums:
        return 0
    ordered = sorted(nums)
    best = cur = 1
    for prev, curr in zip(ordered, ordered[1:]):
        if curr == prev + 1:
            cur += 1
            if cur > best:
                best = cur
        else:
            cur = 1
    return best


def detect_page_offset(pages_data: list[tuple[int, str]], max_sample_pages: int = 3) -> int:
    """Определяет сдвиг журнальной пагинации (journal_page = pdf_page + offset).

    Проверяет верхние 3 и нижние 3 непустые строки первых max_sample_pages страниц.
    Требует совпадения неотрицательного сдвига минимум на 2 последовательных страницах.
    """
    offset_pages: dict[int, set[int]] = {}
    for pdf_page, page_text in pages_data[:max_sample_pages]:
        ne = [ln.strip() for ln in page_text.splitlines() if ln.strip()]
        edge_lines = ne if len(ne) <= 6 else ne[:3] + ne[-3:]
        for line in edge_lines:
            for match in PAGE_NUM_TOKEN_RE.finditer(line):
                prefix = line[: match.start()]
                suffix = line[match.end() :]
                if PAGE_NUM_SKIP_PREFIX_RE.search(prefix):
                    continue
                if RANGE_BEFORE_RE.search(prefix) or RANGE_AFTER_RE.search(suffix):
                    continue
                val = int(match.group(1))
                offset = val - pdf_page
                if val <= 0 or offset < 0:
                    continue
                offset_pages.setdefault(offset, set()).add(pdf_page)

    candidates: list[tuple[int, int, int, int]] = []
    for offset, page_set in offset_pages.items():
        streak = _max_consecutive_streak(page_set)
        if streak >= 2:
            candidates.append((streak, len(page_set), -offset, offset))
    if not candidates:
        return 0
    candidates.sort(reverse=True)
    return candidates[0][3]


def detect_two_column(pages_data: list[tuple[int, str]], is_layout_backend: bool = True) -> str:
    """Определяет двухколоночную вёрстку по доле строк с устойчивым осевым пробельным зазором."""
    if not is_layout_backend:
        return "unknown"
    widths = [
        max((len(ln) for ln in page_text.splitlines() if ln.strip()), default=0)
        for _, page_text in pages_data
    ]
    widths = [w for w in widths if w >= 90]
    if not widths:
        return "false"
    widths_sorted = sorted(widths)
    med_w = widths_sorted[len(widths_sorted) // 2]
    lo = int(med_w * 0.35)
    hi = int(med_w * 0.65)

    col_hits: dict[int, int] = {}
    total_lines = 0
    for _, page_text in pages_data:
        ne = [ln for ln in page_text.splitlines() if ln.strip()]
        if len(ne) < 10:
            continue
        for ln in ne:
            total_lines += 1
            for match in GUTTER_GAP_RE.finditer(ln):
                start = max(lo, match.start() + 1)
                end = min(hi + 1, match.end())
                for x in range(start, end):
                    col_hits[x] = col_hits.get(x, 0) + 1

    if not col_hits or total_lines == 0:
        return "false"
    best_cnt = max(col_hits.values())
    return "true" if (best_cnt / total_lines) >= TWO_COL_RATIO_THRESHOLD else "false"


def detect_glyph_issues(pages_data: list[tuple[int, str]]) -> tuple[list[int], dict[str, int]]:
    """Подсчитывает подозрительные формульные глифы (Control Pictures, PUA, CJK-скобки) по страницам."""
    totals = {"control_pictures": 0, "pua": 0, "cjk_brackets": 0}
    flagged_pages: list[int] = []
    for page_num, page_text in pages_data:
        cp = pua = cjk = 0
        for ch in page_text:
            code = ord(ch)
            if 0x2400 <= code <= 0x243F:
                cp += 1
            elif 0xE000 <= code <= 0xF8FF:
                pua += 1
            elif ch in CJK_BRACKET_CHARS:
                cjk += 1
        if cp or pua or cjk:
            flagged_pages.append(page_num)
            totals["control_pictures"] += cp
            totals["pua"] += pua
            totals["cjk_brackets"] += cjk
    return flagged_pages, totals


def extract_preserved_ocr_lines(meta_file: Path) -> list[str]:
    """Читает ручные строки ocr_layer: из существующего meta.txt (строго до секции pdfinfo:)."""
    if not meta_file.is_file():
        return []
    preserved: list[str] = []
    seen: set[str] = set()
    for raw_line in meta_file.read_text(encoding="utf-8-sig", errors="replace").splitlines():
        stripped = raw_line.strip()
        if stripped.lower() == "pdfinfo:":
            break
        if stripped.lower().startswith("ocr_layer:") and stripped not in seen:
            seen.add(stripped)
            preserved.append(stripped)
    return preserved


def parse_args():
    parser = argparse.ArgumentParser(description="Извлечение текста и метаданных из PDF.")
    parser.add_argument("--pdf", required=True, type=Path, help="Путь к файлу PDF")
    parser.add_argument("--out-dir", required=True, type=Path, help="Целевой каталог full text")
    parser.add_argument("--start-page", type=int, default=1, help="Начальная страница (по умолчанию 1)")
    parser.add_argument("--end-page", type=int, default=None, help="Конечная страница (по умолчанию последняя)")
    parser.add_argument("--note", type=str, default="", help="Относительный путь к файлу заметки vault")
    return parser.parse_args()


def has_poppler() -> bool:
    return bool(shutil.which("pdfinfo") and shutil.which("pdftotext"))


def extract_with_poppler(pdf_path: Path, start_page: int, end_page: int | None):
    res = subprocess.run(["pdfinfo", str(pdf_path)], capture_output=True, text=True, encoding="utf-8", errors="replace")
    if res.returncode != 0:
        raise RuntimeError(f"Ошибка вызова pdfinfo: {res.stderr}")
    total_pages = 0
    for line in res.stdout.splitlines():
        if line.startswith("Pages:"):
            total_pages = int(line.split(":", 1)[1].strip())
            break
    if total_pages == 0:
        raise ValueError("Не удалось определить количество страниц в PDF.")

    last = min(end_page, total_pages) if end_page is not None else total_pages
    pages = []
    for page in range(start_page, last + 1):
        cmd = ["pdftotext", "-f", str(page), "-l", str(page), "-layout", "-enc", "UTF-8", str(pdf_path), "-"]
        p_res = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if p_res.returncode != 0:
            raise RuntimeError(f"Ошибка извлечения страницы {page}: {p_res.stderr}")
        pages.append((page, p_res.stdout))
    return total_pages, res.stdout, pages, last


def extract_with_python_fallback(pdf_path: Path, start_page: int, end_page: int | None):
    """Резервное извлечение через pypdf -> fitz (PyMuPDF) -> pdfplumber."""
    # 1. pypdf
    try:
        from pypdf import PdfReader
        reader = PdfReader(str(pdf_path))
        total = len(reader.pages)
        last = min(end_page, total) if end_page is not None else total
        pages = [(p, reader.pages[p - 1].extract_text() or "") for p in range(start_page, last + 1)]
        return total, f"backend: pypdf\nPages: {total}", pages, last
    except ImportError:
        pass

    # 2. fitz (PyMuPDF)
    try:
        import fitz
        doc = fitz.open(str(pdf_path))
        total = len(doc)
        last = min(end_page, total) if end_page is not None else total
        pages = [(p, doc[p - 1].get_text() or "") for p in range(start_page, last + 1)]
        return total, f"backend: pymupdf\nPages: {total}", pages, last
    except ImportError:
        pass

    # 3. pdfplumber
    try:
        import pdfplumber
        with pdfplumber.open(str(pdf_path)) as pdf:
            total = len(pdf.pages)
            last = min(end_page, total) if end_page is not None else total
            pages = [(p, pdf.pages[p - 1].extract_text() or "") for p in range(start_page, last + 1)]
        return total, f"backend: pdfplumber\nPages: {total}", pages, last
    except ImportError:
        pass

    raise RuntimeError(
        "Не найдены ни утилиты Poppler/MiKTeX (pdfinfo, pdftotext), ни Python-библиотеки (pypdf, pymupdf, pdfplumber)."
    )


def detect_ocr_warnings(pages_content: list[str], raw_info: str) -> list[str]:
    """Эвристическая проверка качества текстового слоя PDF и пропусков формул."""
    eq_isolated_re = re.compile(r"^\s*\([0-9]+(\.[0-9]+[a-z]?|[a-z])?\)\s*$")
    eq_trail_re = re.compile(r"\(([A-Z]?\d+(?:\.\d+)?[a-z]?)\)\s*$")
    # Исключаем [A-Za-z]\( (срабатывает на u(x), sin(x)) и \x01 (глиф копирайта/акцента Elsevier),
    # чтобы warnings: в meta.txt не вызывал ложные срабатывания is_ocr_meta().
    ocr_noise_re = re.compile(r"(?:[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00\x02-\x08\x0b\x0c\x0e-\x1f])")

    isolated_eq_count = 0
    trail_eq_no_op = 0
    ocr_noise_lines = 0

    for page_str in pages_content:
        for line in page_str.splitlines():
            if eq_isolated_re.match(line):
                isolated_eq_count += 1
            elif eq_trail_re.search(line.rstrip()):
                stripped = line.strip()
                if len(stripped) < 120 and not any(op in stripped for op in ("=", "+", "-", "−")):
                    trail_eq_no_op += 1
            if ocr_noise_re.search(line):
                ocr_noise_lines += 1

    warnings: list[str] = []
    info_low = raw_info.lower()
    if "paper capture" in info_low:
        warnings.append("PDF обработан Adobe Acrobat Paper Capture")
    elif "acrobat capture" in info_low:
        warnings.append("PDF обработан Acrobat Capture (возможны искажения формул в OCR-слое)")
    if isolated_eq_count >= 5:
        warnings.append(
            f"обнаружено изолированных номеров формул: {isolated_eq_count} "
            "(вероятны пропуски выключных уравнений в текстовом слое)"
        )
    if trail_eq_no_op >= 2:
        warnings.append(
            f"обнаружены строки с номерами формул без операторов: {trail_eq_no_op} "
            "(вероятны частично битые inline/выключные формулы)"
        )
    if ocr_noise_lines >= 5:
        warnings.append(
            f"обнаружены строки с OCR-артефактами: {ocr_noise_lines} "
            "(обязательна визуальная сверка по page_image)"
        )
    return warnings


def write_extracted(pdf_path: Path, out_dir: Path, start_page: int, end_page: int, total_pages: int, raw_info: str, pages_data, note_path: str):
    out_dir.mkdir(parents=True, exist_ok=True)
    text_file = out_dir / "text.txt"
    meta_file = out_dir / "meta.txt"

    pages_content = []
    has_text = False
    for page_num, page_text in pages_data:
        if page_text.strip():
            has_text = True
        pages_content.append(f"=== стр. {page_num} ===\n{page_text.rstrip()}\n")

    if not has_text:
        raise RuntimeError("Извлечённый текст пуст. Возможно, PDF является графическим сканом без текстового слоя (OCR).")

    text_file.write_text("\n".join(pages_content), encoding="utf-8")

    warnings = detect_ocr_warnings(pages_content, raw_info)

    is_layout_backend = not raw_info.lstrip().startswith("backend:")
    page_offset = detect_page_offset(pages_data)
    two_column = detect_two_column(pages_data, is_layout_backend=is_layout_backend)
    glyph_pages, glyph_totals = detect_glyph_issues(pages_data)
    glyph_pages_str = format_page_ranges(glyph_pages)
    glyph_summary = (
        f"control_pictures={glyph_totals['control_pictures']}, "
        f"pua={glyph_totals['pua']}, "
        f"cjk_brackets={glyph_totals['cjk_brackets']}"
    )
    long_doc_flag = total_pages > LONG_DOC_PAGE_THRESHOLD
    preserved_ocr_lines = extract_preserved_ocr_lines(meta_file)

    meta_lines = [
        f"source_file: {pdf_path.as_posix()}",
        f"note: {note_path}",
        f"extraction_date: {date.today().isoformat()}",
        f"total_pages: {total_pages}",
        f"read_pages: {start_page}–{end_page}",
        f"page_offset: {page_offset}",
        f"two_column: {two_column}",
        f"glyph_issues_pages: {glyph_pages_str}",
        f"glyph_issues_summary: {glyph_summary}",
        f"long_doc_flag: {'true' if long_doc_flag else 'false'}",
    ]
    meta_lines.extend(preserved_ocr_lines)
    if long_doc_flag:
        print(f"INFO: объёмный документ ({total_pages} стр. > {LONG_DOC_PAGE_THRESHOLD}). Рекомендуется почанковый разбор по разделам.")
    if glyph_pages:
        print(
            f"INFO: на стр. {glyph_pages_str} обнаружены нетипичные глифы ({glyph_summary}). "
            "Для визуальной сверки спорных формул и таблиц выполните рендер страниц в PNG или откройте PDF как page_image."
        )
    if warnings:
        warn_msg = "; ".join(warnings)
        print(f"ВНИМАНИЕ: {warn_msg}. Рекомендуется визуальная сверка уравнений с PDF (через PyMuPDF/read_file).")
        meta_lines.append(f"warnings: {warn_msg}")
    meta_lines.extend(["pdfinfo:", raw_info.replace("\x00", "").strip()])
    meta_file.write_text("\n".join(meta_lines) + "\n", encoding="utf-8")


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


def main():
    args = parse_args()
    pdf_path = resolve_pdf_path(args.pdf)
    if not pdf_path.exists():
        raise FileNotFoundError(f"PDF-файл не найден: {pdf_path}")

    if has_poppler():
        total_pages, raw_info, pages_data, end_page = extract_with_poppler(pdf_path, args.start_page, args.end_page)
    else:
        total_pages, raw_info, pages_data, end_page = extract_with_python_fallback(pdf_path, args.start_page, args.end_page)

    write_extracted(pdf_path, args.out_dir, args.start_page, end_page, total_pages, raw_info, pages_data, args.note)
    print(f"OK: успешно извлечено {end_page - args.start_page + 1} стр. в {args.out_dir.as_posix()}")


if __name__ == "__main__":
    main()
