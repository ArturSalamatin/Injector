#!/usr/bin/env python3
"""Пакетный генератор кратких заметок RU/EN и алфавитной вставки в cited-references.md.

Только Python 3 stdlib; переиспользует нормализацию и индекс заметок из extract_structure.py.
"""

from __future__ import annotations

import argparse
import datetime as dt
import json
import re
import sys
from pathlib import Path
from typing import Any

for _stream in (sys.stdin, sys.stdout, sys.stderr):
    if hasattr(_stream, "reconfigure"):
        _stream.reconfigure(encoding="utf-8")

SCRIPTS_DIR = Path(__file__).resolve().parent
if str(SCRIPTS_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPTS_DIR))

from extract_structure import (  # noqa: E402
    _SURNAME_PARTICLES,
    _extract_initials_token,
    _extract_title_words,
    _surname_keys,
    normalize_author_key,
    scan_vault_notes_index,
    strip_diacritics_and_ligatures,
)

REQUIRED_FIELDS: tuple[str, ...] = (
    "author",
    "year",
    "title",
    "journal",
    "lang",
    "topic",
    "abstract",
    "relevance",
    "ru_topic",
    "cited_by",
)
YEAR_RE = re.compile(r"^(1[89]\d{2}|20[0-2]\d)([a-z])?$")
FORBIDDEN_PLACEHOLDER_RE = re.compile(r"\b(?:TODO|FIXME|TBD|XXX)\b|file://", re.IGNORECASE)
WIN_BAD_CHARS_RE = re.compile(r'[<>:"/\\|?*\x00-\x1f]')
TITLE_STOP_FOR_SLUG = frozenset(
    {
        "a", "an", "the", "of", "on", "in", "to", "for", "and", "with", "from", "by",
        "at", "into", "over", "under", "between", "through", "about", "as", "is",
        "в", "во", "на", "и", "с", "со", "по", "о", "об", "для", "от", "из", "к", "при",
    }
)
NO_TITLE_PREFIX = "[без заглавия]"

JSON_EXAMPLE = """Пример входного JSON (10 обязательных полей + опциональный title_verified):
[
  {
    "author": "A. B. Author",
    "year": 1983,
    "title": "Nonlinear adjustment of a thin annular film in a pipe",
    "journal": "J. Fluid Mech., 137, 363–384",
    "lang": "en",
    "topic": "1",
    "abstract": "Analyzes nonlinear capillary drainage of a thin annular film in a tube.",
    "relevance": "Benchmark for the target model (Section 1, Direction 2).",
    "ru_topic": "нелинейная эволюция тонкой плёнки внутри цилиндра",
    "cited_by": "Source 2020 – concise topic of the citing paper",
    "title_verified": true
  }
]"""


_INITIALS_ONLY_RE = re.compile(r"^(?:[A-Za-zА-Яа-яЁё]\.?-?\s*){1,3}$")
_TRAIL_ET_AL_RE = re.compile(r"(?:,?\s*\bet\s+al\.?|\s*,?\s*\bи\s+др\.?)\s*$", re.IGNORECASE)


def _split_authors(author_str: str) -> list[str]:
    cleaned = re.sub(r"\s+and\s+|\s+&\s+|\s+и\s+", "; ", author_str.strip(), flags=re.IGNORECASE)
    cleaned = _TRAIL_ET_AL_RE.sub("", cleaned).strip(" ,;")
    raw_parts = [p.strip() for p in re.split(r"[,;]", cleaned) if p.strip()]
    merged: list[str] = []
    for p in raw_parts:
        p = _TRAIL_ET_AL_RE.sub("", p).strip()
        if not p or p.lower() in {"et al.", "et al", "и др.", "и др"}:
            continue
        # Склеиваем 'Surname, P. S.' -> 'P. S. Surname', чтобы не дробить инициалы в отдельного автора
        if merged and _INITIALS_ONLY_RE.match(p) and not _INITIALS_ONLY_RE.match(merged[-1]):
            merged[-1] = f"{p} {merged[-1]}"
        else:
            merged.append(p)
    return merged


