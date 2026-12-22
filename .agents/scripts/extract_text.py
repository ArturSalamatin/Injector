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
    ocr_noise_re = re.compile(r"(?:[A-Za-z]\(|[0-9][A-Za-z]{2}[0-9„]|[„‟]|[\x00-\x08\x0b\x0c\x0e-\x1f])")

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

    meta_lines = [
        f"source_file: {pdf_path.as_posix()}",
        f"note: {note_path}",
        f"extraction_date: {date.today().isoformat()}",
        f"total_pages: {total_pages}",
        f"read_pages: {start_page}–{end_page}",
    ]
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
