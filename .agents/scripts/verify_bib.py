# -*- coding: utf-8 -*-
"""Автономная CLI-утилита верификации и обогащения библиографии через Crossref API.

Стандарт: Python 3 stdlib (без внешних pip-зависимостей).
Канонический модуль: catalog/writing/verify_bib.py.
"""
from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import shutil
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional, Tuple


# ==============================================================================
# 1. Очистка и нормализация LaTeX-разметки
# ==============================================================================

LATEX_ACCENTS = [
    (re.compile(r'\\"[oO]'), 'o'),
    (re.compile(r'\\"[aA]'), 'a'),
    (re.compile(r'\\"[uU]'), 'u'),
    (re.compile(r'\\"[eE]'), 'e'),
    (re.compile(r'\\\'[eE]'), 'e'),
    (re.compile(r'\\\'[aA]'), 'a'),
    (re.compile(r'\\\'[oO]'), 'o'),
    (re.compile(r'\\\'[iI]'), 'i'),
    (re.compile(r'\\\'[uU]'), 'u'),
    (re.compile(r'\\`[eE]'), 'e'),
    (re.compile(r'\\`[aA]'), 'a'),
    (re.compile(r'\\\^[eE]'), 'e'),
    (re.compile(r'\\\^[oO]'), 'o'),
    (re.compile(r'\\\^[aA]'), 'a'),
    (re.compile(r'\\\^[iI]'), 'i'),
    (re.compile(r'\\\^[uU]'), 'u'),
    (re.compile(r'\\~[nN]'), 'n'),
    (re.compile(r'\\~[aA]'), 'a'),
    (re.compile(r'\\~[oO]'), 'o'),
    (re.compile(r'\\c\{[cC]\}'), 'c'),
    (re.compile(r'\\v\{[sS]\}'), 's'),
    (re.compile(r'\\v\{[cC]\}'), 'c'),
    (re.compile(r'\\v\{[zZ]\}'), 'z'),
    (re.compile(r'\\ss\b'), 'ss'),
    (re.compile(r'\\aa\b'), 'a'),
    (re.compile(r'\\AA\b'), 'A'),
    (re.compile(r'\\o\b'), 'o'),
    (re.compile(r'\\O\b'), 'O'),
]


def clean_latex(s: str) -> str:
    """Очищает строку от LaTeX-команд, формул, акцентов, защитных скобок и XML/HTML-тегов (MathML)."""
    if not s:
        return ""

    # Удаляем XML/HTML теги (Crossref часто возвращает <mml:math>...</mml:math>, <i>, <sub> и т.д.)
    s = re.sub(r'<[^>]+>', ' ', s)
    s = s.replace('&amp;', '&').replace('&lt;', '<').replace('&gt;', '>').replace('&quot;', '"')

    # Раскрываем формулы типа $\text{CO}_2$ или $\mathrm{CO_2}$ -> CO2
    s = re.sub(r'\$\s*\\(?:text|mathrm)\{([^{}]+)\}_?(\d*)\s*\$', r'\1\2', s)
    s = re.sub(r'\$\s*([A-Za-z]+)_(\d+)\s*\$', r'\1\2', s)
    s = re.sub(r'\\(?:text|mathrm)\{([^{}]+)\}', r'\1', s)

    # Заменяем $\mu$m -> um
    s = re.sub(r'\$\s*\\mu\s*m?\s*\$', 'um', s)

    # Заменяем стрелки и частые математические команды LaTeX
    s = re.sub(r'\\(?:to|rightarrow)\b', ' ', s)

    # Применяем замену акцентов
    for rx, repl in LATEX_ACCENTS:
        s = rx.sub(repl, s)

    # Удаляем команды шрифтов и обёртки
    s = re.sub(r'\\[a-zA-Z]+\*?(?:\[[^\]]*\])?\{([^{}]*)\}', r'\1', s)
    s = re.sub(r'\\[a-zA-Z]+\b', ' ', s)

    # Удаляем оставшиеся спецсимволы LaTeX
    s = re.sub(r'[{}\$"\\]', '', s)

    # Схлопываем дефисы и пробелы
    s = re.sub(r'[\u2013\u2014\u2212]', '-', s)
    s = re.sub(r'\s+', ' ', s)
    return s.strip()