def _extract_author_surname(person: str) -> str:
    """Извлекает фамилию из 'A. B. Author', 'G. de Gennes', 'R. J. H. van der Meer', 'И. И. Иванов'."""
    p = strip_diacritics_and_ligatures(person).strip()
    tokens = p.split()
    if not tokens:
        return ""
    # Отбрасываем ведущие инициалы ('P.', 'S.', 'A.B.')
    idx = 0
    while idx < len(tokens) - 1 and re.match(r"^(?:[A-Za-zА-Яа-яЁё]\.-?){1,3}$", tokens[idx]):
        idx += 1
    tail = tokens[idx:]
    p_end = 0
    while p_end < len(tail) - 1 and tail[p_end].lower() in _SURNAME_PARTICLES:
        p_end += 1
    if p_end > 0:
        return " ".join([w.lower() for w in tail[:p_end]] + [tail[p_end].strip(".,;:")])
    return tail[-1].strip(".,;:")


def _format_short_authors(author_str: str, lang: str) -> str:
    raw = author_str.strip()
    has_et_al = bool(re.search(r"\bet\s+al\.?\b|\bи\s+др\.?\b", raw, flags=re.IGNORECASE))
    people = _split_authors(raw)
    surnames = [_extract_author_surname(p) for p in people if _extract_author_surname(p)]
    if not surnames:
        return strip_diacritics_and_ligatures(raw).strip(".,;:")
    if has_et_al or len(surnames) >= 4:
        return f"{surnames[0]} и др." if lang == "ru" else f"{surnames[0]} et al."
    if len(surnames) == 1:
        return surnames[0]
    if len(surnames) == 2:
        return f"{surnames[0]}, {surnames[1]}" if lang == "ru" else f"{surnames[0]} and {surnames[1]}"
    return (
        f"{surnames[0]}, {surnames[1]}, {surnames[2]}"
        if lang == "ru"
        else f"{surnames[0]}, {surnames[1]} and {surnames[2]}"
    )


def _format_cited_ref_author(author_str: str, year_str: str, lang: str) -> str:
    raw = author_str.strip()
    has_et_al = bool(re.search(r"\bet\s+al\.?\b|\bи\s+др\.?\b", raw, flags=re.IGNORECASE))
    people = _split_authors(raw)
    surnames = [_extract_author_surname(p) for p in people if _extract_author_surname(p)]
    if not surnames:
        return f"{raw}, {year_str}"
    if has_et_al or len(surnames) >= 4:
        label = f"{surnames[0]} и др." if lang == "ru" else f"{surnames[0]} et al."
        return f"{label}, {year_str}"
    return f"{', '.join(surnames)}, {year_str}"


def _derive_filename_topic(entry: dict[str, Any]) -> str:
    explicit = entry.get("filename_topic")
    if isinstance(explicit, str) and explicit.strip():
        slug = explicit.strip()
    else:
        source_text = entry["ru_topic"] if entry["lang"] == "ru" else entry["title"]
        if entry["title_verified"] is False and entry["lang"] == "en":
            source_text = entry["ru_topic"]
        words = re.findall(r"[A-Za-zА-Яа-яЁё0-9][A-Za-zА-Яа-яЁё0-9\-']*", source_text)
        picked = [w for w in words if w.lower() not in TITLE_STOP_FOR_SLUG][:6]
        slug = " ".join(picked) if picked else "topic"
        if entry["lang"] == "en":
            slug = slug.lower()
    slug = slug.replace("\u2014", "\u2013")
    slug = WIN_BAD_CHARS_RE.sub("", slug)
    slug = re.sub(r"\s+", " ", slug).strip(" .")
    return slug[:70].rstrip(" .")


def make_note_stem(entry: dict[str, Any]) -> str:
    short_auth = _format_short_authors(entry["author"], entry["lang"])
    topic = _derive_filename_topic(entry)
    stem = f"{short_auth} {entry['year_str']} \u2013 {topic}"
    stem = WIN_BAD_CHARS_RE.sub("", stem).replace("\u2014", "\u2013")
    return re.sub(r"\s+", " ", stem).strip(" .")


