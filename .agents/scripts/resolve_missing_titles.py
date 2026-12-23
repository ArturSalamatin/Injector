#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Резолвер пропущенных заглавий и DOI для библиографий APS/RMP через Crossref API.

Стандарт: Python 3 stdlib (повторно использует функции из verify_bib.py).
Режим по умолчанию: строго read-only / dry-run; запись выполняется только с --apply
и только при однозначном жёстком совпадении (author, year, volume, first_page/article-number).
"""
from __future__ import annotations

import argparse
import html
import json
import os
import re
import sys
import tempfile
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Callable, Dict, List, Optional, Set, Tuple

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")

def find_repo_root(start: Path) -> Path:
    for parent in (start, *start.parents):
        if (parent / "AGENTS.md").is_file() or (parent / ".git").exists():
            return parent
    return start.parents[1] if len(start.parents) > 1 else start


SCRIPTS_DIR = Path(__file__).resolve().parent
REPO_ROOT = find_repo_root(SCRIPTS_DIR)
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

from verify_bib import (  # noqa: E402
    calculate_similarity,
    clean_latex,
    extract_first_author,
)

EXCLUDED_LIT_FILES = {"index-literature.md", "cited-references.md"}
MULTI_PARTICLES = {
    ("van", "der"),
    ("van", "den"),
    ("van", "de"),
    ("de", "la"),
    ("de", "los"),
    ("von", "der"),
}
EXTRA_PARTICLES = {"der", "la", "le", "du", "di", "ten", "ter"}
TRANSLIT_TABLE = str.maketrans({
    "ß": "ss",
    "ø": "o",
    "ł": "l",
    "đ": "d",
    "æ": "ae",
    "œ": "oe",
})
IGNORED_CROSSREF_TYPES = {
    "journal-issue",
    "journal-volume",
    "component",
    "dataset",
    "peer-review",
}
RETRY_HTTP_CODES = {429, 502, 503, 504}
YEAR_RE = re.compile(r"(?:17|18|19|20)\d{2}")
YEAR_EXACT_RE = re.compile(r"^(?:17|18|19|20)\d{2}$")
INLINE_TAG_RE = re.compile(
    r"</?(?:(?:jats:)?(?:i|em|b|strong|sub|sup|span|scp|small|u|tt|italic|bold|monospace))\b[^>]*>",
    re.IGNORECASE,
)
ANY_TAG_RE = re.compile(r"<[^>]+>")
BIB_RE = re.compile(
    r"^\*\*(?P<authors>.+?)\.?\*\*"
    r"(?:\s+[^*]+?)?\s*"
    r"\*(?P<journal>[^*]+?)\*\.?,?\s*"
    r"(?P<year>(?:17|18|19|20)\d{2})[a-z]?,\s*"
    r"(?P<volume>[A-Za-z0-9-]+)(?:\s*\([^)]*\))?,\s*"
    r"(?:pp?\.\s*)?"
    r"(?P<page>[A-Za-z0-9]+(?:[\u2010-\u2014-]+[A-Za-z0-9]+)?)"
    r"(?:\s*\(|[.,;]|$)"
)
FM_RE = re.compile(r"^---(?P<open_nl>\r?\n)(?P<fm>.*?)(?P<close_pre>\r?\n)---(?P<close_post>\r?\n|$)", re.DOTALL)
NO_TITLE_PREFIX_RE = re.compile(r"^\s*\[без заглавия\](?:\s*[\u2013\u2014:\-;])?\s*")
PIPE_PROTECT_RE = re.compile(r"\[\[[^\]]*\]\]|\\\|")
AUTHOR_SPLIT_RE = re.compile(r",|;|\s+and\s+|\s*&\s*")
AUTHOR_SUFFIX_RE = re.compile(r"(?:\s*\([^)]*\)|\s+(?:et\s+al\.?|Jr\.?|Sr\.?|II|III|IV))$", re.IGNORECASE)
PAGE_SPLIT_RE = re.compile(r"[\u2010-\u2014-,]")
HYPHEN_NORM_RE = re.compile(r"[\u2010-\u2014\u2212]+")


class CacheError(RuntimeError):
    """Ошибка загрузки или записи JSON-кеша Crossref."""


@dataclass
class NoteQuery:
    path: Path
    stem: str
    raw_text: str
    eol: str
    title_raw: str
    author_raw: str
    first_author_norm: str
    year: str
    journal: str
    journal_short: str
    volume: str
    first_page: str
    status: str = ""
    parse_error: str = ""


@dataclass
class Candidate:
    title: str
    doi: str
    item_type: str
    first_author_family: str
    first_author_norm: str
    primary_year: str
    all_years: Set[str]
    volume: str
    page_tokens: Set[str]
    journal: str
    raw_item: Dict[str, Any] = field(repr=False)


@dataclass
class Resolution:
    note: NoteQuery
    status: str  # matched | ambiguous | not_found | parse_error | network_error
    confidence: str  # exact | none
    matched_title: str = ""
    matched_doi: str = ""
    matched_journal: str = ""
    journal_sim: float = 0.0
    reason: str = ""
    applied: bool = False
    cited_updated: bool = False


# ==============================================================================
# 1. Нормализация текста, имён и парсинг заметок
# ==============================================================================

def format_crossref_title(raw_title: str) -> str:
    """Форматирует заглавие из Crossref для хранения в YAML.

    Сначала удаляются XML/HTML/JATS-теги (inline без пробела, прочие с пробелом),
    и только затем выполняется html.unescape(), чтобы неравенства вида
    'Re &lt; 100 and Ma &gt; 0.1' не вырезались как XML-тег.
    """
    if not raw_title:
        return ""
    s = INLINE_TAG_RE.sub("", str(raw_title))
    s = ANY_TAG_RE.sub(" ", s)
    s = html.unescape(s)
    s = s.replace("\u2014", "\u2013")
    return re.sub(r"\s+", " ", s).strip()


def normalize_token(s: str) -> str:
    """Нормализует строку для строгого сопоставления (диакритика, регистр, дефисы)."""
    if not s:
        return ""
    s = clean_latex(html.unescape(str(s)))
    s = unicodedata.normalize("NFKD", s)
    s = "".join(ch for ch in s if unicodedata.category(ch) != "Mn")
    s = s.lower().translate(TRANSLIT_TABLE)
    s = HYPHEN_NORM_RE.sub("-", s)
    return re.sub(r"\s+", " ", s).strip(" .,;")


def normalize_surname(s: str) -> str:
    """Нормализует фамилию автора с сохранением внутренних дефисов и частиц."""
    norm = normalize_token(s)
    return re.sub(r"['\u2019`]", "", norm)


def extract_note_first_author_surname(author_field: str) -> str:
    """Извлекает нормализованную фамилию первого автора из форматов заметок и BibTeX."""
    if not author_field:
        return ""
    cleaned = str(author_field).replace("\u00a0", " ").strip()
    if not cleaned:
        return ""
    first = AUTHOR_SPLIT_RE.split(cleaned, maxsplit=1)[0].strip()
    while True:
        new_first = AUTHOR_SUFFIX_RE.sub("", first).strip()
        if new_first == first:
            break
        first = new_first
    if not first:
        return ""
    tokens = first.split()
    if len(tokens) >= 3 and (tokens[-3].lower(), tokens[-2].lower()) in MULTI_PARTICLES:
        raw = " ".join(tokens[-3:])
    elif len(tokens) >= 2 and tokens[-2].lower() in EXTRA_PARTICLES:
        raw = " ".join(tokens[-2:])
    else:
        raw = extract_first_author(first)
    return normalize_surname(raw)


def split_frontmatter(text: str) -> Tuple[str, str, int, int]:
    """Разделяет YAML frontmatter и тело заметки."""
    m = FM_RE.match(text)
    if not m:
        return "", text, 0, 0
    return m.group("fm"), text[m.end():], m.start(), m.end()


def parse_frontmatter_lines(fm_raw: str) -> Dict[str, str]:
    """Разбирает однострочные пары key: value из блока YAML frontmatter."""
    data: Dict[str, str] = {}
    for line in fm_raw.splitlines():
        kv = re.match(r"^([A-Za-z0-9_]+)\s*:\s*(.*)$", line.strip())
        if not kv:
            continue
        key = kv.group(1).strip()
        val = kv.group(2).strip()
        if len(val) >= 2 and val[0] == val[-1] and val[0] in ("'", '"'):
            val = val[1:-1].strip()
        data[key] = val
    return data


def is_omitted_title_note(fm: Dict[str, str]) -> bool:
    """Проверяет strictly по YAML frontmatter, помечена ли заметка как без заглавия."""
    title = fm.get("title", "").strip()
    tv = fm.get("title_verified", "").strip().lower()
    return bool(re.match(r'^["\']?Title omitted\b', title, re.IGNORECASE)) or bool(
        re.match(r'^["\']?false\b', tv, re.IGNORECASE)
    )


def extract_first_page(page_str: str) -> str:
    """Выделяет первую страницу или номер статьи в нижнем регистре."""
    if not page_str:
        return ""
    s = re.sub(r"^pp?\.\s*", "", str(page_str).strip(), flags=re.IGNORECASE)
    if not s:
        return ""
    return PAGE_SPLIT_RE.split(s, maxsplit=1)[0].strip().lower()


def parse_h1_bib_line(body: str) -> Dict[str, str]:
    """Извлекает (authors, journal, year, volume, first_page) из шапки до первого ##."""
    head = re.split(r"\r?\n##\s+", body, maxsplit=1)[0]
    for line in head.splitlines():
        stripped = line.strip()
        if not stripped.startswith("**") or "*" not in stripped[2:]:
            continue
        m = BIB_RE.match(stripped)
        if m:
            return {
                "authors": m.group("authors").strip(),
                "journal": m.group("journal").strip().rstrip(".,;"),
                "year": m.group("year").strip(),
                "volume": m.group("volume").strip(),
                "first_page": extract_first_page(m.group("page")),
            }
    return {}