def extract_first_author(author_field: str) -> str:
    """Извлекает нормализованную фамилию первого автора из поля author."""
    if not author_field:
        return ""

    first_chunk = author_field.split(" and ")[0].strip()

    if "," in first_chunk:
        surname = first_chunk.split(",")[0].strip()
    else:
        parts = first_chunk.split()
        if len(parts) >= 2 and parts[-2].lower() in {"de", "del", "van", "von", "da"}:
            surname = f"{parts[-2]} {parts[-1]}"
        elif parts:
            surname = parts[-1]
        else:
            surname = first_chunk

    return clean_latex(surname)


def normalize_doi(doi: str) -> str:
    """Нормализует строку DOI: удаляет URL-префиксы, пробелы и переводит в нижний регистр."""
    if not doi:
        return ""
    d = doi.strip()
    d = re.sub(r'^https?://(?:dx\.)?doi\.org/', '', d, flags=re.IGNORECASE)
    return d.lower()


def calculate_similarity(s1: str, s2: str) -> float:
    """Вычисляет комбинированное сходство двух названий (SequenceMatcher + token set overlap)."""
    norm1 = re.sub(r'[^a-zA-Z0-9\s]', ' ', clean_latex(s1).lower())
    norm2 = re.sub(r'[^a-zA-Z0-9\s]', ' ', clean_latex(s2).lower())

    str1 = re.sub(r'\s+', '', norm1)
    str2 = re.sub(r'\s+', '', norm2)

    if not str1 or not str2:
        return 0.0

    seq_ratio = difflib.SequenceMatcher(None, str1, str2).ratio()

    tokens1 = set(norm1.split())
    tokens2 = set(norm2.split())
    if not tokens1 or not tokens2:
        return seq_ratio

    overlap = len(tokens1 & tokens2) / max(len(tokens1), len(tokens2))
    return max(seq_ratio, overlap)


# ==============================================================================
# 2. Синтаксический разбор BibTeX
# ==============================================================================

@dataclass
class BibEntry:
    key: str
    entry_type: str
    fields: Dict[str, str] = field(default_factory=dict)
    raw: str = ""
    start_pos: int = 0
    end_pos: int = 0


def parse_bib_content(content: str) -> List[BibEntry]:
    """Разбирает содержимое BibTeX-файла на список записей BibEntry."""
    entries: List[BibEntry] = []
    length = len(content)
    i = 0

    while i < length:
        at_pos = content.find("@", i)
        if at_pos == -1:
            break

        # Пропускаем комментарии @comment
        type_match = re.match(r'@([a-zA-Z]+)\s*\{', content[at_pos:])
        if not type_match:
            i = at_pos + 1
            continue

        entry_type = type_match.group(1).lower()
        if entry_type == "comment":
            i = at_pos + 1
            continue

        # Захват предшествующих комментариев (% no-doi / % no-verify)
        entry_start = at_pos
        prefix = content[i:at_pos]
        if "%" in prefix:
            prefix_lines = prefix.splitlines(keepends=True)
            offset = at_pos
            for line in reversed(prefix_lines):
                stripped = line.strip()
                if stripped.startswith("%") or not stripped:
                    offset -= len(line)
                else:
                    break
            entry_start = offset

        start_brace = at_pos + type_match.end() - 1
        brace_count = 1
        curr = start_brace + 1

        in_quote = False
        while curr < length and brace_count > 0:
            ch = content[curr]
            if ch == '"' and content[curr - 1] != '\\':
                in_quote = not in_quote
            elif not in_quote:
                if ch == '{':
                    brace_count += 1
                elif ch == '}':
                    brace_count -= 1
            curr += 1

        if brace_count == 0:
            raw_entry = content[at_pos:curr]
            body = content[start_brace + 1:curr - 1]

            # Извлекаем ключ (до первой запятой)
            first_comma = body.find(",")
            if first_comma != -1:
                key = body[:first_comma].strip()
                fields_str = body[first_comma + 1:]
                fields = _parse_fields(fields_str)
                entries.append(BibEntry(
                    key=key,
                    entry_type=entry_type,
                    fields=fields,
                    raw=content[entry_start:curr],
                    start_pos=entry_start,
                    end_pos=curr
                ))
            i = curr
        else:
            i = at_pos + 1

    return entries


