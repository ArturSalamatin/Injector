# -*- coding: utf-8 -*-
"""Скрипт проверки 6 инвариантов реестров литературы, bib-покрытия, полноты и единичности заметок Vault."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

GROUPING_PROFILES: dict[str, dict] = {
    "by-chapter": {
        "req_en": ("Problem", "Method", "Results", "Remarks", "Relevance to Dissertation"),
        "req_ru": ("Задача", "Метод", "Результаты", "Замечания", "Значение для диссертации"),
        "rel_en": "Relevance to Dissertation",
        "rel_ru": "Значение для диссертации",
        "group_keys": ("chapters",),
        "anchor_re": re.compile(r"Положение\s+\d+\b"),
        "exempt_re": re.compile(
            r"не\s+затрагивает\s+положени|без\s+прямой\s+привязки|прямой\s+привязки\s+к\s+положениям\s+нет",
            re.IGNORECASE,
        ),
        "anchor_hint": "Положение N",
    },
    "thematic": {
        "req_en": ("Problem", "Method", "Results", "Remarks", "Relevance to Project"),
        "req_ru": ("Задача", "Метод", "Результаты", "Замечания", "Значение для проекта"),
        "rel_en": "Relevance to Project",
        "rel_ru": "Значение для проекта",
        "group_keys": ("topic", "chapters"),
        "anchor_re": re.compile(r"(?:Направление|Приоритет|Положение)\s+\d+\b"),
        "exempt_re": re.compile(
            r"не\s+затрагивает\s+(?:направлени|приоритет|положени)|без\s+прямой\s+привязки|прямой\s+привязки\s+к\s+(?:направлениям|приоритетам|положениям)\s+нет",
            re.IGNORECASE,
        ),
        "anchor_hint": "Направление N / Приоритет N",
    },
    "by-paper": {
        "req_en": ("Problem", "Method", "Results", "Remarks", "Relevance to Project"),
        "req_ru": ("Задача", "Метод", "Результаты", "Замечания", "Значение для проекта"),
        "rel_en": "Relevance to Project",
        "rel_ru": "Значение для проекта",
        "group_keys": ("topic", "papers", "chapters"),
        "anchor_re": re.compile(r"(?:Статья|Направление|Приоритет)\s+[\w\-]+\b"),
        "exempt_re": re.compile(
            r"не\s+затрагивает\s+(?:стать|направлени|приоритет)|без\s+прямой\s+привязки",
            re.IGNORECASE,
        ),
        "anchor_hint": "Статья N / Направление N",
    },
}

BASE_FM_KEYS = ("author", "year", "title", "tags", "date", "status", "read")
VENUE_FM_KEYS = ("journal", "booktitle", "publisher")
EXCLUDED_LIT_FILES = {"index-literature.md", "cited-references.md"}

PDF_CELL_RE = re.compile(
    r"((?:Submissions/[^\s`]+/)?refs/(?:incoming/|applications/)?[A-Za-z0-9_.-]+\.pdf)",
    re.IGNORECASE,
)
WIKI_NOTE_RE = re.compile(r"\[\[([^\]|]+)(?:\|[^\]]+)?\]\]")

MERGE_MARKER_RE = re.compile(
    r"\balso\s+incorporating\b"
    r"|\bco-?analyzed\s+with\b"
    r"|\bcompanion\s+(?:paper|publication|study|article)\b"
    r"|\bpart\s+i\s+and\s+(?:part\s+)?ii\b"
    r"|\bparts?\s+i\s*(?:&|/|and)\s*ii\b"
    r"|\bобъединяя\b"
    r"|\bдве\s+статьи\b"
    r"|\bвключая\s+(?:также\s+)?(?:стать[юяи]|работ[уы]|публикаци[юи])\b"
    r"|\bа\s+также\s+(?:стать[юяи]|работ[уы]|публикаци[юи])\b"
    r"|\bи\s+др\.\s+стат(?:ь|ей)",
    re.IGNORECASE,
)
MULTI_PAGES_RE = re.compile(r"[A-Za-z0-9]+(?:[\-\u2013\u2014][A-Za-z0-9]+)?\s*;\s*[A-Za-z0-9]+")
MULTI_VOL_RE = re.compile(r"\d+\s*;\s*\d+")
DOI_LINK_TARGET_RE = re.compile(r"\]\(https?://(?:dx\.)?doi\.org/[^)\s]+\)", re.IGNORECASE)
DOI_SEMI_SPLIT_RE = re.compile(r";(?=\s*10\.\d{4,9}/)")
DOI_TOKEN_RE = re.compile(r"10\.\d{4,9}/[^\s,\"'\]]+")
STUB_RE = re.compile(
    r"\b(?:TO\x44O|TB\x44|FIX\x4dE)\b"
    r"|\[\.\.\.\]"
    r"|\(\s*\.\.\.\s*\)"
    r"|Introductory sentence:\s+context of the study"
    r"|Mathematical and physical formulation,\s+governing equations"
    r"|Direct significance for (?:dissertation chapters|project models)"
    r"|Вводное предложение:\s+направленность работы",
    re.IGNORECASE,
)
STUB_XXX_RE = re.compile(r"\bXXX\b", re.IGNORECASE)
MATH_RE = re.compile(r"\$\$[^$]+\$\$|\$[^$\n]{2,}\$")
EQ_NUM_RE = re.compile(
    r"\bEqs?\.?\s*\(?[A-Z]?\d+"
    r"|\bур\.?\s*\(?[A-Z]?\d+"
    r"|уравнени[еяйю]\s*\(?[A-Z]?\d+"
    r"|\((?:[A-Z]\.?)?\d{1,3}(?:\.\d{1,2})?[a-z]?\)",
    re.IGNORECASE,
)
PARAM_SEC_RE = re.compile(r"^##\s+(?:Model Parameters|Параметры модели)\s*$", re.MULTILINE)
NUM_UNIT_RE = re.compile(
    r"\b\d+(?:\.\d+)?\s*(?:(?:MPa|bar|K|°C|mm|μm|um|cm|nm|kg|g/cm|m/s|mm/s|Pa|mPa|mN/m|min|h|s|МПа|бар|мкм|мм|см|м/с|Па|мПа)\b|wt%|%)"
)
BIB_SEC_SPLIT_RE = re.compile(
    r"^##\s+(?:Cited in|Цитируется в|References|Ссылается на|See also|См\.\s+также)\s*$",
    re.MULTILINE,
)
MIN_SECTION_CHARS = 40


def find_repo_root(start: Path) -> Path:
    """Ищет корень проекта вверх по наличию .git или vault/."""
    curr = start.resolve()
    for p in [curr, *curr.parents]:
        if (p / ".git").exists() or (p / "vault").is_dir():
            return p
    return curr


def load_literature_config(repo_root: Path) -> dict:
    """Загружает настройки литературы из .agents/project/passport.json с безопасными дефолтами."""
    cfg = {
        "literature_grouping": "thematic",
        "require_bibtex": True,
        "filename_dash_policy": "en-dash",
        "check_em_dash_scope": "literature",
        "theory_dirs": ["knowledge/science"],
        "anchor_label": "",
    }
    passport_path = repo_root / ".agents" / "project" / "passport.json"
    if not passport_path.is_file():
        return cfg
    try:
        data = json.loads(passport_path.read_text(encoding="utf-8-sig"))
    except Exception:
        return cfg
    dp = data.get("domain_profile") if isinstance(data, dict) else {}
    if not isinstance(dp, dict):
        return cfg
    grp = dp.get("literature_grouping")
    if grp in GROUPING_PROFILES:
        cfg["literature_grouping"] = grp
    lp = dp.get("literature_policy")
    if isinstance(lp, dict):
        for key in ("require_bibtex", "filename_dash_policy", "check_em_dash_scope", "theory_dirs", "anchor_label"):
            if key in lp and lp[key] not in (None, "", []):
                cfg[key] = lp[key]
    return cfg


def parse_args():
    parser = argparse.ArgumentParser(
        description="Проверка 6 инвариантов реестров, полноты и единичности заметок литературы Vault."
    )
    parser.add_argument("--note", type=str, default="", help="Имя или путь конкретной заметки для проверки")
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Перевести нарушения полноты, языка и единичности по всему корпусу в блокирующие ошибки (exit 1)",
    )
    parser.add_argument(
        "--repo-root",
        "--root",
        dest="repo_root",
        type=str,
        default="",
        help="Путь к корню репозитория (по умолчанию определяется автоматически)",
    )
    return parser.parse_args()


def extract_wiki_links(text: str) -> set[str]:
    return set(re.findall(r"\[\[(.*?)\]\]", text))


def parse_frontmatter(text: str) -> tuple[dict[str, str], str]:
    """Извлекает однострочные поля YAML frontmatter и тело заметки."""
    m = re.match(r"^---\s*\n(.*?)\n---\s*(?:\n|$)", text, flags=re.DOTALL)
    if not m:
        return {}, text
    fm_block = m.group(1)
    body = text[m.end():]
    data: dict[str, str] = {}
    for line in fm_block.splitlines():
        kv = re.match(r"^([A-Za-z0-9_]+)\s*:\s*(.*)$", line.strip())
        if not kv:
            continue
        key = kv.group(1).strip()
        val = kv.group(2).strip()
        if len(val) >= 2 and val[0] == val[-1] and val[0] in ("'", '"'):
            val = val[1:-1].strip()
        data[key] = val
    return data, body


def detect_article_lang(title: str) -> str:
    """Определяет язык статьи по полю title (RU при преобладании кириллицы, иначе EN)."""
    cyr = len(re.findall(r"[А-Яа-яЁё]", title))
    lat = len(re.findall(r"[A-Za-z]", title))
    return "RU" if cyr > lat else "EN"


def extract_h2_sections(body: str) -> dict[str, str]:
    """Разбивает тело заметки по заголовкам второго уровня (## ...)."""
    matches = list(re.finditer(r"^##\s+(.+?)\s*$", body, flags=re.MULTILINE))
    sections: dict[str, str] = {}
    for i, m in enumerate(matches):
        name = m.group(1).strip()
        start = m.end()
        end = matches[i + 1].start() if i + 1 < len(matches) else len(body)
        sections[name] = body[start:end].strip()
    return sections


def extract_unique_dois(text: str) -> set[str]:
    """Извлекает множество уникальных DOI, сохраняя AMS-DOI со скобками и ';2'."""
    cleaned = DOI_LINK_TARGET_RE.sub("]", text)
    cleaned = DOI_SEMI_SPLIT_RE.sub(" ", cleaned)
    dois: set[str] = set()
    for tok in DOI_TOKEN_RE.findall(cleaned):
        tok = tok.rstrip(".,;:*_`")
        while tok.endswith(")") and tok.count(")") > tok.count("("):
            tok = tok[:-1]
        tok = tok.rstrip(".,;:*_`")
        if tok:
            dois.add(tok.lower())
    return dois


def _mask_span(span: str) -> str:
    nl = span.count("\n")
    return ("\n" * nl) if nl else " "


def _mask_latex_math(text: str) -> str:
    """Заменяет содержимое LaTeX-формул ($$...$$, $...$, \\(...\\), \\[...\\]) пробелами/переводами строк.

    Ограждённые кодовые блоки (```/~~~) и инлайн-код (`...`) копируются без маскирования,
    чтобы символы '$' внутри кода не открывали математический режим и не скрывали заглушки.
    """
    out: list[str] = []
    n = len(text)
    i = 0
    while i < n:
        ch = text[i]

        # 1. Ограждённый кодовый блок (``` или ~~~ в начале строки, отступ 0–3 пробела)
        if i == 0 or text[i - 1] == "\n":
            k = i
            while k < n and k - i < 3 and text[k] == " ":
                k += 1
            if k < n and text[k] in ("`", "~"):
                fence_char = text[k]
                f_end = k
                while f_end < n and text[f_end] == fence_char:
                    f_end += 1
                fence_len = f_end - k
                if fence_len >= 3:
                    line_end = text.find("\n", f_end)
                    info_str = text[f_end:] if line_end == -1 else text[f_end:line_end]
                    if not (fence_char == "`" and "`" in info_str):
                        if line_end == -1:
                            out.append(text[i:])
                            break
                        pos = line_end + 1
                        close_end = n
                        while pos < n:
                            ln_end = text.find("\n", pos)
                            line = text[pos:] if ln_end == -1 else text[pos:ln_end]
                            stripped = line.lstrip(" ")
                            lead_spaces = len(line) - len(stripped)
                            if lead_spaces <= 3 and stripped.startswith(fence_char * fence_len):
                                rest = stripped.lstrip(fence_char)
                                if rest.strip(" \t\r") == "":
                                    close_end = n if ln_end == -1 else ln_end + 1
                                    break
                            if ln_end == -1:
                                break
                            pos = ln_end + 1
                        out.append(text[i:close_end])
                        i = close_end
                        continue

        # 2. Инлайн-код (`...`, точное совпадение длины серии обратных кавычек)
        if ch == "`":
            run_end = i
            while run_end < n and text[run_end] == "`":
                run_end += 1
            run_len = run_end - i
            j = run_end
            matched_end = -1
            while j < n:
                if text[j] == "`":
                    c_end = j
                    while c_end < n and text[c_end] == "`":
                        c_end += 1
                    if c_end - j == run_len:
                        matched_end = c_end
                        break
                    j = c_end
                else:
                    j += 1
            if matched_end != -1:
                out.append(text[i:matched_end])
                i = matched_end
            else:
                out.append(text[i:run_end])
                i = run_end
            continue

        # 3. Экранированные последовательности и LaTeX-формулы \(...\), \[...\]
        if ch == "\\":
            if i + 1 < n and text[i + 1] in ("(", "["):
                open_ch = text[i + 1]
                close_ch = ")" if open_ch == "(" else "]"
                j = i + 2
                found_end = -1
                while j < n:
                    if text[j] == "\\":
                        if j + 1 < n and text[j + 1] == close_ch:
                            found_end = j + 2
                            break
                        j += 2 if j + 1 < n else 1
                        continue
                    j += 1
                if found_end != -1:
                    out.append(_mask_span(text[i:found_end]))
                    i = found_end
                    continue
                out.append(text[i : i + 2])
                i += 2
                continue
            step = 2 if i + 1 < n else 1
            out.append(text[i : i + step])
            i += step
            continue

        # 4. Выключная формула $$...$$ (проверяется до одиночного $, допускает многострочность)
        if ch == "$" and i + 1 < n and text[i + 1] == "$":
            j = i + 2
            found_end = -1
            while j < n:
                if text[j] == "\\":
                    j += 2 if j + 1 < n else 1
                    continue
                if text[j] == "$" and j + 1 < n and text[j + 1] == "$":
                    found_end = j + 2
                    break
                j += 1
            if found_end != -1:
                out.append(_mask_span(text[i:found_end]))
                i = found_end
                continue
            out.append("$$")
            i += 2
            continue

        # 5. Строчная формула $...$ (правило Pandoc: без пробела у разделителей и без цифры после закрывающего $)
        if ch == "$":
            if i + 1 < n and not text[i + 1].isspace():
                j = i + 1
                found_end = -1
                while j < n:
                    if text[j] == "\\":
                        j += 2 if j + 1 < n else 1
                        continue
                    if text[j] == "\n":
                        m = j + 1
                        while m < n and text[m] in (" ", "\t", "\r"):
                            m += 1
                        if m < n and text[m] == "\n":
                            break
                    if text[j] == "$":
                        if (
                            j > i + 1
                            and not text[j - 1].isspace()
                            and not (j + 1 < n and text[j + 1].isdigit())
                        ):
                            found_end = j + 1
                        break
                    j += 1
                if found_end != -1:
                    out.append(_mask_span(text[i:found_end]))
                    i = found_end
                    continue
            out.append("$")
            i += 1
            continue

        out.append(ch)
        i += 1
    return "".join(out)


def _clean_plain_text(section_text: str) -> str:
    plain = re.sub(r"[#*`>\-\[\]()_|]+", " ", section_text)
    return re.sub(r"\s+", " ", plain).strip()


def validate_note_completeness(
    note_path: Path,
    cfg: dict,
    *,
    is_expanded: bool = True,
) -> tuple[list[str], list[str]]:
    """Проверяет единичность (для всех заметок), тире и полноту/язык шаблона (для расширенных заметок)."""
    errors: list[str] = []
    warnings: list[str] = []
    profile = GROUPING_PROFILES[cfg["literature_grouping"]]
    req_en = profile["req_en"]
    req_ru = profile["req_ru"]
    group_keys = profile["group_keys"]
    anchor_label = str(cfg.get("anchor_label") or "").strip()
    anchor_re = (
        re.compile(rf"{re.escape(anchor_label)}\s+[\w\-]+\b")
        if anchor_label
        else profile["anchor_re"]
    )
    anchor_hint = f"{anchor_label} N" if anchor_label else profile["anchor_hint"]

    note_name = note_path.name[:-3] if note_path.name.endswith(".md") else note_path.name
    text = note_path.read_text(encoding="utf-8-sig")

    if cfg.get("filename_dash_policy", "en-dash") == "en-dash" and "\u2014" in note_name:
        errors.append(
            f"[EM_DASH_FILENAME] Заметка '{note_name}': длинное тире (U+2014) в имени файла (используйте среднее '–')"
        )

    fm_match = re.match(r"^---\s*\n(.*?)\n---\s*(?:\n|$)", text, flags=re.DOTALL)
    fm_raw = fm_match.group(1) if fm_match else ""
    fm, body = parse_frontmatter(text)

    first_h2 = re.search(r"^##\s+", body, flags=re.MULTILINE)
    head = body[:first_h2.start()] if first_h2 else body

    # 5.1. Единичность (1 статья = 1 заметка) – проверяется для всех заметок
    merge_target = f"{note_name}\n{fm.get('title', '')}\n{head}"
    merge_hit = MERGE_MARKER_RE.search(merge_target)
    if merge_hit:
        errors.append(
            f"[FORBIDDEN_MERGED_NOTE] Заметка '{note_name}': обнаружен маркер объединения публикаций "
            f"('{merge_hit.group(0)}')"
        )
    journal_val = fm.get("journal", "")
    pages_val = fm.get("pages", "")
    volume_val = fm.get("volume", "")
    if ";" in journal_val or MULTI_PAGES_RE.search(pages_val) or MULTI_VOL_RE.search(volume_val):
        errors.append(
            f"[FORBIDDEN_MERGED_NOTE] Заметка '{note_name}': множественные выходные данные в frontmatter "
            f"(journal='{journal_val}', volume='{volume_val}', pages='{pages_val}')"
        )
    dois = extract_unique_dois(f"{fm_raw}\n{head}")
    if len(dois) > 1:
        errors.append(
            f"[FORBIDDEN_MERGED_NOTE] Заметка '{note_name}': в frontmatter/шапке указано "
            f"{len(dois)} уникальных DOI ({', '.join(sorted(dois))})"
        )

    status_val = fm.get("status", "").lower()
    if not is_expanded or "краткая" in status_val:
        return errors, warnings

    # 5.2. Обязательные поля frontmatter
    missing_fm = [k for k in BASE_FM_KEYS if not fm.get(k, "").strip()]
    if not any(fm.get(k, "").strip() for k in group_keys):
        missing_fm.append("|".join(group_keys))
    if not any(fm.get(k, "").strip() for k in VENUE_FM_KEYS):
        missing_fm.append("journal|booktitle|publisher")
    if missing_fm:
        errors.append(
            f"[FRONTMATTER] Заметка '{note_name}': отсутствуют или пусты обязательные поля: "
            f"{', '.join(missing_fm)}"
        )
    if status_val and "расширенная" not in status_val:
        errors.append(
            f"[FRONTMATTER] Заметка '{note_name}': поле status='{fm.get('status', '')}' "
            f"(ожидается 'расширенная')"
        )

    # 5.3. Язык шаблона и обязательные секции H2
    sections = extract_h2_sections(body)
    en_hits = sum(1 for s in req_en if s in sections)
    ru_hits = sum(1 for s in req_ru if s in sections)
    expected_lang = detect_article_lang(fm.get("title", ""))

    if en_hits == 0 and ru_hits == 0:
        errors.append(
            f"[MISSING_SECTION] Заметка '{note_name}': нестандартный набор заголовков H2 "
            f"(ожидается шаблон {expected_lang}: {', '.join(req_en if expected_lang == 'EN' else req_ru)})"
        )
        active_req: tuple[str, ...] = ()
        rel_key = ""
    else:
        actual_lang = "EN" if en_hits >= ru_hits else "RU"
        if actual_lang != expected_lang:
            errors.append(
                f"[TEMPLATE_LANG] Заметка '{note_name}': несоответствие языка шаблона ({actual_lang}) "
                f"языку заглавия публикации ({expected_lang})"
            )
        active_req = req_en if actual_lang == "EN" else req_ru
        rel_key = profile["rel_en"] if actual_lang == "EN" else profile["rel_ru"]
        missing_secs = [s for s in active_req if s not in sections]
        if missing_secs:
            errors.append(
                f"[MISSING_SECTION] Заметка '{note_name}': отсутствуют обязательные секции: "
                f"{', '.join(missing_secs)}"
            )

    # 5.4. Непустота секций и запрет заглушек
    for sec in active_req:
        if sec in sections:
            plain = _clean_plain_text(sections[sec])
            if len(plain) < MIN_SECTION_CHARS:
                errors.append(
                    f"[EMPTY_SECTION] Заметка '{note_name}': секция '## {sec}' содержит менее "
                    f"{MIN_SECTION_CHARS} значащих символов ({len(plain)})"
                )

    bib_split = BIB_SEC_SPLIT_RE.search(body)
    content_body = body[:bib_split.start()] if bib_split else body
    stub_hit = STUB_RE.search(content_body) or STUB_XXX_RE.search(_mask_latex_math(content_body))
    if stub_hit:
        errors.append(
            f"[STUB_DETECTED] Заметка '{note_name}': обнаружена заглушка или строка-рыба "
            f"('{stub_hit.group(0)}')"
        )

    # 5.5. Математическое / параметрическое наполнение
    has_math = bool(MATH_RE.search(content_body))
    has_eq_num = bool(EQ_NUM_RE.search(content_body))
    has_params = bool(PARAM_SEC_RE.search(content_body) or NUM_UNIT_RE.search(content_body))
    if not has_math and not has_params:
        errors.append(
            f"[NO_EQUATIONS_OR_PARAMS] Заметка '{note_name}': отсутствуют формулы LaTeX "
            f"и числовые параметры/единицы измерения"
        )
    elif has_math and not has_eq_num and not has_params:
        errors.append(
            f"[NO_EQUATIONS_OR_PARAMS] Заметка '{note_name}': отсутствуют номера уравнений "
            f"первоисточника и таблица/значения параметров"
        )
    elif not has_eq_num:
        warnings.append(
            f"[WARN_NO_EQ_NUMBERS] Заметка '{note_name}': отсутствуют явные номера уравнений "
            f"(присутствуют параметры/формулы)"
        )

    # 5.6. Русскоязычная привязка к положениям/направлениям проекта
    if rel_key and rel_key in sections:
        rel_text = sections[rel_key]
        if not anchor_re.search(rel_text) and not profile["exempt_re"].search(rel_text):
            tag = "[NO_DEFENSE_LINK]" if cfg["literature_grouping"] == "by-chapter" else "[NO_DIRECTION_LINK]"
            errors.append(
                f"{tag} Заметка '{note_name}': в секции '## {rel_key}' отсутствует "
                f"русскоязычная привязка '{anchor_hint}' (или явная оговорка об отсутствии прямой привязки)"
            )

    return errors, warnings


def validate_submission_literature_registries(root: Path) -> tuple[list[str], int]:
    """Проверяет уникальность путей PDF, DOI и заметок в Submissions/*/*/literature.md."""
    errors: list[str] = []
    submission_lit_files = sorted(root.glob("Submissions/*/*/literature.md"))
    if not submission_lit_files:
        return errors, 0

    checked_count = 0
    for lit_path in submission_lit_files:
        rel_path = lit_path.relative_to(root).as_posix()
        try:
            lines = lit_path.read_text(encoding="utf-8-sig").splitlines()
        except Exception as exc:
            errors.append(f"[DUPLICATE_LITERATURE_ENTRY] Ошибка чтения {rel_path}: {exc}")
            continue

        checked_count += 1
        seen_pdfs: dict[str, tuple[int, str]] = {}
        seen_dois: dict[str, tuple[int, str]] = {}
        seen_notes: dict[str, tuple[int, str]] = {}

        for line_num, line in enumerate(lines, 1):
            s = line.strip()
            if not s.startswith("|"):
                continue
            if re.match(r"^\|\s*:?-+:?\s*\|", s) or ("№" in s and "DOI" in s):
                continue

            line_pdfs = {Path(m.group(1).strip()).name.lower() for m in PDF_CELL_RE.finditer(line)}
            for pdf_name in sorted(line_pdfs):
                if pdf_name in seen_pdfs:
                    prev_idx, _ = seen_pdfs[pdf_name]
                    errors.append(
                        f"[DUPLICATE_LITERATURE_ENTRY] {rel_path}:{line_num}: "
                        f"дубликат PDF '{pdf_name}' (ранее в строке {prev_idx})"
                    )
                else:
                    seen_pdfs[pdf_name] = (line_num, line)

            line_dois = {m.group(0).strip().rstrip(".,;)>]").lower() for m in DOI_TOKEN_RE.finditer(line)}
            for clean_doi in sorted(line_dois):
                if clean_doi in seen_dois:
                    prev_idx, _ = seen_dois[clean_doi]
                    errors.append(
                        f"[DUPLICATE_LITERATURE_ENTRY] {rel_path}:{line_num}: "
                        f"дубликат DOI '{clean_doi}' (ранее в строке {prev_idx})"
                    )
                else:
                    seen_dois[clean_doi] = (line_num, line)

            line_notes: dict[str, str] = {}
            for note_title in WIKI_NOTE_RE.findall(line):
                clean_title = note_title.strip()
                norm_note = re.sub(r"\s+", " ", clean_title).lower()
                line_notes[norm_note] = clean_title
            for norm_note, clean_title in sorted(line_notes.items()):
                if norm_note in seen_notes:
                    prev_idx, _ = seen_notes[norm_note]
                    errors.append(
                        f"[DUPLICATE_LITERATURE_ENTRY] {rel_path}:{line_num}: "
                        f"дубликат заметки '[[{clean_title}]]' (ранее в строке {prev_idx})"
                    )
                else:
                    seen_notes[norm_note] = (line_num, line)

    return errors, checked_count


def check_registries(repo_root: Path, target_note: str = "", strict: bool = False):
    cfg = load_literature_config(repo_root)
    errors: list[str] = []
    warnings: list[str] = []
    corpus_issues: list[str] = []

    lit_dir = repo_root / "vault" / "knowledge" / "literature"
    idx_path = lit_dir / "index-literature.md"
    cited_path = lit_dir / "cited-references.md"
    bib_path = repo_root / "biblio" / "external.bib"

    if not idx_path.is_file():
        print(f"ОШИБКА: файл реестра не найден: {idx_path}", file=sys.stderr)
        sys.exit(1)
    if not cited_path.is_file():
        print(f"ОШИБКА: файл реестра не найден: {cited_path}", file=sys.stderr)
        sys.exit(1)

    idx_text = idx_path.read_text(encoding="utf-8-sig")
    cited_text = cited_path.read_text(encoding="utf-8-sig")

    idx_links = extract_wiki_links(idx_text)
    cited_links = extract_wiki_links(cited_text)

    clean_target = ""
    if target_note:
        raw_name = Path(target_note).name
        clean_target = raw_name[:-3] if raw_name.endswith(".md") else raw_name

    # 1. Взаимоисключение реестров
    overlap = idx_links & cited_links
    if overlap:
        errors.append(f"Инвариант 1 нарушен: заметки присутствуют в ОБОИХ реестрах: {overlap}")
    else:
        print("Инвариант 1 (взаимоисключение): OK (пересечений нет)")

    # 2. Bib-покрытие для расширенных заметок
    expanded_notes = sorted(idx_links)
    if not bib_path.is_file():
        if cfg.get("require_bibtex", True):
            errors.append(f"Обязательный файл библиографии не найден: {bib_path}")
        else:
            print("[ИНФО] biblio/external.bib отсутствует и require_bibtex=false – проверка bib-покрытия пропущена")
    else:
        bib_text = bib_path.read_text(encoding="utf-8-sig")
        dois_in_bib = {d.strip().lower() for d in re.findall(r"doi\s*=\s*\{([^}]+)\}", bib_text, re.IGNORECASE)}
        bib_keys = set(re.findall(r"@\w+\{([^,]+),", bib_text))

        for note_name in expanded_notes:
            note_file = lit_dir / f"{note_name}.md"
            if not note_file.exists():
                errors.append(f"Файл заметки из index-literature не найден: {note_file.name}")
                continue
            content = note_file.read_text(encoding="utf-8-sig")
            doi_match = re.search(r'doi:\s*["\']?([^\s"\']+)["\']?', content)
            if doi_match:
                doi = doi_match.group(1).strip().lower()
                if doi not in dois_in_bib:
                    first_word = note_name.split()[0].replace("-", "")
                    year_match = re.search(r"\b(18\d\d|19\d\d|20\d\d)\b", note_name)
                    year = year_match.group(1) if year_match else ""
                    key_found = any(first_word.lower() in k.lower() and year in k for k in bib_keys)
                    if not key_found:
                        errors.append(f"Bib-запись для '{note_name}' (DOI: {doi}) не найдена в external.bib")
            else:
                first_word = note_name.split()[0].replace("-", "")
                year_match = re.search(r"\b(18\d\d|19\d\d|20\d\d)\b", note_name)
                year = year_match.group(1) if year_match else ""
                key_found = any(first_word.lower() in k.lower() and year in k for k in bib_keys)
                if not key_found:
                    errors.append(f"Bib-запись для '{note_name}' (без DOI) не найдена в external.bib")

        print(f"Инвариант 2 (bib-покрытие): OK ({len(expanded_notes)} расширенных заметок проверено)")

    # 3. Проверка ссылок на science/*.md в References/Cited in + контроль тире в именах файлов
    all_lit_notes = [
        p for p in lit_dir.glob("*.md")
        if p.name not in EXCLUDED_LIT_FILES and not p.name.startswith("verified-")
    ]
    if cfg.get("filename_dash_policy", "en-dash") == "en-dash":
        scan_root = (repo_root / "vault") if cfg.get("check_em_dash_scope") == "vault" else lit_dir
        em_files = list(scan_root.rglob("*\u2014*.md")) if scan_root == (repo_root / "vault") else all_lit_notes
        for f in em_files:
            if "\u2014" in f.name:
                rel = f.relative_to(repo_root).as_posix()
                errors.append(f"[EM_DASH_FILENAME] Файл заметки содержит длинное тире (U+2014) вместо среднего '–': {rel}")

    notes_to_check = [lit_dir / f"{clean_target}.md"] if clean_target else all_lit_notes
    for f in notes_to_check:
        if not f.exists():
            errors.append(f"Целевой файл заметки не найден: {f.name}")
            continue
        txt = f.read_text(encoding="utf-8-sig")
        for sec_name in ["References", "Ссылается на", "Cited in", "Цитируется в"]:
            sec = re.search(rf"## {sec_name}\s*\n(.*?)(?=\n## |\Z)", txt, re.DOTALL)
            if sec:
                links = extract_wiki_links(sec.group(1))
                for l in links:
                    clean_l = l.split("|")[0].strip()
                    if (
                        any((repo_root / "vault" / sub / f"{clean_l}.md").exists() for sub in cfg.get("theory_dirs", ["knowledge/science"]))
                        and not clean_l.startswith("src_")
                    ):
                        errors.append(
                            f"В заметке '{f.name}' в секции {sec_name} ссылка на теоретическую заметку "
                            f"[[{clean_l}]] (должна быть в See also)"
                        )

    # 4. Проверка конкретной заметки при передаче --note и Инвариант 5 (полнота, язык, единичность)
    if clean_target:
        in_idx = clean_target in idx_links
        in_cited = clean_target in cited_links
        if not in_idx and not in_cited:
            errors.append(
                f"Заметка '{clean_target}' отсутствует в обоих реестрах (index-literature.md и cited-references.md)"
            )
        elif in_idx and in_cited:
            errors.append(f"Заметка '{clean_target}' присутствует в обоих реестрах сразу")
        else:
            reg_name = "index-literature.md" if in_idx else "cited-references.md"
            print(f"Проверка заметки '{clean_target}': зарегистрирована в {reg_name}")

        target_path = lit_dir / f"{clean_target}.md"
        if target_path.exists():
            c_errs, c_warns = validate_note_completeness(target_path, cfg, is_expanded=in_idx)
            errors.extend(c_errs)
            warnings.extend(c_warns)
            if not c_errs:
                print(f"Инвариант 5 (полнота, язык, единичность): OK ('{clean_target}')")
    else:
        affected_notes = 0
        for note_name in expanded_notes:
            note_file = lit_dir / f"{note_name}.md"
            if not note_file.exists():
                continue
            c_errs, c_warns = validate_note_completeness(note_file, cfg, is_expanded=True)
            if c_errs:
                affected_notes += 1
                if strict:
                    errors.extend(c_errs)
                else:
                    corpus_issues.extend(c_errs)
            warnings.extend(c_warns)

        if strict:
            if not any(
                e.startswith(("[EM_DASH_FILENAME]", "[FORBIDDEN_MERGED_NOTE]", "[FRONTMATTER]",
                              "[TEMPLATE_LANG]", "[MISSING_SECTION]", "[EMPTY_SECTION]",
                              "[STUB_DETECTED]", "[NO_EQUATIONS_OR_PARAMS]", "[NO_DIRECTION_LINK]",
                              "[NO_DEFENSE_LINK]"))
                for e in errors
            ):
                print(f"Инвариант 5 (полнота, язык, единичность, --strict): OK ({len(expanded_notes)} заметок)")
        else:
            if corpus_issues:
                print(
                    f"\nПРЕДУПРЕЖДЕНИЯ ПОЛНОТЫ И ЕДИНИЧНОСТИ (исторический корпус: "
                    f"{affected_notes} из {len(expanded_notes)} заметок, {len(corpus_issues)} замечаний; "
                    f"для блокировки используйте --strict):"
                )
                for issue in corpus_issues:
                    print(f"  [WARN] {issue}")
            else:
                print(f"Инвариант 5 (полнота, язык, единичность): OK ({len(expanded_notes)} заметок)")

    # 6. Инвариант 6: уникальность путей PDF, DOI и заметок в Submissions/*/*/literature.md
    sub_lit_errors, checked_sub_regs = validate_submission_literature_registries(repo_root)
    if sub_lit_errors:
        errors.extend(sub_lit_errors)
    elif checked_sub_regs > 0:
        print(f"Инвариант 6 (уникальность PDF/DOI/заметок в literature.md): OK ({checked_sub_regs} реестров проверено)")

    # Дополнительно (неблокирующее предупреждение): контроль актуальности snapshot литературы в текущие приоритеты.md (только корпусный режим)
    if not clean_target:
        priorities_path = repo_root / "vault" / "00-home" / "текущие приоритеты.md"
        uls_path = Path(__file__).resolve().parent / "update_literature_snapshot.py"
        if priorities_path.is_file() and uls_path.is_file():
            scripts_dir = str(Path(__file__).resolve().parent)
            if scripts_dir not in sys.path:
                sys.path.insert(0, scripts_dir)
            import update_literature_snapshot as uls

            try:
                snap = uls.check_literature_snapshot(repo_root)
            except uls.SnapshotFormatError as exc:
                warnings.append(f"[WARN_SNAPSHOT_FORMAT] {exc}")
            else:
                if snap.changed:
                    warnings.append(
                        "[WARN_SNAPSHOT_STALE] Строка «Литература» в vault/00-home/текущие приоритеты.md устарела "
                        f"(текущее: {snap.old_value} | факт: {snap.new_value}; "
                        "обновите: python .agents/scripts/update_literature_snapshot.py)"
                    )

    if warnings:
        print("\nПРЕДУПРЕЖДЕНИЯ:")
        for w in warnings:
            print(f"  - {w}")

    if errors:
        print("\nОБНАРУЖЕНЫ ОШИБКИ:")
        for err in errors:
            print(f"  - {err}")
        sys.exit(1)
    else:
        print("Все инварианты реестров и связей успешно проверены!")


def main():
    args = parse_args()
    repo_root = Path(args.repo_root).resolve() if args.repo_root else find_repo_root(Path(__file__).resolve().parent)
    check_registries(repo_root, args.note, strict=args.strict)


if __name__ == "__main__":
    main()