def load_note_query(path: Path) -> NoteQuery:
    """Загружает заметку и формирует запрос для поиска в Crossref."""
    raw_bytes = path.read_bytes()
    eol = "\r\n" if b"\r\n" in raw_bytes else "\n"
    raw_text = raw_bytes.decode("utf-8-sig")
    fm_raw, body, _, _ = split_frontmatter(raw_text)
    fm = parse_frontmatter_lines(fm_raw)
    bib = parse_h1_bib_line(body)

    author_raw = fm.get("author") or bib.get("authors", "")
    first_author_norm = extract_note_first_author_surname(author_raw)

    year_source = fm.get("year") or bib.get("year", "")
    ym = YEAR_RE.search(str(year_source))
    year = ym.group(0) if ym else ""

    journal_short = bib.get("journal", "")
    journal = fm.get("journal") or journal_short
    volume = (bib.get("volume") or fm.get("volume", "")).strip()
    first_page = (
        bib.get("first_page")
        or extract_first_page(fm.get("pages", ""))
        or str(fm.get("article", "")).strip().lower()
    )

    missing = []
    if not first_author_norm:
        missing.append("first_author")
    if not year:
        missing.append("year")
    if not volume:
        missing.append("volume")
    if not first_page:
        missing.append("first_page")

    return NoteQuery(
        path=path,
        stem=path.stem,
        raw_text=raw_text,
        eol=eol,
        title_raw=fm.get("title", ""),
        author_raw=author_raw,
        first_author_norm=first_author_norm,
        year=year,
        journal=journal,
        journal_short=journal_short,
        volume=volume,
        first_page=first_page,
        status=fm.get("status", ""),
        parse_error=f"missing_fields: {', '.join(missing)}" if missing else "",
    )