def _yaml_escape(val: str) -> str:
    return val.replace("\\", "\\\\").replace('"', '\\"')


def _derive_direction(entry: dict[str, Any]) -> str:
    explicit = entry.get("direction")
    if isinstance(explicit, str) and explicit.strip():
        return explicit.strip()
    m = re.match(r"^\s*([1-5])\b", str(entry["topic"]))
    return f"{m.group(1)}" if m else str(entry["topic"]).strip()


def validate_entries(
    raw_data: Any,
    normalize_dashes: bool = False,
) -> tuple[list[dict[str, Any]], list[str]]:
    """Строго валидирует JSON-массив кратких заметок и возвращает (normalized, errors)."""
    if not isinstance(raw_data, list) or len(raw_data) == 0:
        return [], ["[ERROR] Корневой JSON должен быть непустым массивом объектов [...]"]

    errors: list[str] = []
    out: list[dict[str, Any]] = []
    for idx, item in enumerate(raw_data):
        if not isinstance(item, dict):
            errors.append(f"[ERROR] item[{idx}]: ожидается JSON-объект")
            continue

        norm_item: dict[str, Any] = {}
        item_ok = True

        for k, v in item.items():
            if isinstance(v, str) and "\u2014" in v:
                if normalize_dashes:
                    norm_item[k] = v.replace("\u2014", "\u2013")
                else:
                    errors.append(
                        f"[ERROR] item[{idx}].{k}: обнаружено длинное тире U+2014 "
                        "(используйте '–' U+2013 или флаг --normalize-dashes)"
                    )
                    item_ok = False
            else:
                norm_item[k] = v

        for field in REQUIRED_FIELDS:
            val = norm_item.get(field)
            if val is None or (isinstance(val, str) and not val.strip()):
                errors.append(f"[ERROR] item[{idx}].{field}: обязательное поле отсутствует или пусто")
                item_ok = False

        lang = str(norm_item.get("lang", "")).strip().lower()
        if lang not in ("en", "ru"):
            errors.append(f"[ERROR] item[{idx}].lang: ожидается 'en' или 'ru', получено {lang!r}")
            item_ok = False
        norm_item["lang"] = lang

        year_raw = str(norm_item.get("year", "")).strip()
        ym = YEAR_RE.match(year_raw)
        if not ym:
            errors.append(f"[ERROR] item[{idx}].year: ожидается YYYY или YYYY[a-z], получено {year_raw!r}")
            item_ok = False
        else:
            norm_item["year_str"] = year_raw
            norm_item["year_digits"] = ym.group(1)
            norm_item["year_suffix"] = ym.group(2) or ""

        tv = norm_item.get("title_verified", True)
        if not isinstance(tv, bool):
            errors.append(f"[ERROR] item[{idx}].title_verified: ожидается bool (true/false)")
            item_ok = False
        norm_item["title_verified"] = tv

        tags = norm_item.get("tags", [])
        if tags is None:
            tags = []
        if not isinstance(tags, list) or not all(isinstance(t, str) and t.strip() for t in tags):
            errors.append(f"[ERROR] item[{idx}].tags: ожидается список непустых строк")
            item_ok = False
        else:
            cleaned_tags = ["literature"]
            for t in tags:
                if "\u2014" in t:
                    if normalize_dashes:
                        t = t.replace("\u2014", "\u2013")
                    else:
                        errors.append(
                            f"[ERROR] item[{idx}].tags: обнаружено длинное тире U+2014 "
                            "(используйте '–' U+2013 или флаг --normalize-dashes)"
                        )
                        item_ok = False
                        continue
                ts = t.strip()
                if ts.lower() != "literature" and ts not in cleaned_tags:
                    cleaned_tags.append(ts)
            norm_item["tags"] = cleaned_tags

        for text_field in ("abstract", "relevance", "ru_topic"):
            val = norm_item.get(text_field, "")
            if isinstance(val, str):
                hit = FORBIDDEN_PLACEHOLDER_RE.search(val)
                if hit:
                    errors.append(
                        f"[ERROR] item[{idx}].{text_field}: запрещённый маркер '{hit.group(0)}'"
                    )
                    item_ok = False

        if item_ok:
            for sfield in ("author", "title", "journal", "topic", "abstract", "relevance", "ru_topic", "cited_by"):
                norm_item[sfield] = str(norm_item[sfield]).strip()
            if not norm_item["title_verified"] and norm_item["title"] in ("", "-", "?", "[без заглавия]"):
                norm_item["title"] = (
                    "Заглавие опущено в библиографии источника"
                    if norm_item["lang"] == "ru"
                    else "Title omitted in citing bibliography"
                )
            out.append(norm_item)

    return out, errors


