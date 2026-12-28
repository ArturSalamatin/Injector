#!/usr/bin/env python3
"""Пакетная детерминированная финализация расширенной заметки о статье.

По одному JSON-пакету выполняет проверку дублей и валидацию до записи,
атомарно обновляет biblio/external.bib, index-literature.md,
cited-references.md (при promote_from_brief: true), glossary.md и обратные
ссылки '## Cited in' / '## Цитируется в', затем запускает 4 CLI-валидатора.

Только Python 3 stdlib (+ импорт parse_bib_content из соседнего verify_bib.py).
Не выполняет git commit и не перемещает PDF.
"""

from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any

for _stream in (sys.stdin, sys.stdout, sys.stderr):
    if hasattr(_stream, "reconfigure"):
        _stream.reconfigure(encoding="utf-8")

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

from verify_bib import parse_bib_content  # noqa: E402
from literature_config import find_repo_root, get_literature_paths, load_literature_config  # noqa: E402

BIB_KEY_RE = re.compile(r"^[A-Za-z0-9_.:-]+$")
ALLOWED_BIB_TYPES = frozenset(
    {
        "article",
        "book",
        "incollection",
        "inproceedings",
        "phdthesis",
        "mastersthesis",
        "techreport",
        "misc",
    }
)
BIB_FIELD_ORDER: tuple[str, ...] = (
    "author",
    "title",
    "journal",
    "booktitle",
    "editor",
    "school",
    "publisher",
    "address",
    "edition",
    "year",
    "volume",
    "number",
    "pages",
    "isbn",
    "doi",
    "url",
    "note",
)
DOI_FALLBACK_RE = re.compile(
    r'(?:^|,)\s*doi\s*=\s*(?:\{+|\")([^\"}\r\n]+)(?:\}+|\")',
    re.IGNORECASE,
)
WIKI_LINK_RE = re.compile(r"\[\[([^\]|]+)(?:\|[^\]]*)?\]\]")
TABLE_SEP_RE = re.compile(r"^\|[\s:-]+\|")
YEAR_DIGITS_RE = re.compile(r"^\d{4}$")

GLOSSARY_SECTIONS: dict[int, str] = {
    1: "Термины: геометрия, плёнка и канал",
    2: "Термины: гидродинамика и устойчивость",
    3: "Термины: боковой подвод и смачивание",
    4: "Термины: спектральный анализ и методы решения",
    5: "Термины: биомеханика (хоботок бабочки)",
    6: "Устойчивые обороты",
}
GLOSSARY_FORBIDDEN_SECTIONS = frozenset({"расхождения"})

ALLOWED_TOP_KEYS = frozenset(
    {
        "note_path",
        "topic_section",
        "index_row_desc_ru",
        "promote_from_brief",
        "bib_key",
        "bib_entry",
        "glossary_terms",
        "cited_vault_notes",
    }
)
REQUIRED_TOP_KEYS: tuple[str, ...] = (
    "note_path",
    "topic_section",
    "index_row_desc_ru",
    "bib_key",
    "bib_entry",
)
ALLOWED_GLOSSARY_KEYS = frozenset(
    {"section", "ru", "en", "avoid", "symbol", "page", "note_extra"}
)
RU_HEADING_MARKERS: tuple[str, ...] = (
    "## Ссылается на",
    "## См. также",
    "## Значение для проекта",
    "## Значение для диссертации",
    "## Аннотация",
)
CITED_IN_HEADER_RE = re.compile(
    r"(^##[ \t]+(?:Cited in|Цитируется в)[ \t]*)(?:\r?\n|\Z)",
    re.MULTILINE | re.IGNORECASE,
)
ANY_H2_RE = re.compile(r"^##[ \t]+", re.MULTILINE)
INDEX_SEC_RE = re.compile(r"^##[ \t]+(\d+)\.[ \t]+", re.MULTILINE)
REF_HEADER_RE = re.compile(
    r"^##[ \t]+(?:References|Ссылается на)[ \t]*$",
    re.MULTILINE | re.IGNORECASE,
)
SEE_ALSO_HEADER_RE = re.compile(
    r"^##[ \t]+(?:See also|См\. также)[ \t]*$",
    re.MULTILINE | re.IGNORECASE,
)
DOI_PREFIX_RE = re.compile(r"^(?:https?://(?:dx\.)?doi\.org/|doi:\s*)", re.IGNORECASE)

AUDIT_WARNING_KEYS: tuple[str, ...] = (
    "missing_tables",
    "missing_appendices",
    "missing_open_problems",
    "missing_table_numbers",
    "bare_eq_refs",
    "exp_mismatches",
    "numbers_not_in_text",
)
AUDIT_PREVIEW_PRIORITY: tuple[str, ...] = (
    "missing_tables",
    "missing_appendices",
    "bare_eq_refs",
    "exp_mismatches",
    "numbers_not_in_text",
)

JSON_EXAMPLE = """Пример входного JSON-пакета:
{
  "note_path": "vault/knowledge/literature/Author 2020 – short paper topic.md",
  "topic_section": 3,
  "index_row_desc_ru": "экспериментально-аналитическая, основная тема (направления 1, 2)",
  "promote_from_brief": false,
  "bib_key": "Author2020",
  "bib_entry": {
    "entry_type": "article",
    "author": "Author, First and Coauthor, Second",
    "title": "Paradox of the drinking-straw model of the butterfly proboscis",
    "journal": "The Journal of Experimental Biology",
    "year": "2014", "volume": "217", "pages": "2130--2138", "doi": "10.1242/jeb.097998"
  },
  "glossary_terms": [{"section": 5, "ru": "питьевая зона", "en": "drinking region", "avoid": "sipping tip", "symbol": "$H$", "page": "1, 2", "note_extra": "дистальная часть"}],
  "cited_vault_notes": ["Washburn 1921 – dynamics of capillary flow"]
}"""


class ValidationError(ValueError):
    """Ошибка валидации входного JSON-пакета или структуры целевых файлов."""


@dataclass(frozen=True)
class FileSnapshot:
    """Снимок текстового файла с сохранённым форматом перевода строк и BOM."""

    path: Path
    text_lf: str
    eol: str
    has_bom: bool


@dataclass(frozen=True)
class GlossaryTerm:
    """Нормализованный элемент массива glossary_terms."""

    section: str
    ru: str
    en: str
    avoid: str
    symbol: str
    page: str
    note_extra: str


@dataclass(frozen=True)
class ValidatedPacket:
    """Проверенный входной пакет, готовый к вычислению правок в памяти."""

    note_path: Path
    note_stem: str
    topic_section: int
    index_row_desc_ru: str
    promote_from_brief: bool
    bib_key: str
    bib_formatted: str
    bib_doi: str
    glossary_terms: list[GlossaryTerm]
    cited_vault_notes: list[Path]
    self_cited_skipped: list[str]


def _sanitize_dashes(text: str) -> str:
    return text.replace("\u2014", "\u2013")


