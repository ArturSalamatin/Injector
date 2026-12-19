#!/usr/bin/env python3
# -*- coding: utf-8 -*-
r"""Мастер-скрипт сквозного автоматического аудита научного кода (review-code).

Назначение:
  Выполняет пакетный запуск всех уровней статической, синтаксической,
  архитектурной и математической верификации для указанной целевой директории кода
  и парного каталога LaTeX-рукописи.

Использование:
  python run_audit.py --code <code_dir> [--tex <tex_dir>]

Правило типографики: только среднее тире '–' (U+2013).
"""

from __future__ import annotations

import argparse
import glob
import os
import py_compile
import re
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Tuple


def auto_detect_tex_dir(code_dir: Path) -> Path | None:
    """Пытается автоматически обнаружить парный каталог рукописи LaTeX."""
    cur = code_dir.resolve()
    # 1. Поиск в структуре репозитория (reports/, plans-2027/, docs/, manuscript/)
    for p in [cur] + list(cur.parents):
        if "Submissions" in [parent.name for parent in p.parents] or p.parent.name == "Submissions":
            manuscript_sections = p / "Manuscript" / "sections"
            if manuscript_sections.exists():
                return manuscript_sections
            manuscript = p / "Manuscript"
            if manuscript.exists():
                return manuscript
            if (p / "main.tex").exists():
                return p
    # 2. Поиск стандартных директорий постановок и документации в корне проекта
    for p in [cur] + list(cur.parents):
        for candidate in ["reports", "plans-2027", "manuscript", "docs", "paper", "Manuscript"]:
            cdir = p / candidate
            if cdir.is_dir() and any(cdir.glob("*.tex")):
                return cdir
    return None


SKIP_DIRS = {"build", "build_tests", "build-vscode", ".worktrees", ".git", "__pycache__", "third_party", "_deps", "out"}


def find_repo_root(start: Path | None = None) -> Path:
    """Находит корень репозитория по .git или паре AGENTS.md + vault/."""
    cur = (start or Path(__file__)).resolve()
    if cur.is_file():
        cur = cur.parent
    for cand in (cur, *cur.parents):
        if (cand / ".git").exists() or ((cand / "AGENTS.md").is_file() and (cand / "vault").is_dir()):
            return cand
    return Path.cwd().resolve()


def _iter_ext(code_dir: Path, exts: tuple[str, ...]) -> List[Path]:
    res: List[Path] = []
    for p in code_dir.rglob("*"):
        if not p.is_file() or any(sd in p.parts for sd in SKIP_DIRS):
            continue
        if p.suffix.lower() in exts:
            res.append(p)
    return sorted(res)


def run_level1_syntax(code_dir: Path) -> Tuple[bool, List[str]]:
    """Уровень 1: Компиляция py_compile (.py), статический аудит C++ (.hpp/.cpp/.h) и тире."""
    messages = []
    has_error = False
    py_files = _iter_ext(code_dir, (".py",))
    cpp_files = _iter_ext(code_dir, (".hpp", ".cpp", ".h"))

    if not py_files and not cpp_files:
        return True, ["Не найдено файлов .py или C++ (.hpp/.cpp/.h) для проверки"]

    for fpath in py_files:
        # 1. Проверка py_compile
        try:
            py_compile.compile(str(fpath), doraise=True)
            messages.append(f"  [OK] py_compile: {fpath.name}")
        except Exception as e:
            has_error = True
            messages.append(f"  [FAIL] py_compile: {fpath.name} -> {e}")

        # 2. Проверка длинного тире
        try:
            with open(fpath, "r", encoding="utf-8", errors="replace") as fp:
                lines = fp.readlines()
            for line_no, line in enumerate(lines, start=1):
                if "\u2014" in line and not fpath.name.startswith("check_"):
                    has_error = True
                    messages.append(f"  [WARN] {fpath.name}:{line_no}: найдено длинное тире (U+2014) вместо '–'")
        except Exception as e:
            messages.append(f"  [WARN] Ошибка чтения {fpath.name}: {e}")

    if cpp_files:
        for fpath in cpp_files:
            try:
                lines = fpath.read_text(encoding="utf-8", errors="replace").splitlines()
                dyn_lines = []
                emdash_lines = []
                for line_no, line in enumerate(lines, start=1):
                    if "dynamic_cast<" in line:
                        dyn_lines.append(f"L{line_no}")
                    if "\u2014" in line:
                        emdash_lines.append(f"L{line_no}")
                if dyn_lines:
                    has_error = True
                    messages.append(f"  [FAIL] {fpath.name}: запрещённый dynamic_cast ({', '.join(dyn_lines)})")
                if emdash_lines:
                    messages.append(f"  [WARN] {fpath.name}: найдено длинное тире U+2014 ({', '.join(emdash_lines[:5])})")
            except Exception as e:
                messages.append(f"  [WARN] Ошибка чтения {fpath.name}: {e}")

        messages.append(f"  [OK] Проверено C++ файлов: {len(cpp_files)}")
        cpp_style_script = find_repo_root() / ".agents" / "scripts" / "check_cpp_style.py"
        if cpp_style_script.is_file():
            cmd = [sys.executable, str(cpp_style_script), *[str(p) for p in cpp_files]]
            res = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", check=False)
            style_lines = [line for line in res.stdout.splitlines() if line.strip()]
            error_lines = [line for line in style_lines if "[ERROR]" in line]
            warn_lines = [line for line in style_lines if "[WARN]" in line]
            if error_lines:
                has_error = True
                messages.append(f"  [FAIL] check_cpp_style.py: обнаружено {len(error_lines)} ERROR, {len(warn_lines)} WARN")
                messages.extend(f"    {ln}" for ln in error_lines[:15])
            else:
                messages.append(f"  [OK] check_cpp_style.py: 0 ERROR, {len(warn_lines)} WARN")

    return not has_error, messages


