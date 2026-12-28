#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Автономный CLI-валидатор соответствия заметки литературы первоисточнику (TOOL-043).

Сверяет метаданные заметки Vault (заглавие, первый автор, DOI, год, ссылки на уравнения)
с извлечённым текстом первоисточника (full text/<Имя заметки>/text.txt и meta.txt).
Предотвращает параметрические галлюцинации LLM и подмену PDF чужими статьями.
"""
from __future__ import annotations

import argparse
import difflib
import re
import sys
import unicodedata
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

_THIS_DIR = str(Path(__file__).resolve().parent)
if _THIS_DIR not in sys.path:
    sys.path.insert(0, _THIS_DIR)

from literature_config import find_repo_root, get_literature_paths  # noqa: E402

REPO_ROOT = find_repo_root(Path(__file__).resolve().parent)
_DEFAULT_PATHS = get_literature_paths(REPO_ROOT)
DEFAULT_LIT_DIR = _DEFAULT_PATHS["lit_dir"]
DEFAULT_FT_DIR = _DEFAULT_PATHS["full_text_dir"]

LIGATURES: dict[str, str] = {
    "\ufb00": "ff",
    "\ufb01": "fi",
    "\ufb02": "fl",
    "\ufb03": "ffi",
    "\ufb04": "ffl",
    "\u0131": "i",
    "\u0130": "I",
    "\u0142": "l",
    "\u0141": "L",
    "\u00f8": "o",
    "\u00d8": "O",
    "\u00df": "ss",
    "\u5171": "(",  # AIP/APS TeX font '(' -> 共 (U+5171)
    "\u5172": ")",  # AIP/APS TeX font ')' -> 兲 (U+5172)
    "\uff08": "(",  # Fullwidth '('
    "\uff09": ")",  # Fullwidth ')'
}

EQ_REF_RE = re.compile(
    r"(?:\bEqs?\.?\s*|\bEquations?\s*|\bур\.?\s*|уравнени[еяйю]\s*)\(([A-Z]?\d{1,3}(?:\.\d{1,2})?[a-z]?)\)",
    re.IGNORECASE,
)

OCR_META_RE = re.compile(
    r"\b(?:acrobat|paper)\s+(?:\d+(?:\.\d+)*\s+)?capture\b",
    re.IGNORECASE,
)

EQ_DELIM_PAIRS: tuple[tuple[str, str], ...] = (
    ("(", ")"),
    ("~", "!"),
    ("\u00f0", "\u00de"),  # Acrobat Distiller 4.05: '(' -> ð, ')' -> Þ
)

# Пары разделителей, в которых CMap/Arbortext кодирует '.' в номере уравнения как ':'
EQ_COLON_DELIM_PAIRS: frozenset[tuple[str, str]] = frozenset(
    {
        ("\u00f0", "\u00de"),  # Arbortext/Royal Society: ð6:14Þ для Eq. (6.14)
    }
)


# Односторонние правые CMap-разделители номера уравнения:
# в Elsevier 3B2 / Acrobat Distiller 4.05 открывающая '(' выпадает, ')' -> U+0086 ('\x86').
EQ_RIGHT_ONLY_DELIMS: tuple[str, ...] = (
    "\u0086",
)


def _allow_colon_for_escaped_dot(inner: str) -> str:
    """Заменяет экранированную точку '\\.' на '[.:]', не трогая '.' и '\\\\.'."""
    return re.sub(r"(?<!\\)((?:\\\\)*)\\\.", r"\1[.:]", inner)


def _eq_right_only_pattern(inner: str, right_delim: str) -> str:
    """Формирует строго заякоренный шаблон для одностороннего правого разделителя (напр. \\x86)."""
    safe_inner = re.sub(r"(?<!\\)((?:\\\\)*)\\s", r"\1[ \t]", inner)
    rd = re.escape(right_delim)
    return (
        rf"(?m:(?:^[ \t]*{safe_inner}[ \t]*{rd}[ \t]*\r?$"
        rf"|(?:^|[ \t]{{2,}}){safe_inner}[ \t]*{rd}(?:[ \t]*\r?$|[ \t]{{2,}})))"
    )


def _eq_delim_pattern(inner: str) -> str:
    """Формирует шаблон разделителей номера уравнения (парных с ':' в ð...Þ и заякоренных односторонних)."""
    alts: list[str] = []
    for op, cl in EQ_DELIM_PAIRS:
        pair_inner = (
            _allow_colon_for_escaped_dot(inner)
            if (op, cl) in EQ_COLON_DELIM_PAIRS
            else inner
        )
        alts.append(rf"{re.escape(op)}\s*{pair_inner}\s*{re.escape(cl)}")
    for rd in EQ_RIGHT_ONLY_DELIMS:
        alts.append(_eq_right_only_pattern(inner, rd))
    return "(?:" + "|".join(alts) + ")"


def fold_special(s: str) -> str:
    """Заменяет типографские лигатуры, TeX-скобки и снимает диакритические знаки."""
    for k, v in LIGATURES.items():
        s = s.replace(k, v)
    s = re.sub(r"\{\\['\"`^~=.uvHc]\s*([A-Za-z])\}", r"\1", s)
    s = re.sub(r"\\['\"`^~=.uvHc]\{([A-Za-z])\}", r"\1", s)
    nfd = unicodedata.normalize("NFKD", s)
    return "".join(ch for ch in nfd if not unicodedata.combining(ch))


def norm_text(s: str) -> str:
    """Нормализует текст: склейка переносов, fold_special, строчные буквы, отсоединение сносок."""
    s = re.sub(r"-\s*\n\s*", "", s)
    s = fold_special(s).lower()
    # Отсоединение приклеенных цифр аффилиаций к фамилиям (напр. Ladd1 -> Ladd)
    s = re.sub(r"\b([a-zа-яё]{3,})\d+\b", r"\1", s)
    s = re.sub(r"[^a-zа-яё0-9]+", " ", s)
    return re.sub(r"\s+", " ", s).strip()


def norm_doi(s: str) -> str:
    """Извлекает и нормализует DOI из строки."""
    s = fold_special(s).strip().lower()
    m = re.search(r"10\.\d{4,9}/[^\s,\"'\]]+", s)
    if not m:
        return ""
    tok = m.group(0).rstrip(".,;:*_`")
    while tok.endswith(")") and tok.count(")") > tok.count("("):
        tok = tok[:-1]
    return tok.rstrip(".,;:*_`")


def parse_frontmatter(text: str) -> tuple[dict[str, str], str]:
    """Разбирает YAML frontmatter заметки Vault."""
    m = re.match(r"^---\s*\n(.*?)\n---\s*(?:\n|$)", text, flags=re.DOTALL)
    if not m:
        return {}, text
    data: dict[str, str] = {}
    for line in m.group(1).splitlines():
        kv = re.match(r"^([A-Za-z0-9_]+)\s*:\s*(.*)$", line.strip())
        if not kv:
            continue
        k, v = kv.group(1).strip(), kv.group(2).strip()
        if len(v) >= 2 and v[0] == v[-1] and v[0] in ("'", '"'):
            v = v[1:-1].strip()
        data[k] = v
    return data, text[m.end():]


def extract_pages_slice(full_text: str, max_pages: int = 2) -> str:
    """Возвращает срез текста первых max_pages страниц (по маркерам === стр. N ===)."""
    marker = re.search(rf"===\s*стр\.\s*{max_pages + 1}\s*===", full_text)
    if marker:
        return full_text[: marker.start()]
    if max_pages >= 2:
        return full_text
    return full_text[:6000]


def page_lines_head(full_text: str, page_num: int, max_lines: int = 40) -> str:
    """Возвращает первые max_lines непустых строк шапки страницы page_num."""
    marker_curr = re.search(rf"===\s*стр\.\s*{page_num}\s*===", full_text)
    if marker_curr:
        start_pos = marker_curr.end()
        marker_next = re.search(rf"===\s*стр\.\s*{page_num + 1}\s*===", full_text)
        page_chunk = full_text[start_pos : marker_next.start()] if marker_next else full_text[start_pos:]
    else:
        if page_num == 1:
            page_chunk = full_text[:3000]
        else:
            return ""

    lines = [ln.strip() for ln in page_chunk.splitlines() if ln.strip()]
    header_lines = [ln for ln in lines if not re.match(r"^===\s*стр\.\s*\d+\s*===", ln)]
    return "\n".join(header_lines[:max_lines])


def last_page_slice(full_text: str) -> str:
    """Возвращает срез последней страницы документа для поиска аффилиаций в конце статьи (ACS)."""
    markers = list(re.finditer(r"===\s*стр\.\s*\d+\s*===", full_text))
    if markers:
        return full_text[markers[-1].start():]
    return full_text[-3000:] if len(full_text) > 3000 else full_text


def title_similarity(title: str, header_text: str) -> tuple[float, float, float]:
    """Вычисляет сходство заглавия со скользящим окном в шапке страницы.
    
    Возвращает (overall_score, seq_ratio, win_token_coverage).
    """
    nt = norm_text(title)
    np = norm_text(header_text)
    if not nt or not np:
        return 0.0, 0.0, 0.0
    if nt in np:
        return 1.0, 1.0, 1.0

    t_tokens = [w for w in nt.split() if len(w) >= 3]
    p_words = np.split()
    t_len = len(nt.split())
    win = max(t_len, 1)

    if len(p_words) <= win + 6:
        seq = difflib.SequenceMatcher(None, nt, np).ratio()
        p_tok_set = set(p_words)
        win_tok = sum(1 for w in t_tokens if w in p_tok_set) / max(len(t_tokens), 1)
        score = max(seq, min(win_tok, seq + 0.15))
        return score, seq, win_tok

    best_score = 0.0
    best_seq = 0.0
    best_tok = 0.0
    for i in range(0, len(p_words) - win + 1):
        chunk_words = p_words[i : i + win + 3]
        chunk_str = " ".join(chunk_words)
        seq = difflib.SequenceMatcher(None, nt, chunk_str).ratio()
        chunk_set = set(chunk_words)
        win_tok = sum(1 for w in t_tokens if w in chunk_set) / max(len(t_tokens), 1)
        score = max(seq, min(win_tok, seq + 0.15))
        if score > best_score:
            best_score = score
            best_seq = seq
            best_tok = win_tok
    return best_score, best_seq, best_tok


def extract_actual_title_hint(p1_text: str) -> str:
    """Извлекает 1–2 первые содержательные строки для диагностического сообщения."""
    lines: list[str] = []
    for raw in p1_text.splitlines():
        ln = raw.strip()
        if not ln or re.match(r"^===\s*стр\.\s*\d+\s*===", ln):
            continue
        lower_ln = ln.lower()
        if any(marker in lower_ln for marker in ("http://", "https://", "www.", "doi.org", "copyright", "©", "all rights reserved")):
            continue
        if len(ln) >= 20:
            lines.append(ln)
            if len(lines) >= 2:
                break
    hint = " ".join(lines)[:120].strip()
    return hint if hint else "Не удалось извлечь заглавие из PDF"


def extract_first_author_surnames(author_field: str, note_name: str) -> list[str]:
    """Извлекает возможные варианты фамилии первого автора из frontmatter и имени файла."""
    cands: list[str] = []
    if author_field:
        first_part = re.split(r";|\band\b", author_field, maxsplit=1)[0].strip()
        if "," in first_part:
            left, _ = [p.strip() for p in first_part.split(",", 1)]
            first_author = left
        else:
            first_author = first_part
        first_author = re.sub(r",?\s*\b(?:Jr\.?|Sr\.?|II|III)\b$", "", first_author).strip()
        tokens = [t for t in norm_text(first_author).split() if len(t) >= 2]
        if tokens:
            cands.append(tokens[-1])
            if len(tokens) >= 2 and tokens[-2] in ("de", "del", "van", "von", "la", "le", "di", "da"):
                cands.append(f"{tokens[-2]} {tokens[-1]}")

    m = re.match(r"^(.+?)\s+(?:19|20)\d\d", note_name)
    if m:
        fn_tokens = [t for t in norm_text(m.group(1)).split() if len(t) >= 2]
        if fn_tokens:
            cands.append(fn_tokens[-1])
            if len(fn_tokens) >= 2 and fn_tokens[-2] in ("de", "del", "van", "von", "la", "le", "di", "da"):
                cands.append(f"{fn_tokens[-2]} {fn_tokens[-1]}")

    unique = list(dict.fromkeys(cands))
    return sorted(unique, key=len, reverse=True)


def author_matches(surnames: list[str], p12_norm: str, last_norm: str) -> tuple[bool, str]:
    """Проверяет наличие фамилии первого автора в нормализованном тексте."""
    for s in surnames:
        if re.search(rf"\b{re.escape(s)}\b", p12_norm):
            return True, f"exact-p12({s})"

    p12_tokens = set(p12_norm.split())
    for s in surnames:
        if len(s) >= 6 and " " not in s:
            for tok in p12_tokens:
                if abs(len(tok) - len(s)) <= 2 and difflib.SequenceMatcher(None, s, tok).ratio() >= 0.85:
                    return True, f"fuzzy-p12({s}->{tok})"

    for s in surnames:
        if re.search(rf"\b{re.escape(s)}\b", last_norm):
            return True, f"exact-lastpage({s})"

    return False, "miss"


def extract_pdfinfo_author(meta_text: str) -> str:
    """Извлекает значение поля Author из секции pdfinfo файла meta.txt.

    Парсинг включается строго после строки-заголовка 'pdfinfo:' (финальный блок
    meta.txt в extract_text.py), чтобы исключить ложное совпадение со строками
    'note:', 'source_file:' или 'warnings:'.
    """
    in_pdfinfo = False
    for line in meta_text.splitlines():
        if not in_pdfinfo:
            if re.match(r"^\s*pdfinfo\s*:\s*$", line, re.IGNORECASE):
                in_pdfinfo = True
            continue
        m = re.match(r"^\s*Author\s*:\s*(\S.*?)\s*$", line, re.IGNORECASE)
        if m:
            return m.group(1)
    return ""


def meta_author_matches(surnames: list[str], meta_author: str) -> tuple[bool, str]:
    """Проверяет точное совпадение фамилии первого автора с полем Author из pdfinfo."""
    meta_author_norm = norm_text(meta_author)
    if not meta_author_norm:
        return False, "miss"

    for s in surnames:
        if re.search(rf"\b{re.escape(s)}\b", meta_author_norm):
            return True, f"meta-author({s})"

    return False, "miss"


def is_ocr_meta(meta_text: str) -> bool:
    """Определяет по meta.txt, является ли документ сканом с OCR-слоем."""
    m_lower = meta_text.lower()
    return any(marker in m_lower for marker in (
        "warnings:",
        "ocr",
        "finereader",
        "omnipage",
    )) or bool(OCR_META_RE.search(m_lower))


def extract_eq_refs_from_note(body: str) -> list[str]:
    """Извлекает номера уравнений из содержательной части заметки (до библиографии)."""
    bib_split = re.search(
        r"^##\s+(?:Cited in|Цитируется в|References|Ссылается на|See also|См\.\s+также)\s*$",
        body,
        flags=re.MULTILINE | re.IGNORECASE,
    )
    content = body[: bib_split.start()] if bib_split else body
    found: list[str] = []
    for match in EQ_REF_RE.finditer(content):
        found.append(match.group(1))
    return list(dict.fromkeys(found))


def validate_single_note(
    note_path: Path,
    text_path: Path,
    meta_path: Path,
    threshold: float = 0.60,
) -> tuple[list[str], list[str], list[str]]:
    """Выполняет 5 проверок соответствия заметки тексту первоисточника.
    
    Возвращает (errors, warnings, info).
    """
    errors: list[str] = []
    warnings: list[str] = []
    info: list[str] = []

    note_name = note_path.stem
    if not note_path.is_file():
        errors.append(f"[MISSING_NOTE] Файл заметки не найден: {note_path}")
        return errors, warnings, info

    try:
        note_raw = note_path.read_text(encoding="utf-8-sig", errors="replace")
    except Exception as exc:
        errors.append(f"[READ_ERROR] Не удалось прочитать заметку '{note_name}': {exc}")
        return errors, warnings, info

    fm, body = parse_frontmatter(note_raw)
    status_field = fm.get("status", "").lower()
    if "краткая" in status_field:
        info.append(f"SKIP: краткая заметка '{note_name}' не требует сверки с full text/")
        return errors, warnings, info

    # Проверка 1: Наличие text.txt
    if not text_path.is_file() or text_path.stat().st_size == 0:
        errors.append(
            f"[MISSING_FULL_TEXT] Заметка '{note_name}': не найден извлечённый текст первоисточника ({text_path})"
        )
        return errors, warnings, info

    try:
        full_text = text_path.read_text(encoding="utf-8-sig", errors="replace")
    except Exception as exc:
        errors.append(f"[READ_ERROR] Не удалось прочитать text.txt для '{note_name}': {exc}")
        return errors, warnings, info

    meta_text = ""
    if meta_path.is_file():
        try:
            meta_text = meta_path.read_text(encoding="utf-8-sig", errors="replace")
        except Exception:
            pass

    # Проверка 2: Сходство заглавия
    title = fm.get("title", "").strip()
    if not title:
        errors.append(f"[FATAL HALLUCINATION_DETECTED]: Frontmatter заметки '{note_name}' не содержит title!")
    else:
        h1 = page_lines_head(full_text, 1, 40)
        sim1, _, _ = title_similarity(title, h1)
        sim = sim1
        if sim < threshold:
            h2 = page_lines_head(full_text, 2, 40)
            if h2:
                sim2, _, _ = title_similarity(title, h2)
                sim = max(sim1, sim2)

        if sim < threshold:
            actual_hint = extract_actual_title_hint(page_lines_head(full_text, 1, 40))
            errors.append(
                f"[FATAL HALLUCINATION_DETECTED]: Extracted text does not match note metadata! "
                f"Similarity={sim:.2f} < {threshold:.2f}. "
                f"PDF contains '{actual_hint}', but note describes '{title}'. Execution aborted."
            )

    # Проверка 3: Фамилия первого автора
    surnames = extract_first_author_surnames(fm.get("author", ""), note_name)
    if not surnames:
        warnings.append(f"[WARN_NO_AUTHOR_IN_NOTE] В заметке '{note_name}' не удалось определить первого автора")
    else:
        p12_text = extract_pages_slice(full_text, max_pages=2)
        p12_norm = norm_text(p12_text)
        last_norm = norm_text(last_page_slice(full_text))
        matched, method = author_matches(surnames, p12_norm, last_norm)
        if not matched:
            meta_author = extract_pdfinfo_author(meta_text)
            meta_matched, meta_method = meta_author_matches(surnames, meta_author)
            if meta_matched:
                warnings.append(
                    f"[WARN_AUTHOR_IN_META_ONLY] Заметка '{note_name}': фамилия первого автора "
                    f"({meta_method}) найдена только в метаданных PDF (meta.txt, Author: '{meta_author}'), "
                    f"но отсутствует в тексте text.txt (требуется проверка титульной страницы)"
                )
                info.append(f"Author match for '{note_name}': {meta_method}")
            else:
                errors.append(
                    f"[FATAL HALLUCINATION_DETECTED]: First author surname ({'/'.join(surnames)}) "
                    f"not found in extracted PDF text for '{note_name}'. Execution aborted."
                )
        else:
            info.append(f"Author match for '{note_name}': {method}")

    # Проверка 4: Согласованность DOI и года
    p12_text = extract_pages_slice(full_text, max_pages=2)
    p12_folded = fold_special(p12_text)
    raw_dois = re.findall(r"10\.\d{4,9}/[^\s,\"'\]]+", p12_folded)
    pdf_dois = sorted(list(set(norm_doi(d) for d in raw_dois if norm_doi(d))))

    fm_doi = norm_doi(fm.get("doi", ""))
    is_valid_fm_doi = bool(fm_doi and fm_doi not in ("null", "none", "-", "\u2013", "\u2014"))

    if is_valid_fm_doi:
        if pdf_dois:
            matched_doi = any(fm_doi in d or d in fm_doi for d in pdf_dois)
            if not matched_doi:
                errors.append(
                    f"[FATAL HALLUCINATION_DETECTED]: DOI mismatch for '{note_name}'! "
                    f"Note frontmatter has '{fm_doi}', but PDF contains {pdf_dois}. Execution aborted."
                )
            else:
                info.append(f"DOI match for '{note_name}': {fm_doi}")
    else:
        if pdf_dois:
            warnings.append(
                f"[WARN_DOI_MISSING_IN_FM] Заметка '{note_name}': в frontmatter отсутствует DOI, но в PDF найдены {pdf_dois}"
            )

    fm_year = fm.get("year", "").strip()
    if re.match(r"^(?:19|20)\d\d$", fm_year):
        year_in_text = fm_year in full_text
        year_in_meta = fm_year in meta_text
        if not (year_in_text or year_in_meta):
            warnings.append(
                f"[WARN_YEAR_NOT_FOUND] Заметка '{note_name}': год {fm_year} не найден в тексте и метаданных первоисточника"
            )

    # Проверка 5: Аутентичность номеров уравнений
    eq_refs = extract_eq_refs_from_note(body)
    if eq_refs:
        fold_full = fold_special(full_text)
        missing_eqs: list[str] = []
        for eq in eq_refs:
            esc = re.escape(eq)
            pat = _eq_delim_pattern(esc)
            if re.search(pat, fold_full):
                continue
            base = re.sub(r"[a-z]$", "", eq)
            if base != eq:
                base_pat = _eq_delim_pattern(rf"{re.escape(base)}\s*[a-z,\u2013\-]*")
                if re.search(base_pat, fold_full):
                    continue
            missing_eqs.append(eq)

        if missing_eqs:
            if is_ocr_meta(meta_text):
                warnings.append(
                    f"[WARN_OCR_EQ_UNVERIFIED] Заметка '{note_name}': уравнения {missing_eqs} "
                    f"не найдены в OCR-слое text.txt (требуется визуальная сверка с PDF)"
                )
            else:
                errors.append(
                    f"[UNVERIFIED_EQUATION_REF] Заметка '{note_name}': ссылки на уравнения {missing_eqs} "
                    f"отсутствуют в извлечённом тексте первоисточника text.txt"
                )

    return errors, warnings, info


def parse_expanded_notes_from_index(index_path: Path) -> list[str]:
    """Извлекает имена расширенных заметок из index-literature.md."""
    if not index_path.is_file():
        return []
    text = index_path.read_text(encoding="utf-8-sig", errors="replace")
    raw_links = re.findall(r"\[\[(.*?)\]\]", text)
    notes: list[str] = []
    for lk in raw_links:
        cand = lk.split("|")[0].strip()
        if cand:
            notes.append(cand)
    return sorted(set(notes))


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Антигаллюцинационный валидатор соответствия заметки литературы тексту первоисточника (TOOL-043)."
    )
    parser.add_argument("--note", type=str, default=None, help="Имя заметки или путь к файлу .md для строгой проверки")
    parser.add_argument("--all", action="store_true", help="Проверить все расширенные заметки из index-literature.md")
    parser.add_argument("--require-nonempty", action="store_true", help="В режиме --all считать пустой index-literature.md ошибкой (exit 1)")
    parser.add_argument("--strict", action="store_true", help="В режиме --all считать исторические дефекты ошибками (exit 1)")
    parser.add_argument("--text", type=str, default=None, help="Явный путь к text.txt (переопределение)")
    parser.add_argument("--meta", type=str, default=None, help="Явный путь к meta.txt (переопределение)")
    parser.add_argument("--threshold", type=float, default=0.60, help="Порог сходства заглавия (по умолчанию 0.60)")
    parser.add_argument("--repo-root", type=str, default=None, help="Корень репозитория")

    if argv is None:
        argv = sys.argv[1:]

    args = parser.parse_args(argv)
    if not args.note and not args.all:
        parser.print_help()
        sys.exit(2)
    return args


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)

    repo_root = Path(args.repo_root).resolve() if args.repo_root else REPO_ROOT
    paths = get_literature_paths(repo_root)
    lit_dir = paths["lit_dir"]
    ft_dir = paths["full_text_dir"]
    index_path = paths["index_path"]

    if args.note:
        raw_note = args.note.strip()
        if raw_note.endswith(".md"):
            cand_path = Path(raw_note)
            if not cand_path.is_file():
                cand_path = lit_dir / raw_note
        else:
            cand_path = lit_dir / f"{raw_note}.md"

        if not cand_path.is_file():
            print(f"ОШИБКА: Заметка не найдена: {args.note}", file=sys.stderr)
            return 1

        note_name = cand_path.stem
        if args.text:
            text_path = Path(args.text).resolve()
            meta_path = Path(args.meta).resolve() if args.meta else text_path.parent / "meta.txt"
        else:
            text_path = ft_dir / note_name / "text.txt"
            meta_path = ft_dir / note_name / "meta.txt"

        errors, warnings, info = validate_single_note(cand_path, text_path, meta_path, threshold=args.threshold)

        for inf in info:
            print(f"[INFO] {inf}")
        for warn in warnings:
            print(f"[WARN] {warn}")
        for err in errors:
            print(f"[FAIL] {err}", file=sys.stderr)

        if errors:
            print(f"\nПРОВЕРКА НЕ ПРОЙДЕНА: {len(errors)} критических несоответствий в '{note_name}'", file=sys.stderr)
            return 1

        print(f"\nПРОВЕРКА ПРОЙДЕНА: Заметка '{note_name}' полностью аутентична первоисточнику")
        return 0

    if args.all:
        notes = parse_expanded_notes_from_index(index_path)
        if not notes:
            if args.require_nonempty:
                print(f"ОШИБКА: Не удалось найти расширенные заметки в {index_path}", file=sys.stderr)
                return 1
            print(f"[ИНФО] 0 расширенных заметок в {index_path} – проверка пропущена")
            return 0

        print(f"Запуск пакетной проверки {len(notes)} расширенных заметок...")
        total_errors = 0
        total_warnings = 0
        passed_count = 0
        historical_defects: list[str] = []

        for note_name in notes:
            note_path = lit_dir / f"{note_name}.md"
            text_path = ft_dir / note_name / "text.txt"
            meta_path = ft_dir / note_name / "meta.txt"

            errors, warnings, _ = validate_single_note(note_path, text_path, meta_path, threshold=args.threshold)
            if warnings:
                total_warnings += len(warnings)
                for w in warnings:
                    print(f"[WARN] {w}")

            if errors:
                total_errors += len(errors)
                historical_defects.append(note_name)
                for err in errors:
                    if args.strict:
                        print(f"[FAIL-STRICT] {err}", file=sys.stderr)
                    else:
                        print(f"[WARN-HISTORICAL-DEFECT] {err}")
            else:
                passed_count += 1

        print(
            f"\nИтоги: проверено {len(notes)} заметок, "
            f"успешно: {passed_count}, дефектов: {len(historical_defects)}, предупреждений: {total_warnings}"
        )

        if args.strict and total_errors > 0:
            print(f"\nПРОВЕРКА НЕ ПРОЙДЕНА: {total_errors} ошибок в режиме --strict", file=sys.stderr)
            return 1

        print("\nПАКЕТНАЯ ПРОВЕРКА ЗАВЕРШЕНА (исторические дефекты зафиксированы как предупреждения)")
        return 0

    return 0


if __name__ == "__main__":
    sys.exit(main())