def read_text_preserve_format(path: Path) -> FileSnapshot:
    """Читает файл в UTF-8, нормализует к LF в памяти и запоминает EOL/BOM."""
    raw = path.read_bytes()
    has_bom = raw.startswith(b"\xef\xbb\xbf")
    if has_bom:
        raw = raw[3:]
    eol = "\r\n" if b"\r\n" in raw else "\n"
    text_lf = raw.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
    return FileSnapshot(path=path, text_lf=text_lf, eol=eol, has_bom=has_bom)


def write_text_atomic(path: Path, text_lf: str, eol: str, has_bom: bool) -> None:
    """Атомарно записывает файл с восстановлением исходных EOL и BOM."""
    payload = text_lf.replace("\n", eol).encode("utf-8")
    if has_bom:
        payload = b"\xef\xbb\xbf" + payload
    tmp_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb",
            dir=path.parent,
            delete=False,
            prefix=f".{path.name}.",
            suffix=".tmp",
        ) as fh:
            fh.write(payload)
            fh.flush()
            os.fsync(fh.fileno())
            tmp_path = Path(fh.name)
        os.replace(tmp_path, path)
    except Exception:
        if tmp_path is not None and tmp_path.exists():
            try:
                tmp_path.unlink()
            except OSError:
                pass
        raise


def make_unified_diff(rel_path: str, old_lf: str, new_lf: str) -> str:
    """Строит unified diff между старым и новым LF-текстом."""
    diff_lines = difflib.unified_diff(
        old_lf.splitlines(keepends=True),
        new_lf.splitlines(keepends=True),
        fromfile=f"a/{rel_path}",
        tofile=f"b/{rel_path}",
    )
    return "".join(diff_lines)


def find_em_dash_paths(obj: Any, prefix: str = "$") -> list[str]:
    """Рекурсивно ищет длинное тире U+2014 во всех ключах и строковых значениях JSON."""
    hits: list[str] = []
    if isinstance(obj, str):
        if "\u2014" in obj:
            hits.append(prefix)
    elif isinstance(obj, list):
        for idx, item in enumerate(obj):
            hits.extend(find_em_dash_paths(item, f"{prefix}[{idx}]"))
    elif isinstance(obj, dict):
        for k, v in obj.items():
            key_path = f"{prefix}.{k}"
            if isinstance(k, str) and "\u2014" in k:
                hits.append(f"{key_path} (ключ)")
            hits.extend(find_em_dash_paths(v, key_path))
    return hits


def normalize_space_lower(s: str) -> str:
    """Схлопывает пробельные последовательности и переводит в нижний регистр."""
    return re.sub(r"\s+", " ", s.strip()).lower()


def normalize_en_term(s: str) -> str:
    """Нормализует EN-термин: снимает внешние обратные кавычки, пробелы и регистр."""
    cleaned = s.strip().strip("`").strip()
    return normalize_space_lower(cleaned)


def normalize_doi(raw: str) -> str:
    """Снимает парные внешние {}/\"\", префиксы URL/doi:, пробелы, регистр и хвост '.,;'."""
    val = raw.strip()
    while len(val) >= 2 and (
        (val[0] == "{" and val[-1] == "}") or (val[0] == '"' and val[-1] == '"')
    ):
        val = val[1:-1].strip()
    val = val.lower()
    val = DOI_PREFIX_RE.sub("", val).strip()
    val = val.rstrip(".,;")
    return val


def extract_entry_doi(entry: Any) -> str:
    """Безопасно извлекает нормализованный DOI из BibEntry.

    Для многострочной записи приоритет у entry.fields['doi'] с fallback на
    DOI_FALLBACK_RE. Для однострочной записи entry.fields игнорируется, так как
    verify_bib._parse_fields делит поля только по '\\n'.
    """
    raw_doi = ""
    if "\n" in entry.raw:
        raw_doi = entry.fields.get("doi", "")
    if not raw_doi.strip():
        m = DOI_FALLBACK_RE.search(entry.raw)
        if m:
            raw_doi = m.group(1)
    return normalize_doi(raw_doi) if raw_doi.strip() else ""


def escape_md_pipe(s: str) -> str:
    """Схлопывает переводы строк и экранирует неэкранированный символ '|' как '\\|'."""
    collapsed = re.sub(r"[\r\n]+", " ", s).strip()
    return re.sub(r"(?<!\\)\|", r"\|", collapsed)


def split_md_row(line: str) -> list[str]:
    """Разбивает строку Markdown-таблицы на ячейки с учётом экранирования '\\|'."""
    s = line.strip()
    if s.startswith("|"):
        s = s[1:]
    s = re.sub(r"(?<!\\)\|$", "", s)
    return [cell.strip() for cell in re.split(r"(?<!\\)\|", s)]


def has_pipe(s: str) -> bool:
    """Проверяет наличие символа '|' в строке."""
    return "|" in s


def _rel_display(path: Path, repo_root: Path) -> str:
    try:
        return path.resolve().relative_to(repo_root.resolve()).as_posix()
    except ValueError:
        return path.as_posix()


def resolve_note_path(raw: str, repo_root: Path) -> Path:
    """Разрешает путь к целевой расширенной заметке."""
    if not isinstance(raw, str) or not raw.strip():
        raise ValidationError("Поле 'note_path' должно быть непустой строкой.")
    lit_dir = repo_root / "vault" / "knowledge" / "literature"
    p = Path(raw.strip())
    candidates: list[Path]
    if p.is_absolute():
        candidates = [p]
    else:
        candidates = [repo_root / p, lit_dir / p]
        if p.suffix.lower() != ".md":
            candidates.append(lit_dir / f"{raw.strip()}.md")

    resolved: Path | None = None
    for cand in candidates:
        if cand.is_file():
            resolved = cand
            break
    if resolved is None:
        raise ValidationError(f"Целевой файл заметки не найден: {raw!r}")
    if resolved.suffix.lower() != ".md":
        raise ValidationError(f"Файл заметки должен иметь расширение .md: {resolved}")
    if "\u2014" in resolved.name:
        raise ValidationError(
            f"Имя файла заметки содержит запрещённое длинное тире U+2014: {resolved.name!r}"
        )
    return resolved


def resolve_cited_note_path(raw: str, repo_root: Path, lit_dir: Path) -> Path:
    """Разрешает путь к существующей заметке vault из списка cited_vault_notes."""
    if not isinstance(raw, str) or not raw.strip():
        raise ValidationError("Элемент 'cited_vault_notes' должен быть непустой строкой.")
    token = raw.strip()
    p = Path(token)
    if p.is_absolute():
        candidates = [p]
    else:
        candidates = [repo_root / p, lit_dir / p]
        if p.suffix.lower() != ".md":
            candidates.append(lit_dir / f"{token}.md")
    for cand in candidates:
        if cand.is_file():
            if cand.suffix.lower() != ".md":
                raise ValidationError(f"Файл в 'cited_vault_notes' не является .md: {cand}")
            return cand
    raise ValidationError(f"Файл из 'cited_vault_notes' не найден: {token!r}")