def render_brief_note(entry: dict[str, Any], date_str: str, stem: str) -> str:
    """Рендерит краткую заметку по шаблону templates-ru.md §2.1 или templates-en.md §2.2."""
    tags_yaml = "[" + ", ".join(entry["tags"]) + "]"
    tv_line = "title_verified: false\n" if not entry["title_verified"] else ""
    year_yaml = entry["year_str"]
    author_fmt = entry["author"]
    title_fmt = entry["title"]
    journal_fmt = entry["journal"]
    topic_fmt = _yaml_escape(entry["topic"])
    cited_by = entry["cited_by"]

    if entry["lang"] == "ru":
        return (
            "---\n"
            f"author: {author_fmt}\n"
            f"year: {year_yaml}\n"
            f'title: "{_yaml_escape(title_fmt)}"\n'
            f'journal: "{_yaml_escape(journal_fmt)}"\n'
            f"tags: {tags_yaml}\n"
            f"date: {date_str}\n"
            "status: краткая (из контекста)\n"
            "source: контекст цитирования\n"
            f'topic: "{topic_fmt}"\n'
            f"{tv_line}"
            "---\n\n"
            f"# {stem}\n\n"
            "> [!warning] Заметка составлена по контексту цитирования, не по первоисточнику.\n\n"
            f"**{author_fmt}.** {title_fmt}. *{journal_fmt}*, {year_yaml}.\n\n"
            "## Аннотация\n\n"
            f"{entry['abstract']}\n\n"
            "## Значение для проекта\n\n"
            f"{entry['relevance']}\n\n"
            "## Цитируется в\n\n"
            f"- [[{cited_by}]]\n\n"
            "## Ссылается на\n"
        )
    return (
        "---\n"
        f"author: {author_fmt}\n"
        f"year: {year_yaml}\n"
        f'title: "{_yaml_escape(title_fmt)}"\n'
        f'journal: "{_yaml_escape(journal_fmt)}"\n'
        f"tags: {tags_yaml}\n"
        f"date: {date_str}\n"
        "status: краткая (из контекста)\n"
        "source: citation context\n"
        f'topic: "{topic_fmt}"\n'
        f"{tv_line}"
        "---\n\n"
        f"# {stem}\n\n"
        "> [!warning] Note compiled from citation context, not the original source.\n\n"
        f"**{author_fmt}.** {title_fmt}. *{journal_fmt}*, {year_yaml}.\n\n"
        "## Abstract\n\n"
        f"{entry['abstract']}\n\n"
        "## Relevance to Project\n\n"
        f"{entry['relevance']}\n\n"
        "## Cited in\n\n"
        f"- [[{cited_by}]]\n\n"
        "## References\n"
    )


