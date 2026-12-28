# -*- coding: utf-8 -*-
"""Единый загрузчик конфигурации литературы из .agents/project/passport.json.

Стандарт: Python 3 stdlib (UTF-8-sig, Windows/POSIX).
Используется всеми общими скриптами литературы (.agents/scripts/*.py).
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

GROUPING_PROFILES: dict[str, dict[str, Any]] = {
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

EXCLUDED_LIT_FILES: frozenset[str] = frozenset({"index-literature.md", "cited-references.md"})

DEFAULT_LITERATURE_POLICY: dict[str, Any] = {
    "require_bibtex": True,
    "filename_dash_policy": "en-dash",
    "check_em_dash_scope": "literature",
    "pdf_naming_rule": "author_year_manual",
    "pdf_skills_rename": False,
    "pdf_move_after_review": True,
    "literature_dir": "vault/knowledge/literature",
    "full_text_dir": "vault/knowledge/literature/full text",
    "index_file": "index-literature.md",
    "cited_refs_file": "cited-references.md",
    "bib_path": "biblio/external.bib",
    "glossary_path": "vault/knowledge/glossary.md",
    "context_map_path": "vault/00-home/карта контекста.md",
    "incoming_dir": "refs/incoming",
    "archive_dir": "refs",
    "refs_search_dirs": ["refs"],
    "submissions_dir": "Submissions",
    "own_papers_paths": [],
    "theory_dirs": ["knowledge/science"],
    "anchor_label": "",
    "anchor_labels_extra": [],
    "relevance_heading_ru": "",
    "relevance_heading_en": "",
    "leak_tokens": [],
}

DEFAULT_AREA_SPECS: tuple[tuple[str, tuple[str, ...], bool], ...] = (
    ("manuscript", (".md", ".docx"), False),
    ("Draft", (".md", ".docx"), True),
    ("Submissions", (".md", ".docx", ".tex"), True),
    ("reports", (".md", ".docx", ".tex"), True),
    ("vault/knowledge/literature", (".md",), True),
)

# Ключи, для которых пустой список является значимым явным значением.
_ALLOW_EMPTY_LIST_KEYS = frozenset(
    {"own_papers_paths", "anchor_labels_extra", "leak_tokens"}
)


def _norm_rel(value: str) -> str:
    return value.replace("\\", "/").strip("/")


def find_repo_root(start: Path | None = None) -> Path:
    """Находит корень проекта по маркерам без хрупкого `.parents[N]`."""
    curr = (start if start is not None else Path.cwd()).resolve()
    if curr.is_file():
        curr = curr.parent
    candidates = (curr, *curr.parents)
    for p in candidates:
        if (p / "vault" / "knowledge" / "literature").is_dir():
            return p
    for p in candidates:
        if (p / ".agents" / "project" / "passport.json").is_file():
            return p
    for p in candidates:
        if (p / ".git").exists() or (p / "AGENTS.md").is_file() or (p / "CLAUDE.md").is_file():
            return p
    return curr


def _read_passport(repo_root: Path) -> dict[str, Any]:
    passport_path = repo_root / ".agents" / "project" / "passport.json"
    if not passport_path.is_file():
        return {}
    try:
        data = json.loads(passport_path.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError):
        return {}
    return data if isinstance(data, dict) else {}


def load_literature_config(repo_root: Path | None = None) -> dict[str, Any]:
    """Загружает настройки литературы из `.agents/project/passport.json` с безопасными дефолтами."""
    root = repo_root.resolve() if repo_root is not None else find_repo_root()
    cfg: dict[str, Any] = {
        "literature_grouping": "thematic",
        **{
            k: (list(v) if isinstance(v, list) else v)
            for k, v in DEFAULT_LITERATURE_POLICY.items()
        },
        "citation_search_areas": [],
    }
    data = _read_passport(root)
    dp = data.get("domain_profile")
    if not isinstance(dp, dict):
        return cfg

    grp = dp.get("literature_grouping")
    if grp in GROUPING_PROFILES:
        cfg["literature_grouping"] = grp

    lp = dp.get("literature_policy")
    if isinstance(lp, dict):
        for key, default_val in DEFAULT_LITERATURE_POLICY.items():
            if key not in lp:
                continue
            val = lp[key]
            if val is None:
                continue
            if isinstance(default_val, bool):
                cfg[key] = bool(val)
            elif isinstance(default_val, list):
                if isinstance(val, list) and (val or key in _ALLOW_EMPTY_LIST_KEYS):
                    cfg[key] = [str(item) for item in val if str(item).strip()]
                elif isinstance(val, str) and val.strip():
                    cfg[key] = [val.strip()]
            else:
                sval = str(val).strip()
                if sval:
                    cfg[key] = _norm_rel(sval) if key.endswith(("_dir", "_path", "_file")) else sval

    raw_areas = dp.get("citation_search_areas")
    if isinstance(raw_areas, list):
        cfg["citation_search_areas"] = raw_areas

    return cfg


def resolve_case_insensitive_dir(repo_root: Path, rel_path: str) -> Path | None:
    """Возвращает каталог по относительному пути с регистронезависимым fallback по сегментам."""
    norm = _norm_rel(rel_path)
    if not norm:
        return None
    direct = repo_root / norm
    if direct.is_dir():
        return direct
    curr = repo_root
    for part in Path(norm).parts:
        candidate = curr / part
        if candidate.is_dir():
            curr = candidate
            continue
        if not curr.is_dir():
            return None
        target_low = part.lower()
        found: Path | None = None
        try:
            for child in curr.iterdir():
                if child.is_dir() and child.name.lower() == target_low:
                    found = child
                    break
        except OSError:
            return None
        if found is None:
            return None
        curr = found
    return curr if curr.is_dir() else None


def get_excluded_lit_files(cfg: dict[str, Any] | None = None) -> frozenset[str]:
    """Возвращает имена служебных реестров литературы (исключаются из обхода заметок)."""
    if not cfg:
        return EXCLUDED_LIT_FILES
    idx_name = Path(str(cfg.get("index_file") or "index-literature.md")).name
    cited_name = Path(str(cfg.get("cited_refs_file") or "cited-references.md")).name
    return frozenset({idx_name, cited_name})


def get_literature_paths(repo_root: Path, cfg: dict[str, Any] | None = None) -> dict[str, Path]:
    """Возвращает нормализованный словарь путей литературы для проекта."""
    root = repo_root.resolve()
    c = cfg if cfg is not None else load_literature_config(root)
    lit_rel = _norm_rel(str(c.get("literature_dir") or DEFAULT_LITERATURE_POLICY["literature_dir"]))
    ft_rel = _norm_rel(str(c.get("full_text_dir") or DEFAULT_LITERATURE_POLICY["full_text_dir"]))
    lit_dir = root / lit_rel
    full_text_dir = root / ft_rel
    index_file = str(c.get("index_file") or "index-literature.md")
    cited_file = str(c.get("cited_refs_file") or "cited-references.md")
    bib_rel = _norm_rel(str(c.get("bib_path") or DEFAULT_LITERATURE_POLICY["bib_path"]))
    glossary_rel = _norm_rel(str(c.get("glossary_path") or DEFAULT_LITERATURE_POLICY["glossary_path"]))
    context_map_rel = _norm_rel(
        str(c.get("context_map_path") or DEFAULT_LITERATURE_POLICY["context_map_path"])
    )
    incoming_rel = _norm_rel(str(c.get("incoming_dir") or DEFAULT_LITERATURE_POLICY["incoming_dir"]))
    archive_rel = _norm_rel(str(c.get("archive_dir") or DEFAULT_LITERATURE_POLICY["archive_dir"]))
    subs_rel = _norm_rel(str(c.get("submissions_dir") or DEFAULT_LITERATURE_POLICY["submissions_dir"]))

    archive_resolved = resolve_case_insensitive_dir(root, archive_rel) or (root / archive_rel)
    incoming_resolved = resolve_case_insensitive_dir(root, incoming_rel) or (root / incoming_rel)
    subs_resolved = resolve_case_insensitive_dir(root, subs_rel) or (root / subs_rel)

    return {
        "repo_root": root,
        "lit_dir": lit_dir,
        "full_text_dir": full_text_dir,
        "index_path": lit_dir / index_file,
        "cited_path": lit_dir / cited_file,
        "bib_path": root / bib_rel,
        "glossary_path": root / glossary_rel,
        "context_map_path": root / context_map_rel,
        "incoming_dir": incoming_resolved,
        "archive_dir": archive_resolved,
        "submissions_dir": subs_resolved,
    }


def get_refs_search_dirs(repo_root: Path, cfg: dict[str, Any] | None = None) -> list[Path]:
    """Возвращает существующие каталоги поиска PDF (с регистронезависимым fallback)."""
    root = repo_root.resolve()
    c = cfg if cfg is not None else load_literature_config(root)
    raw_dirs = c.get("refs_search_dirs") or [c.get("archive_dir") or "refs"]
    seen: set[Path] = set()
    result: list[Path] = []
    for rel in raw_dirs:
        found = resolve_case_insensitive_dir(root, str(rel))
        if found is not None:
            resolved = found.resolve()
            if resolved not in seen:
                seen.add(resolved)
                result.append(found)
    return result


def build_anchor_regex(cfg: dict[str, Any]) -> tuple[re.Pattern[str], str]:
    """Строит регулярное выражение и подсказку для проверки якоря направления/положения."""
    grp = str(cfg.get("literature_grouping") or "thematic")
    profile = GROUPING_PROFILES.get(grp, GROUPING_PROFILES["thematic"])
    labels: list[str] = []
    primary = str(cfg.get("anchor_label") or "").strip()
    if primary:
        labels.append(primary)
    for extra in cfg.get("anchor_labels_extra") or []:
        s = str(extra).strip()
        if s and s not in labels:
            labels.append(s)
    if not labels:
        return profile["anchor_re"], str(profile["anchor_hint"])
    escaped = "|".join(re.escape(lbl) for lbl in labels)
    pattern = re.compile(rf"(?:{escaped})\s+[\w\-]+\b")
    hint = " / ".join(f"{lbl} N" for lbl in labels)
    return pattern, hint


def get_relevance_headings(cfg: dict[str, Any]) -> tuple[str, str]:
    """Возвращает (ru_heading, en_heading) для секции значимости заметки."""
    grp = str(cfg.get("literature_grouping") or "thematic")
    profile = GROUPING_PROFILES.get(grp, GROUPING_PROFILES["thematic"])
    ru = str(cfg.get("relevance_heading_ru") or "").strip() or str(profile["rel_ru"])
    en = str(cfg.get("relevance_heading_en") or "").strip() or str(profile["rel_en"])
    return ru, en


def load_area_specs(repo_root: Path) -> tuple[tuple[str, tuple[str, ...], bool], ...]:
    """Загружает список областей поиска цитирований из passport.json либо DEFAULT_AREA_SPECS."""
    cfg = load_literature_config(repo_root)
    raw_areas = cfg.get("citation_search_areas")
    lit_rel = _norm_rel(str(cfg.get("literature_dir") or DEFAULT_LITERATURE_POLICY["literature_dir"]))
    if isinstance(raw_areas, list) and raw_areas:
        parsed: list[tuple[str, tuple[str, ...], bool]] = []
        for item in raw_areas:
            if isinstance(item, dict) and isinstance(item.get("path"), str):
                exts = tuple(str(e) for e in (item.get("exts") or [".md", ".docx", ".tex"]))
                parsed.append((_norm_rel(item["path"]), exts, bool(item.get("recursive", True))))
            elif isinstance(item, str) and item.strip():
                parsed.append((_norm_rel(item), (".md", ".docx", ".tex"), True))
        if parsed:
            return tuple(parsed)
    return tuple(
        (lit_rel, exts, rec) if path == "vault/knowledge/literature" else (path, exts, rec)
        for path, exts, rec in DEFAULT_AREA_SPECS
    )


def _run_self_test() -> int:
    import tempfile

    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        cfg_default = load_literature_config(root)
        assert cfg_default["literature_grouping"] == "thematic"
        assert cfg_default["bib_path"] == "biblio/external.bib"
        pp = root / ".agents" / "project" / "passport.json"
        pp.parent.mkdir(parents=True)
        pp.write_text(
            json.dumps(
                {
                    "domain_profile": {
                        "literature_grouping": "by-chapter",
                        "literature_policy": {
                            "require_bibtex": False,
                            "filename_dash_policy": "em-dash",
                            "anchor_label": "Положение",
                            "refs_search_dirs": ["Refs"],
                        },
                    }
                },
                ensure_ascii=False,
            ),
            encoding="utf-8",
        )
        cfg = load_literature_config(root)
        assert cfg["literature_grouping"] == "by-chapter"
        assert cfg["require_bibtex"] is False
        assert cfg["filename_dash_policy"] == "em-dash"
        rx, hint = build_anchor_regex(cfg)
        assert rx.search("Положение 2: подтверждает")
        assert hint == "Положение N"
        (root / "Refs").mkdir()
        assert len(get_refs_search_dirs(root, cfg)) == 1
    print("OK literature_config self-test passed")
    return 0


def main(argv: list[str] | None = None) -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(
        description="Загрузчик конфигурации литературы из .agents/project/passport.json."
    )
    parser.add_argument("--repo-root", type=Path, default=None, help="Корень проекта")
    parser.add_argument("--dump-json", action="store_true", help="Вывести эффективную конфигурацию JSON")
    parser.add_argument("--self-test", action="store_true", help="Встроенная самопроверка")
    args = parser.parse_args(argv)
    if args.self_test:
        return _run_self_test()
    root = args.repo_root.resolve() if args.repo_root else find_repo_root()
    cfg = load_literature_config(root)
    paths = {k: str(v) for k, v in get_literature_paths(root, cfg).items()}
    payload = {"config": cfg, "paths": paths}
    if args.dump_json or True:
        print(json.dumps(payload, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