def _wrap_bib_title(title: str) -> str:
    t = title.strip()
    if t.startswith("{{") and t.endswith("}}"):
        return t
    if t.startswith("{") and t.endswith("}"):
        return f"{{{t}}}"
    return f"{{{{{t}}}}}"


def _format_bib_dict(bib_key: str, data: dict[str, Any]) -> str:
    entry_type_raw = data.get("entry_type", "article")
    if not isinstance(entry_type_raw, str) or not entry_type_raw.strip():
        raise ValidationError("Поле 'bib_entry.entry_type' должно быть непустой строкой.")
    entry_type = entry_type_raw.strip().lower()
    if entry_type not in ALLOWED_BIB_TYPES:
        raise ValidationError(
            f"Недопустимый тип BibTeX 'bib_entry.entry_type': {entry_type!r} "
            f"(допустимы: {', '.join(sorted(ALLOWED_BIB_TYPES))})"
        )

    fields: dict[str, str] = {}
    for k, v in data.items():
        if k == "entry_type":
            continue
        if not isinstance(k, str) or not re.fullmatch(r"[A-Za-z][A-Za-z0-9_-]*", k):
            raise ValidationError(f"Недопустимое имя поля в 'bib_entry': {k!r}")
        if v is None:
            continue
        if isinstance(v, bool):
            raise ValidationError(f"Поле 'bib_entry.{k}' не должно быть boolean.")
        val_str = str(v).strip()
        if "\r" in val_str or "\n" in val_str:
            raise ValidationError(
                f"Поле 'bib_entry.{k}' содержит перевод строки; передайте однострочное значение."
            )
        if not val_str:
            continue
        fields[k.lower()] = val_str

    for req in ("author", "title", "year"):
        if req not in fields:
            raise ValidationError(f"В словаре 'bib_entry' отсутствует обязательное поле '{req}'.")
    if not YEAR_DIGITS_RE.fullmatch(fields["year"]):
        raise ValidationError(
            f"Поле 'bib_entry.year' должно содержать 4 цифры, получено: {fields['year']!r}"
        )

    fields["title"] = _wrap_bib_title(fields["title"])
    if "doi" in fields:
        fields["doi"] = normalize_doi(fields["doi"])

    ordered_keys = [k for k in BIB_FIELD_ORDER if k in fields]
    extra_keys = sorted(k for k in fields if k not in BIB_FIELD_ORDER)
    all_keys = ordered_keys + extra_keys
    width = max(9, max(len(k) for k in all_keys))

    lines = [f"@{entry_type}{{{bib_key},"]
    for idx, k in enumerate(all_keys):
        comma = "," if idx < len(all_keys) - 1 else ""
        val = fields[k]
        if k == "title":
            formatted_val = val
        elif val.startswith("{") and val.endswith("}"):
            formatted_val = val
        else:
            formatted_val = f"{{{val}}}"
        lines.append(f"  {k:<{width}} = {formatted_val}{comma}")
    lines.append("}")
    return "\n".join(lines)


def validate_and_format_bib(bib_key: str, bib_entry: Any) -> tuple[str, str]:
    """Проверяет bib_key и bib_entry (str или dict), возвращает (bib_lf, norm_doi)."""
    if not isinstance(bib_key, str) or not BIB_KEY_RE.fullmatch(bib_key.strip()):
        raise ValidationError(
            f"Поле 'bib_key' должно быть непустым ASCII-ключом ({BIB_KEY_RE.pattern}): {bib_key!r}"
        )
    key = bib_key.strip()

    if isinstance(bib_entry, str):
        formatted = bib_entry.strip().replace("\r\n", "\n").replace("\r", "\n")
        if not formatted:
            raise ValidationError("Поле 'bib_entry' (строка) не должно быть пустым.")
    elif isinstance(bib_entry, dict):
        formatted = _format_bib_dict(key, bib_entry)
    else:
        raise ValidationError("Поле 'bib_entry' должно быть строкой BibTeX или объектом JSON.")

    entries = parse_bib_content(formatted)
    if len(entries) != 1:
        raise ValidationError(
            f"Поле 'bib_entry' должно содержать ровно 1 корректную запись BibTeX (найдено: {len(entries)})."
        )
    parsed = entries[0]
    if parsed.key != key:
        raise ValidationError(
            f"Ключ внутри 'bib_entry' ({parsed.key!r}) не совпадает с 'bib_key' ({key!r})."
        )
    if parsed.entry_type not in ALLOWED_BIB_TYPES:
        raise ValidationError(
            f"Недопустимый тип BibTeX в 'bib_entry': {parsed.entry_type!r}"
        )
    return formatted, extract_entry_doi(parsed)


def resolve_glossary_section(raw: Any) -> str:
    """Преобразует номер (1–6) или название раздела в канонический заголовок glossary.md."""
    if isinstance(raw, bool):
        raise ValidationError("Поле 'glossary_terms[].section' не должно быть boolean.")
    if isinstance(raw, int):
        if raw == 7:
            raise ValidationError(
                "Вставка в раздел '## Расхождения' (7) запрещена; конфликты попадают в отчёт."
            )
        if raw not in GLOSSARY_SECTIONS:
            raise ValidationError(
                f"Недопустимый номер раздела глоссария: {raw} (допустимы 1..6)."
            )
        return GLOSSARY_SECTIONS[raw]
    if isinstance(raw, str):
        s = raw.strip()
        if s.isdigit():
            return resolve_glossary_section(int(s))
        if s.startswith("##"):
            s = s.lstrip("#").strip()
        s_low = normalize_space_lower(s)
        if s_low in GLOSSARY_FORBIDDEN_SECTIONS:
            raise ValidationError(
                "Вставка в раздел '## Расхождения' запрещена; конфликты попадают в отчёт."
            )
        for title in GLOSSARY_SECTIONS.values():
            if normalize_space_lower(title) == s_low:
                return title
        raise ValidationError(f"Неизвестный раздел глоссария: {raw!r}")
    raise ValidationError(f"Недопустимый тип поля 'glossary_terms[].section': {type(raw).__name__}")