def find_existing_note(
    entry: dict[str, Any],
    stem: str,
    lit_dir: Path,
    vault_index: list[dict[str, Any]],
) -> dict[str, Any] | None:
    """Ищет существующую заметку по прямому имени или по (фамилия, год, суффикс, инициалы)."""
    if (lit_dir / f"{stem}.md").exists():
        for rec in vault_index:
            if rec["stem"] == stem:
                return rec
        return {"stem": stem, "rel_path": (lit_dir / f"{stem}.md").as_posix()}

    first_person = _split_authors(entry["author"])[0] if _split_authors(entry["author"]) else entry["author"]
    sur_keys = _surname_keys(normalize_author_key(_extract_author_surname(first_person)))
    init = _extract_initials_token(first_person)
    e_words = _extract_title_words(entry["title"])

    for rec in vault_index:
        if rec["year_digits"] != entry["year_digits"]:
            continue
        if not (sur_keys & _surname_keys(rec["surname_norm"])):
            continue
        if entry["year_suffix"] and rec["year_suffix"] and entry["year_suffix"] != rec["year_suffix"]:
            continue
        if init and rec["initials"] and init[0] != rec["initials"][0]:
            continue
        if entry["title_verified"] and len(e_words) >= 3 and len(rec["title_words"]) >= 3:
            if not (e_words & rec["title_words"]):
                continue
        return rec
    return None


def add_cited_in_link(note_path: Path, cited_by: str, dry_run: bool = False) -> bool:
    """Добавляет '- [[cited_by]]' в секцию Cited in / Цитируется в, если ссылки ещё нет."""
    raw = note_path.read_bytes()
    eol = "\r\n" if b"\r\n" in raw else "\n"
    text = raw.decode("utf-8-sig")
    link_token = f"[[{cited_by}]]"
    sec_re = re.compile(
        r"(^##[ \t]+(?:Cited in|Цитируется в)[ \t]*(?:\r?\n|\Z))(.*?)(?=^##[ \t]+|\Z)",
        re.MULTILINE | re.DOTALL,
    )
    m = sec_re.search(text)
    if not m:
        return False
    sec_body = m.group(2)
    if link_token in sec_body:
        return False
    stripped_body = sec_body.rstrip("\r\n")
    header = m.group(1) if m.group(1).endswith("\n") else m.group(1) + eol
    if stripped_body.strip() == "":
        new_body = f"{eol}- {link_token}{eol}{eol}"
    else:
        new_body = f"{stripped_body}{eol}- {link_token}{eol}{eol}"
    updated = text[: m.start(1)] + header + new_body + text[m.end(2) :]
    if not dry_run:
        note_path.write_bytes(updated.encode("utf-8"))
    return True


def _cited_row_sort_key(author_col: str) -> tuple[str, str, str, str]:
    ym = re.search(r"\b(1[89]\d{2}|20[0-2]\d)([a-z])?\b", author_col)
    yr_d = ym.group(1) if ym else ""
    yr_s = (ym.group(2) or "") if ym else ""
    first_chunk = re.split(r"\s+et\s+al\.?|\s+и\s+др\.?|,", author_col, maxsplit=1, flags=re.IGNORECASE)[0]
    return (normalize_author_key(first_chunk), yr_d, yr_s, author_col.lower())


def build_cited_ref_row(entry: dict[str, Any], stem: str) -> tuple[str, tuple[str, str, str, str]]:
    author_col = _format_cited_ref_author(entry["author"], entry["year_str"], entry["lang"])
    ru_topic = entry["ru_topic"].replace("|", "/").replace("\u2014", "\u2013").strip()
    if not entry["title_verified"] and not ru_topic.startswith(NO_TITLE_PREFIX):
        ru_topic = f"{NO_TITLE_PREFIX} {ru_topic}"
    direction = _derive_direction(entry).replace("|", "/")
    row = f"| {author_col} | {ru_topic} | {direction} | [[{stem}]] |"
    return row, _cited_row_sort_key(author_col)


