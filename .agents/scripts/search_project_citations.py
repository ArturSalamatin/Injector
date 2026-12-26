#!/usr/bin/env python3
"""Детерминированный поиск цитирований статьи в материалах проекта (stdlib).

Ищет упоминания работы по (фамилия первого автора, год) либо по YAML frontmatter
заметки (--note) в 5 областях проекта:
  - manuscript/ (*.md, *.docx)
  - Draft/ (*.md, *.docx)
  - дополнительные каталоги из passport.json (domain_profile.citation_search_areas)
  - Submissions/ (*.md, *.docx, *.tex; при отсутствии каталога пропускается)
  - vault/knowledge/literature/ (*.md, кроме подкаталога full text/)

Для .docx разбирает word/document.xml (а также word/footnotes.xml и
word/endnotes.xml при наличии и непустоте; word/comments.xml и удалённый текст
Track Changes w:delText намеренно вне области сканирования) без распаковки медиа и OLE:
  1) извлекает номер ссылки N из секции списка литературы (в т.ч. без пробела
     после точки: '42.Author...'), останавливаясь на следующем Heading*;
  2) ищет в теле документа (вне списка литературы) фамилию автора, надстрочные
     прогоны w:vertAlign="superscript" и скобочные ссылки [...] с раскрытием
     списков и диапазонов ('8, 42-43' -> {8, 42, 43});
  3) разбирает HTML-экранированные поля ADDIN EN.CITE через html.unescape().

Только Python 3 stdlib; рукописи открываются строго в режиме чтения.
"""

from __future__ import annotations

import argparse
import html
import json
import re
import sys
import time
import unicodedata
import zipfile
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any
from xml.etree import ElementTree as ET

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

W_NS = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
W = f"{{{W_NS}}}"

CONFIDENCE_ORDER: dict[str, int] = {
    "endnote": 4,
    "exact-author": 3,
    "superscript-num": 2,
    "heuristic": 1,
}

LIGATURES: dict[str, str] = {
    "\ufb00": "ff",
    "\ufb01": "fi",
    "\ufb02": "fl",
    "\ufb03": "ffi",
    "\ufb04": "ffl",
    "\u00df": "ss",
    "\u00e6": "ae",
    "\u00c6": "AE",
    "\u0153": "oe",
    "\u0152": "OE",
    "\u00f8": "o",
    "\u00d8": "O",
    "\u0142": "l",
    "\u0141": "L",
}

DEFAULT_AREA_SPECS: tuple[tuple[str, tuple[str, ...], bool], ...] = (
    ("manuscript", (".md", ".docx"), False),
    ("Draft", (".md", ".docx"), True),
    ("Submissions", (".md", ".docx", ".tex"), True),
    ("reports", (".md", ".docx", ".tex"), True),
    ("vault/knowledge/literature", (".md",), True),
)
AREA_SPECS: tuple[tuple[str, tuple[str, ...], bool], ...] = DEFAULT_AREA_SPECS