def _validate_glossary_term(idx: int, item: Any) -> GlossaryTerm:
    prefix = f"glossary_terms[{idx}]"
    if not isinstance(item, dict):
        raise ValidationError(f"Элемент '{prefix}' должен быть объектом JSON.")
    unknown = sorted(set(item.keys()) - ALLOWED_GLOSSARY_KEYS)
    if unknown:
        raise ValidationError(f"Неизвестные ключи в '{prefix}': {', '.join(unknown)}")
    for req in ("section", "ru", "en", "page"):
        if req not in item:
            raise ValidationError(f"В '{prefix}' отсутствует обязательное поле '{req}'.")

    section = resolve_glossary_section(item["section"])

    def _req_single_line(field_name: str) -> str:
        val = item[field_name]
        if not isinstance(val, str) or not val.strip():
            raise ValidationError(f"Поле '{prefix}.{field_name}' должно быть непустой строкой.")
        if "\r" in val or "\n" in val:
            raise ValidationError(f"Поле '{prefix}.{field_name}' не должно содержать перевод строки.")
        return val.strip()

    def _opt_str(field_name: str) -> str:
        val = item.get(field_name, "")
        if val is None:
            return ""
        if not isinstance(val, str):
            raise ValidationError(f"Поле '{prefix}.{field_name}' должно быть строкой.")
        if "\r" in val or "\n" in val:
            raise ValidationError(f"Поле '{prefix}.{field_name}' не должно содержать перевод строки.")
        return val.strip()

    ru = _req_single_line("ru")
    en = _req_single_line("en")
    avoid = _opt_str("avoid")
    symbol_raw = _opt_str("symbol")
    note_extra_raw = _opt_str("note_extra")

    for fname, fval in (("ru", ru), ("en", en), ("avoid", avoid)):
        if has_pipe(fval):
            raise ValidationError(
                f"Символ '|' запрещён в '{prefix}.{fname}' "
                "(парсеры check_en.py и check_notation.py делят колонки 1–3 наивно по '|')."
            )

    page_raw = item["page"]
    if isinstance(page_raw, bool):
        raise ValidationError(f"Поле '{prefix}.page' не должно быть boolean.")
    if isinstance(page_raw, int):
        if page_raw <= 0:
            raise ValidationError(f"Поле '{prefix}.page' должно быть положительным числом.")
        page = str(page_raw)
    elif isinstance(page_raw, str) and page_raw.strip():
        if "\r" in page_raw or "\n" in page_raw:
            raise ValidationError(f"Поле '{prefix}.page' не должно содержать перевод строки.")
        page = escape_md_pipe(page_raw)
    else:
        raise ValidationError(
            f"Поле '{prefix}.page' должно быть положительным целым или непустой строкой."
        )

    return GlossaryTerm(
        section=section,
        ru=ru,
        en=en,
        avoid=avoid,
        symbol=escape_md_pipe(symbol_raw) if symbol_raw else "",
        page=page,
        note_extra=escape_md_pipe(note_extra_raw) if note_extra_raw else "",
    )


def validate_payload(payload: Any, repo_root: Path) -> ValidatedPacket:
    """Полная валидация JSON-пакета до чтения/изменения целевых реестров."""
    if not isinstance(payload, dict):
        raise ValidationError("Корень JSON-пакета должен быть объектом ({...}).")

    em_hits = find_em_dash_paths(payload)
    if em_hits:
        raise ValidationError(
            "Обнаружено запрещённое длинное тире U+2014 в полях JSON: "
            + ", ".join(em_hits)
            + ". Замените на среднее тире '–' (U+2013)."
        )

    unknown = sorted(set(payload.keys()) - ALLOWED_TOP_KEYS)
    if unknown:
        raise ValidationError(f"Неизвестные верхнеуровневые ключи JSON: {', '.join(unknown)}")
    missing = [k for k in REQUIRED_TOP_KEYS if k not in payload]
    if missing:
        raise ValidationError(f"Отсутствуют обязательные ключи JSON: {', '.join(missing)}")

    note_path = resolve_note_path(payload["note_path"], repo_root)
    note_stem = note_path.stem

    ts_raw = payload["topic_section"]
    if isinstance(ts_raw, bool):
        raise ValidationError("Поле 'topic_section' не должно быть boolean.")
    if isinstance(ts_raw, str) and ts_raw.strip().isdigit():
        topic_section = int(ts_raw.strip())
    elif isinstance(ts_raw, int):
        topic_section = ts_raw
    else:
        raise ValidationError(f"Поле 'topic_section' должно быть целым 1..5, получено: {ts_raw!r}")
    if not (1 <= topic_section <= 5):
        raise ValidationError(f"Поле 'topic_section' вне диапазона 1..5: {topic_section}")

    desc_raw = payload["index_row_desc_ru"]
    if not isinstance(desc_raw, str) or not desc_raw.strip():
        raise ValidationError("Поле 'index_row_desc_ru' должно быть непустой строкой.")
    if "\r" in desc_raw or "\n" in desc_raw:
        raise ValidationError("Поле 'index_row_desc_ru' не должно содержать перевод строки.")
    index_row_desc_ru = escape_md_pipe(desc_raw)

    promote_raw = payload.get("promote_from_brief", False)
    if not isinstance(promote_raw, bool):
        raise ValidationError("Поле 'promote_from_brief' должно быть булевым (true/false).")

    bib_formatted, bib_doi = validate_and_format_bib(payload["bib_key"], payload["bib_entry"])
    bib_key = payload["bib_key"].strip()

    terms_raw = payload.get("glossary_terms", [])
    if not isinstance(terms_raw, list):
        raise ValidationError("Поле 'glossary_terms' должно быть списком объектов.")
    glossary_terms = [_validate_glossary_term(i, item) for i, item in enumerate(terms_raw)]

    cited_raw = payload.get("cited_vault_notes", [])
    if not isinstance(cited_raw, list):
        raise ValidationError("Поле 'cited_vault_notes' должно быть списком строк.")
    lit_dir = repo_root / "vault" / "knowledge" / "literature"
    note_resolved = note_path.resolve()
    seen_cited: set[Path] = set()
    cited_vault_notes: list[Path] = []
    self_cited_skipped: list[str] = []
    for raw_item in cited_raw:
        cpath = resolve_cited_note_path(raw_item, repo_root, lit_dir)
        creal = cpath.resolve()
        if creal == note_resolved:
            self_cited_skipped.append(_rel_display(cpath, repo_root))
            continue
        if creal in seen_cited:
            continue
        seen_cited.add(creal)
        cited_vault_notes.append(cpath)

    return ValidatedPacket(
        note_path=note_path,
        note_stem=note_stem,
        topic_section=topic_section,
        index_row_desc_ru=index_row_desc_ru,
        promote_from_brief=promote_raw,
        bib_key=bib_key,
        bib_formatted=bib_formatted,
        bib_doi=bib_doi,
        glossary_terms=glossary_terms,
        cited_vault_notes=cited_vault_notes,
        self_cited_skipped=self_cited_skipped,
    )


def apply_bib_update(
    bib_text_lf: str, bib_key: str, formatted_entry: str, new_doi: str
) -> tuple[str, dict[str, Any]]:
    """Проверяет дубли/конфликты и при необходимости добавляет запись в external.bib."""
    entries = parse_bib_content(bib_text_lf)
    key_match = None
    doi_match = None
    for entry in entries:
        if key_match is None and entry.key.lower() == bib_key.lower():
            key_match = entry
        ex_doi = extract_entry_doi(entry)
        if doi_match is None and new_doi and ex_doi == new_doi:
            doi_match = entry

    if key_match is not None:
        ex_doi = extract_entry_doi(key_match)
        if ex_doi == new_doi:
            return bib_text_lf, {
                "status": "skipped",
                "key": key_match.key,
                "doi": ex_doi,
                "reason": "already_present",
            }
        return bib_text_lf, {
            "status": "conflict",
            "key": key_match.key,
            "doi": new_doi,
            "reason": f"key_exists_different_doi ({key_match.key}: '{ex_doi}' vs '{new_doi}')",
        }

    if doi_match is not None:
        return bib_text_lf, {
            "status": "conflict",
            "key": bib_key,
            "doi": new_doi,
            "reason": f"doi_exists_different_key ({doi_match.key}: '{new_doi}')",
        }

    stripped = bib_text_lf.rstrip("\n")
    if stripped:
        updated = f"{stripped}\n\n{formatted_entry}\n"
    else:
        updated = f"{formatted_entry}\n"
    return updated, {
        "status": "added",
        "key": bib_key,
        "doi": new_doi,
        "reason": "inserted",
    }