def insert_rows_into_cited_refs(
    cited_ref_path: Path,
    new_rows: list[tuple[str, str, tuple[str, str, str, str]]],
    dry_run: bool = False,
    anchor_label: str = "Направление",
) -> tuple[int, int]:
    """Вставляет строки (stem, row, sort_key) в алфавитном порядке без пересортировки старых строк."""
    if not new_rows:
        return 0, 0
    if cited_ref_path.exists():
        raw = cited_ref_path.read_bytes()
        eol = "\r\n" if b"\r\n" in raw else "\n"
        text = raw.decode("utf-8-sig")
    else:
        eol = "\n"
        text = (
            "# Реестр цитируемых источников (краткие заметки)\n\n"
            f"| Автор, год | Тема работы | Раздел / {anchor_label} | Файл заметки |\n"
            "|---|---|---|---|\n"
        )

    lines = text.splitlines()
    sep_idx = -1
    for i, ln in enumerate(lines):
        if re.match(r"^\|\s*-{3,}\s*\|", ln):
            sep_idx = i
            break
    if sep_idx < 0:
        raise ValueError(f"В файле {cited_ref_path} не найдена строка-разделитель таблицы '|---|'")

    data_start = sep_idx + 1
    data_end = data_start
    while data_end < len(lines) and lines[data_end].lstrip().startswith("|"):
        data_end += 1

    existing_links = set()
    for ln in lines[data_start:data_end]:
        for m in re.finditer(r"\[\[([^\]|]+)", ln):
            existing_links.add(m.group(1).strip())

    inserted = 0
    skipped = 0
    for stem, row_text, new_key in new_rows:
        if stem in existing_links:
            skipped += 1
            continue
        insert_at = data_end
        for idx in range(data_start, data_end):
            parts = [p.strip() for p in lines[idx].strip().strip("|").split("|")]
            if not parts:
                continue
            cur_key = _cited_row_sort_key(parts[0])
            if cur_key > new_key:
                insert_at = idx
                break
        lines.insert(insert_at, row_text)
        data_end += 1
        existing_links.add(stem)
        inserted += 1

    if inserted > 0 and not dry_run:
        trailing = eol if (not cited_ref_path.exists() or text.endswith("\n")) else ""
        cited_ref_path.write_bytes((eol.join(lines) + trailing).encode("utf-8"))
    return inserted, skipped


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Пакетный генератор кратких заметок RU/EN и алфавитной вставки в cited-references.md.",
        epilog=JSON_EXAMPLE,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--input", default="-", help="Путь к JSON-файлу или '-' для stdin (по умолчанию: stdin)")
    parser.add_argument("--lit-dir", type=Path, default=None, help="Каталог заметок литературы vault")
    parser.add_argument("--cited-ref", type=Path, default=None, help="Путь к cited-references.md")
    parser.add_argument("--date", default=dt.date.today().isoformat(), help="Дата для YAML frontmatter (ГГГГ-ММ-ДД)")
    parser.add_argument("--dry-run", action="store_true", help="Предпросмотр без записи файлов на диск")
    parser.add_argument(
        "--update-cited-in",
        action="store_true",
        help="Для уже существующих заметок добавить обратную ссылку в '## Cited in' / '## Цитируется в'",
    )
    parser.add_argument(
        "--normalize-dashes",
        action="store_true",
        help="Заменять длинное тире U+2014 на среднее '–' U+2013 вместо ошибки валидации",
    )
    parser.add_argument("--json", action="store_true", help="Вывести машинночитаемую сводку в JSON")
    return parser.parse_args(argv)


_THIS_DIR = str(Path(__file__).resolve().parent)
if _THIS_DIR not in sys.path:
    sys.path.insert(0, _THIS_DIR)

