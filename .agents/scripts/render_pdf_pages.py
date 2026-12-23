"""Точечный рендер выбранных страниц PDF в PNG для визуальной сверки формул и таблиц."""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

RANGE_PART_RE = re.compile(r"^(\d+)(?:\s*[\-\u2013]\s*(\d+))?$")
MIN_DPI = 50
MAX_DPI = 600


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


def render_with_pdftoppm(
    pdf_path: Path, pages: list[int], out_dir: Path, dpi: int, width: int
) -> list[Path]:
    outputs: list[Path] = []
    for page_num in pages:
        prefix = out_dir / f"page_{page_num:0{width}d}"
        out_file = prefix.with_suffix(".png")
        cmd = [
            "pdftoppm",
            "-png",
            "-r",
            str(dpi),
            "-f",
            str(page_num),
            "-l",
            str(page_num),
            "-singlefile",
            str(pdf_path),
            str(prefix),
        ]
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
    pdf_path: Path, pages: list[int], out_dir: Path, dpi: int, width: int
) -> list[Path]:
    import fitz

    outputs: list[Path] = []
    zoom = dpi / 72.0
    matrix = fitz.Matrix(zoom, zoom)
    with fitz.open(str(pdf_path)) as doc:
        for page_num in pages:
            out_file = out_dir / f"page_{page_num:0{width}d}.png"
            pix = doc[page_num - 1].get_pixmap(matrix=matrix, alpha=False)
            pix.save(str(out_file))
            if not out_file.is_file() or out_file.stat().st_size == 0:
                raise RuntimeError(
                    f"PyMuPDF не создал непустой PNG для страницы {page_num}: {out_file}"
                )
            outputs.append(out_file)
    return outputs


def render_pdf_pages(
    pdf_path: Path,
    pages_spec: str,
    out_dir: Path | None = None,
    dpi: int = 180,
    backend: str = "auto",
) -> tuple[str, list[Path]]:
    if not (MIN_DPI <= dpi <= MAX_DPI):
        raise ValueError(f"Значение --dpi ({dpi}) должно быть в диапазоне [{MIN_DPI}, {MAX_DPI}].")
    resolved_pdf = resolve_pdf_path(pdf_path)
    if not resolved_pdf.is_file():
        raise FileNotFoundError(f"PDF-файл не найден: {pdf_path}")

    total_pages = get_total_pages(resolved_pdf)
    pages = parse_page_spec(pages_spec, total_pages=total_pages)
    target_dir = out_dir if out_dir is not None else (Path("_work") / "pdf_pages" / resolved_pdf.stem)
    width = max(3, len(str(total_pages)))

    selected_backend: str | None = None
    if backend == "pdftoppm":
        if not shutil.which("pdftoppm"):
            raise RuntimeError("Утилита pdftoppm (Poppler) не найдена в PATH.")
        selected_backend = "pdftoppm"
    elif backend == "pymupdf":
        try:
            import fitz  # noqa: F401
        except ImportError as exc:
            raise RuntimeError("Библиотека PyMuPDF (fitz) не установлена.") from exc
        selected_backend = "pymupdf"
    elif backend == "auto":
        if shutil.which("pdftoppm"):
            selected_backend = "pdftoppm"
        else:
            try:
                import fitz  # noqa: F401

                selected_backend = "pymupdf"
            except ImportError:
                pass
    else:
        raise ValueError(f"Неизвестный backend: {backend!r}")

    if selected_backend is None:
        raise RuntimeError(
            "Не найдены ни утилита pdftoppm (Poppler), ни Python-библиотека pymupdf (fitz)."
        )

    target_dir.mkdir(parents=True, exist_ok=True)
    if selected_backend == "pdftoppm":
        rendered = render_with_pdftoppm(resolved_pdf, pages, target_dir, dpi, width)
    else:
        rendered = render_with_pymupdf(resolved_pdf, pages, target_dir, dpi, width)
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
        default=180,
        help=f"Разрешение рендера ({MIN_DPI}–{MAX_DPI}, по умолчанию 180)",
    )
    parser.add_argument(
        "--backend",
        choices=["auto", "pdftoppm", "pymupdf"],
        default="auto",
        help="Бэкенд рендера (по умолчанию auto: pdftoppm при наличии, иначе pymupdf)",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    used_backend, rendered = render_pdf_pages(
        pdf_path=args.pdf,
        pages_spec=args.pages,
        out_dir=args.out_dir,
        dpi=args.dpi,
        backend=args.backend,
    )
    print(
        f"OK: отрендерено {len(rendered)} стр. (backend: {used_backend}, dpi: {args.dpi}):"
    )
    for out_file in rendered:
        print(f"  {out_file.as_posix()} ({out_file.stat().st_size} байт)")
    print("Напоминание: удалите временные PNG в _work/pdf_pages/ после визуальной сверки.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