def _extract_row_stems(line: str) -> list[str]:
    return [m.group(1).strip() for m in WIKI_LINK_RE.finditer(line)]


def _parse_index_sections(lines: list[str]) -> list[tuple[int, int, int]]:
    """Возвращает [(section_num, start_idx, end_idx)] для заголовков '## N. ...'."""
    headers: list[tuple[int, int]] = []
    for idx, ln in enumerate(lines):
        m = re.match(r"^##[ \t]+(\d+)\.[ \t]+", ln)
        if m:
            headers.append((int(m.group(1)), idx))
    sections: list[tuple[int, int, int]] = []
    for i, (num, start) in enumerate(headers):
        end = headers[i + 1][1] if i + 1 < len(headers) else len(lines)
        sections.append((num, start, end))
    return sections


def _find_table_bounds(lines: list[str], start: int, end: int) -> tuple[int, int]:
    """Находит (data_start, data_end) первой Markdown-таблицы в диапазоне строк [start, end)."""
    sep_idx = -1
    for i in range(start, end):
        if TABLE_SEP_RE.match(lines[i].strip()):
            sep_idx = i
            break
    if sep_idx < 0:
        raise ValidationError(f"В разделе (строки {start + 1}..{end}) не найдена таблица '|---|'.")
    data_start = sep_idx + 1
    data_end = data_start
    while data_end < end and lines[data_end].lstrip().startswith("|"):
        data_end += 1
    return data_start, data_end


def apply_index_literature_update(
    idx_text_lf: str, topic_section: int, note_stem: str, desc_ru: str
) -> tuple[str, dict[str, Any]]:
    """Проверяет дубль по всем 5 разделам и вставляет строку по алфавиту в целевой раздел."""
    had_trailing_nl = idx_text_lf.endswith("\n")
    lines = idx_text_lf.splitlines()
    sections = _parse_index_sections(lines)
    if not sections:
        raise ValidationError("В index-literature.md не найдены тематические разделы '## N. ...'.")

    target_norm = normalize_space_lower(note_stem)
    target_bounds: tuple[int, int] | None = None
    for sec_num, start, end in sections:
        if sec_num == topic_section:
            target_bounds = (start, end)
        for ln in lines[start:end]:
            if not ln.lstrip().startswith("|"):
                continue
            row_stems = {normalize_space_lower(s) for s in _extract_row_stems(ln)}
            if target_norm in row_stems:
                if sec_num == topic_section:
                    return idx_text_lf, {
                        "status": "skipped",
                        "section": topic_section,
                        "reason": "already_present",
                    }
                return idx_text_lf, {
                    "status": "conflict",
                    "section": topic_section,
                    "reason": f"present_in_section_{sec_num}",
                }

    if target_bounds is None:
        raise ValidationError(f"Раздел '## {topic_section}.' не найден в index-literature.md.")

    data_start, data_end = _find_table_bounds(lines, target_bounds[0], target_bounds[1])
    insert_at = data_end
    for idx in range(data_start, data_end):
        cells = split_md_row(lines[idx])
        if not cells:
            continue
        stems = _extract_row_stems(cells[0])
        if stems and stems[0].lower() > note_stem.lower():
            insert_at = idx
            break

    new_row = f"| [[{note_stem}]] | {desc_ru} | расширенная |"
    lines.insert(insert_at, new_row)
    trailing = "\n" if (had_trailing_nl or not idx_text_lf) else ""
    return "\n".join(lines) + trailing, {
        "status": "added",
        "section": topic_section,
        "reason": "inserted",
    }


def apply_cited_refs_update(
    cited_text_lf: str, note_stem: str, promote_from_brief: bool
) -> tuple[str, dict[str, Any]]:
    """Обрабатывает cited-references.md для новой регистрации или повышения краткой заметки."""
    had_trailing_nl = cited_text_lf.endswith("\n")
    lines = cited_text_lf.splitlines()
    target_norm = normalize_space_lower(note_stem)

    kept: list[str] = []
    removed_count = 0
    for ln in lines:
        if ln.lstrip().startswith("|"):
            row_stems = {normalize_space_lower(s) for s in _extract_row_stems(ln)}
            if target_norm in row_stems:
                removed_count += 1
                continue
        kept.append(ln)

    if not promote_from_brief:
        if removed_count > 0:
            return cited_text_lf, {
                "status": "conflict",
                "removed_count": 0,
                "reason": "present_in_cited_references_without_promote",
            }
        return cited_text_lf, {
            "status": "not_requested",
            "removed_count": 0,
        }

    if removed_count == 0:
        return cited_text_lf, {
            "status": "skipped",
            "removed_count": 0,
            "reason": "not_present",
        }

    trailing = "\n" if had_trailing_nl else ""
    return "\n".join(kept) + trailing, {
        "status": "removed",
        "removed_count": removed_count,
    }


def _extract_en_variants(en_cell: str) -> set[str]:
    norm_full = normalize_en_term(en_cell)
    variants = {norm_full} if norm_full else set()
    if " / " in en_cell:
        for part in en_cell.split(" / "):
            np = normalize_en_term(part)
            if np:
                variants.add(np)
    return variants