def _parse_fields(body: str) -> Dict[str, str]:
    """Разбирает пары ключ-значение внутри тела BibTeX-записи."""
    fields: Dict[str, str] = {}
    tokens = re.split(r'(\n\s*[a-zA-Z_-]+\s*=)', "\n" + body)

    i = 1
    while i < len(tokens):
        field_match = re.match(r'\n\s*([a-zA-Z_-]+)\s*=', tokens[i])
        if field_match and i + 1 < len(tokens):
            f_name = field_match.group(1).lower()
            raw_val = tokens[i + 1].strip()

            val = re.sub(r',\s*$', '', raw_val).strip()
            if (val.startswith('{') and val.endswith('}')) or (val.startswith('"') and val.endswith('"')):
                val = val[1:-1].strip()
            fields[f_name] = val
            i += 2
        else:
            i += 1

    return fields


# ==============================================================================
# 3. Сетевой клиент Crossref API (Polite Pool)
# ==============================================================================

class CrossrefClient:
    """Клиент Crossref API с вежливым пулом и экспоненциальным backoff."""

    def __init__(self, mailto: str = "research@example.com", delay: float = 0.2,
                 timeout: int = 10, max_retries: int = 3):
        self.mailto = mailto
        self.delay = delay
        self.timeout = timeout
        self.max_retries = max_retries
        self.headers = {
            "User-Agent": f"AcademicBibVerifier/1.0 (mailto:{self.mailto})"
        }

    def _request_json(self, url: str) -> Optional[dict]:
        time.sleep(self.delay)
        for attempt in range(self.max_retries + 1):
            req = urllib.request.Request(url, headers=self.headers)
            try:
                with urllib.request.urlopen(req, timeout=self.timeout) as resp:
                    return json.loads(resp.read().decode("utf-8"))
            except urllib.error.HTTPError as e:
                if e.code == 404:
                    return None
                elif e.code in (429, 502, 503, 504) and attempt < self.max_retries:
                    backoff = (2 ** attempt) * 1.0
                    time.sleep(backoff)
                    continue
                else:
                    return None
            except Exception:
                if attempt < self.max_retries:
                    time.sleep(1.0)
                    continue
                return None
        return None

    def get_by_doi(self, doi: str) -> Optional[dict]:
        """Прямой запрос метаданных работы по DOI."""
        if not doi:
            return None
        clean_doi = doi.strip()
        clean_doi = re.sub(r'^https?://(?:dx\.)?doi\.org/', '', clean_doi)
        quoted = urllib.parse.quote(clean_doi, safe="")
        url = f"https://api.crossref.org/works/{quoted}"
        data = self._request_json(url)
        return data.get("message") if data else None

    def search_works(self, query: str = "", title: str = "", author: str = "",
                     year_from: Optional[int] = None, year_to: Optional[int] = None,
                     rows: int = 10, sort: str = "relevance") -> List[dict]:
        """Универсальный поиск работ в Crossref API по ключевым словам, названию, автору и диапазону дат."""
        params = {"rows": rows}
        if query:
            params["query"] = clean_latex(query)
        if title:
            params["query.title"] = clean_latex(title)
        if author:
            params["query.author"] = clean_latex(author)
        if sort and sort in ("relevance", "is-referenced-by-count", "published"):
            params["sort"] = sort
            params["order"] = "desc"

        filters = []
        if year_from:
            filters.append(f"from-pub-date:{year_from}-01-01")
        if year_to:
            filters.append(f"until-pub-date:{year_to}-12-31")
        if filters:
            params["filter"] = ",".join(filters)

        url = f"https://api.crossref.org/works?{urllib.parse.urlencode(params)}"
        data = self._request_json(url)
        if data and "message" in data and "items" in data["message"]:
            return data["message"]["items"]
        return []

    def search(self, title: str, author: str = "", rows: int = 5) -> List[dict]:
        """Поиск кандидатов по названию и автору (обратная совместимость)."""
        return self.search_works(title=title, author=author, rows=rows)