def scan_omitted_notes(lit_dir: Path) -> List[Path]:
    """Находит все краткие заметки с пропущенным заглавием строго по YAML frontmatter."""
    found: List[Path] = []
    for path in sorted(lit_dir.glob("*.md")):
        if path.name in EXCLUDED_LIT_FILES or path.name.startswith("verified-"):
            continue
        raw_text = path.read_bytes().decode("utf-8-sig")
        fm_raw, _, _, _ = split_frontmatter(raw_text)
        if not fm_raw:
            continue
        fm = parse_frontmatter_lines(fm_raw)
        if is_omitted_title_note(fm):
            found.append(path)
    return found


# ==============================================================================
# 2. Клиент Crossref API с кешем, backoff и безопасной обработкой ошибок
# ==============================================================================

class CrossrefResolverClient:
    """Клиент Crossref API для библиографического поиска с JSON-кешем."""

    def __init__(
        self,
        mailto: str = "research@example.com",
        delay: float = 0.25,
        timeout: float = 15.0,
        max_retries: int = 3,
        cache_path: Optional[Path] = None,
        opener: Optional[Callable[..., Any]] = None,
    ):
        self.mailto = mailto
        self.delay = delay
        self.timeout = timeout
        self.max_retries = max_retries
        self.cache_path = cache_path
        self.opener = opener or urllib.request.urlopen
        self.headers = {
            "User-Agent": f"InjectorGPN-TitleResolver/1.0 (mailto:{self.mailto})"
        }
        self._cache: Dict[str, List[Dict[str, Any]]] = {}
        self._dirty = False
        self._request_count = 0
        if self.cache_path is not None and self.cache_path.exists():
            self._load_cache()

    def _load_cache(self) -> None:
        assert self.cache_path is not None
        try:
            data = json.loads(self.cache_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            raise CacheError(f"Ошибка чтения кеша {self.cache_path}: {exc}") from exc
        if not isinstance(data, dict):
            raise CacheError(f"Некорректный формат кеша {self.cache_path}: ожидается JSON-объект")
        self._cache = data

    def save_cache(self) -> None:
        """Атомарно сохраняет кеш на диск, только если были новые успешные ответы."""
        if self.cache_path is None or not self._dirty:
            return
        tmp_path: Optional[Path] = None
        try:
            self.cache_path.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(
                mode="w",
                encoding="utf-8",
                newline="\n",
                dir=str(self.cache_path.parent),
                prefix=f".{self.cache_path.name}.",
                suffix=".tmp",
                delete=False,
            ) as tmp:
                tmp_path = Path(tmp.name)
                json.dump(self._cache, tmp, ensure_ascii=False, indent=2, sort_keys=True)
            os.replace(tmp_path, self.cache_path)
            self._dirty = False
        except OSError as exc:
            if tmp_path is not None:
                tmp_path.unlink(missing_ok=True)
            raise CacheError(f"Ошибка записи кеша {self.cache_path}: {exc}") from exc

    @staticmethod
    def _cache_key(note: NoteQuery) -> str:
        journal_key = normalize_token(note.journal_short or note.journal)
        return f"{note.first_author_norm}|{note.year}|{note.volume.strip().lower()}|{note.first_page.strip().lower()}|{journal_key}"

    @staticmethod
    def _retry_after_seconds(err: urllib.error.HTTPError, attempt: int) -> float:
        raw = err.headers.get("Retry-After") if err.headers else None
        if raw is not None:
            try:
                val = float(raw.strip())
                return max(0.0, min(val, 30.0))
            except ValueError:
                pass
        return float((2 ** attempt) * 1.0)

    def search_bibliographic(
        self, note: NoteQuery, rows: int = 20
    ) -> Tuple[Optional[List[Dict[str, Any]]], str]:
        """Возвращает (items, error_message). Ошибки сети не кешируются."""
        key = self._cache_key(note)
        if key in self._cache:
            return self._cache[key], ""

        bib_parts = [
            note.first_author_norm,
            note.journal_short or note.journal,
            note.year,
            note.volume,
            note.first_page,
        ]
        params = {
            "query.bibliographic": " ".join(p for p in bib_parts if p),
            "query.author": note.first_author_norm,
            "rows": rows,
        }
        url = f"https://api.crossref.org/works?{urllib.parse.urlencode(params)}"

        if self._request_count > 0 and self.delay > 0:
            time.sleep(self.delay)
        self._request_count += 1

        last_err = ""
        for attempt in range(self.max_retries + 1):
            req = urllib.request.Request(url, headers=self.headers)
            try:
                with self.opener(req, timeout=self.timeout) as resp:
                    headers = getattr(resp, "headers", None)
                    charset = headers.get_content_charset("utf-8") if headers else "utf-8"
                    raw = resp.read().decode(charset or "utf-8", errors="replace")
                payload = json.loads(raw)
                if not isinstance(payload, dict):
                    return None, "network_error: invalid_crossref_payload"
                msg = payload.get("message")
                if not isinstance(msg, dict):
                    return None, "network_error: invalid_crossref_payload"
                items = msg.get("items")
                if not isinstance(items, list):
                    return None, "network_error: invalid_crossref_payload"
                self._cache[key] = items
                self._dirty = True
                return items, ""
            except urllib.error.HTTPError as err:
                with err:
                    code = err.code
                    if code == 404:
                        self._cache[key] = []
                        self._dirty = True
                        return [], ""
                    last_err = f"network_error: HTTP {code}"
                    if code in RETRY_HTTP_CODES and attempt < self.max_retries:
                        wait_s = self._retry_after_seconds(err, attempt)
                        time.sleep(wait_s)
                        continue
                    return None, last_err
            except (TimeoutError, urllib.error.URLError, json.JSONDecodeError) as exc:
                last_err = f"network_error: {exc}"
                if attempt < self.max_retries:
                    time.sleep(float((2 ** attempt) * 1.0))
                    continue
                return None, last_err
        return None, last_err or "network_error: unknown"


# ==============================================================================
# 3. Разбор кандидатов Crossref и жёсткая проверка совпадения
# ==============================================================================

def _extract_date_year(item: Dict[str, Any], field_name: str) -> str:
    obj = item.get(field_name)
    if not isinstance(obj, dict):
        return ""
    date_parts = obj.get("date-parts")
    if not isinstance(date_parts, list) or not date_parts:
        return ""
    first_part = date_parts[0]
    if not isinstance(first_part, list) or not first_part:
        return ""
    val = first_part[0]
    if val is None:
        return ""
    year_str = str(val).strip()
    return year_str if YEAR_EXACT_RE.match(year_str) else ""


def parse_candidate(item: Dict[str, Any]) -> Candidate:
    """Преобразует сырой JSON-элемент Crossref в Candidate без падения на null/битых полях."""
    t_list = item.get("title")
    if isinstance(t_list, list) and t_list:
        t_raw = t_list[0]
    elif isinstance(t_list, str):
        t_raw = t_list
    else:
        t_raw = ""
    title = format_crossref_title(str(t_raw or ""))

    item_type = str(item.get("type") or "").strip().lower()
    doi = re.sub(
        r"^https?://(?:dx\.)?doi\.org/",
        "",
        str(item.get("DOI") or "").strip(),
        flags=re.IGNORECASE,
    )

    authors = item.get("author")
    if isinstance(authors, list) and authors and isinstance(authors[0], dict):
        first_author_family = str(authors[0].get("family") or "")
    else:
        first_author_family = ""
    first_author_norm = normalize_surname(first_author_family)

    containers = item.get("container-title")
    if isinstance(containers, list) and containers:
        journal = str(containers[0] or "")
    else:
        journal = ""

    y_print = _extract_date_year(item, "published-print")
    y_issued = _extract_date_year(item, "issued")
    y_online = _extract_date_year(item, "published-online")
    all_years = {y for y in (y_print, y_issued, y_online) if y}
    primary_year = y_print or y_issued or y_online

    volume = str(item.get("volume") or "").strip().lower()

    page_tokens: Set[str] = set()
    for p_val in (
        extract_first_page(str(item.get("page") or "")),
        str(item.get("article-number") or "").strip().lower(),
        extract_first_page(str(item.get("elocationid") or "")),
    ):
        if p_val:
            page_tokens.add(p_val)

    return Candidate(
        title=title,
        doi=doi,
        item_type=item_type,
        first_author_family=first_author_family,
        first_author_norm=first_author_norm,
        primary_year=primary_year,
        all_years=all_years,
        volume=volume,
        page_tokens=page_tokens,
        journal=journal,
        raw_item=item,
    )


def evaluate_match(note: NoteQuery, items: List[Dict[str, Any]]) -> Resolution:
    """Выполняет жёсткую проверку 6 условий совпадения для списка кандидатов Crossref."""
    note_vol = note.volume.strip().lower()
    note_page = note.first_page.strip().lower()

    exact_by_doi: Dict[str, List[Candidate]] = {}
    best_rejected_score = -1
    best_rejected_reason = ""
    online_year_reason = ""

    for raw in items:
        if not isinstance(raw, dict):
            continue
        cand = parse_candidate(raw)
        if cand.item_type in IGNORED_CROSSREF_TYPES:
            continue

        checks = {
            "title": bool(cand.title) and not re.match(r"^Title omitted\b", cand.title, re.IGNORECASE),
            "doi": cand.doi.startswith("10."),
            "author": bool(cand.first_author_norm) and cand.first_author_norm == note.first_author_norm,
            "year": cand.primary_year == note.year,
            "volume": cand.volume == note_vol,
            "page": note_page in cand.page_tokens,
        }
        if all(checks.values()):
            exact_by_doi.setdefault(cand.doi.lower(), []).append(cand)
            continue

        if (
            checks["title"]
            and checks["doi"]
            and checks["author"]
            and checks["volume"]
            and checks["page"]
            and not checks["year"]
            and note.year in cand.all_years
        ):
            online_year_reason = (
                f"year_mismatch_print_vs_online(primary={cand.primary_year}, note={note.year})"
            )

        score = sum(1 for k in ("author", "year", "volume", "page") if checks[k])
        if score > best_rejected_score:
            best_rejected_score = score
            mismatches = []
            if not checks["author"]:
                mismatches.append(f"author({cand.first_author_norm or 'empty'}!={note.first_author_norm})")
            if not checks["year"]:
                mismatches.append(f"year({cand.primary_year or 'empty'}!={note.year})")
            if not checks["volume"]:
                mismatches.append(f"volume({cand.volume or 'empty'}!={note_vol})")
            if not checks["page"]:
                got_pg = "/".join(sorted(cand.page_tokens)) if cand.page_tokens else "empty"
                mismatches.append(f"page({got_pg}!={note_page})")
            if not checks["title"]:
                mismatches.append("empty_title")
            if not checks["doi"]:
                mismatches.append("invalid_doi")
            best_rejected_reason = f"closest_mismatch: {', '.join(mismatches)}"

    if not exact_by_doi:
        if online_year_reason:
            reason = online_year_reason
        elif best_rejected_reason:
            reason = best_rejected_reason
        else:
            reason = "no_candidates"
        return Resolution(
            note=note,
            status="not_found",
            confidence="none",
            reason=reason,
        )

    if len(exact_by_doi) >= 2:
        dois_sorted = sorted(cands[0].doi for cands in exact_by_doi.values())
        return Resolution(
            note=note,
            status="ambiguous",
            confidence="none",
            reason=f"multiple_doi_matches: {', '.join(dois_sorted)}",
        )

    cands = next(iter(exact_by_doi.values()))
    norm_titles = {normalize_token(c.title) for c in cands if normalize_token(c.title)}
    if len(norm_titles) > 1:
        return Resolution(
            note=note,
            status="ambiguous",
            confidence="none",
            reason=f"same_doi_conflicting_titles: {cands[0].doi}",
        )

    chosen = cands[0]
    journal_sim = 0.0
    if note.journal and chosen.journal:
        journal_sim = calculate_similarity(note.journal, chosen.journal)
    return Resolution(
        note=note,
        status="matched",
        confidence="exact",
        matched_title=chosen.title,
        matched_doi=chosen.doi,
        matched_journal=chosen.journal,
        journal_sim=journal_sim,
        reason=f"journal_sim={journal_sim:.2f}" if (note.journal and chosen.journal) else "",
    )


# ==============================================================================
# 4. Безопасное применение изменений (--apply)
# ==============================================================================

def escape_yaml_double_quoted(val: str) -> str:
    """Гарантирует однострочную экранированную строку для YAML в двойных кавычках."""
    single_line = re.sub(r"[\r\n]+", " ", str(val)).strip()
    return single_line.replace("\\", "\\\\").replace('"', '\\"')


def apply_to_note(note: NoteQuery, title: str, doi: str) -> bool:
    """Обновляет title, doi и title_verified: true в YAML frontmatter краткой заметки."""
    if "расширенная" in note.status.lower():
        print(
            f"[SKIP] Расширенная заметка защищена от перезаписи: {note.path.name}",
            file=sys.stderr,
        )
        return False

    m = FM_RE.match(note.raw_text)
    if not m:
        print(f"[SKIP] Не найден YAML frontmatter: {note.path.name}", file=sys.stderr)
        return False

    open_nl = m.group("open_nl")
    fm_raw = m.group("fm")
    close_pre = m.group("close_pre")
    close_post = m.group("close_post")
    body = note.raw_text[m.end():]
    eol = note.eol

    new_title_line = f'title: "{escape_yaml_double_quoted(title)}"'
    new_doi_line = f'doi: "{escape_yaml_double_quoted(doi)}"'
    new_tv_line = "title_verified: true"

    fm_lines = fm_raw.splitlines()
    has_title = False
    has_doi = False
    has_tv = False

    # Проход 1: обновление существующих строк на месте
    updated_lines: List[str] = []
    for line in fm_lines:
        if re.match(r"^title\s*:", line):
            updated_lines.append(new_title_line)
            has_title = True
        elif re.match(r"^doi\s*:", line, re.IGNORECASE):
            updated_lines.append(new_doi_line)
            has_doi = True
        elif re.match(r"^title_verified\s*:", line):
            updated_lines.append(new_tv_line)
            has_tv = True
        else:
            updated_lines.append(line)

    # Проход 2: вставка отсутствующих полей в порядке title -> doi -> title_verified
    to_insert: List[str] = []
    if not has_doi:
        to_insert.append(new_doi_line)
    if not has_tv:
        to_insert.append(new_tv_line)

    if to_insert:
        if has_title:
            final_lines: List[str] = []
            inserted = False
            for line in updated_lines:
                final_lines.append(line)
                if not inserted and re.match(r"^title\s*:", line):
                    final_lines.extend(to_insert)
                    inserted = True
            updated_lines = final_lines
        else:
            updated_lines.append(new_title_line)
            updated_lines.extend(to_insert)

    new_fm = eol.join(updated_lines)
    new_text = f"---{open_nl}{new_fm}{close_pre}---{close_post}{body}"
    if new_text == note.raw_text:
        return False

    with open(note.path, "w", encoding="utf-8", newline="") as fh:
        fh.write(new_text)
    return True


def _split_markdown_row_safe(line: str) -> Tuple[List[str], Dict[str, str]]:
    """Разбивает строку таблицы Markdown по |, защищая [[Stem|Alias]] и \\|."""
    placeholders: Dict[str, str] = {}

    def _repl(match: re.Match[str]) -> str:
        token = f"\x00PH{len(placeholders)}\x00"
        placeholders[token] = match.group(0)
        return token

    masked = PIPE_PROTECT_RE.sub(_repl, line)
    return masked.split("|"), placeholders


def _restore_placeholders(text: str, placeholders: Dict[str, str]) -> str:
    for token, original in placeholders.items():
        text = text.replace(token, original)
    return text


def remove_no_title_prefix_in_cited(cited_path: Path, note_stem: str) -> bool:
    """Удаляет ведущий префикс [без заглавия] у строки указанной заметки в cited-references.md."""
    if not cited_path.is_file():
        return False

    raw_bytes = cited_path.read_bytes()
    eol = "\r\n" if b"\r\n" in raw_bytes else "\n"
    raw_text = raw_bytes.decode("utf-8-sig")
    trailing_eol = raw_text.endswith(("\r\n", "\n"))
    lines = raw_text.splitlines()
    link_re = re.compile(rf"\[\[{re.escape(note_stem)}(?:\|[^\]]*)?\]\]")

    changed = False
    new_lines: List[str] = []
    for line in lines:
        if not link_re.search(line):
            new_lines.append(line)
            continue
        parts, placeholders = _split_markdown_row_safe(line)
        if len(parts) != 6:
            print(
                f"[WARN] Пропуск строки cited-references.md с неожиданным числом столбцов ({len(parts)}): {note_stem}",
                file=sys.stderr,
            )
            new_lines.append(line)
            continue
        col2 = _restore_placeholders(parts[2], placeholders)
        cleaned = NO_TITLE_PREFIX_RE.sub("", col2)
        if cleaned != col2:
            parts[2] = f" {cleaned.strip()} "
            rebuilt = "|".join(_restore_placeholders(p, placeholders) for p in parts)
            new_lines.append(rebuilt)
            changed = True
        else:
            new_lines.append(line)

    if not changed:
        return False

    output = eol.join(new_lines) + (eol if trailing_eol else "")
    with open(cited_path, "w", encoding="utf-8", newline="") as fh:
        fh.write(output)
    return True


# ==============================================================================
# 5. Вывод отчёта и CLI
# ==============================================================================

def _md_cell(val: str) -> str:
    single = re.sub(r"[\r\n]+", " ", str(val or "")).strip()
    return single.replace("|", r"\|")


def format_markdown_report(results: List[Resolution], apply_mode: bool) -> str:
    lines = [
        "| Файл | Статус | Уверенность | Найденное заглавие | DOI | Причина / примечание |",
        "|---|---|---|---|---|---|",
    ]
    counts: Dict[str, int] = {
        "matched": 0,
        "ambiguous": 0,
        "not_found": 0,
        "parse_error": 0,
        "network_error": 0,
        "applied": 0,
        "cited_updated": 0,
    }
    for res in results:
        counts[res.status] = counts.get(res.status, 0) + 1
        if res.applied:
            counts["applied"] += 1
        if res.cited_updated:
            counts["cited_updated"] += 1
        note_info = res.reason
        if apply_mode and res.status != "matched":
            unchanged = "title_verified: false (unchanged)"
            note_info = f"{note_info}; {unchanged}" if note_info else unchanged
        elif res.applied:
            note_info = f"{note_info}; applied" if note_info else "applied"
        lines.append(
            f"| {_md_cell(res.note.path.name)} | `{res.status}` | `{res.confidence}` | "
            f"{_md_cell(res.matched_title or '–')} | {_md_cell(res.matched_doi or '–')} | "
            f"{_md_cell(note_info or '–')} |"
        )
    lines.append("")
    summary = (
        f"Итого: всего {len(results)} | matched: {counts['matched']} | "
        f"ambiguous: {counts['ambiguous']} | not_found: {counts['not_found']} | "
        f"parse_error: {counts['parse_error']} | network_error: {counts['network_error']} | "
        f"applied: {counts['applied']} | cited_updated: {counts['cited_updated']}"
    )
    lines.append(summary)
    return "\n".join(lines)


def format_json_report(results: List[Resolution]) -> str:
    payload = []
    for res in results:
        payload.append({
            "file": str(res.note.path),
            "name": res.note.path.name,
            "query": {
                "first_author_norm": res.note.first_author_norm,
                "year": res.note.year,
                "volume": res.note.volume,
                "first_page": res.note.first_page,
                "journal_short": res.note.journal_short,
            },
            "status": res.status,
            "confidence": res.confidence,
            "matched_title": res.matched_title,
            "matched_doi": res.matched_doi,
            "matched_journal": res.matched_journal,
            "journal_sim": round(res.journal_sim, 4),
            "reason": res.reason,
            "applied": res.applied,
            "cited_updated": res.cited_updated,
        })
    return json.dumps(payload, ensure_ascii=False, indent=2)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Резолвер пропущенных заглавий и DOI (APS/RMP) через Crossref API (dry-run по умолчанию)."
    )
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--note", type=Path, help="Путь к конкретной заметке (без фильтра is_omitted_title_note)")
    target.add_argument(
        "--scan-omitted",
        action="store_true",
        help="Найти все краткие заметки с title: 'Title omitted...' или title_verified: false",
    )
    parser.add_argument(
        "--lit-dir",
        type=Path,
        default=REPO_ROOT / "vault" / "knowledge" / "literature",
        help="Каталог заметок литературы",
    )
    parser.add_argument(
        "--cited-file",
        type=Path,
        default=REPO_ROOT / "vault" / "knowledge" / "literature" / "cited-references.md",
        help="Путь к реестру cited-references.md",
    )
    parser.add_argument(
        "--apply",
        action="store_true",
        help="Записать подтверждённые заглавия и DOI в заметки (по умолчанию read-only dry-run)",
    )
    parser.add_argument("--timeout", type=float, default=15.0, help="Таймаут HTTP-запроса в секундах")
    parser.add_argument("--delay", type=float, default=0.25, help="Пауза между реальными HTTP-запросами в секундах")
    parser.add_argument("--max-retries", type=int, default=3, help="Максимум повторов при сетевых ошибках/429")
    parser.add_argument("--email", default="research@example.com", help="Email для polite pool Crossref")
    parser.add_argument("--cache", type=Path, default=None, help="Путь к JSON-файлу кеша ответов Crossref")
    parser.add_argument("--json", action="store_true", help="Вывести результат в формате JSON")
    return parser