def apply_glossary_update(
    glossary_text_lf: str, bib_key: str, terms: list[GlossaryTerm]
) -> tuple[str, dict[str, Any]]:
    """Проверяет дубли/конфликты и дописывает новые термины в конец целевых таблиц glossary.md."""
    result: dict[str, Any] = {
        "added": [],
        "skipped": [],
        "conflicts": [],
        "warnings": [],
    }
    if not terms:
        return glossary_text_lf, result

    had_trailing_nl = glossary_text_lf.endswith("\n")
    lines = glossary_text_lf.splitlines()

    # Индексируем все разделы '## <header>'
    sec_headers: list[tuple[str, int]] = []
    for idx, ln in enumerate(lines):
        if ln.startswith("## "):
            sec_headers.append((ln[3:].strip(), idx))

    allowed_norm_map = {normalize_space_lower(v): v for v in GLOSSARY_SECTIONS.values()}
    # canon_name -> list of (raw_line, parsed_5_cells)
    section_tables: dict[str, tuple[int, int, list[tuple[str, list[str]]]]] = {}
    section_insert_line: dict[str, int] = {}
    for i, (raw_title, start) in enumerate(sec_headers):
        end = sec_headers[i + 1][1] if i + 1 < len(sec_headers) else len(lines)
        canon = allowed_norm_map.get(normalize_space_lower(raw_title))
        if canon is None:
            continue
        data_start, data_end = _find_table_bounds(lines, start, end)
        rows: list[tuple[str, list[str]]] = []
        for ln in lines[data_start:data_end]:
            cells = split_md_row(ln)
            if len(cells) >= 5:
                rows.append((ln, cells))
        section_tables[canon] = (data_start, data_end, rows)
        section_insert_line[canon] = data_end

    # Проверяем наличие всех требуемых разделов до начала модификации
    for term in terms:
        if term.section not in section_tables:
            raise ValidationError(f"Раздел '## {term.section}' не найден в glossary.md.")

    # Накапливаем вставки по разделам, чтобы не сдвигать индексы раньше времени
    pending_inserts: dict[str, list[str]] = {canon: [] for canon in section_tables}

    for term in terms:
        note_col = (
            f"{bib_key} с. {term.page}; {term.note_extra}; предложено"
            if term.note_extra
            else f"{bib_key} с. {term.page}; предложено"
        )
        new_row = f"| {term.ru} | {term.en} | {term.avoid} | {term.symbol} | {note_col} |"
        new_cells = split_md_row(new_row)
        target_en = normalize_en_term(term.en)

        _, _, target_rows = section_tables[term.section]
        matched_row: tuple[str, list[str]] | None = None
        for existing_line, cells in target_rows:
            if target_en in _extract_en_variants(cells[1]):
                matched_row = (existing_line, cells)
                break

        if matched_row is not None:
            ex_line, c = matched_row
            same_ru = normalize_space_lower(c[0]) == normalize_space_lower(term.ru)
            same_avoid = normalize_space_lower(c[2]) == normalize_space_lower(term.avoid)
            same_symbol = normalize_space_lower(c[3]) == normalize_space_lower(term.symbol)
            same_key = bib_key.lower() in c[4].lower()
            if same_ru and same_avoid and same_symbol and same_key:
                result["skipped"].append(
                    {"section": term.section, "en": term.en, "reason": "already_present"}
                )
            else:
                result["conflicts"].append(
                    {
                        "section": term.section,
                        "en": term.en,
                        "ru": term.ru,
                        "existing_row": ex_line,
                        "reason": "en_term_exists_with_different_fields",
                    }
                )
            continue

        # Неблокирующее предупреждение при совпадении EN в другом разделе 1..6
        for other_sec, (_, _, other_rows) in section_tables.items():
            if other_sec == term.section:
                continue
            for _, oc in other_rows:
                if target_en in _extract_en_variants(oc[1]):
                    result["warnings"].append(
                        f"glossary: термин '{term.en}' уже встречается в другом разделе '{other_sec}'"
                    )
                    break

        pending_inserts[term.section].append(new_row)
        target_rows.append((new_row, new_cells))
        result["added"].append({"section": term.section, "en": term.en, "ru": term.ru})

    # Применяем вставки снизу вверх по номерам строк файла
    inserts_by_pos = sorted(
        ((section_insert_line[sec], rows) for sec, rows in pending_inserts.items() if rows),
        key=lambda item: item[0],
        reverse=True,
    )
    if not inserts_by_pos:
        return glossary_text_lf, result

    for pos, new_rows in inserts_by_pos:
        lines[pos:pos] = new_rows

    trailing = "\n" if (had_trailing_nl or not glossary_text_lf) else ""
    return "\n".join(lines) + trailing, result


def insert_cited_in_link(note_text_lf: str, citing_stem: str) -> tuple[str, str]:
    """Добавляет '- [[citing_stem]]' в '## Cited in' / '## Цитируется в' или создаёт секцию."""
    citing_norm = normalize_space_lower(citing_stem)
    link_line = f"- [[{citing_stem}]]"

    m = CITED_IN_HEADER_RE.search(note_text_lf)
    if m:
        body_start = m.end()
        next_h2 = ANY_H2_RE.search(note_text_lf, body_start)
        body_end = next_h2.start() if next_h2 else len(note_text_lf)
        sec_body = note_text_lf[body_start:body_end]

        existing_stems = {normalize_space_lower(s) for s in _extract_row_stems(sec_body)}
        if citing_norm in existing_stems:
            return note_text_lf, "skipped_exists"

        stripped_body = sec_body.rstrip("\n")
        header_line = m.group(1).rstrip()
        if not stripped_body.strip():
            replacement = f"{header_line}\n\n{link_line}\n"
        else:
            replacement = f"{header_line}\n{stripped_body}\n{link_line}\n"
        if next_h2:
            replacement += "\n"
        updated = note_text_lf[: m.start()] + replacement + note_text_lf[body_end:]
        return updated, "updated_append"

    is_ru = any(
        re.search(rf"^{re.escape(marker)}[ \t]*$", note_text_lf, re.MULTILINE)
        for marker in RU_HEADING_MARKERS
    )
    header = "## Цитируется в" if is_ru else "## Cited in"
    new_block = f"{header}\n\n{link_line}"

    anchor = REF_HEADER_RE.search(note_text_lf) or SEE_ALSO_HEADER_RE.search(note_text_lf)
    if anchor:
        before = note_text_lf[: anchor.start()].rstrip("\n")
        after = note_text_lf[anchor.start() :]
        if before:
            updated = f"{before}\n\n{new_block}\n\n{after}"
        else:
            updated = f"{new_block}\n\n{after}"
        return updated, "updated_new_section"

    before = note_text_lf.rstrip("\n")
    if before:
        updated = f"{before}\n\n{new_block}\n"
    else:
        updated = f"{new_block}\n"
    return updated, "updated_new_section"


def _first_tail_summary(stdout: str, stderr: str) -> str:
    combined = (stderr or "").strip() or (stdout or "").strip()
    lines = [ln.strip() for ln in combined.splitlines() if ln.strip()]
    if not lines:
        return ""
    return _sanitize_dashes(lines[-1][:220])