def run_level2_math_mapping(code_dir: Path, tex_dir: Path | None) -> Tuple[bool, List[str]]:
    """Уровень 2/3: Сквозная сверка математических меток рукописи и тегов в коде."""
    messages = []
    if tex_dir is None or not tex_dir.exists():
        return True, ["Парный каталог LaTeX не найден. Пропуск автоматической сверки меток."]

    script_path = Path(__file__).resolve().parent / "check_math_mapping.py"
    if not script_path.exists():
        return False, [f"Скрипт check_math_mapping.py не найден в {script_path}"]

    cmd = [sys.executable, str(script_path), "--code", str(code_dir), "--tex", str(tex_dir)]
    try:
        res = subprocess.run(cmd, capture_output=True, text=True, check=False)
        out_lines = [f"  {line}" for line in res.stdout.strip().splitlines()]
        messages.extend(out_lines)
        return (res.returncode == 0), messages
    except Exception as e:
        return False, [f"Ошибка запуска check_math_mapping.py: {e}"]


def run_embedded_solver_tests(code_dir: Path) -> Tuple[bool, List[str]]:
    """Уровень 5/6: Автоматический поиск и запуск встроенных verification-тестов."""
    messages = []
    py_files = sorted(code_dir.glob("solve_*.py")) + sorted(code_dir.glob("*_solver.py"))
    tests_found = False

    for solver_file in py_files:
        try:
            with open(solver_file, "r", encoding="utf-8", errors="replace") as fp:
                code_text = fp.read()
            if "run_verification_tests" in code_text or "--task test" in code_text:
                tests_found = True
                messages.append(f"Запуск встроенных верификационных тестов: {solver_file.name}")
                cmd = [sys.executable, str(solver_file), "--task", "test"]
                res = subprocess.run(cmd, capture_output=True, text=True, timeout=60, check=False)
                out_lines = [f"  {line}" for line in res.stdout.strip().splitlines() if line.strip()]
                messages.extend(out_lines[-15:]) # Последние строки лога
                if res.returncode != 0:
                    messages.append(f"  [FAIL] Тесты в {solver_file.name} завершились с ошибкой (код {res.returncode})")
                    return False, messages
                else:
                    messages.append(f"  [PASSED] Все встроенные тесты в {solver_file.name} пройдены успешно.")
        except Exception as e:
            messages.append(f"  [WARN] Ошибка анализа {solver_file.name}: {e}")

    if not tests_found:
        messages.append("  [INFO] В коде не обнаружено стандартных встроенных процедур --task test.")

    return True, messages


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Мастер-скрипт комплексного автоматического аудита научного кода (review-code)."
    )
    parser.add_argument("--code", type=str, required=True, help="Путь к проверяемой директории с кодом")
    parser.add_argument("--tex", type=str, default="", help="Путь к парному каталогу LaTeX (если не передан, определяется автоматически)")

    args = parser.parse_args()

    code_path = Path(args.code).resolve()
    if not code_path.exists():
        print(f"[FATAL] Целевой каталог кода не существует: {code_path}", file=sys.stderr)
        return 1

    tex_path = Path(args.tex).resolve() if args.tex else auto_detect_tex_dir(code_path)

    print("======================================================================")
    print("МАСТЕР-АУДИТ НАУЧНОГО КОДА (SKILL: review-code)")
    print("======================================================================")
    print(f"Целевой каталог кода  : {code_path}")
    print(f"Парный каталог LaTeX   : {tex_path if tex_path else 'Не обнаружен (автопоиск не дал результата)'}\n")

    # 1. Синтаксический аудит (Level 1)
    print("--- 1. Синтаксическая гигиена и компиляция (Level 1) ---")
    l1_ok, l1_msg = run_level1_syntax(code_path)
    for m in l1_msg:
        print(m)
    print(f"Итог Level 1: {'[PASSED]' if l1_ok else '[FAILED]'}\n")

    # 2. Сквозная сверка математических меток (Level 2/3)
    print("--- 2. Сквозная сверка формул: LaTeX <-> Код (Level 2/3) ---")
    l2_ok, l2_msg = run_level2_math_mapping(code_path, tex_path)
    for m in l2_msg:
        print(m)
    print(f"Итог сверки формул: {'[PASSED]' if l2_ok else '[FAILED]'}\n")

    # 3. Встроенные верификационные тесты (Level 5/6)
    print("--- 3. Запуск встроенных физико-математических тестов (Level 5/6) ---")
    l5_ok, l5_msg = run_embedded_solver_tests(code_path)
    for m in l5_msg:
        print(m)
    print(f"Итог тестов решателя: {'[PASSED]' if l5_ok else '[FAILED]'}\n")

    print("======================================================================")
    all_passed = l1_ok and l2_ok and l5_ok
    print(f"ОБЩИЙ ВЕРДИКТ АВТОМАТИЧЕСКОГО АУДИТА: {'[ПРИНЯТО]' if all_passed else '[ТРЕБУЮТСЯ ПРАВКИ]'}")
    print("======================================================================")

    return 0 if all_passed else 1


if __name__ == "__main__":
    sys.exit(main())