# ==============================================================================
# 4. Верификатор и классификатор статусов
# ==============================================================================

@dataclass
class VerificationResult:
    entry: BibEntry
    status: str  # VERIFIED_OK, RESOLVED_NEW_DOI, DOI_MISMATCH, NO_DOI_FOUND, ERROR
    resolved_doi: str = ""
    verified_title: str = ""
    verified_author: str = ""
    verified_container: str = ""
    verified_year: str = ""
    verified_volume: str = ""
    verified_pages: str = ""
    similarity: float = 0.0
    metadata_mismatches: List[str] = field(default_factory=list)
    error_message: str = ""


class BibVerifier:
    """Выполняет верификацию BibTeX-записей через Crossref API."""

    def __init__(self, client: CrossrefClient, threshold: float = 0.60):
        self.client = client
        self.threshold = threshold

    def _extract_meta(self, msg: dict) -> Tuple[str, str, str, str, str, str, str]:
        t_list = msg.get("title", [])
        title = t_list[0] if isinstance(t_list, list) and t_list else str(msg.get("title", ""))
        doi = msg.get("DOI", "")

        containers = msg.get("container-title", [])
        container = containers[0] if isinstance(containers, list) and containers else str(msg.get("publisher", ""))

        c_authors = []
        for a in msg.get("author", []):
            fam = a.get("family", "")
            giv = a.get("given", "")
            if fam:
                c_authors.append(f"{fam} {giv}".strip())
        authors = ", ".join(c_authors[:3])
        if len(c_authors) > 3:
            authors += " et al."

        issued = msg.get("issued", {}).get("date-parts", [[None]])[0][0]
        year = str(issued) if issued else ""

        volume = msg.get("volume", "")
        page = msg.get("page", "")
        return title, doi, container, authors, year, volume, page

    def verify(self, entry: BibEntry) -> VerificationResult:
        orig_doi = entry.fields.get("doi", "").strip()
        orig_title = entry.fields.get("title", "")
        orig_author = entry.fields.get("author", "")
        orig_year = entry.fields.get("year", "")
        orig_vol = entry.fields.get("volume", "")
        orig_pages = entry.fields.get("pages", "")

        first_auth = extract_first_author(orig_author)

        # 0. Проверка маркеров отсутствия DOI (легальный обход)
        doi_val = entry.fields.get("doi", "").strip().lower()
        if doi_val in ("none", "no-doi", "no") or "% no-doi" in entry.raw or "% no-verify" in entry.raw:
            return VerificationResult(
                entry=entry,
                status="SKIPPED_NO_DOI",
                similarity=1.0,
                error_message="Пропущено по маркеру no-doi / no-verify"
            )

        # 1. Попытка прямой валидации существующего DOI
        if orig_doi:
            msg = self.client.get_by_doi(orig_doi)
            if msg:
                v_title, v_doi, v_cont, v_auth, v_yr, v_vol, v_page = self._extract_meta(msg)
                sim = calculate_similarity(orig_title, v_title)
                if sim >= self.threshold:
                    mismatches = self._check_mismatches(orig_year, v_yr, orig_vol, v_vol, orig_pages, v_page)
                    return VerificationResult(
                        entry=entry,
                        status="VERIFIED_OK",
                        resolved_doi=v_doi,
                        verified_title=v_title,
                        verified_author=v_auth,
                        verified_container=v_cont,
                        verified_year=v_yr,
                        verified_volume=v_vol,
                        verified_pages=v_page,
                        similarity=sim,
                        metadata_mismatches=mismatches
                    )
                else:
                    return VerificationResult(
                        entry=entry,
                        status="DOI_MISMATCH",
                        resolved_doi=v_doi,
                        verified_title=v_title,
                        verified_author=v_auth,
                        verified_container=v_cont,
                        similarity=sim,
                        error_message=f"DOI указывает на другую работу (сходство {sim:.2f})"
                    )

        # 2. Поиск через Crossref
        candidates = self.client.search(orig_title, first_auth)
        best_cand = None
        best_score = 0.0

        for cand in candidates:
            c_title, _, _, _, _, _, _ = self._extract_meta(cand)
            score = calculate_similarity(orig_title, c_title)
            if score > best_score:
                best_score = score
                best_cand = cand

        if best_cand and best_score >= self.threshold:
            v_title, v_doi, v_cont, v_auth, v_yr, v_vol, v_page = self._extract_meta(best_cand)
            mismatches = self._check_mismatches(orig_year, v_yr, orig_vol, v_vol, orig_pages, v_page)
            if orig_doi and normalize_doi(orig_doi) != normalize_doi(v_doi):
                return VerificationResult(
                    entry=entry,
                    status="DOI_MISMATCH",
                    resolved_doi=v_doi,
                    verified_title=v_title,
                    verified_author=v_auth,
                    verified_container=v_cont,
                    verified_year=v_yr,
                    verified_volume=v_vol,
                    verified_pages=v_page,
                    similarity=best_score,
                    metadata_mismatches=mismatches,
                    error_message=f"Указанный DOI ({orig_doi}) не совпадает с Crossref ({v_doi})"
                )
            return VerificationResult(
                entry=entry,
                status="RESOLVED_NEW_DOI",
                resolved_doi=v_doi,
                verified_title=v_title,
                verified_author=v_auth,
                verified_container=v_cont,
                verified_year=v_yr,
                verified_volume=v_vol,
                verified_pages=v_page,
                similarity=best_score,
                metadata_mismatches=mismatches
            )

        return VerificationResult(
            entry=entry,
            status="NO_DOI_FOUND",
            similarity=best_score,
            error_message="Кандидаты с достаточным сходством не найдены"
        )

    def _check_mismatches(self, o_yr: str, v_yr: str, o_vol: str, v_vol: str, o_pg: str, v_pg: str) -> List[str]:
        diffs = []
        if o_yr and v_yr and o_yr != v_yr:
            diffs.append(f"Год: {o_yr} vs Crossref: {v_yr}")
        if o_vol and v_vol and o_vol != v_vol:
            diffs.append(f"Том: {o_vol} vs Crossref: {v_vol}")
        if o_pg and v_pg:
            norm_o = o_pg.replace("--", "-").replace(" ", "")
            norm_v = v_pg.replace("--", "-").replace(" ", "")
            if norm_o != norm_v:
                diffs.append(f"Стр: {o_pg} vs Crossref: {v_pg}")
        return diffs