def main(argv: Optional[List[str]] = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)

    if args.timeout <= 0:
        print(f"Ошибка: --timeout должен быть > 0 (получено {args.timeout})", file=sys.stderr)
        return 1
    if args.delay < 0:
        print(f"Ошибка: --delay должен быть >= 0 (получено {args.delay})", file=sys.stderr)
        return 1
    if args.max_retries < 0:
        print(f"Ошибка: --max-retries должен быть >= 0 (получено {args.max_retries})", file=sys.stderr)
        return 1

    if args.note is not None:
        if not args.note.is_file():
            print(f"Ошибка: файл заметки не найден: {args.note}", file=sys.stderr)
            return 1
        note_paths = [args.note]
    else:
        if not args.lit_dir.is_dir():
            print(f"Ошибка: каталог литературы не найден: {args.lit_dir}", file=sys.stderr)
            return 1
        note_paths = scan_omitted_notes(args.lit_dir)

    try:
        client = CrossrefResolverClient(
            mailto=args.email,
            delay=args.delay,
            timeout=args.timeout,
            max_retries=args.max_retries,
            cache_path=args.cache,
        )
    except CacheError as exc:
        print(f"Ошибка: {exc}", file=sys.stderr)
        return 1

    results: List[Resolution] = []
    for path in note_paths:
        note = load_note_query(path)
        if note.parse_error:
            results.append(Resolution(note=note, status="parse_error", confidence="none", reason=note.parse_error))
            continue

        items, err = client.search_bibliographic(note, rows=20)
        if items is None:
            results.append(Resolution(note=note, status="network_error", confidence="none", reason=err))
            continue

        res = evaluate_match(note, items)
        if args.apply and res.status == "matched":
            res.applied = apply_to_note(note, res.matched_title, res.matched_doi)
            if res.applied or "расширенная" not in note.status.lower():
                res.cited_updated = remove_no_title_prefix_in_cited(args.cited_file, note.stem)
        results.append(res)

    try:
        client.save_cache()
    except CacheError as exc:
        print(f"Ошибка: {exc}", file=sys.stderr)
        return 1

    if args.json:
        print(format_json_report(results))
    else:
        print(format_markdown_report(results, apply_mode=args.apply))
    return 0


if __name__ == "__main__":
    sys.exit(main())