from literature_config import find_repo_root, get_literature_paths, load_literature_config  # noqa: E402


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    default_repo_root = find_repo_root(Path(__file__).resolve().parent)
    cfg = load_literature_config(default_repo_root)
    paths = get_literature_paths(default_repo_root, cfg)
    lit_dir = args.lit_dir if args.lit_dir is not None else paths["lit_dir"]
    cited_ref = args.cited_ref if args.cited_ref is not None else paths["cited_path"]

    try:
        if args.input == "-":
            raw_text = sys.stdin.read()
        else:
            raw_text = Path(args.input).read_text(encoding="utf-8-sig")
        raw_data = json.loads(raw_text)
    except (OSError, json.JSONDecodeError) as exc:
        print(f"[ERROR] Не удалось прочитать/разобрать входной JSON: {exc}", file=sys.stderr)
        return 2

    entries, errors = validate_entries(raw_data, normalize_dashes=args.normalize_dashes)
    if errors:
        for err in errors:
            print(err, file=sys.stderr)
        return 2

    vault_index = scan_vault_notes_index(lit_dir, repo_root=default_repo_root if args.lit_dir is None else lit_dir.parent.parent.parent)

    created = 0
    skipped_dup = 0
    updated_cited_in = 0
    ref_links: list[str] = []
    rows_to_insert: list[tuple[str, str, tuple[str, str, str, str]]] = []
    warnings: list[str] = []
    actions: list[dict[str, str]] = []

    for entry in entries:
        cited_by = entry["cited_by"]
        if not (lit_dir / f"{cited_by}.md").exists():
            warnings.append(f"[WARN] Основная заметка cited_by не найдена в {lit_dir}: {cited_by}.md")

        stem = make_note_stem(entry)
        existing = find_existing_note(entry, stem, lit_dir, vault_index)
        if existing is not None:
            ex_stem = existing["stem"]
            ref_links.append(ex_stem)
            if args.update_cited_in:
                ex_path = lit_dir / f"{ex_stem}.md"
                changed = add_cited_in_link(ex_path, cited_by, dry_run=args.dry_run) if ex_path.exists() else False
                if changed:
                    updated_cited_in += 1
                    actions.append({"action": "update_cited_in", "stem": ex_stem})
                    continue
            skipped_dup += 1
            actions.append({"action": "skip_duplicate", "stem": ex_stem})
            continue

        note_path = lit_dir / f"{stem}.md"
        note_content = render_brief_note(entry, args.date, stem)
        if not args.dry_run:
            lit_dir.mkdir(parents=True, exist_ok=True)
            note_path.write_text(note_content, encoding="utf-8", newline="\n")
        created += 1
        ref_links.append(stem)
        row_text, sort_key = build_cited_ref_row(entry, stem)
        rows_to_insert.append((stem, row_text, sort_key))
        actions.append({"action": "create", "stem": stem, "row": row_text})
        # Добавляем созданную запись в текущий индекс, чтобы дубли внутри одного JSON не прошли дважды
        first_p = _split_authors(entry["author"])[0] if _split_authors(entry["author"]) else entry["author"]
        vault_index.append(
            {
                "stem": stem,
                "rel_path": note_path.as_posix(),
                "surname_norm": normalize_author_key(_extract_author_surname(first_p)),
                "initials": _extract_initials_token(first_p),
                "year_digits": entry["year_digits"],
                "year_suffix": entry["year_suffix"],
                "title_words": _extract_title_words(entry["title"]),
                "status": "краткая (из контекста)",
            }
        )

    anchor_lbl = str(cfg.get("anchor_label") or "").strip() or "Направление"
    cr_inserted, cr_skipped = insert_rows_into_cited_refs(
        cited_ref, rows_to_insert, dry_run=args.dry_run, anchor_label=anchor_lbl
    )
    unique_links = list(dict.fromkeys(ref_links))

    report = {
        "dry_run": args.dry_run,
        "created": created,
        "skipped_duplicate": skipped_dup,
        "updated_cited_in": updated_cited_in,
        "cited_ref_inserted": cr_inserted,
        "cited_ref_skipped": cr_skipped,
        "warnings": warnings,
        "actions": actions,
        "references_wikilinks": [f"- [[{lnk}]]" for lnk in unique_links],
    }

    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
    else:
        mode = "DRY-RUN" if args.dry_run else "APPLIED"
        print(
            f"[{mode}] created={created} skipped_duplicate={skipped_dup} "
            f"updated_cited_in={updated_cited_in} cited_ref_inserted={cr_inserted} cited_ref_skipped={cr_skipped}"
        )
        for w in warnings:
            print(w, file=sys.stderr)
        for a in actions:
            print(f"  - {a['action']}: [[{a['stem']}]]")
        if unique_links:
            print("\nДля секции References / Ссылается на:")
            for lnk in unique_links:
                print(f"- [[{lnk}]]")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