# ==============================================================================
# 5. Экспорт отчёта Markdown и безопасное обновление .bib
# ==============================================================================

def update_bib_file(bib_path: str, results: List[VerificationResult], dry_run: bool = False) -> int:
    """Безопасно дозаписывает найденные DOI в исходный .bib файл."""
    to_update = [r for r in results if r.status in ("RESOLVED_NEW_DOI",) and r.resolved_doi]
    if not to_update:
        return 0

    p = Path(bib_path)
    content = p.read_text(encoding="utf-8")
    updated_count = 0

    # Сортируем записи по положению в файле с конца к началу, чтобы не сбивать смещения
    # Или используем точечную регулярную замену по ключу записи
    for r in to_update:
        k = re.escape(r.entry.key)
        pattern = rf'(@[a-zA-Z]+\s*\{{\s*{k}\s*,[\s\S]*?\n\}})'
        m = re.search(pattern, content)
        if m:
            entry_text = m.group(1)
            doi_val = r.resolved_doi

            if re.search(r'\bdoi\s*=', entry_text, re.IGNORECASE):
                # Обновляем существующее поле doi
                new_entry_text = re.sub(
                    r'(doi\s*=\s*[\{"])[^"\}]+([\}"])',
                    rf'\g<1>{doi_val}\g<2>',
                    entry_text,
                    flags=re.IGNORECASE
                )
            else:
                # Вставляем поле doi перед последней закрывающей фигурной скобкой
                insert_line = f"  doi       = {{{doi_val}}},\n"
                last_brace = entry_text.rfind('}')
                if last_brace != -1:
                    new_entry_text = entry_text[:last_brace] + insert_line + entry_text[last_brace:]
                else:
                    new_entry_text = entry_text

            if new_entry_text != entry_text:
                if not dry_run:
                    content = content[:m.start(1)] + new_entry_text + content[m.end(1):]
                updated_count += 1

    if not dry_run and updated_count > 0:
        backup_path = p.with_suffix(p.suffix + ".bak")
        shutil.copyfile(p, backup_path)
        p.write_text(content, encoding="utf-8")

    return updated_count


