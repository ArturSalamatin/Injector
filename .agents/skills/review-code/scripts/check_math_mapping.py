#!/usr/bin/env python3
# -*- coding: utf-8 -*-
r"""Скрипт сквозного аудита математического покрытия: LaTeX-метки <-> Код.

Назначение:
  Сверяет математические метки уравнений в рукописи (\label{eq:...})
  с тегами реализации в коде (// LaTeX: eq:..., /// @note eq:..., # LaTeX: eq:..., % LaTeX: eq:...).

Использование:
  python check_math_mapping.py --code <code_path> --tex <tex_path> [--strict]

Правило типографики: только среднее тире '–' (U+2013).
"""

from __future__ import annotations

import argparse
import os
import re
import sys
from pathlib import Path
from typing import Dict, List, Set, Tuple


def extract_tex_labels(tex_dir_or_file: Path) -> Dict[str, Tuple[Path, int]]:
    """Извлекает все метки уравнений из LaTeX-файлов."""
    labels: Dict[str, Tuple[Path, int]] = {}
    label_pattern = re.compile(r"\\label\{(eq:[^}]+)\}")

    if tex_dir_or_file.is_file():
        files = [tex_dir_or_file]
    else:
        files = sorted([*tex_dir_or_file.glob("**/*.tex"), *tex_dir_or_file.glob("**/*.md")])

    for fpath in files:
        try:
            with open(fpath, "r", encoding="utf-8", errors="replace") as fp:
                for line_no, line in enumerate(fp, start=1):
                    for match in label_pattern.finditer(line):
                        lbl = match.group(1).strip()
                        labels[lbl] = (fpath, line_no)
        except Exception as e:
            print(f"[WARNING] Не удалось прочитать {fpath}: {e}", file=sys.stderr)

    return labels


def extract_code_tags(code_dir_or_file: Path) -> Dict[str, List[Tuple[Path, int]]]:
    """Извлекает ссылки на математические уравнения из исходного кода (C++, Python, MATLAB)."""
    tags: Dict[str, List[Tuple[Path, int]]] = {}
    # Шаблоны тегов в комментариях C++ (//, ///, /*, *), Python (#) и MATLAB (%)
    tag_pattern = re.compile(
        r"(?:///?|/\*+|\*|#|%)\s*(?:@note\s+)?(?:LaTeX:\s*|Formula:\s*|eq:\s*)?(eq:[\w\-:]+)",
        re.IGNORECASE,
    )

    if code_dir_or_file.is_file():
        files = [code_dir_or_file]
    else:
        files = sorted(
            [
                *code_dir_or_file.glob("**/*.hpp"),
                *code_dir_or_file.glob("**/*.h"),
                *code_dir_or_file.glob("**/*.cpp"),
                *code_dir_or_file.glob("**/*.py"),
                *code_dir_or_file.glob("**/*.m"),
            ]
        )

    for fpath in files:
        try:
            with open(fpath, "r", encoding="utf-8", errors="replace") as fp:
                for line_no, line in enumerate(fp, start=1):
                    for match in tag_pattern.finditer(line):
                        tag = match.group(1).strip()
                        if tag not in tags:
                            tags[tag] = []
                        tags[tag].append((fpath, line_no))
        except Exception as e:
            print(f"[WARNING] Не удалось прочитать {fpath}: {e}", file=sys.stderr)

    return tags


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Проверка взаимного соответствия уравнений рукописи (LaTeX) и реализации в коде."
    )
    parser.add_argument("--code", type=str, required=True, help="Путь к файлу или папке с кодом (.hpp, .h, .cpp, .py, .m)")
    parser.add_argument("--tex", type=str, required=True, help="Путь к файлу или папке с текстом рукописи (.tex, .md)")
    parser.add_argument("--filter-prefix", type=str, default="", help="Префикс для фильтрации меток (например, 'eq:lin-')")
    parser.add_argument("--verbose", action="store_true", help="Подробный вывод всех связок")
    parser.add_argument("--strict", action="store_true", help="Возвращать код 1, если есть неразмеченные уравнения или висячие теги")

    args = parser.parse_args()

    code_path = Path(args.code).resolve()
    tex_path = Path(args.tex).resolve()

    if not code_path.exists():
        print(f"[ERROR] Путь к коду не существует: {code_path}", file=sys.stderr)
        return 1
    if not tex_path.exists():
        print(f"[ERROR] Путь к LaTeX не существует: {tex_path}", file=sys.stderr)
        return 1

    tex_labels = extract_tex_labels(tex_path)
    code_tags = extract_code_tags(code_path)

    if args.filter_prefix:
        tex_labels = {k: v for k, v in tex_labels.items() if k.startswith(args.filter_prefix)}

    all_tex_keys = set(tex_labels.keys())
    all_code_keys = set(code_tags.keys())

    matched = all_tex_keys & all_code_keys
    missing_in_code = all_tex_keys - all_code_keys
    orphan_in_code = all_code_keys - all_tex_keys

    print("======================================================================")
    print("Отчет аудита математического покрытия: LaTeX <-> Код")
    print("======================================================================")
    print(f"Текст рукописи: {tex_path}")
    print(f"Исходный код : {code_path}")
    print(f"Всего меток уравнений в LaTeX    : {len(all_tex_keys)}")
    print(f"Всего тегов реализации в коде     : {len(all_code_keys)}")
    print(f"Точно сопоставлено уравнений     : {len(matched)}")
    print(f"Уравнений без тегов в коде       : {len(missing_in_code)}")
    print(f"Тегов в коде без меток в тексте  : {len(orphan_in_code)}")

    coverage = (len(matched) / len(all_tex_keys) * 100.0) if all_tex_keys else 0.0
    print(f"Полнота взаимного покрытия       : {coverage:.1f}%\n")

    if matched and args.verbose:
        print("--- Сопоставленные уравнения ---")
        for k in sorted(matched):
            tex_file, tex_line = tex_labels[k]
            impls = ", ".join(f"{f.name}:{line}" for f, line in code_tags[k])
            print(f"  [OK] {k:25s} -> {tex_file.name}:{tex_line} <=> {impls}")
        print()

    if missing_in_code:
        print("--- Уравнения в LaTeX, не аннотированные в коде ---")
        for k in sorted(missing_in_code):
            tex_file, tex_line = tex_labels[k]
            print(f"  [?] {k:25s} в {tex_file.name}:{tex_line}")
        print()

    if orphan_in_code:
        print("--- Теги в коде, отсутствующие в LaTeX-исходниках ---")
        for k in sorted(orphan_in_code):
            impls = ", ".join(f"{f.name}:{line}" for f, line in code_tags[k])
            print(f"  [!] {k:25s} в коде: {impls}")
        print()

    print("======================================================================")
    if args.strict and (missing_in_code or orphan_in_code):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
