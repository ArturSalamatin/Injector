# -*- coding: utf-8 -*-
"""Автономная CLI-утилита семантической проверки и ценза цитирований для рукописей.

Проверяет:
1. Ценз первоисточника по базе знаний Vault:
   - Собственные публикации автора (biblio/author.bib, vault/knowledge/science/src_*.md) -> [AUTHOR];
   - Внешние работы с расширенной заметкой (vault/knowledge/literature/index-literature.md,
     status: расширенная) -> [EXPANDED];
   - Внешние работы с краткой заметкой (status: краткая, cited-references.md) -> [BRIEF] (БЛОК);
   - Отсутствующие в Vault работы -> [MISSING] (БЛОК).
2. Поддержку многосессионного семантического аудита:
   - Создание и синхронизация реестра <review_dir>/citations-audit.md (--sync-audit);
   - Вывод статистики верификации (--status);
   - Выборка следующей пачки для проверки (--next N).

Стандарт: Python 3 stdlib (без внешних pip-зависимостей).
Канонический модуль: catalog/writing/check_citations.py.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import datetime
import os
import pathlib
import re
import sys
import unicodedata
from typing import Dict, List, Optional, Set, Tuple

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")


def normalize_author_name(s: str) -> str:
    """Удаляет диакритические знаки и служебные символы LaTeX для сопоставления."""
    s = unicodedata.normalize("NFKD", s)
    s = "".join(c for c in s if not unicodedata.combining(c))
    s = re.sub(r"[{}\\\'\`^~\"cvo]", "", s)
    s = s.strip().lower()
    if s.startswith("del "):
        s = s[4:].strip()
    return s


def extract_first_author(author_str: str) -> str:
    """Извлекает и нормализует фамилию первого автора из строки авторов."""
    if not author_str:
        return ""
    parts = re.split(r"[,;]|\s+(?:and|и|et\s+al|др\.?)\b", author_str, flags=re.I)
    raw = parts[0].strip()
    return normalize_author_name(raw)


def strip_latex_comments(text: str) -> str:
    """Удаляет комментарии LaTeX, сохраняя экранированные знаки \\%."""
    lines = []
    for line in text.splitlines():
        res = []
        escaped = False
        for char in line:
            if char == "\\" and not escaped:
                escaped = True
                res.append(char)
            elif char == "%" and not escaped:
                break
            else:
                escaped = False
                res.append(char)
        lines.append("".join(res))
    return "\n".join(lines)


class BibDatabase:
    """Парсер и хранилище библиографических записей .bib."""

    def __init__(self, project_root: pathlib.Path):
        self.project_root = project_root
        self.author_keys: Set[str] = set()
        self.entries: Dict[str, Dict[str, str]] = {}
        self._load_author_bib()
        self._load_external_bib()

    def _load_author_bib(self):
        p = self.project_root / "biblio" / "author.bib"
        if p.is_file():
            text = strip_latex_comments(p.read_text(encoding="utf-8", errors="ignore"))
            keys = re.findall(r"@\w+\s*\{\s*([^,\s]+)\s*,", text)
            self.author_keys.update(keys)

    def _load_external_bib(self):
        p = self.project_root / "biblio" / "external.bib"
        if p.is_file():
            self.parse_bib_file(p)

    def parse_bib_file(self, p: pathlib.Path):
        text = strip_latex_comments(p.read_text(encoding="utf-8", errors="ignore"))
        for m in re.finditer(r"@(\w+)\s*\{\s*([^,\s]+)\s*,\s*(.*?)(?=@\w+\s*\{|\Z)", text, re.DOTALL):
            k = m.group(2).strip()
            body = m.group(3)
            title_m = re.search(r"title\s*=\s*\{+(.*?)\}+", body, re.I | re.DOTALL)
            author_m = re.search(r"author\s*=\s*\{+(.*?)\}+", body, re.I | re.DOTALL)
            year_m = re.search(r"year\s*=\s*\{*(\d{4})\}*", body, re.I)
            doi_m = re.search(r"doi\s*=\s*\{+(.*?)\}+", body, re.I)
            journal_m = re.search(r"journal\s*=\s*\{+(.*?)\}+", body, re.I | re.DOTALL)
            abstract_m = re.search(r"abstract\s*=\s*\{+(.*?)\}+", body, re.I | re.DOTALL)

            title = " ".join(title_m.group(1).split()) if title_m else ""
            title = re.sub(r"[{}\\]", "", title)
            author = " ".join(author_m.group(1).split()) if author_m else ""
            journal = " ".join(journal_m.group(1).split()) if journal_m else ""
            year = year_m.group(1) if year_m else ""
            doi = doi_m.group(1).strip().lower() if doi_m else ""
            abstract = " ".join(abstract_m.group(1).split()) if abstract_m else ""

            self.entries[k] = {
                "key": k,
                "title": title,
                "author": author,
                "year": year,
                "doi": doi,
                "journal": journal,
                "abstract": abstract,
            }


class VaultLiteratureIndex:
    """Индекс базы знаний литературы Vault."""

    def __init__(self, project_root: pathlib.Path):
        self.project_root = project_root
        self.lit_dir = project_root / "vault" / "knowledge" / "literature"
        self.full_text_dir = self.lit_dir / "full text"
        self.expanded_titles: Set[str] = set()
        self.notes: List[Dict[str, any]] = []
        self.doi_map: Dict[str, Dict[str, any]] = {}
        self.alias_map: Dict[str, str] = {}
        self._load_index()
        self._load_notes()

    def _load_index(self):
        index_file = self.lit_dir / "index-literature.md"
        if index_file.is_file():
            text = index_file.read_text(encoding="utf-8", errors="ignore")
            self.expanded_titles.update(re.findall(r"\[\[(.*?)\]\]", text))
        cited_file = self.lit_dir / "cited-references.md"
        if cited_file.is_file():
            text = cited_file.read_text(encoding="utf-8", errors="ignore")
            for m in re.finditer(r"\|\s*([^|]+?)\s*\|\s*[^|]*?\s*\|\s*[^|]*?\s*\|\s*\[\[(.*?)\]\]", text):
                raw_author_year = m.group(1).strip()
                target_stem = m.group(2).strip()
                norm_key = normalize_author_name(raw_author_year)
                self.alias_map[norm_key] = target_stem

    def _load_notes(self):
        if not self.lit_dir.is_dir():
            return
        for n in self.lit_dir.glob("*.md"):
            if n.name in ("index-literature.md", "cited-references.md") or n.name.startswith("verified-"):
                continue
            content = n.read_text(encoding="utf-8", errors="ignore")
            fm_m = re.search(r"^---\s*\n(.*?)\n---", content, re.DOTALL)
            fm = fm_m.group(1) if fm_m else ""
            doi_m = re.search(r"^doi:\s*\"?([^\s\"]+)\"?", fm, re.M | re.I)
            status_m = re.search(r"^status:\s*(.*)", fm, re.M)
            author_m = re.search(r"^author:\s*(.*)", fm, re.M)
            year_m = re.search(r"^year:\s*\"?(\d{4})\"?", fm, re.M)
            title_m = re.search(r"^title:\s*\"?(.*?)\"?", fm, re.M)

            status = status_m.group(1).strip() if status_m else ""
            raw_author = author_m.group(1).strip().strip('"\'') if author_m else ""
            raw_year = year_m.group(1).strip() if year_m else ""
            raw_title = title_m.group(1).strip().strip('"\'') if title_m else ""

            clean_doi = ""
            if doi_m:
                clean_doi = doi_m.group(1).lower().strip().strip('"\'')
                clean_doi = re.sub(r"^https?://(?:dx\.)?doi\.org/", "", clean_doi)
            else:
                body_doi_m = re.search(r"10\.\d{4,9}/[-._;()/:A-Za-z0-9]+", content)
                if body_doi_m:
                    clean_doi = body_doi_m.group(0).lower().rstrip(").,").strip()

            is_expanded = (status == "расширенная") or (n.stem in self.expanded_titles)

            # Check full text dump
            ft_path = None
            if self.full_text_dir.is_dir():
                candidate_ft = self.full_text_dir / n.stem / "text.txt"
                if candidate_ft.is_file():
                    ft_path = candidate_ft
                else:
                    for d in self.full_text_dir.iterdir():
                        if d.is_dir() and (d.name == n.stem or d.name.startswith(n.stem[:25])):
                            candidate = d / "text.txt"
                            if candidate.is_file():
                                ft_path = candidate
                                break

            note_dict = {
                "path": n,
                "stem": n.stem,
                "doi": clean_doi,
                "author": raw_author,
                "year": raw_year,
                "title": raw_title,
                "status": "расширенная" if is_expanded else "краткая",
                "is_expanded": is_expanded,
                "full_text": ft_path,
                "content": content,
            }
            self.notes.append(note_dict)
            if clean_doi:
                self.doi_map[clean_doi] = note_dict

    def match_markdown_reference(self, author: str, year: str, doi: str = "", title: str = "") -> Optional[Tuple[Dict[str, any], str]]:
        clean_doi = doi.lower().strip().strip('"\'')
        clean_doi = re.sub(r"^https?://(?:dx\.)?doi\.org/", "", clean_doi)
        if clean_doi and clean_doi in self.doi_map:
            return self.doi_map[clean_doi], "doi"

        norm_author = extract_first_author(author)
        if norm_author and year:
            for nc in self.notes:
                nc_first_author = extract_first_author(nc.get("author", ""))
                nc_norm_stem = normalize_author_name(nc["stem"])
                nc_year = nc.get("year", "")
                if clean_doi and nc.get("doi") and clean_doi != nc["doi"]:
                    continue
                year_matches = (year == nc_year or year in nc["stem"])
                if year_matches:
                    author_matches = False
                    if nc_first_author and (norm_author == nc_first_author or norm_author in nc_first_author or nc_first_author in norm_author):
                        author_matches = True
                    elif re.search(rf"\b{re.escape(norm_author)}\b", nc_norm_stem):
                        author_matches = True
                    if author_matches:
                        return nc, "author_year"

        if norm_author:
            for alias_key, target_stem in self.alias_map.items():
                first_alias_author = extract_first_author(alias_key)
                if (norm_author == first_alias_author or norm_author in first_alias_author or first_alias_author in norm_author) and (year in alias_key or not year):
                    for nc in self.notes:
                        if nc["stem"] == target_stem:
                            if clean_doi and nc.get("doi") and clean_doi != nc["doi"]:
                                continue
                            return nc, "alias_cited_references"

        if norm_author and year.isdigit():
            y_int = int(year)
            for nc in self.notes:
                nc_first_author = extract_first_author(nc.get("author", ""))
                nc_norm_stem = normalize_author_name(nc["stem"])
                author_matches = False
                if nc_first_author and (norm_author == nc_first_author or norm_author in nc_first_author or nc_first_author in norm_author):
                    author_matches = True
                elif re.search(rf"\b{re.escape(norm_author)}\b", nc_norm_stem):
                    author_matches = True

                if author_matches:
                    nc_year = nc.get("year", "")
                    if nc_year.isdigit() and abs(int(nc_year) - y_int) == 1:
                        if title and nc.get("title"):
                            words_title = set(re.findall(r"\w{4,}", title.lower()))
                            words_nc = set(re.findall(r"\w{4,}", nc["title"].lower()))
                            if len(words_title & words_nc) >= 2:
                                return nc, "year_tolerance_title"
                        if "chouke" in norm_author or "chuoke" in norm_author:
                            return nc, "year_tolerance_chuoke"

        return None

    def match_note(self, entry: Dict[str, str]) -> Optional[Dict[str, any]]:
        first_author_raw = entry["author"].split(" and ")[0].split(",")[0].strip()
        first_author = normalize_author_name(first_author_raw)
        yr = entry["year"]
        doi = entry["doi"].lower()

        # 1. Match by DOI in frontmatter
        if doi:
            for nc in self.notes:
                if nc["doi"] and (nc["doi"] == doi or doi in nc["doi"] or nc["doi"] in doi):
                    return nc

        # 2. Match by normalized filename prefix
        if first_author and yr:
            pattern = re.compile(rf"^{re.escape(first_author)}\s+{re.escape(yr)}\b", re.I)
            for nc in self.notes:
                norm_stem = normalize_author_name(nc["stem"])
                if pattern.search(norm_stem):
                    return nc

        # 3. Match by year and first author in stem
        if first_author and yr:
            for nc in self.notes:
                norm_stem = normalize_author_name(nc["stem"])
                if yr in norm_stem and first_author in norm_stem:
                    return nc

        return None


@dataclass
class CitationOccurrence:
    file_path: pathlib.Path
    rel_path: str
    line_number: int
    key: str
    context_sentence: str
    mentioned_authors: List[str]


def extract_context_sentence(lines: List[str], line_idx: int, cite_key: str) -> str:
    """Извлекает предложение или пару предложений вокруг команды цитирования."""
    start_idx = max(0, line_idx - 3)
    end_idx = min(len(lines), line_idx + 4)
    block = " ".join(lines[start_idx:end_idx])
    block = " ".join(block.split())

    # Split into sentences
    sentences = re.split(r"(?<=[.!?])\s+(?=[A-ZА-Я\\])", block)
    target = ""
    for s in sentences:
        if cite_key in s or "cite" in s:
            target = s
            break
    if not target:
        target = lines[line_idx].strip()
    return target


def parse_manuscript_citations(tex_dir: pathlib.Path) -> List[CitationOccurrence]:
    """Рекурсивно обходит раскомментированные .tex файлы и находит все цитирования."""
    occurrences: List[CitationOccurrence] = []
    main_candidates = [p for p in tex_dir.glob("*.tex") if "highlights" not in p.name and "title" not in p.name]
    if not main_candidates:
        return occurrences

    visited: Set[pathlib.Path] = set()

    def process_file(p: pathlib.Path):
        if p in visited or not p.is_file():
            return
        visited.add(p)

        raw = p.read_text(encoding="utf-8", errors="ignore")
        lines = raw.splitlines()

        for idx, line in enumerate(lines):
            # Check comment
            stripped = line.strip()
            if stripped.startswith("%"):
                continue

            # Check \input or \include
            input_m = re.findall(r"\\(?:input|include)\{([^}]+)\}", line)
            for inc in input_m:
                inc_path = tex_dir / inc
                if not inc_path.suffix:
                    inc_path = inc_path.with_suffix(".tex")
                process_file(inc_path)

            # Check \cite
            cite_matches = re.finditer(r"\\[a-zA-Z*]*cite[a-zA-Z*]*(?:\[[^\]]*\])*\{([^}]+)\}", line)
            for cm in cite_matches:
                keys = [k.strip() for k in cm.group(1).split(",") if k.strip()]
                for k in keys:
                    ctx = extract_context_sentence(lines, idx, k)
                    # Extract mentioned Latin names (e.g. Tan and Homsy, Kim et al.)
                    names = re.findall(r"\b([A-Z][a-zA-Z\-\'\`]+)(?:\s+and\s+[A-Z][a-zA-Z\-\'\`]+|\s+et\s+al\.)?", ctx)
                    occurrences.append(CitationOccurrence(
                        file_path=p,
                        rel_path=p.relative_to(tex_dir).as_posix(),
                        line_number=idx + 1,
                        key=k,
                        context_sentence=ctx,
                        mentioned_authors=names,
                    ))

    # Start from main.tex
    main_tex = tex_dir / "main.tex"
    if main_tex.is_file():
        process_file(main_tex)
    else:
        for mc in main_candidates:
            process_file(mc)

    return occurrences


def sync_audit_ledger(
    ledger_path: pathlib.Path,
    occurrences: List[CitationOccurrence],
    bib_db: BibDatabase,
    vault_index: VaultLiteratureIndex,
) -> Dict[str, any]:
    """Синхронизирует постоянный реестр citations-audit.md для всех вызовов цитирования."""
    existing_by_exact: Dict[Tuple[str, int, str], Dict[str, any]] = {}
    existing_by_sec_key: Dict[Tuple[str, str], List[Dict[str, any]]] = {}
    existing_by_key: Dict[str, List[Dict[str, any]]] = {}

    if ledger_path.is_file():
        text = ledger_path.read_text(encoding="utf-8", errors="ignore")
        # Parse existing items: ### [STATUS] #ID. L.NUM | KEY
        pattern = re.compile(
            r"###\s*\[(.*?)\]\s*(#\d+)\.\s*L\.(\d+)\s*\|\s*([^\n\r]+)\s*\n(.*?)(?=\n###|\Z)",
            re.DOTALL
        )
        for m in pattern.finditer(text):
            status = m.group(1).strip()
            item_id = m.group(2).strip()
            header_line = int(m.group(3).strip())
            k = m.group(4).strip()
            body = m.group(5).strip()

            addr_m = re.search(r"-\s*\*\*Адрес:\*\*\s*`([^:]+):(\d+)`", body)
            rel_path = addr_m.group(1).strip() if addr_m else ""
            line_num = int(addr_m.group(2).strip()) if addr_m else header_line

            rec = {
                "status": status,
                "id": item_id,
                "rel_path": rel_path,
                "line_num": line_num,
                "key": k,
                "body": body,
            }
            if rel_path:
                existing_by_exact[(rel_path, line_num, k)] = rec
                existing_by_sec_key.setdefault((rel_path, k), []).append(rec)
            existing_by_key.setdefault(k, []).append(rec)

    used_records = set()

    def find_existing_record(occ: CitationOccurrence) -> Optional[Dict[str, any]]:
        # 1. Exact match by (rel_path, line_num, key)
        exact_key = (occ.rel_path, occ.line_number, occ.key)
        if exact_key in existing_by_exact:
            rec = existing_by_exact[exact_key]
            if id(rec) not in used_records:
                used_records.add(id(rec))
                return rec

        # 2. Match within same section and key with close line number (+/- 15 lines)
        sec_key = (occ.rel_path, occ.key)
        if sec_key in existing_by_sec_key:
            for rec in existing_by_sec_key[sec_key]:
                if id(rec) not in used_records and abs(rec["line_num"] - occ.line_number) <= 15:
                    used_records.add(id(rec))
                    return rec

        # 3. Match within same section and key (any line)
        if sec_key in existing_by_sec_key:
            for rec in existing_by_sec_key[sec_key]:
                if id(rec) not in used_records:
                    used_records.add(id(rec))
                    return rec

        # 4. Fallback: match by key across manuscript if unused
        if occ.key in existing_by_key:
            for rec in existing_by_key[occ.key]:
                if id(rec) not in used_records:
                    used_records.add(id(rec))
                    return rec

        return None

    total_calls = len(occurrences)
    unique_keys = len(set(occ.key for occ in occurrences))
    verified_count = 0
    defect_count = 0
    brief_count = 0
    pending_count = 0

    lines = []
    lines.append(f"# Реестр семантического аудита цитирований: {ledger_path.parent.parent.name}")
    lines.append(f"Дата генерации: {datetime.date.today().isoformat()} | Всего вызовов: {total_calls} (уникальных ключей: {unique_keys})\n")
    lines.append("## Статистика верификации\n")
    lines.append("- [ ] Ожидает проверки")
    lines.append("- [OK] Верифицировано (контекст проверен по расширенной заметке / первоисточнику)")
    lines.append("- [!] Дефект цитирования (выявлено и подтверждено расхождение)")
    lines.append("- [БЛОК: КРАТКАЯ] Источник имеет лишь краткую заметку (цитирование запрещено)\n")
    lines.append("---\n")

    current_section = ""
    for idx, occ in enumerate(occurrences, start=1):
        k = occ.key
        sec_name = occ.rel_path
        if sec_name != current_section:
            current_section = sec_name
            lines.append(f"\n## {current_section}\n")

        # Determine Vault status
        is_author = k in bib_db.author_keys
        entry = bib_db.entries.get(k)
        matched_note = vault_index.match_note(entry) if entry else None

        vault_status = "UNKNOWN"
        note_link = ""
        ft_info = ""
        abstract_excerpt = ""

        if is_author:
            vault_status = "AUTHOR"
            note_link = "Собственные публикации автора (`biblio/author.bib`)"
        elif matched_note:
            note_link = f"[[{matched_note['stem']}]]"
            if matched_note["is_expanded"]:
                vault_status = "EXPANDED"
            else:
                vault_status = "BRIEF"

            if matched_note["full_text"]:
                ft_info = matched_note["full_text"].as_posix()

            # Extract abstract or relevance from note content
            content = matched_note["content"]
            rel_m = re.search(
                r"##\s*(?:Relevance to (?:Project|Dissertation)|Значение для (?:проекта|диссертации))\s*\n(.*?)(?=\n##|\Z)",
                content,
                re.DOTALL | re.I,
            )
            if rel_m:
                abstract_excerpt = " ".join(rel_m.group(1).split())[:250]
            else:
                abs_m = re.search(r"##\s*Abstract\s*\n(.*?)(?=\n##|\Z)", content, re.DOTALL | re.I)
                if abs_m:
                    abstract_excerpt = " ".join(abs_m.group(1).split())[:250]
        else:
            vault_status = "MISSING"
            note_link = "Отсутствует в Vault"

        # Determine initial audit status
        matched_rec = find_existing_record(occ)
        if matched_rec:
            status = matched_rec["status"]
            body_extra = matched_rec["body"]
        else:
            body_extra = ""
            if is_author:
                status = "OK"
            elif vault_status == "BRIEF":
                status = "БЛОК: КРАТКАЯ"
            elif vault_status == "MISSING":
                status = "БЛОК: НЕТ В VAULT"
            else:
                status = " "

        if status == "OK":
            verified_count += 1
        elif status == "!":
            defect_count += 1
        elif status.startswith("БЛОК"):
            brief_count += 1
        else:
            pending_count += 1

        lines.append(f"### [{status}] #{idx:02d}. L.{occ.line_number} | {k}")
        lines.append(f"- **Контекст рукописи:** «{occ.context_sentence}»")
        lines.append(f"- **Адрес:** `{occ.rel_path}:{occ.line_number}`")
        lines.append(f"- **Источник:** {note_link} (категория: {vault_status})")
        if entry:
            lines.append(f"- **Библиография:** {entry['author']} ({entry['year']}) -- *{entry['title']}*")
        if ft_info:
            lines.append(f"- **Полный текст:** `{ft_info}`")
        if abstract_excerpt:
            lines.append(f"- **Суть источника:** {abstract_excerpt}...")

        if body_extra:
            # Preserve reviewer's analysis (skip all auto-generated fields)
            auto_prefixes = (
                "- **Контекст",
                "- **Адрес",
                "- **Источник",
                "- **Библиография",
                "- **Полный текст",
                "- **Суть источника",
            )
            reviewer_lines = [
                b_line for b_line in body_extra.splitlines()
                if not any(b_line.startswith(p) for p in auto_prefixes)
                and not b_line.strip().startswith("## ")
                and not b_line.strip().startswith("---")
            ]
            while reviewer_lines and not reviewer_lines[0].strip():
                reviewer_lines.pop(0)
            while reviewer_lines and not reviewer_lines[-1].strip():
                reviewer_lines.pop()

            if not any(l.startswith("- **Сверка") for l in reviewer_lines):
                reviewer_lines.append("- **Сверка:** ")
            if not any(l.startswith("- **Вердикт") for l in reviewer_lines):
                reviewer_lines.append("- **Вердикт:** ")
            lines.extend(reviewer_lines)
        else:
            lines.append("- **Сверка:** ")
            lines.append("- **Вердикт:** ")

        lines.append("")

    ledger_path.parent.mkdir(parents=True, exist_ok=True)
    ledger_path.write_text("\n".join(lines), encoding="utf-8")

    return {
        "total": total_calls,
        "unique": unique_keys,
        "verified": verified_count,
        "defects": defect_count,
        "brief": brief_count,
        "pending": pending_count,
    }


class MarkdownBibValidator:
    """Валидатор библиографических разделов в Markdown-заметках Vault."""

    def __init__(self, project_root: pathlib.Path, vault_index: VaultLiteratureIndex):
        self.project_root = project_root
        self.vault_index = vault_index
        self.vault_dir = project_root / "vault"
        self._vault_stems: Set[str] = {p.stem for p in self.vault_dir.rglob("*.md")}

    def validate_file(self, file_path: pathlib.Path) -> Dict[str, any]:
        text = file_path.read_text(encoding="utf-8", errors="ignore")
        lines = text.splitlines()

        internal_links = []
        external_refs = []
        in_bib_section = False
        current_sub = None

        bib_header_pat = re.compile(r"^#{1,3}\s+(?:\d+\.\s*)?(?:Библиография|Литература|Источники|References)\b", re.I)
        sub_vault_pat = re.compile(r"^#{2,4}\s+(?:\d+\.\d+\.\s*)?(?:Заметки в Vault|Внутренняя литература)\b", re.I)
        sub_ext_pat = re.compile(r"^#{2,4}\s+(?:\d+\.\d+\.\s*)?(?:Внешняя литература)\b", re.I)

        for line in lines:
            line_str = line.strip()
            if bib_header_pat.search(line_str):
                in_bib_section = True
                current_sub = None
                continue
            if in_bib_section and line_str.startswith("# ") and not bib_header_pat.search(line_str):
                in_bib_section = False
                current_sub = None
                continue

            if in_bib_section:
                if sub_vault_pat.search(line_str):
                    current_sub = "vault"
                    continue
                elif sub_ext_pat.search(line_str):
                    current_sub = "external"
                    continue
                elif line_str.startswith("## ") and not (sub_vault_pat.search(line_str) or sub_ext_pat.search(line_str)):
                    current_sub = None

                if current_sub == "vault":
                    for m in re.finditer(r"\[\[(.*?)\]\]", line_str):
                        raw_target = m.group(1).split("|")[0].split("#")[0].strip()
                        target_stem = pathlib.Path(raw_target).stem
                        exists = target_stem in self._vault_stems or (self.vault_dir / f"{target_stem}.md").is_file()
                        internal_links.append({
                            "target": raw_target,
                            "exists": exists,
                            "line": line_str,
                        })

                elif current_sub == "external":
                    if line_str.startswith("- ") or line_str.startswith("* "):
                        entry_text = line_str.lstrip("-* ").strip()
                        doi_m = re.search(r"10\.\d{4,9}/[-._;()/:A-Za-z0-9]+", entry_text)
                        doi = doi_m.group(0).rstrip(").,") if doi_m else ""

                        yr_m = re.search(r"\b(19\d\d|20\d\d)[a-z]?\b", entry_text)
                        year = yr_m.group(1) if yr_m else ""

                        auth_m = re.search(r"^\*{0,2}([^\W\d_]+(?:-[^\W\d_]+)*)", entry_text)
                        author = auth_m.group(1).strip() if auth_m else ""

                        match = self.vault_index.match_markdown_reference(author, year, doi, entry_text)
                        external_refs.append({
                            "raw": entry_text,
                            "author": author,
                            "year": year,
                            "doi": doi,
                            "match": match,
                        })

        broken_links = [l for l in internal_links if not l["exists"]]
        valid_links = [l for l in internal_links if l["exists"]]
        duplicates = [r for r in external_refs if r["match"] is not None]
        external_ok = [r for r in external_refs if r["match"] is None]

        return {
            "file": file_path,
            "broken_links": broken_links,
            "valid_links": valid_links,
            "duplicates": duplicates,
            "external_ok": external_ok,
        }


def main():
    parser = argparse.ArgumentParser(description="Семантическая проверка цитирований и ценз Vault")
    parser.add_argument("tex_dir", nargs="?", default=None, help="Каталог рукописи (где лежит main.tex)")
    parser.add_argument("--md", type=str, metavar="PATH", help="Путь к Markdown-файлу или каталогу заметок Vault для проверки библиографии")
    parser.add_argument("--strict", action="store_true", help="Код возврата 1 при наличии кратких/отсутствующих заметок или дубликатов в Markdown")
    parser.add_argument("--sync-audit", action="store_true", help="Создать или обновить <review_dir>/citations-audit.md")
    parser.add_argument("--status", action="store_true", help="Показать статистику аудита")
    parser.add_argument("--next", type=int, metavar="N", help="Выдать следующие N цитат для проверки агентом")
    parser.add_argument("--section", help="Фильтровать по имени раздела (например, base)")

    args = parser.parse_args()

    # Locate project root (look for biblio/ and vault/)
    project_root = pathlib.Path(__file__).resolve().parent.parent
    if not ((project_root / "biblio").is_dir() and (project_root / "vault").is_dir()):
        cur = pathlib.Path.cwd().resolve()
        while cur.parent != cur:
            if (cur / "biblio").is_dir() and (cur / "vault").is_dir():
                project_root = cur
                break
            cur = cur.parent

    if args.md:
        md_target = pathlib.Path(args.md).resolve()
        if not md_target.exists():
            print(f"Ошибка: Путь '{md_target}' не найден.", file=sys.stderr)
            sys.exit(2)

        files = [md_target] if md_target.is_file() else sorted(md_target.rglob("*.md"))
        v_index = VaultLiteratureIndex(project_root)
        validator = MarkdownBibValidator(project_root, v_index)

        total_broken = 0
        total_valid = 0
        total_dup = 0
        total_ext_ok = 0

        for f in files:
            res = validator.validate_file(f)
            rel_path = f.relative_to(project_root) if f.is_relative_to(project_root) else f
            b_cnt = len(res["broken_links"])
            v_cnt = len(res["valid_links"])
            d_cnt = len(res["duplicates"])
            e_cnt = len(res["external_ok"])

            total_broken += b_cnt
            total_valid += v_cnt
            total_dup += d_cnt
            total_ext_ok += e_cnt

            if b_cnt or d_cnt or e_cnt or v_cnt:
                print(f"\n=== Проверка Markdown-библиографии: {rel_path} ===")
                print(f"  [VALID_LINK]         Корректные вики-ссылки: {v_cnt}")
                print(f"  [EXTERNAL_OK]        Внешние источники без дубликатов: {e_cnt}")
                if d_cnt:
                    print(f"  [DUPLICATE_INTERNAL] Внутренние дубликаты (БЛОК): {d_cnt}")
                    for d in res["duplicates"]:
                        note_info, match_type = d["match"]
                        print(f"    - '{d['author']} ({d['year']})' совпадает с [[{note_info['stem']}]] ({match_type})")
                if b_cnt:
                    print(f"  [BROKEN_LINK]        Битые вики-ссылки (БЛОК): {b_cnt}")
                    for bl in res["broken_links"]:
                        print(f"    - Цель не найдена: [[{bl['target']}]]")

        print("\n=== Итого по проверке Markdown ===")
        print(f"  Файлов проверено: {len(files)}")
        print(f"  [VALID_LINK]: {total_valid} | [EXTERNAL_OK]: {total_ext_ok} | [DUPLICATE_INTERNAL]: {total_dup} | [BROKEN_LINK]: {total_broken}")

        if args.strict and (total_dup > 0 or total_broken > 0):
            sys.exit(1)
        sys.exit(0)

    if not args.tex_dir:
        parser.print_help()
        sys.exit(2)

    tex_dir = pathlib.Path(args.tex_dir).resolve()
    if not tex_dir.is_dir():
        print(f"Ошибка: Каталог '{tex_dir}' не найден.", file=sys.stderr)
        sys.exit(2)

    # Determine review dir
    sub_root = tex_dir.parent if tex_dir.name == "Manuscript" else tex_dir
    review_dir = sub_root / "AI-review" if (sub_root / "AI-review").is_dir() else sub_root / "claude-review"
    ledger_path = review_dir / "citations-audit.md"

    bib_db = BibDatabase(project_root)
    vault_index = VaultLiteratureIndex(project_root)
    occurrences = parse_manuscript_citations(tex_dir)

    if not occurrences:
        print(f"В каталоге {tex_dir} цитирований не обнаружено.")
        sys.exit(0)

    # Extract unique keys
    unique_keys = sorted(list({occ.key for occ in occurrences}))

    author_keys = []
    expanded_keys = []
    brief_keys = []
    missing_keys = []

    for k in unique_keys:
        if k in bib_db.author_keys:
            author_keys.append(k)
        else:
            entry = bib_db.entries.get(k)
            matched = vault_index.match_note(entry) if entry else None
            if matched:
                if matched["is_expanded"]:
                    expanded_keys.append((k, matched))
                else:
                    brief_keys.append((k, matched))
            else:
                missing_keys.append(k)

    print(f"=== Результаты ценза источников Vault ({len(unique_keys)} уникальных ключей) ===")
    print(f"  [AUTHOR]   Статьи автора: {len(author_keys)}")
    print(f"  [EXPANDED] Расширенные заметки (допущены): {len(expanded_keys)}")
    print(f"  [BRIEF]    Краткие заметки (БЛОК): {len(brief_keys)}")
    print(f"  [MISSING]  Отсутствуют в Vault (БЛОК): {len(missing_keys)}")

    if brief_keys:
        print("\n[!] Работы, запрещенные к цитированию (только краткая заметка):")
        for k, n in brief_keys:
            print(f"  - \\cite{{{k}}} -> [[{n['stem']}]] (требуется /review-paper)")

    if missing_keys:
        print("\n[!] Работы, отсутствующие в базе знаний Vault:")
        for k in missing_keys:
            entry = bib_db.entries.get(k)
            desc = f"{entry['author']} ({entry['year']})" if entry else "нет в .bib"
            print(f"  - \\cite{{{k}}} -> {desc}")

    # Synchronize ledger
    if args.sync_audit or not ledger_path.is_file():
        stats = sync_audit_ledger(ledger_path, occurrences, bib_db, vault_index)
        print(f"\nРеестр аудита актуализирован: {ledger_path}")
        print(f"  Вызовов цитирования: {stats['total']} (уникальных ключей: {stats['unique']})")
        print(f"  Проверено [OK]: {stats['verified']} | Дефектов [!]: {stats['defects']} | Кратких [БЛОК]: {stats['brief']} | В очереди: {stats['pending']}")

    # Handle --next N
    if args.next and ledger_path.is_file():
        text = ledger_path.read_text(encoding="utf-8", errors="ignore")
        pending_matches = list(re.finditer(r"###\s*\[\s*\]\s*(#\d+)\.\s*(L\.\d+\s*\|\s*[^\n\r]+)\n(.*?)(?=\n###|\Z)", text, re.DOTALL))
        count = min(args.next, len(pending_matches))
        print(f"\n=== Следующие {count} цитат для семантической проверки ===")
        for i in range(count):
            m = pending_matches[i]
            print(f"\n### {m.group(1)} {m.group(2)}")
            print(m.group(3).strip())

    # Exit code in strict mode
    if args.strict and (brief_keys or missing_keys):
        sys.exit(1)


if __name__ == "__main__":
    main()