def generate_markdown_report(results: List[VerificationResult], output_path: str, bib_path: str) -> None:
    """Генерирует подробный Markdown-отчёт верификации библиографии."""
    total = len(results)
    ok_count = sum(1 for r in results if r.status == "VERIFIED_OK")
    new_doi_count = sum(1 for r in results if r.status == "RESOLVED_NEW_DOI")
    mismatch_count = sum(1 for r in results if r.status == "DOI_MISMATCH")
    not_found_count = sum(1 for r in results if r.status == "NO_DOI_FOUND")
    error_count = sum(1 for r in results if r.status == "ERROR")

    lines = [
        f"# Отчёт верификации библиографии: {Path(bib_path).name}",
        "",
        f"- **Всего проверено записей:** {total}",
        f"- **Подтверждено существующих DOI (`VERIFIED_OK`):** {ok_count}",
        f"- **Найдено новых DOI через поиск (`RESOLVED_NEW_DOI`):** {new_doi_count}",
        f"- **Несовпадений существующих DOI (`DOI_MISMATCH`):** {mismatch_count}",
        f"- **DOI не найден (`NO_DOI_FOUND`):** {not_found_count}",
        f"- **Ошибок запроса (`ERROR`):** {error_count}",
        "",
        "---",
        "",
        "## Сводная таблица результатов",
        "",
        "| № | Ключ | Статус | Сходство | DOI | Издание | Предупреждения |",
        "|---|---|---|---|---|---|---|"
    ]

    for idx, r in enumerate(results, 1):
        doi_link = f"[{r.resolved_doi}](https://doi.org/{r.resolved_doi})" if r.resolved_doi else "–"
        warn = "; ".join(r.metadata_mismatches) if r.metadata_mismatches else (r.error_message or "–")
        cont = r.verified_container or "–"
        if len(cont) > 35:
            cont = cont[:32] + "..."
        sim_str = f"{r.similarity:.2f}" if r.similarity > 0 else "–"

        lines.append(f"| {idx} | `{r.entry.key}` | `{r.status}` | {sim_str} | {doi_link} | {cont} | {warn} |")

    lines.append("")
    out_p = Path(output_path)
    out_p.parent.mkdir(parents=True, exist_ok=True)
    out_p.write_text("\n".join(lines), encoding="utf-8")


# ==============================================================================
# 6. Точка входа CLI
# ==============================================================================