def run_validators(
    repo_root: Path,
    bib_path: Path,
    bib_key_canonical: str,
    note_path: Path,
    note_stem: str,
    skip_verify_bib: bool = False,
) -> dict[str, dict[str, Any]]:
    """Запускает 4 валидатора (check_note_coverage.py – строго неблокирующий)."""
    env = {**os.environ, "PYTHONUTF8": "1"}
    validators: dict[str, dict[str, Any]] = {}

    def _exec(cmd: list[str]) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            env=env,
        )

    # 1. verify_bib.py
    if skip_verify_bib:
        validators["verify_bib"] = {
            "status": "skipped",
            "rc": 0,
            "summary": "пропущен (--skip-verify-bib)",
        }
    else:
        proc = _exec(
            [
                sys.executable,
                str(SCRIPTS_DIR / "verify_bib.py"),
                str(bib_path),
                "--keys",
                bib_key_canonical,
                "--check",
            ]
        )
        validators["verify_bib"] = {
            "status": "ok" if proc.returncode == 0 else "failed",
            "rc": proc.returncode,
            "summary": _first_tail_summary(proc.stdout, proc.stderr),
        }

    # 2. check_registries.py
    proc = _exec(
        [
            sys.executable,
            str(SCRIPTS_DIR / "check_registries.py"),
            "--note",
            note_stem,
            "--repo-root",
            str(repo_root),
        ]
    )
    validators["check_registries"] = {
        "status": "ok" if proc.returncode == 0 else "failed",
        "rc": proc.returncode,
        "summary": _first_tail_summary(proc.stdout, proc.stderr),
    }

    # 3. validate_paper_match.py
    proc = _exec(
        [
            sys.executable,
            str(SCRIPTS_DIR / "validate_paper_match.py"),
            "--note",
            note_stem,
            "--repo-root",
            str(repo_root),
        ]
    )
    validators["validate_paper_match"] = {
        "status": "ok" if proc.returncode == 0 else "failed",
        "rc": proc.returncode,
        "summary": _first_tail_summary(proc.stdout, proc.stderr),
    }

    # 4. check_note_coverage.py (неблокирующий дифференциальный аудит)
    proc = _exec(
        [
            sys.executable,
            str(SCRIPTS_DIR / "check_note_coverage.py"),
            "--diff",
            "--note",
            str(note_path),
            "--json",
        ]
    )
    if proc.returncode == 2:
        validators["check_note_coverage"] = {
            "status": "no_text",
            "rc": 2,
            "total_warnings": 0,
            "counts": {},
            "preview": [],
            "summary": _first_tail_summary(proc.stdout, proc.stderr) or "text.txt отсутствует",
        }
    elif proc.returncode == 0:
        try:
            data = json.loads(proc.stdout)
        except json.JSONDecodeError as exc:
            validators["check_note_coverage"] = {
                "status": "error",
                "rc": 0,
                "total_warnings": 0,
                "counts": {},
                "preview": [],
                "summary": _sanitize_dashes(f"некорректный JSON от аудитора: {exc}"),
            }
        else:
            counts = {
                key: (
                    (1 if data.get(key) else 0)
                    if key == "missing_open_problems"
                    else len(data.get(key) or [])
                )
                for key in AUDIT_WARNING_KEYS
            }
            total_warnings = sum(counts.values())
            preview: list[str] = []
            for pkey in AUDIT_PREVIEW_PRIORITY:
                for entry in data.get(pkey) or []:
                    if len(preview) >= 5:
                        break
                    if isinstance(entry, dict):
                        detail = entry.get("token") or entry.get("ref") or entry.get("label") or json.dumps(entry, ensure_ascii=False)
                    else:
                        detail = str(entry)
                    preview.append(_sanitize_dashes(f"{pkey}: {detail}"[:140]))
                if len(preview) >= 5:
                    break
            validators["check_note_coverage"] = {
                "status": "ok",
                "rc": 0,
                "total_warnings": total_warnings,
                "counts": counts,
                "preview": preview,
            }
    else:
        validators["check_note_coverage"] = {
            "status": "error",
            "rc": proc.returncode,
            "total_warnings": 0,
            "counts": {},
            "preview": [],
            "summary": _first_tail_summary(proc.stdout, proc.stderr),
        }

    return validators


def format_text_report(report: dict[str, Any], diffs: list[str] | None = None) -> str:
    """Формирует компактную русскоязычную сводку без длинного тире U+2014."""
    lines = [
        f"Статус: {report['status']} | Заметка: {report['note_stem']}",
        f"- bib ({report['bib']['key']}): {report['bib']['status']}"
        + (f" ({report['bib']['reason']})" if report["bib"].get("reason") else ""),
        f"- index-literature.md (раздел {report['index_literature']['section']}): "
        f"{report['index_literature']['status']}"
        + (
            f" ({report['index_literature']['reason']})"
            if report["index_literature"].get("reason")
            else ""
        ),
        f"- cited-references.md: {report['cited_references']['status']} "
        f"(удалено: {report['cited_references']['removed_count']})",
        f"- glossary.md: added={len(report['glossary']['added'])}, "
        f"skipped={len(report['glossary']['skipped'])}, "
        f"conflicts={len(report['glossary']['conflicts'])}, "
        f"warnings={len(report['glossary']['warnings'])}",
        f"- Cited in: updated={len(report['cited_in']['updated'])}, "
        f"skipped={len(report['cited_in']['skipped'])}",
    ]

    if report["conflicts"]:
        lines.append("Конфликты:")
        for c in report["conflicts"]:
            lines.append(f"  - {c}")

    if report["warnings"]:
        lines.append("Предупреждения:")
        for w in report["warnings"]:
            lines.append(f"  - {w}")

    if report["validators"]:
        lines.append("Валидаторы:")
        for name, v in report["validators"].items():
            if name == "check_note_coverage" and v["status"] == "ok":
                nz = ", ".join(f"{k}={val}" for k, val in v["counts"].items() if val)
                detail = f"warnings={v['total_warnings']}" + (f" ({nz})" if nz else "")
                lines.append(f"  - {name}: ok (неблокирующий), {detail}")
                for item in v.get("preview", []):
                    lines.append(f"      * {item}")
            else:
                extra = f" – {v['summary']}" if v.get("summary") else ""
                lines.append(f"  - {name}: {v['status']} (rc={v['rc']}){extra}")

    if report["files_changed"]:
        lines.append("Изменённые файлы: " + ", ".join(report["files_changed"]))
    else:
        lines.append("Изменённые файлы: нет")

    if diffs:
        lines.append("\n--- DRY-RUN DIFF ---")
        lines.extend(d.rstrip("\n") for d in diffs if d)

    return _sanitize_dashes("\n".join(lines))


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Пакетная детерминированная финализация расширенной заметки "
            "(external.bib, index-literature.md, cited-references.md, glossary.md, "
            "обратные Cited in и запуск 4 валидаторов)."
        ),
        epilog=JSON_EXAMPLE,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument(
        "--input",
        default="-",
        help="Путь к JSON-файлу или '-' для чтения из stdin (по умолчанию: '-')",
    )
    parser.add_argument(
        "--repo-root",
        type=Path,
        default=None,
        help="Корень репозитория (по умолчанию: <script>/../..)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Предпросмотр без записи на диск и без запуска валидаторов (с unified diff)",
    )
    parser.add_argument(
        "--skip-verify-bib",
        action="store_true",
        help="Пропустить только verify_bib.py (остальные 3 валидатора выполняются)",
    )
    parser.add_argument(
        "--skip-validators",
        action="store_true",
        help="Пропустить запуск всех 4 валидаторов после записи",
    )
    parser.add_argument(
        "--fail-on-conflict",
        action="store_true",
        help="Возвращать rc=1 также при конфликтах в glossary.md (и отменять запись)",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Вывести структурированный JSON-отчёт в stdout",
    )
    return parser.parse_args(argv)


