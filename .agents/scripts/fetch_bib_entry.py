#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Автосбор метаданных, заготовки BibTeX, YAML frontmatter и строки H1 по DOI.

Стандарт: Python 3 stdlib (повторно использует функции из crossref_helpers.py,
register_paper.py и verify_bib.py без их изменения).
Приоритет: проверка дубля в biblio/external.bib выполняется строго ДО сетевого запроса;
при отсутствии DOI или недоступности сети возвращается мягкий код 0 (PDF-First).
"""
from __future__ import annotations

import argparse
import json
import re
import sys
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path
from typing import Any, Callable, Dict, List, Optional, Tuple

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")


def find_repo_root(start: Path) -> Path:
    for p in (start, *start.parents):
        if (p / ".git").exists() or (p / "AGENTS.md").is_file():
            return p
    raise RuntimeError(f"Не найден корень репозитория (.git/AGENTS.md) от {start}")


SCRIPTS_DIR = Path(__file__).resolve().parent
REPO_ROOT = find_repo_root(SCRIPTS_DIR)
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

from register_paper import extract_entry_doi, normalize_doi  # noqa: E402
from crossref_helpers import (  # noqa: E402
    IGNORED_CROSSREF_TYPES,
    RETRY_HTTP_CODES,
    CacheError,
    CrossrefResolverClient,
    _extract_date_year,
    format_crossref_title,
    normalize_surname,
)
from verify_bib import parse_bib_content  # noqa: E402

DEFAULT_MAILTO = "research@example.com"
DEFAULT_CACHE_REL = Path("_work") / "crossref_doi_cache.json"
DEFAULT_BIB_REL = Path("biblio") / "external.bib"

DOI_EXTRACT_RE = re.compile(
    r"(?:doi\s*[:\s]\s*|https?://(?:dx\.)?doi\.org/|\b)(10\.\d{4,9}/[^\s\"'<>\]}]+)",
    re.IGNORECASE,
)
PAGE_MARKER_RE = re.compile(r"^===\s*стр\.\s*(\d+)\s*===[ \t]*\r?$", re.MULTILINE)
META_PRIORITY_LINE_RE = re.compile(
    r"^\s*(?:Subject|Keywords|DOI)\s*:", re.IGNORECASE
)
PAGE_RANGE_DASH_RE = re.compile(r"\s*[\-\u2010-\u2014\u2212]+\s*")

TYPE_MAP: Dict[str, str] = {
    "journal-article": "article",
    "proceedings-article": "inproceedings",
    "book-chapter": "incollection",
    "book": "book",
    "monograph": "book",
    "posted-content": "misc",
    "report": "techreport",
}


def _clean_en_dash(text: str) -> str:
    return text.replace("\u2014", "\u2013")


def clean_extracted_doi(raw: str) -> str:
    """Нормализует DOI: NFKC-лигатуры, хвостовая пунктуация, баланс скобок, lowercase."""
    if not raw:
        return ""
    s = unicodedata.normalize("NFKC", str(raw)).strip()
    s = s.rstrip(".,;:]}>")
    while s.endswith(")") and s.count(")") > s.count("("):
        s = s[:-1]
    s = s.rstrip(".,;:]}>")
    return normalize_doi(s)


def _is_valid_doi(doi: str) -> bool:
    if not doi or "/" not in doi:
        return False
    _, suffix = doi.split("/", 1)
    return len(suffix.strip()) >= 2


def _extract_first_doi(text: str) -> str:
    norm_text = unicodedata.normalize("NFKC", text)
    for match in DOI_EXTRACT_RE.finditer(norm_text):
        doi = clean_extracted_doi(match.group(1))
        if _is_valid_doi(doi):
            return doi
    return ""


def extract_doi_from_text_read(text: str, max_pages: int = 2) -> str:
    """Извлекает первый валидный DOI с первых max_pages страниц text_read.txt."""
    if not text or max_pages <= 0:
        return ""
    matches = list(PAGE_MARKER_RE.finditer(text))
    head = text if len(matches) <= max_pages else text[: matches[max_pages].start()]
    return _extract_first_doi(head)


def extract_doi_from_meta(meta_text: str) -> str:
    """Извлекает DOI из meta.txt (сначала Subject/Keywords/DOI в pdfinfo, затем весь файл)."""
    if not meta_text:
        return ""
    norm_meta = unicodedata.normalize("NFKC", meta_text)
    priority_lines = [
        line for line in norm_meta.splitlines() if META_PRIORITY_LINE_RE.match(line)
    ]
    if priority_lines:
        doi = _extract_first_doi("\n".join(priority_lines))
        if doi:
            return doi
    return _extract_first_doi(norm_meta)


def load_bib_doi_index(bib_path: Path) -> Dict[str, str]:
    """Строит индекс normalized_doi -> bib_key по файлу biblio/external.bib."""
    if not bib_path.is_file():
        return {}
    content = bib_path.read_text(encoding="utf-8-sig", errors="replace")
    index: Dict[str, str] = {}
    for entry in parse_bib_content(content):
        raw_doi = extract_entry_doi(entry)
        if not raw_doi:
            continue
        doi = clean_extracted_doi(raw_doi)
        if _is_valid_doi(doi) and doi not in index:
            index[doi] = entry.key
    return index


def _first_str(value: Any) -> str:
    """Извлекает строку из поля Crossref (list[str] или str)."""
    if isinstance(value, list) and value:
        return str(value[0] or "")
    if isinstance(value, str):
        return value
    return ""


def fetch_crossref_work(
    doi: str,
    *,
    mailto: str = DEFAULT_MAILTO,
    timeout: float = 15.0,
    max_retries: int = 3,
    cache_path: Optional[Path] = None,
    opener: Optional[Callable[..., Any]] = None,
) -> Tuple[Optional[Dict[str, Any]], str, bool]:
    """Запрашивает Crossref Works API /works/<doi>.

    Возвращает (message_dict | None, error_message, from_cache).
    Ошибки сети не кешируются; HTTP 404 кешируется как пустой объект {}.
    """
    doi_norm = clean_extracted_doi(doi)
    if not _is_valid_doi(doi_norm):
        return None, "invalid_doi", False

    try:
        client = CrossrefResolverClient(
            mailto=mailto,
            timeout=timeout,
            max_retries=max_retries,
            cache_path=cache_path,
            opener=opener,
        )
    except CacheError as exc:
        return None, f"cache_error: {exc}", False

    client.headers = {
        "User-Agent": f"Literature-BibFetcher/1.0 (mailto:{mailto})"
    }
    key = f"doi|{doi_norm}"
    if key in client._cache:  # noqa: SLF001
        cached_val = client._cache[key]  # noqa: SLF001
        if isinstance(cached_val, dict):
            if not cached_val:
                return None, "not_found: HTTP 404", True
            return cached_val, "", True

    encoded_doi = urllib.parse.quote(doi_norm, safe="")
    url = f"https://api.crossref.org/works/{encoded_doi}"

    last_err = ""
    for attempt in range(max_retries + 1):
        req = urllib.request.Request(url, headers=client.headers)
        try:
            with client.opener(req, timeout=client.timeout) as resp:
                headers = getattr(resp, "headers", None)
                charset = headers.get_content_charset("utf-8") if headers else "utf-8"
                raw = resp.read().decode(charset or "utf-8", errors="replace")
            payload = json.loads(raw)
            if not isinstance(payload, dict):
                return None, "network_error: invalid_crossref_payload", False
            msg = payload.get("message")
            if not isinstance(msg, dict):
                return None, "network_error: invalid_crossref_payload", False
            item_type = str(msg.get("type") or "").strip().lower()
            if item_type in IGNORED_CROSSREF_TYPES:
                return None, f"ignored_type: {item_type}", False
            client._cache[key] = msg  # type: ignore[assignment]  # noqa: SLF001
            client._dirty = True  # noqa: SLF001
            try:
                client.save_cache()
            except CacheError as exc:
                return msg, f"cache_error: {exc}", False
            return msg, "", False
        except urllib.error.HTTPError as err:
            with err:
                code = err.code
                if code == 404:
                    client._cache[key] = {}  # type: ignore[assignment]  # noqa: SLF001
                    client._dirty = True  # noqa: SLF001
                    try:
                        client.save_cache()
                    except CacheError:
                        pass
                    return None, "not_found: HTTP 404", False
                last_err = f"network_error: HTTP {code}"
                if code in RETRY_HTTP_CODES and attempt < max_retries:
                    wait_s = client._retry_after_seconds(err, attempt)  # noqa: SLF001
                    if wait_s > 0:
                        time.sleep(wait_s)
                    continue
                return None, last_err, False
        except (TimeoutError, urllib.error.URLError, json.JSONDecodeError) as exc:
            last_err = f"network_error: {exc}"
            if attempt < max_retries:
                time.sleep(float((2**attempt) * 1.0))
                continue
            return None, last_err, False

    return None, last_err or "network_error: unknown", False


def build_bib_key(authors: List[Dict[str, Any]], year: str) -> str:
    """Строит ASCII-ключ формата <FirstSurname><Year>."""
    surname_clean = ""
    if authors and isinstance(authors[0], dict):
        family = str(authors[0].get("family") or "").strip()
        norm = normalize_surname(family)
        parts = [p for p in re.split(r"[\s\-]+", norm) if p]
        surname_clean = "".join(
            re.sub(r"[^a-z0-9]", "", p).capitalize() for p in parts
        )
    prefix = surname_clean or "Ref"
    year_clean = re.sub(r"\D", "", str(year or ""))[:4]
    return f"{prefix}{year_clean}"


def format_authors_bibtex(authors: List[Dict[str, Any]]) -> str:
    """Форматирует список авторов для BibTeX: Family, Given and Family2, Given2."""
    formatted: List[str] = []
    for author in authors:
        if not isinstance(author, dict):
            continue
        family = _clean_en_dash(str(author.get("family") or "").strip())
        given = _clean_en_dash(str(author.get("given") or "").strip())
        if family and given:
            formatted.append(f"{family}, {given}")
        elif family:
            formatted.append(family)
        elif author.get("name"):
            formatted.append(_clean_en_dash(str(author["name"]).strip()))
    return " and ".join(formatted)


def format_authors_plain(authors: List[Dict[str, Any]]) -> str:
    """Форматирует список авторов без 'et al.' для YAML и строки H1."""
    formatted: List[str] = []
    for author in authors:
        if not isinstance(author, dict):
            continue
        family = _clean_en_dash(str(author.get("family") or "").strip())
        given = _clean_en_dash(str(author.get("given") or "").strip())
        if family and given:
            formatted.append(f"{given} {family}")
        elif family:
            formatted.append(family)
        elif author.get("name"):
            formatted.append(_clean_en_dash(str(author["name"]).strip()))
    return ", ".join(formatted)


def _format_pages(raw_page: str, article_number: str) -> Tuple[str, str]:
    """Возвращает (pages_bibtex, pages_plain)."""
    page = str(raw_page or "").strip()
    if page:
        page_norm = _clean_en_dash(page)
        parts = PAGE_RANGE_DASH_RE.split(page_norm)
        if len(parts) == 2 and all(parts):
            return f"{parts[0]}--{parts[1]}", f"{parts[0]}\u2013{parts[1]}"
        return page_norm, page_norm
    art = _clean_en_dash(str(article_number or "").strip())
    return art, art


def _yaml_quote(value: str) -> str:
    escaped = value.replace("\\", "\\\\").replace('"', '\\"')
    return f'"{escaped}"'


def format_work_outputs(message: Dict[str, Any], doi_norm: str) -> Dict[str, str]:
    """Формирует заготовки BibTeX, YAML frontmatter и строки под H1 из ответа Crossref."""
    item_type = str(message.get("type") or "").strip().lower()
    bib_type = TYPE_MAP.get(item_type, "article")

    title = _clean_en_dash(format_crossref_title(_first_str(message.get("title"))))
    journal = _clean_en_dash(
        format_crossref_title(_first_str(message.get("container-title")))
    )
    publisher = _clean_en_dash(str(message.get("publisher") or "").strip())

    raw_authors = message.get("author")
    authors: List[Dict[str, Any]] = (
        [a for a in raw_authors if isinstance(a, dict)]
        if isinstance(raw_authors, list)
        else []
    )
    authors_bib = format_authors_bibtex(authors)
    authors_plain = format_authors_plain(authors)

    year = (
        _extract_date_year(message, "published-print")
        or _extract_date_year(message, "issued")
        or _extract_date_year(message, "published-online")
    )
    volume = _clean_en_dash(str(message.get("volume") or "").strip())
    issue = _clean_en_dash(str(message.get("issue") or "").strip())
    pages_bib, pages_plain = _format_pages(
        str(message.get("page") or ""),
        str(message.get("article-number") or ""),
    )

    bib_key = build_bib_key(authors, year)

    bib_fields: List[Tuple[str, str]] = []
    if authors_bib:
        bib_fields.append(("author", f"{{{authors_bib}}}"))
    if title:
        bib_fields.append(("title", f"{{{{{title}}}}}"))
    if journal:
        field_name = "booktitle" if bib_type in {"incollection", "inproceedings"} else "journal"
        bib_fields.append((field_name, f"{{{journal}}}"))
    elif publisher and bib_type == "book":
        bib_fields.append(("publisher", f"{{{publisher}}}"))
    if year:
        bib_fields.append(("year", f"{{{year}}}"))
    if volume:
        bib_fields.append(("volume", f"{{{volume}}}"))
    if issue:
        bib_fields.append(("number", f"{{{issue}}}"))
    if pages_bib:
        bib_fields.append(("pages", f"{{{pages_bib}}}"))
    if publisher and bib_type == "incollection":
        bib_fields.append(("publisher", f"{{{publisher}}}"))
    bib_fields.append(("doi", f"{{{doi_norm}}}"))

    width = max((len(k) for k, _ in bib_fields), default=7)
    bib_lines = [f"@{bib_type}{{{bib_key},"]
    for idx, (fname, fval) in enumerate(bib_fields):
        comma = "," if idx < len(bib_fields) - 1 else ""
        bib_lines.append(f"  {fname.ljust(width)} = {fval}{comma}")
    bib_lines.append("}")
    bibtex = _clean_en_dash("\n".join(bib_lines))

    yaml_lines = [
        "# ВНИМАНИЕ: сверить с титулом PDF (PDF-First)",
        f"title: {_yaml_quote(title)}",
        f"authors: {_yaml_quote(authors_plain)}",
        f"year: {year}" if year else 'year: ""',
        f"journal: {_yaml_quote(journal)}",
        f"volume: {_yaml_quote(volume)}",
        f"issue: {_yaml_quote(issue)}",
        f"pages: {_yaml_quote(pages_plain)}",
        f"doi: {_yaml_quote(doi_norm)}",
        "source_status: crossref_draft",
    ]
    yaml_draft = _clean_en_dash("\n".join(yaml_lines))

    h1_parts: List[str] = []
    if authors_plain:
        h1_parts.append(f"**{authors_plain}.**")
    if title:
        h1_parts.append(f"{title}.")
    if journal:
        h1_parts.append(f"*{journal}*.")
    if year:
        h1_parts.append(f"{year}.")
    if volume:
        h1_parts.append(f"Vol. {volume}.")
    if issue:
        h1_parts.append(f"No. {issue}.")
    if pages_plain:
        h1_parts.append(f"P. {pages_plain}.")
    h1_parts.append(f"DOI: {doi_norm}")
    h1_parts.append("*(сверить с титулом PDF)*")
    h1_line = _clean_en_dash(" ".join(h1_parts))

    return {
        "bib_key": bib_key,
        "bib_type": bib_type,
        "bibtex": bibtex,
        "yaml_draft": yaml_draft,
        "h1_line": h1_line,
        "warning": "Сверить авторов, заглавие, том, выпуск и страницы с титулом PDF (PDF-First).",
    }


def resolve_bib_entry(
    *,
    text_read_path: Optional[Path] = None,
    meta_path: Optional[Path] = None,
    explicit_doi: str = "",
    bib_path: Optional[Path] = None,
    mailto: str = DEFAULT_MAILTO,
    cache_path: Optional[Path] = None,
    no_network: bool = False,
    timeout: float = 15.0,
    max_retries: int = 3,
    max_pages: int = 2,
    opener: Optional[Callable[..., Any]] = None,
) -> Dict[str, Any]:
    """Основной сценарий: извлечение DOI -> проверка дубля -> запрос Crossref -> форматирование."""
    result: Dict[str, Any] = {
        "status": "",
        "doi": "",
        "doi_source": "none",
        "duplicate_key": "",
        "cached": False,
        "network_attempted": False,
        "error": "",
        "warning": "",
        "bibtex": "",
        "yaml_draft": "",
        "h1_line": "",
    }

    doi = ""
    doi_source = "none"
    if explicit_doi.strip():
        doi = clean_extracted_doi(explicit_doi)
        doi_source = "cli"
    else:
        if text_read_path is not None:
            rt_text = text_read_path.read_text(encoding="utf-8-sig", errors="replace")
            doi = extract_doi_from_text_read(rt_text, max_pages=max_pages)
            if doi:
                doi_source = "text_read"
        if not doi and meta_path is not None and meta_path.is_file():
            meta_text = meta_path.read_text(encoding="utf-8-sig", errors="replace")
            doi = extract_doi_from_meta(meta_text)
            if doi:
                doi_source = "meta"

    result["doi"] = doi
    result["doi_source"] = doi_source

    if not _is_valid_doi(doi):
        result["status"] = "no_doi"
        result["warning"] = "no DOI found – снять выходные данные вручную с титула PDF."
        return result

    if bib_path is not None:
        bib_index = load_bib_doi_index(bib_path)
        dup_key = bib_index.get(doi, "")
        if dup_key:
            result["status"] = "duplicate"
            result["duplicate_key"] = dup_key
            result["warning"] = f"DOI уже присутствует в {bib_path.name} под ключом {dup_key}; сетевой запрос пропущен."
            return result

    if no_network:
        result["status"] = "doi_only"
        return result

    result["network_attempted"] = True
    message, err, from_cache = fetch_crossref_work(
        doi,
        mailto=mailto,
        timeout=timeout,
        max_retries=max_retries,
        cache_path=cache_path,
        opener=opener,
    )
    result["cached"] = from_cache
    if from_cache:
        result["network_attempted"] = False

    if message is None:
        result["status"] = "network_fallback"
        result["error"] = _clean_en_dash(err)
        result["warning"] = (
            "Crossref недоступен или вернул ошибку – снять выходные данные вручную с титула PDF (PDF-First)."
        )
        return result

    formatted = format_work_outputs(message, doi)
    result["status"] = "ok"
    result["bibtex"] = formatted["bibtex"]
    result["yaml_draft"] = formatted["yaml_draft"]
    result["h1_line"] = formatted["h1_line"]
    result["warning"] = _clean_en_dash(
        f"{formatted['warning']} ({err})" if err else formatted["warning"]
    )
    return result


def parse_args(argv: Optional[List[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Автосбор метаданных, BibTeX, YAML frontmatter и строки H1 по DOI (Crossref Works API)."
    )
    parser.add_argument(
        "--text-read",
        type=Path,
        default=None,
        help="Путь к text_read.txt (поиск DOI на первых --max-pages страницах)",
    )
    parser.add_argument(
        "--meta",
        type=Path,
        default=None,
        help="Явный путь к meta.txt (иначе автоподстановка <text_read_dir>/meta.txt)",
    )
    parser.add_argument(
        "--doi",
        default="",
        help="Явный DOI (приоритет над извлечением из файлов)",
    )
    parser.add_argument(
        "--bib",
        type=Path,
        default=REPO_ROOT / DEFAULT_BIB_REL,
        help="Путь к biblio/external.bib для проверки дубля до сетевого запроса",
    )
    parser.add_argument(
        "--email",
        default=DEFAULT_MAILTO,
        help="Email для polite pool Crossref (снижает риск HTTP 429)",
    )
    parser.add_argument(
        "--cache",
        type=Path,
        default=None,
        help="Путь к JSON-кэшу (по умолчанию: _work/crossref_doi_cache.json)",
    )
    parser.add_argument(
        "--no-cache",
        action="store_true",
        help="Не использовать локальный JSON-кэш Crossref",
    )
    parser.add_argument(
        "--no-network",
        action="store_true",
        help="Только извлечь DOI и проверить дубль в biblio/external.bib без HTTP-запросов",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=15.0,
        help="Таймаут HTTP-запроса в секундах (по умолчанию: 15.0)",
    )
    parser.add_argument(
        "--max-retries",
        type=int,
        default=3,
        help="Максимум повторов при HTTP 429/502/503/504 и сетевых сбоях",
    )
    parser.add_argument(
        "--max-pages",
        type=int,
        default=2,
        help="Число первых страниц text_read.txt для поиска DOI (по умолчанию: 2)",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Вывести структурированный JSON в stdout",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Режим предпросмотра (утилита всегда read-only кроме кэша)",
    )
    return parser.parse_args(argv)


def _format_human_output(res: Dict[str, Any]) -> str:
    lines = [
        f"status: {res['status']}",
        f"doi: {res['doi'] or '(none)'} (source: {res['doi_source']})",
    ]
    if res["duplicate_key"]:
        lines.append(f"duplicate_key: {res['duplicate_key']}")
    if res["cached"]:
        lines.append("cached: true")
    if res["error"]:
        lines.append(f"error: {res['error']}")
    if res["warning"]:
        lines.append(f"warning: {res['warning']}")
    if res["h1_line"]:
        lines.extend(["", "# H1", res["h1_line"]])
    if res["yaml_draft"]:
        lines.extend(["", "# YAML", res["yaml_draft"]])
    if res["bibtex"]:
        lines.extend(["", "# BibTeX", res["bibtex"]])
    return _clean_en_dash("\n".join(lines))


def main(argv: Optional[List[str]] = None) -> int:
    args = parse_args(argv)

    if not args.doi.strip() and args.text_read is None and args.meta is None:
        print(
            "[ERROR] Укажите хотя бы один источник: --doi, --text-read или --meta.",
            file=sys.stderr,
        )
        return 2

    if args.text_read is not None and not args.text_read.exists():
        print(f"[ERROR] Файл text_read.txt не найден: {args.text_read}", file=sys.stderr)
        return 2

    meta_path = args.meta
    if meta_path is not None:
        if not meta_path.exists():
            print(f"[ERROR] Файл meta.txt не найден: {meta_path}", file=sys.stderr)
            return 2
    elif args.text_read is not None:
        candidate_meta = args.text_read.parent / "meta.txt"
        if candidate_meta.is_file():
            meta_path = candidate_meta

    cache_path: Optional[Path]
    if args.no_cache or args.dry_run:
        cache_path = None
    elif args.cache is not None:
        cache_path = args.cache
    else:
        cache_path = REPO_ROOT / DEFAULT_CACHE_REL

    res = resolve_bib_entry(
        text_read_path=args.text_read,
        meta_path=meta_path,
        explicit_doi=args.doi,
        bib_path=args.bib,
        mailto=args.email,
        cache_path=cache_path,
        no_network=args.no_network,
        timeout=args.timeout,
        max_retries=args.max_retries,
        max_pages=args.max_pages,
    )

    if args.json:
        print(json.dumps(res, ensure_ascii=False, indent=2))
    else:
        print(_format_human_output(res))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