def main():
    parser = argparse.ArgumentParser(
        description="Автономная CLI-утилита верификации и обогащения библиографии через Crossref API."
    )
    parser.add_argument("bib_path", help="Путь к .bib файлу")
    parser.add_argument("--keys", help="Список BibTeX-ключей для фильтрации (через запятую или путь к файлу)")
    parser.add_argument("--report", help="Путь для сохранения отчёта Markdown")
    parser.add_argument("--update-doi", action="store_true", help="Дозаписать найденные DOI в исходный .bib файл")
    parser.add_argument("--dry-run", action="store_true", help="Предпросмотр обновлений без записи на диск")
    parser.add_argument("--threshold", type=float, default=0.60, help="Порог уверенности сходства (по умолчанию 0.60)")
    parser.add_argument("--delay", type=float, default=0.2, help="Задержка между запросами API в сек (по умолчанию 0.2)")
    parser.add_argument("--email", default="research@example.com", help="Email для Polite Pool Crossref")
    parser.add_argument("-v", "--verbose", action="store_true", help="Подробный вывод процесса")
    parser.add_argument("--check", action="store_true", help="Строгий режим верификации: возврат кода 1 при наличии дефектов метаданных")

    args = parser.parse_args()

    bib_file = Path(args.bib_path)
    if not bib_file.is_file():
        print(f"Ошибка: файл не найден: {bib_file}", file=sys.stderr)
        sys.exit(1)

    content = bib_file.read_text(encoding="utf-8")
    entries = parse_bib_content(content)

    if not entries:
        print(f"Внимание: в файле {bib_file} не найдено корректных BibTeX-записей.")
        sys.exit(0)

    # Фильтрация по ключам
    if args.keys:
        if os.path.isfile(args.keys):
            target_keys = set(Path(args.keys).read_text(encoding="utf-8").split())
        else:
            target_keys = set(k.strip() for k in args.keys.split(",") if k.strip())
        entries = [e for e in entries if e.key in target_keys]

    print(f"Запуск верификации: {len(entries)} записей из {bib_file.name}...")

    client = CrossrefClient(mailto=args.email, delay=args.delay)
    verifier = BibVerifier(client=client, threshold=args.threshold)

    results: List[VerificationResult] = []
    for i, entry in enumerate(entries, 1):
        if args.verbose:
            print(f"[{i:02d}/{len(entries)}] Проверка `{entry.key}`...")
        res = verifier.verify(entry)
        results.append(res)
        status_symbol = "✓" if res.status in ("VERIFIED_OK", "RESOLVED_NEW_DOI", "SKIPPED_NO_DOI") else "✗"
        print(f"[{i:02d}/{len(entries)}] {status_symbol} {entry.key:22s} -> {res.status:16s} (sim: {res.similarity:.2f}) DOI: {res.resolved_doi or '–'}")

    # Экспорт отчёта
    if args.report:
        generate_markdown_report(results, args.report, str(bib_file))
        print(f"Отчёт сохранён: {args.report}")

    # Обновление .bib файла
    if args.update_doi:
        updated = update_bib_file(str(bib_file), results, dry_run=args.dry_run)
        mode_str = " (dry-run)" if args.dry_run else ""
        print(f"Обновлено записей в {bib_file.name}{mode_str}: {updated}")

    if args.check:
        failed = [
            r for r in results
            if r.status in ("DOI_MISMATCH", "ERROR", "NO_DOI_FOUND")
        ]
        if failed:
            print(f"\n[ОШИБКА ВЕРИФИКАЦИИ] Дефекты обнаружены в {len(failed)} из {len(results)} записей.", file=sys.stderr)
            sys.exit(1)
        print(f"\n[ВЕРИФИКАЦИЯ ПРОЙДЕНА] Все проверенные записи ({len(results)}) соответствуют Crossref API или имеют маркер no-doi.")
        sys.exit(0)

    sys.exit(0)


if __name__ == "__main__":
    main()