def _load_input_json(input_arg: str) -> Any:
    if input_arg == "-":
        raw_text = sys.stdin.read()
        if not raw_text.strip():
            raise ValidationError("Пустой ввод JSON из stdin.")
    else:
        in_path = Path(input_arg)
        if not in_path.is_file():
            raise ValidationError(f"Входной JSON-файл не найден: {in_path}")
        raw_text = in_path.read_text(encoding="utf-8-sig")
    try:
        return json.loads(raw_text)
    except json.JSONDecodeError as exc:
        raise ValidationError(f"Ошибка синтаксиса JSON: {exc}") from exc


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    repo_root = (
        args.repo_root.resolve()
        if args.repo_root is not None
        else find_repo_root(SCRIPTS_DIR)
    )

    try:
        payload = _load_input_json(args.input)
        packet = validate_payload(payload, repo_root)

        cfg = load_literature_config(repo_root)
        paths = get_literature_paths(repo_root, cfg)
        bib_path = paths["bib_path"]
        lit_dir = paths["lit_dir"]
        idx_path = paths["index_path"]
        cited_path = paths["cited_path"]
        glossary_path = paths["glossary_path"]

        for required_file in (bib_path, idx_path, cited_path, glossary_path):
            if not required_file.is_file():
                raise ValidationError(f"Обязательный файл реестра не найден: {required_file}")

        bib_snap = read_text_preserve_format(bib_path)
        idx_snap = read_text_preserve_format(idx_path)
        cited_snap = read_text_preserve_format(cited_path)
        glossary_snap = read_text_preserve_format(glossary_path)
        cited_snaps = [read_text_preserve_format(p) for p in packet.cited_vault_notes]

        new_bib, bib_res = apply_bib_update(
            bib_snap.text_lf, packet.bib_key, packet.bib_formatted, packet.bib_doi
        )
        new_idx, idx_res = apply_index_literature_update(
            idx_snap.text_lf, packet.topic_section, packet.note_stem, packet.index_row_desc_ru
        )
        new_cited, cited_res = apply_cited_refs_update(
            cited_snap.text_lf, packet.note_stem, packet.promote_from_brief
        )
        new_glossary, glossary_res = apply_glossary_update(
            glossary_snap.text_lf, packet.bib_key, packet.glossary_terms
        )

        cited_in_updated: list[dict[str, str]] = []
        cited_in_skipped: list[dict[str, str]] = [
            {"path": p, "reason": "self"} for p in packet.self_cited_skipped
        ]
        pending_writes: list[tuple[FileSnapshot, str]] = []
        if new_bib != bib_snap.text_lf:
            pending_writes.append((bib_snap, new_bib))
        if new_idx != idx_snap.text_lf:
            pending_writes.append((idx_snap, new_idx))
        if new_cited != cited_snap.text_lf:
            pending_writes.append((cited_snap, new_cited))
        if new_glossary != glossary_snap.text_lf:
            pending_writes.append((glossary_snap, new_glossary))

        for csnap in cited_snaps:
            new_note_lf, action = insert_cited_in_link(csnap.text_lf, packet.note_stem)
            rel = _rel_display(csnap.path, repo_root)
            if action == "skipped_exists":
                cited_in_skipped.append({"path": rel, "reason": action})
            else:
                cited_in_updated.append({"path": rel, "action": action})
                if new_note_lf != csnap.text_lf:
                    pending_writes.append((csnap, new_note_lf))
    except ValidationError as exc:
        err_msg = _sanitize_dashes(str(exc))
        if args.json:
            print(json.dumps({"status": "error", "error": err_msg, "files_changed": []}, ensure_ascii=False, indent=2))
        else:
            print(f"[ERROR] {err_msg}", file=sys.stderr)
        return 2

    conflicts: list[str] = []
    blocking_conflict = False
    if bib_res["status"] == "conflict":
        blocking_conflict = True
        conflicts.append(f"bib: {bib_res['reason']}")
    if idx_res["status"] == "conflict":
        blocking_conflict = True
        conflicts.append(f"index-literature.md: {idx_res['reason']}")
    if cited_res["status"] == "conflict":
        blocking_conflict = True
        conflicts.append(f"cited-references.md: {cited_res['reason']}")
    for gc in glossary_res["conflicts"]:
        conflicts.append(
            f"glossary.md ({gc['section']}): '{gc['en']}' -> {gc['reason']}"
        )
    if args.fail_on_conflict and glossary_res["conflicts"]:
        blocking_conflict = True

    warnings = [_sanitize_dashes(w) for w in glossary_res["warnings"]]
    conflicts = [_sanitize_dashes(c) for c in conflicts]

    report: dict[str, Any] = {
        "status": "ok",
        "note_stem": packet.note_stem,
        "note_path": _rel_display(packet.note_path, repo_root),
        "bib": bib_res,
        "index_literature": idx_res,
        "cited_references": cited_res,
        "glossary": glossary_res,
        "cited_in": {"updated": cited_in_updated, "skipped": cited_in_skipped},
        "conflicts": conflicts,
        "warnings": warnings,
        "validators": {},
        "files_changed": [],
    }

    diffs: list[str] = []
    if args.dry_run:
        diffs = [
            make_unified_diff(_rel_display(snap.path, repo_root), snap.text_lf, new_text)
            for snap, new_text in pending_writes
        ]
        if blocking_conflict:
            report["status"] = "conflict"
            exit_code = 1
        else:
            report["status"] = "dry_run"
            exit_code = 0
        if args.json:
            print(json.dumps(report, ensure_ascii=False, indent=2))
        else:
            print(format_text_report(report, diffs=diffs))
        return exit_code

    if blocking_conflict:
        report["status"] = "conflict"
        if args.json:
            print(json.dumps(report, ensure_ascii=False, indent=2))
        else:
            print(format_text_report(report))
        return 1

    # Атомарная запись всех вычисленных изменений
    changed_paths: list[str] = []
    for snap, new_text in pending_writes:
        write_text_atomic(snap.path, new_text, snap.eol, snap.has_bom)
        changed_paths.append(_rel_display(snap.path, repo_root))
    report["files_changed"] = changed_paths

    # Запуск 4 валидаторов
    if args.skip_validators:
        for vname in (
            "verify_bib",
            "check_registries",
            "validate_paper_match",
            "check_note_coverage",
        ):
            report["validators"][vname] = {
                "status": "skipped",
                "rc": 0,
                "summary": "пропущен (--skip-validators)",
            }
        exit_code = 0
    else:
        validators = run_validators(
            repo_root=repo_root,
            bib_path=bib_path,
            bib_key_canonical=bib_res["key"],
            note_path=packet.note_path,
            note_stem=packet.note_stem,
            skip_verify_bib=args.skip_verify_bib,
        )
        report["validators"] = validators
        blocking_failed = any(
            validators[vname]["status"] == "failed"
            for vname in ("verify_bib", "check_registries", "validate_paper_match")
        )
        if blocking_failed:
            report["status"] = "validator_failed"
            exit_code = 1
        else:
            report["status"] = "ok"
            exit_code = 0

    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
    else:
        print(format_text_report(report))
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())
