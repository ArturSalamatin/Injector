#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Общие stdlib-примитивы для клиентов Crossref API и нормализации метаданных.

Выделены из APS/RMP-резолвера для повторного использования в `fetch_bib_entry.py`
без зависимости от полноразмерного проектного скрипта.
"""

from __future__ import annotations

import html
import json
import os
import re
import tempfile
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable, Dict, List, Optional, Tuple

from verify_bib import clean_latex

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
YEAR_EXACT_RE = re.compile(r"^(?:17|18|19|20)\d{2}$")
INLINE_TAG_RE = re.compile(
    r"</?(?:(?:jats:)?(?:i|em|b|strong|sub|sup|span|scp|small|u|tt|italic|bold|monospace))\b[^>]*>",
    re.IGNORECASE,
)
ANY_TAG_RE = re.compile(r"<[^>]+>")
HYPHEN_NORM_RE = re.compile(r"[\u2010-\u2014\u2212]+")


class CacheError(RuntimeError):
    """Ошибка загрузки или записи JSON-кеша Crossref."""


@dataclass
class NoteQuery:
    """Минимальный запрос для библиографического поиска в Crossref."""

    first_author_norm: str = ""
    year: str = ""
    volume: str = ""
    first_page: str = ""
    journal: str = ""
    journal_short: str = ""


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


class CrossrefResolverClient:
    """Клиент Crossref API для библиографического поиска с атомарным JSON-кешем."""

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
            "User-Agent": f"Literature-TitleResolver/1.0 (mailto:{self.mailto})"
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
            raise CacheError(
                f"Некорректный формат кеша {self.cache_path}: ожидается JSON-объект"
            )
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
        return (
            f"{note.first_author_norm}|{note.year}|{note.volume.strip().lower()}|"
            f"{note.first_page.strip().lower()}|{journal_key}"
        )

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
                        time.sleep(self._retry_after_seconds(err, attempt))
                        continue
                    return None, last_err
            except (TimeoutError, urllib.error.URLError, json.JSONDecodeError) as exc:
                last_err = f"network_error: {exc}"
                if attempt < self.max_retries:
                    time.sleep(float((2 ** attempt) * 1.0))
                    continue
                return None, last_err
        return None, last_err or "network_error: unknown"