def load_area_specs(repo_root: Path) -> tuple[tuple[str, tuple[str, ...], bool], ...]:
    """Загружает список областей поиска из passport.json либо возвращает DEFAULT_AREA_SPECS."""
    passport_path = repo_root / ".agents" / "project" / "passport.json"
    if not passport_path.is_file():
        return DEFAULT_AREA_SPECS
    try:
        data = json.loads(passport_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return DEFAULT_AREA_SPECS
    raw_areas = (data.get("domain_profile") or {}).get("citation_search_areas")
    if not isinstance(raw_areas, list) or not raw_areas:
        return DEFAULT_AREA_SPECS
    parsed: list[tuple[str, tuple[str, ...], bool]] = []
    for item in raw_areas:
        if isinstance(item, dict) and isinstance(item.get("path"), str):
            exts = tuple(str(e) for e in (item.get("exts") or [".md", ".docx", ".tex"]))
            parsed.append((item["path"], exts, bool(item.get("recursive", True))))
        elif isinstance(item, str):
            parsed.append((item, (".md", ".docx", ".tex"), True))
    return tuple(parsed) if parsed else DEFAULT_AREA_SPECS

REF_HEADING_RE = re.compile(
    r"^(?:References|Bibliography|Literature\s+Cited|Список\s+литературы)\s*$",
    re.IGNORECASE,
)
BIB_ENTRY_NUM_RE = re.compile(r"^\s*\[?(\d{1,4})\]?[.)]\s*")
LEADING_MINUS_RE = re.compile(r"^\s*[-\u2013\u2014\u2212]")
CITATION_LIST_RE = re.compile(
    r"^\d{1,3}(?:\s*[,;]\s*\d{1,3}|\s*[-\u2013\u2014]\s*\d{1,3})*$"
)
BRACKET_NUM_RE = re.compile(
    r"\[(\d{1,3}(?:\s*[,;]\s*\d{1,3}|\s*[-\u2013\u2014]\s*\d{1,3})*)\]"
)
YEAR_TOKEN_RE = re.compile(r"(?<!\d)(1[89]\d{2}|20\d{2})(?!\d)")
CITE_BLOCK_RE = re.compile(r"<Cite\b[^>]*>(.*?)</Cite>", re.IGNORECASE | re.DOTALL)
TAG_AUTHOR_RE = re.compile(r"<Author>(.*?)</Author>", re.IGNORECASE | re.DOTALL)
TAG_YEAR_RE = re.compile(r"<Year>(.*?)</Year>", re.IGNORECASE | re.DOTALL)
TAG_RECNUM_RE = re.compile(r"<RecNum>(.*?)</RecNum>", re.IGNORECASE | re.DOTALL)
TAG_DISPLAY_RE = re.compile(r"<DisplayText>(.*?)</DisplayText>", re.IGNORECASE | re.DOTALL)
HTML_TAG_RE = re.compile(r"<[^>]+>")
SURNAME_PARTICLES = {"de", "del", "der", "van", "von", "la", "le", "da", "di", "du", "st"}
NAME_SUFFIXES = {"jr", "sr", "ii", "iii", "iv", "2nd", "3rd", "4th"}
NO_BREAK_ABBR_RE = re.compile(
    r"(?:\bet\s+al|\bFig|\bFigs|\bEq|\bEqs|\bRef|\bRefs|\bSec|\bSecs|\bVol|\bpp|\bp|\bDr|\bProf|\bMr|\bMs|\bNo|\b[A-ZА-ЯЁ])\.$",
    re.IGNORECASE,
)
MATH_PREFIX_RE = re.compile(r"(?:10|[0-9^×+\-\u2013\u2014\u2212=/*(\[])$")
SINGLE_VAR_PREFIX_RE = re.compile(r"(?:^|[\s(\[=+\-\u2013\u2014\u2212*/])[a-zA-Z]$")
SKIP_BRACKET_BEFORE_RE = re.compile(r"(?:\beq|\beqs|\bfig|\bfigs|\btab|\btable|\bsec)\s*\.?\s*$", re.IGNORECASE)
FRONTMATTER_RE = re.compile(r"^---\s*\n(.*?)\n---\s*(?:\n|$)", re.DOTALL)
BIB_INDEX_NAMES = {"index-literature.md", "cited-references.md"}


@dataclass
class CitationHit:
    area: str
    file: str
    location: str
    confidence: str
    methods: list[str]
    matched_token: str
    context: str


@dataclass
class SearchReport:
    author_query: str
    author_folded: str
    year: int
    elapsed_sec: float
    summary: dict[str, dict[str, Any]]
    hits: list[CitationHit]
    missing_dirs: list[str] = field(default_factory=list)
    skipped_pdfs: int = 0
    other_year_filtered: int = 0
    self_note_skipped: str | None = None
    warnings: list[str] = field(default_factory=list)


def fold_text(s: str) -> str:
    """Снимает диакритику, заменяет лигатуры и переводит строку в нижний регистр."""
    for k, v in LIGATURES.items():
        s = s.replace(k, v)
    s = re.sub(r"\{\\['\"`^~=.uvHc]\s*([A-Za-z])\}", r"\1", s)
    s = re.sub(r"\\['\"`^~=.uvHc]\{([A-Za-z])\}", r"\1", s)
    nfd = unicodedata.normalize("NFKD", s)
    return "".join(ch for ch in nfd if not unicodedata.combining(ch)).lower()


TEX_ACCENT_RE = re.compile(
    r"\{\\['\"`^~=.uvHc]\s*([A-Za-z])\}|\\['\"`^~=.uvHc]\{([A-Za-z])\}"
)


def fold_with_map(s: str) -> tuple[str, list[int], list[int]]:
    """Складывает строку как fold_text() и возвращает отображения folded -> [orig_start, orig_end)."""
    out_chars: list[str] = []
    start_map: list[int] = []
    end_map: list[int] = []
    pos = 0
    n = len(s)
    while pos < n:
        tm = TEX_ACCENT_RE.match(s, pos)
        if tm:
            base_ch = (tm.group(1) or tm.group(2)).lower()
            out_chars.append(base_ch)
            start_map.append(pos)
            end_map.append(tm.end())
            pos = tm.end()
            continue
        ch = s[pos]
        repl = LIGATURES.get(ch)
        if repl is not None:
            folded_ch = repl.lower()
        else:
            nfd = unicodedata.normalize("NFKD", ch)
            folded_ch = "".join(c for c in nfd if not unicodedata.combining(c)).lower()
        for fc in folded_ch:
            out_chars.append(fc)
            start_map.append(pos)
            end_map.append(pos + 1)
        pos += 1
    return "".join(out_chars), start_map, end_map


def build_author_regex(surname: str) -> re.Pattern[str]:
    """Строит границу слова для фамилии (включая составные и с дефисом)."""
    folded = fold_text(surname).strip()
    parts = [p for p in re.split(r"[\s\-]+", folded) if p]
    if not parts:
        raise ValueError(f"Пустая фамилия автора: {surname!r}")
    body = r"[\s\-]+".join(re.escape(p) for p in parts)
    return re.compile(rf"(?<![a-zа-яё]){body}(?![a-zа-яё])")


def extract_first_surname(author_field: str) -> str:
    """Извлекает фамилию первого автора из строки frontmatter или свободного ввода."""
    cleaned = author_field.strip().strip('"').strip("'")
    if not cleaned:
        raise ValueError("Пустое поле автора.")
    # Первый автор до запятой (если это не 'Surname, Initials'), точки с запятой или 'and'
    first_chunk = re.split(r"\s+and\s+|;|\s+и\s+", cleaned, maxsplit=1)[0].strip()
    # И для 'Surname, Initials', и для 'First Last, Second Author' первый автор слева от ','
    candidate = first_chunk.split(",", 1)[0].strip() if "," in first_chunk else first_chunk
    tokens = [t.strip(".,()") for t in candidate.split() if t.strip(".,()")]
    while len(tokens) >= 2 and fold_text(tokens[-1]) in NAME_SUFFIXES:
        tokens.pop()
    if not tokens:
        raise ValueError(f"Не удалось выделить фамилию из {author_field!r}")
    idx = len(tokens) - 1
    while idx > 0 and fold_text(tokens[idx - 1]) in SURNAME_PARTICLES:
        idx -= 1
    return " ".join(tokens[idx:])


def parse_note_metadata(repo_root: Path, note_arg: str) -> tuple[str, int, Path]:
    """Читает author и year из YAML frontmatter заметки vault."""
    candidate = Path(note_arg)
    if not candidate.exists():
        lit_dir = repo_root / "vault" / "knowledge" / "literature"
        stem = note_arg if note_arg.endswith(".md") else f"{note_arg}.md"
        candidate = lit_dir / stem
    if not candidate.exists():
        raise FileNotFoundError(f"Заметка не найдена: {note_arg}")
    text = candidate.read_text(encoding="utf-8-sig", errors="replace")
    m = FRONTMATTER_RE.match(text)
    if not m:
        raise ValueError(f"Отсутствует YAML frontmatter в заметке: {candidate}")
    fm: dict[str, str] = {}
    for line in m.group(1).splitlines():
        if ":" in line and not line.lstrip().startswith("#"):
            k, v = line.split(":", 1)
            fm[k.strip().lower()] = v.strip().strip('"').strip("'")
    author_raw = fm.get("author", "")
    year_raw = fm.get("year", "")
    if not author_raw or not re.fullmatch(r"(1[89]\d{2}|20\d{2})", year_raw):
        raise ValueError(
            f"Неполные поля author/year в frontmatter {candidate}: author={author_raw!r}, year={year_raw!r}"
        )
    return extract_first_surname(author_raw), int(year_raw), candidate.resolve()


def expand_citation_numbers(raw: str) -> set[int] | None:
    """Раскрывает строку ссылок ('8, 42-43' -> {8, 42, 43}); отсекает отрицательные степени."""
    s = raw.strip()
    if not s or LEADING_MINUS_RE.match(s):
        return None
    # Допускаем одиночную завершающую запятую/точку внутри ручного прогона ('7,')
    s = s.rstrip(",;.")
    if not s or not CITATION_LIST_RE.fullmatch(s):
        return None
    result: set[int] = set()
    for token in re.split(r"\s*[,;]\s*", s):
        if not token:
            continue
        parts = re.split(r"\s*[-\u2013\u2014]\s*", token)
        if len(parts) == 1:
            num = int(parts[0])
            if not (1 <= num <= 999):
                return None
            result.add(num)
        elif len(parts) == 2:
            a, b = int(parts[0]), int(parts[1])
            if not (1 <= a <= 999 and 1 <= b <= 999) or b < a or (b - a) > 50:
                return None
            result.update(range(a, b + 1))
        else:
            return None
    return result if result else None


def is_math_power_context(preceding_text: str) -> bool:
    """Возвращает True, если текст непосредственно перед надстрочным прогоном похож на основание степени."""
    if not preceding_text:
        return False
    # Если перед прогоном пробел, это обычная ссылка ('theory 7.'), кроме случая после '=' / '^'
    if preceding_text[-1].isspace():
        trimmed = preceding_text.rstrip()
        return bool(trimmed and trimmed[-1] in {"^", "=", "+", "-", "\u2013", "\u2014", "\u2212", "\u00d7"})
    if MATH_PREFIX_RE.search(preceding_text):
        return True
    if SINGLE_VAR_PREFIX_RE.search(preceding_text):
        return True
    return False


def split_sentences(text: str) -> list[tuple[int, int, str]]:
    """Делит текст на предложения с сохранением смещений [start, end)."""
    norm = re.sub(r"\s+", " ", text).strip()
    if not norm:
        return []
    spans: list[tuple[int, int, str]] = []
    start = 0
    for m in re.finditer(r"([.!?])\s+(?=[A-ZА-ЯЁ0-9(\[\"])", norm):
        cand = norm[start : m.end(1)]
        if NO_BREAK_ABBR_RE.search(cand):
            continue
        spans.append((start, m.end(1), cand.strip()))
        start = m.end()
    if start < len(norm):
        spans.append((start, len(norm), norm[start:].strip()))
    return spans


def extract_sentence_context(text: str, needle_pos: int, max_len: int = 420) -> str:
    """Возвращает ±1 предложение вокруг позиции needle_pos."""
    flat = re.sub(r"\s+", " ", text).strip()
    if not flat:
        return ""
    spans = split_sentences(flat)
    if not spans:
        return flat[:max_len]
    pos = max(0, min(needle_pos, len(flat) - 1))
    idx = 0
    for i, (s, e, _) in enumerate(spans):
        if s <= pos <= e:
            idx = i
            break
        if pos > e:
            idx = i
    lo = max(0, idx - 1)
    hi = min(len(spans), idx + 2)
    snippet = " ".join(spans[k][2] for k in range(lo, hi))
    if len(snippet) > max_len:
        hit_sent = spans[idx][2]
        if len(hit_sent) > max_len:
            half = max_len // 2 - 2
            rel = max(0, min(pos - spans[idx][0], len(hit_sent)))
            left = max(0, rel - half)
            right = min(len(hit_sent), left + max_len - 3)
            snippet = hit_sent[left:right].strip()
            if left > 0:
                snippet = "…" + snippet
            if right < len(hit_sent):
                snippet = snippet + "…"
        else:
            snippet = hit_sent
    return snippet.replace("\u2014", "\u2013")


def classify_year_proximity(
    text: str,
    match_start: int,
    match_end: int,
    target_year: int,
    window: int = 180,
) -> str:
    """Различает exact-year, other-year и no-year рядом с найденной фамилией.

    Проверяет прежде всего окно ПОСЛЕ фамилии (до конца клаузы / ';'), чтобы год
    предыдущего автора ('Author A (1988) extended Author B’s model') не
    отфильтровывал текущее упоминание как чужой год.
    """
    target_str = str(target_year)
    after = text[match_end : min(len(text), match_end + 80)]
    # Ограничиваем правый контекст границей цитирования (';', ']]' или концом предложения)
    cut_m = re.search(r";|\]\]|[.!?]\s+(?=[A-ZА-ЯЁ])", after)
    after_clause = after[: cut_m.start()] if cut_m else after
    after_years = YEAR_TOKEN_RE.findall(after_clause)
    if target_str in after_years:
        return "exact-year"
    if after_years:
        return "other-year"
    # Проверяем короткий левый контекст только если между годом и фамилией нет глагольной/ссылочной границы
    before = text[max(0, match_start - 20) : match_start]
    if not re.search(r"\)|;|extended|following|after|unlike|see\s+also", before, re.IGNORECASE):
        before_years = YEAR_TOKEN_RE.findall(before)
        if target_str in before_years:
            return "exact-year"
        if before_years:
            return "other-year"
    # Более широкое окно (длинная библиографическая запись / строка таблицы)
    wide_start = max(0, match_start - window)
    wide_end = min(len(text), match_end + window)
    wide_slice = text[wide_start:wide_end]
    # Если это связное предложение с чужим годом до фамилии (напр. 'Author A (1988) extended Author B’s model'),
    # не считаем чужой год в широком окне доказательством принадлежности текущему автору.
    if re.search(r"\((?:1[89]\d{2}|20\d{2})\)\s+(?:\w+\s+){0,3}$", text[max(0, match_start - 45) : match_start]):
        return "no-year"
    wide_years = YEAR_TOKEN_RE.findall(wide_slice)
    if target_str in wide_years:
        return "exact-year"
    if wide_years:
        sent = extract_sentence_context(text, match_start, max_len=260)
        sent_years = YEAR_TOKEN_RE.findall(sent)
        if target_str in sent_years:
            return "exact-year"
        return "other-year"
    return "no-year"


def extract_field_instructions(paragraph: ET.Element) -> list[tuple[str, int]]:
    """Собирает поля ADDIN EN.CITE (кроме EN.CITE.DATA и EN.REFLIST) и их смещение в тексте абзаца."""
    chunks: list[tuple[str, int]] = []
    depth = 0
    in_instr = False
    buf: list[str] = []
    text_pos = 0
    field_pos = 0
    for el in paragraph.iter():
        if el.tag == f"{W}t":
            text_pos += len(el.text or "")
        elif el.tag == f"{W}fldChar":
            ftype = el.attrib.get(f"{W}fldCharType", "")
            if ftype == "begin":
                if depth == 0:
                    buf = []
                    in_instr = True
                    field_pos = text_pos
                depth += 1
            elif ftype == "separate":
                if depth == 1 and in_instr and buf:
                    chunks.append(("".join(buf), text_pos))
                    buf = []
                if depth == 1:
                    in_instr = False
            elif ftype == "end":
                if depth == 1 and in_instr and buf:
                    chunks.append(("".join(buf), field_pos))
                    buf = []
                depth = max(0, depth - 1)
                if depth == 0:
                    in_instr = False
        elif el.tag == f"{W}instrText" and depth == 1 and in_instr:
            buf.append(el.text or "")
    for fld in paragraph.iter(f"{W}fldSimple"):
        instr = fld.attrib.get(f"{W}instr", "")
        if instr:
            chunks.append((instr, 0))
    result: list[tuple[str, int]] = []
    for chunk, pos in chunks:
        upper = chunk.upper()
        if "ADDIN" not in upper or "EN.CITE" not in upper:
            continue
        if "EN.CITE.DATA" in upper or "EN.REFLIST" in upper:
            continue
        result.append((chunk, pos))
    return result


def parse_endnote_cites(
    instr_chunks: list[tuple[str, int]],
    author_re: re.Pattern[str],
    target_year: int,
) -> tuple[list[tuple[str, str, int]], list[int]]:
    """Разбирает HTML-экранированный XML внутри ADDIN EN.CITE.

    Возвращает список (confidence, matched_token, char_offset) и смещения совпадений с чужим годом.
    """
    hits: list[tuple[str, str, int]] = []
    other_offsets: list[int] = []
    for chunk, pos in instr_chunks:
        unesc = html.unescape(chunk)
        blocks = CITE_BLOCK_RE.findall(unesc)
        if not blocks:
            blocks = [unesc]
        for block in blocks:
            authors = [HTML_TAG_RE.sub("", a).strip() for a in TAG_AUTHOR_RE.findall(block)]
            years = [HTML_TAG_RE.sub("", y).strip() for y in TAG_YEAR_RE.findall(block)]
            if not authors:
                continue
            author_matched = any(author_re.search(fold_text(a)) for a in authors)
            if not author_matched:
                continue
            disp_m = TAG_DISPLAY_RE.search(block)
            disp = HTML_TAG_RE.sub("", disp_m.group(1)).strip() if disp_m else ""
            rec_m = TAG_RECNUM_RE.search(block)
            rec = rec_m.group(1).strip() if rec_m else ""
            tok = f"EN.CITE(RecNum={rec}, display={disp!r})" if rec or disp else "EN.CITE"
            if years:
                if str(target_year) in years:
                    hits.append(("endnote", tok, pos))
                else:
                    other_offsets.append(pos)
            else:
                hits.append(("heuristic", tok, pos))
    return hits, other_offsets


def extract_paragraph_runs(paragraph: ET.Element) -> tuple[str, list[tuple[str, bool, int]]]:
    """Извлекает склеенный текст абзаца и список прогонов (text, is_superscript, start_offset).

    Соседние надстрочные прогоны объединяются в один, чтобы не терять разбитые диапазоны.
    """
    raw_runs: list[tuple[str, bool]] = []
    for r in paragraph.iter(f"{W}r"):
        txt = "".join(t.text or "" for t in r.findall(f"{W}t"))
        if not txt:
            continue
        rpr = r.find(f"{W}rPr")
        va = rpr.find(f"{W}vertAlign") if rpr is not None else None
        is_sup = va is not None and va.attrib.get(f"{W}val") == "superscript"
        if raw_runs and raw_runs[-1][1] and is_sup:
            raw_runs[-1] = (raw_runs[-1][0] + txt, True)
        else:
            raw_runs.append((txt, is_sup))
    pos = 0
    runs: list[tuple[str, bool, int]] = []
    parts: list[str] = []
    for txt, is_sup in raw_runs:
        runs.append((txt, is_sup, pos))
        parts.append(txt)
        pos += len(txt)
    return "".join(parts), runs


def find_bibliography_range(paragraphs: list[tuple[str, str]]) -> tuple[int, int] | None:
    """Возвращает полуинтервал [start, end) абзацев списка литературы или None.

    Останавливается на следующем Heading* (не EndNoteBibliography) либо на первом
    непустом ненумерованном абзаце после начала нумерованных записей (если между ними
    не осталось строк списка литературы).
    """
    ref_start: int | None = None
    for i, (style, text) in enumerate(paragraphs):
        stripped = text.strip()
        if REF_HEADING_RE.match(stripped) and (
            style.lower().startswith("heading") or len(stripped) <= 30
        ):
            ref_start = i + 1
    if ref_start is None:
        return None
    seen_numbered = False
    end = len(paragraphs)
    for i in range(ref_start, len(paragraphs)):
        style, text = paragraphs[i]
        stripped = text.strip()
        if style.lower().startswith("heading"):
            end = i
            break
        if not stripped:
            continue
        is_bib_style = "bibliography" in style.lower()
        is_numbered = bool(BIB_ENTRY_NUM_RE.match(stripped))
        if is_numbered or is_bib_style:
            seen_numbered = True
            continue
        if seen_numbered:
            # Допускаем многострочное продолжение только внутри EndNoteBibliography;
            # иначе считаем, что список литературы завершился.
            end = i
            break
    return (ref_start, end)


def _record_hit(
    bucket: dict[str, CitationHit],
    key: str,
    hit: CitationHit,
) -> None:
    existing = bucket.get(key)
    if existing is None:
        bucket[key] = hit
        return
    for m in hit.methods:
        if m not in existing.methods:
            existing.methods.append(m)
    if CONFIDENCE_ORDER[hit.confidence] > CONFIDENCE_ORDER[existing.confidence]:
        existing.confidence = hit.confidence
        existing.matched_token = hit.matched_token
        existing.context = hit.context


def scan_docx_part(
    area: str,
    rel_path: str,
    part_name: str,
    xml_bytes: bytes,
    author_re: re.Pattern[str],
    target_year: int,
    is_body_xml: bool,
) -> tuple[list[CitationHit], int]:
    """Разбирает одну XML-часть .docx (document.xml, footnotes.xml, endnotes.xml)."""
    root = ET.fromstring(xml_bytes)
    body = root.find(f"{W}body") if is_body_xml else root
    p_elems = list(body.iter(f"{W}p")) if body is not None else []
    if not p_elems:
        return [], 0

    parsed_paras: list[tuple[ET.Element, str, str, list[tuple[str, bool, int]]]] = []
    for p in p_elems:
        pstyle = p.find(f"{W}pPr/{W}pStyle")
        style = pstyle.attrib.get(f"{W}val", "") if pstyle is not None else ""
        text, runs = extract_paragraph_runs(p)
        parsed_paras.append((p, style, text, runs))

    bib_range = (
        find_bibliography_range([(st, tx) for _, st, tx, _ in parsed_paras])
        if is_body_xml
        else None
    )
    bib_numbers: set[int] = set()
    hits_by_loc: dict[str, CitationHit] = {}
    other_year_filtered = 0
    part_prefix = "" if part_name == "word/document.xml" else f"{Path(part_name).stem}:"

    # Проход 1: библиографические записи (сбор номеров N) и прямые упоминания (текст + EN.CITE)
    for i, (p, _style, text, _runs) in enumerate(parsed_paras):
        loc = f"{part_prefix}P{i}"
        in_bib = bib_range is not None and bib_range[0] <= i < bib_range[1]
        # 1a. ADDIN EN.CITE
        instr_chunks = extract_field_instructions(p)
        en_other_offsets: list[int] = []
        if instr_chunks:
            en_hits, en_other_offsets = parse_endnote_cites(instr_chunks, author_re, target_year)
            other_year_filtered += len(en_other_offsets)
            for conf, tok, cpos in en_hits:
                ctx = extract_sentence_context(text, cpos) if text.strip() else tok
                _record_hit(
                    hits_by_loc,
                    loc,
                    CitationHit(
                        area=area,
                        file=rel_path,
                        location=loc,
                        confidence=conf,
                        methods=["endnote-xml"],
                        matched_token=tok,
                        context=ctx,
                    ),
                )
        # 1b. Текстовое упоминание фамилии
        if not author_re.search(fold_text(text)):
            continue
        folded, start_map, end_map = fold_with_map(text)
        for m in author_re.finditer(folded):
            orig_start = start_map[m.start()]
            orig_end = end_map[m.end() - 1]
            status = classify_year_proximity(text, orig_start, orig_end, target_year)
            if status == "other-year":
                other_year_filtered += 1
                continue
            if status == "no-year" and any(abs(orig_end - off) <= 35 for off in en_other_offsets):
                # Соседнее поле EN.CITE уже отнесло этого автора к другому году (без повторного счёта)
                continue
            if status == "exact-year":
                conf = "exact-author"
                method = "bib-entry" if in_bib else "text-author-year"
                if in_bib:
                    nm = BIB_ENTRY_NUM_RE.match(text)
                    if nm:
                        bib_numbers.add(int(nm.group(1)))
            else:
                conf = "heuristic"
                method = "author-no-year"
            tok = text[orig_start:orig_end].strip()
            if in_bib:
                nm = BIB_ENTRY_NUM_RE.match(text)
                if nm:
                    tok = f"{nm.group(1)}. {tok}"
            _record_hit(
                hits_by_loc,
                f"{loc}|bib" if in_bib else loc,
                CitationHit(
                    area=area,
                    file=rel_path,
                    location=f"{loc} (bibliography)" if in_bib else loc,
                    confidence=conf,
                    methods=[method],
                    matched_token=tok,
                    context=extract_sentence_context(text, orig_start),
                ),
            )

    # Проход 2: надстрочные и скобочные числовые ссылки в теле документа (вне списка литературы)
    if bib_numbers:
        for i, (_p, _style, text, runs) in enumerate(parsed_paras):
            if bib_range is not None and bib_range[0] <= i < bib_range[1]:
                continue
            loc = f"{part_prefix}P{i}"
            for r_idx, (r_text, is_sup, r_offset) in enumerate(runs):
                if not is_sup:
                    continue
                nums = expand_citation_numbers(r_text)
                if not nums or not (nums & bib_numbers):
                    continue
                prev_text = text[:r_offset]
                if is_math_power_context(prev_text):
                    continue
                matched_nums = sorted(nums & bib_numbers)
                _record_hit(
                    hits_by_loc,
                    loc,
                    CitationHit(
                        area=area,
                        file=rel_path,
                        location=loc,
                        confidence="superscript-num",
                        methods=[f"superscript-range({','.join(map(str, matched_nums))})"],
                        matched_token=r_text.strip(),
                        context=extract_sentence_context(text, r_offset),
                    ),
                )
            for bm in BRACKET_NUM_RE.finditer(text):
                if SKIP_BRACKET_BEFORE_RE.search(text[max(0, bm.start() - 12) : bm.start()]):
                    continue
                nums = expand_citation_numbers(bm.group(1))
                if not nums or not (nums & bib_numbers):
                    continue
                matched_nums = sorted(nums & bib_numbers)
                _record_hit(
                    hits_by_loc,
                    loc,
                    CitationHit(
                        area=area,
                        file=rel_path,
                        location=loc,
                        confidence="superscript-num",
                        methods=[f"bracket-range({','.join(map(str, matched_nums))})"],
                        matched_token=bm.group(0),
                        context=extract_sentence_context(text, bm.start()),
                    ),
                )

    return list(hits_by_loc.values()), other_year_filtered


def scan_docx(
    area: str,
    path: Path,
    repo_root: Path,
    author_re: re.Pattern[str],
    target_year: int,
) -> tuple[list[CitationHit], int, list[str]]:
    """Безопасно сканирует .docx без распаковки медиа/OLE."""
    rel_path = path.relative_to(repo_root).as_posix()
    hits: list[CitationHit] = []
    other_year = 0
    warnings: list[str] = []
    try:
        with zipfile.ZipFile(path, "r") as zf:
            names = set(zf.namelist())
            if "word/document.xml" not in names:
                return [], 0, [f"[WARN_DOCX_INVALID] {rel_path}: отсутствует word/document.xml"]
            for part in ("word/document.xml", "word/footnotes.xml", "word/endnotes.xml"):
                if part not in names:
                    continue
                part_hits, part_other = scan_docx_part(
                    area=area,
                    rel_path=rel_path,
                    part_name=part,
                    xml_bytes=zf.read(part),
                    author_re=author_re,
                    target_year=target_year,
                    is_body_xml=(part == "word/document.xml"),
                )
                hits.extend(part_hits)
                other_year += part_other
    except (zipfile.BadZipFile, ET.ParseError, OSError, KeyError) as exc:
        warnings.append(f"[WARN_DOCX_ERROR] {rel_path}: {exc}")
    return hits, other_year, warnings


def scan_text_file(
    area: str,
    path: Path,
    repo_root: Path,
    author_re: re.Pattern[str],
    target_year: int,
) -> tuple[list[CitationHit], int, list[str]]:
    """Сканирует .md или .tex построчно с учётом года рядом с фамилией."""
    rel_path = path.relative_to(repo_root).as_posix()
    try:
        raw = path.read_text(encoding="utf-8-sig", errors="replace")
    except OSError as exc:
        return [], 0, [f"[WARN_READ_ERROR] {rel_path}: {exc}"]

    hits: list[CitationHit] = []
    other_year = 0
    lines = raw.splitlines()
    is_index = path.name.lower() in BIB_INDEX_NAMES
    fm_end = 0
    fm_year: int | None = None
    fm_m = FRONTMATTER_RE.match(raw)
    if fm_m:
        fm_end = raw[: fm_m.end()].count("\n")
        for fl in fm_m.group(1).splitlines():
            if fl.lstrip().lower().startswith("year:"):
                yr_val = fl.split(":", 1)[1].strip().strip('"').strip("'")
                if re.fullmatch(r"(1[89]\d{2}|20\d{2})", yr_val):
                    fm_year = int(yr_val)
                break

    for idx, line in enumerate(lines, start=1):
        if not line.strip():
            continue
        if not author_re.search(fold_text(line)):
            continue
        folded, start_map, end_map = fold_with_map(line)
        matches = list(author_re.finditer(folded))
        if not matches:
            continue
        best_conf = ""
        best_tok = ""
        best_pos = 0
        for m in matches:
            orig_start = start_map[m.start()]
            orig_end = end_map[m.end() - 1]
            if fm_year is not None and idx <= fm_end:
                status = "exact-year" if fm_year == target_year else "other-year"
            else:
                status = classify_year_proximity(line, orig_start, orig_end, target_year)
            if status == "other-year":
                other_year += 1
                continue
            conf = "exact-author" if status == "exact-year" else "heuristic"
            if not best_conf or CONFIDENCE_ORDER[conf] > CONFIDENCE_ORDER[best_conf]:
                best_conf = conf
                best_tok = line[orig_start:orig_end].strip()
                best_pos = orig_start
        if best_conf:
            method = "index-row" if is_index else ("text-author-year" if best_conf == "exact-author" else "author-no-year")
            hits.append(
                CitationHit(
                    area=area,
                    file=rel_path,
                    location=f"L{idx}",
                    confidence=best_conf,
                    methods=[method],
                    matched_token=best_tok,
                    context=extract_sentence_context(line, best_pos),
                )
            )
    return hits, other_year, []


def iter_area_files(
    area_dir: Path,
    area_name: str,
    exts: tuple[str, ...],
    recursive: bool,
) -> tuple[list[Path], int]:
    """Собирает целевые файлы области (без ~$-файлов и без vault/knowledge/literature/full text/)."""
    files: list[Path] = []
    skipped_pdfs = 0
    iterator = area_dir.rglob("*") if recursive else area_dir.glob("*")
    for p in sorted(iterator):
        if not p.is_file():
            continue
        if p.name.startswith("~$"):
            continue
        if area_name == "vault/knowledge/literature" and "full text" in p.relative_to(area_dir).parts:
            continue
        suf = p.suffix.lower()
        if suf == ".pdf":
            skipped_pdfs += 1
            continue
        if suf in exts:
            files.append(p)
    return files, skipped_pdfs


def search_project(
    repo_root: Path,
    author: str,
    year: int,
    skip_note_path: Path | None = None,
    max_hits_per_file: int = 20,
) -> SearchReport:
    """Выполняет полный поиск цитирований (author, year) по всем областям проекта."""
    t0 = time.perf_counter()
    repo_root = repo_root.resolve()
    author_re = build_author_regex(author)
    author_folded = fold_text(author).strip()
    all_hits: list[CitationHit] = []
    summary: dict[str, dict[str, Any]] = {}
    missing_dirs: list[str] = []
    skipped_pdfs = 0
    other_year_total = 0
    warnings: list[str] = []
    self_note_skipped: str | None = None

    for area_name, exts, recursive in load_area_specs(repo_root):
        area_dir = repo_root / area_name
        area_stat: dict[str, Any] = {
            "files_scanned": 0,
            "files_hit": 0,
            "hits": 0,
            "by_confidence": {},
        }
        if not area_dir.exists():
            missing_dirs.append(area_name)
            summary[area_name] = area_stat
            continue
        files, area_pdfs = iter_area_files(area_dir, area_name, exts, recursive)
        skipped_pdfs += area_pdfs
        for f in files:
            if skip_note_path is not None and f.resolve() == skip_note_path.resolve():
                self_note_skipped = f.relative_to(repo_root).as_posix()
                continue
            area_stat["files_scanned"] += 1
            if f.suffix.lower() == ".docx":
                fhits, fother, fwarn = scan_docx(area_name, f, repo_root, author_re, year)
            else:
                fhits, fother, fwarn = scan_text_file(area_name, f, repo_root, author_re, year)
            other_year_total += fother
            warnings.extend(fwarn)
            if fhits:
                area_stat["files_hit"] += 1
                kept = fhits if max_hits_per_file <= 0 else fhits[:max_hits_per_file]
                all_hits.extend(kept)
                area_stat["hits"] += len(fhits)
                for h in fhits:
                    bc = area_stat["by_confidence"]
                    bc[h.confidence] = bc.get(h.confidence, 0) + 1
        summary[area_name] = area_stat

    elapsed = time.perf_counter() - t0
    return SearchReport(
        author_query=author,
        author_folded=author_folded,
        year=year,
        elapsed_sec=round(elapsed, 3),
        summary=summary,
        hits=all_hits,
        missing_dirs=missing_dirs,
        skipped_pdfs=skipped_pdfs,
        other_year_filtered=other_year_total,
        self_note_skipped=self_note_skipped,
        warnings=warnings,
    )


def render_text_report(report: SearchReport) -> str:
    """Форматирует компактный читаемый отчёт в Markdown/UTF-8 (строго со средним тире)."""
    lines: list[str] = [
        f"# Поиск цитирований: {report.author_query} ({report.year})",
        f"- Нормализованная фамилия: `{report.author_folded}` | Время: `{report.elapsed_sec:.3f}` с | Отфильтровано других лет: `{report.other_year_filtered}`",
    ]
    if report.self_note_skipped:
        lines.append(f"- Пропущена собственная заметка: `{report.self_note_skipped}`")
    if report.missing_dirs:
        lines.append(f"- Отсутствующие каталоги (пропущены): `{', '.join(report.missing_dirs)}`")
    if report.skipped_pdfs:
        lines.append(f"- Пропущено PDF (вне текстового скана): `{report.skipped_pdfs}`")
    lines.append("")
    lines.append("| Область | Проверено файлов | Файлов с совпадением | Совпадений | По уверенности |")
    lines.append("|---|---:|---:|---:|---|")
    for area, st in report.summary.items():
        bc = ", ".join(f"{k}: {v}" for k, v in sorted(st["by_confidence"].items())) or "–"
        lines.append(f"| `{area}` | {st['files_scanned']} | {st['files_hit']} | {st['hits']} | {bc} |")
    total_hits = sum(st["hits"] for st in report.summary.values())
    if len(report.hits) < total_hits:
        lines.append(
            f"- Показано совпадений: `{len(report.hits)}` из `{total_hits}` (ограничение `--max-hits-per-file`; используйте `0` для полного вывода)"
        )
    lines.append("")
    if report.hits:
        grouped: dict[str, list[CitationHit]] = {}
        for h in report.hits:
            grouped.setdefault(h.file, []).append(h)
        for fname, fhits in grouped.items():
            lines.append(f"## `{fname}` ({len(fhits)})")
            for h in fhits:
                methods = ", ".join(h.methods)
                lines.append(
                    f"- `{h.location}` [`{h.confidence}` | {methods}] токен `{h.matched_token}`: {h.context}"
                )
            lines.append("")
    else:
        lines.append("Совпадений не найдено.")
    if report.warnings:
        lines.append("## Предупреждения")
        for w in report.warnings:
            lines.append(f"- {w}")
    return "\n".join(lines).replace("\u2014", "\u2013")


def build_arg_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Детерминированный поиск цитирований статьи в .md, .tex и .docx материалах проекта (stdlib)."
    )
    parser.add_argument("--author", help="Фамилия первого автора (без необходимости в диакритике).")
    parser.add_argument("--year", type=int, help="Год публикации (YYYY).")
    parser.add_argument("--note", help="Путь или имя заметки в vault/knowledge/literature/ (читает author и year).")
    parser.add_argument("--repo-root", default=".", help="Корень репозитория (по умолчанию '.').")
    parser.add_argument("--json", action="store_true", help="Вывести результат в формате JSON.")
    parser.add_argument(
        "--max-hits-per-file",
        type=int,
        default=20,
        help="Максимум выводимых совпадений на один файл (0 = без ограничения).",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_arg_parser().parse_args(argv)
    repo_root = Path(args.repo_root)
    skip_note: Path | None = None
    try:
        if args.note:
            note_author, note_year, skip_note = parse_note_metadata(repo_root, args.note)
            author = extract_first_surname(args.author) if args.author else note_author
            year = args.year if args.year is not None else note_year
        else:
            if not args.author or args.year is None:
                print("Ошибка: укажите пару --author/--year либо --note.", file=sys.stderr)
                return 2
            author = extract_first_surname(args.author)
            year = args.year
        if not (1800 <= year <= 2100):
            print(f"Ошибка: некорректный год публикации {year}.", file=sys.stderr)
            return 2
    except (FileNotFoundError, ValueError) as exc:
        print(f"Ошибка входных параметров: {exc}", file=sys.stderr)
        return 2

    report = search_project(
        repo_root=repo_root,
        author=author,
        year=year,
        skip_note_path=skip_note,
        max_hits_per_file=args.max_hits_per_file,
    )
    if args.json:
        payload = {
            "query": {
                "author": report.author_query,
                "author_folded": report.author_folded,
                "year": report.year,
            },
            "elapsed_sec": report.elapsed_sec,
            "summary": report.summary,
            "hits": [asdict(h) for h in report.hits],
            "missing_dirs": report.missing_dirs,
            "skipped_pdfs": report.skipped_pdfs,
            "other_year_filtered": report.other_year_filtered,
            "self_note_skipped": report.self_note_skipped,
            "warnings": report.warnings,
        }
        print(json.dumps(payload, ensure_ascii=False, indent=2))
    else:
        print(render_text_report(report))
    return 0


if __name__ == "__main__":
    sys.exit(main())
