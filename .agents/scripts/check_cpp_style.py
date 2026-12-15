# -*- coding: utf-8 -*-
"""Статические проверки кода C++20 по навыку cpp-style (InjectorGPN).

Проверяет либо только добавленные/изменённые строки в git diff (--diff),
чтобы не придираться к нетронутому legacy-коду, либо указанные файлы целиком.

Примеры:
    python .agents/scripts/check_cpp_style.py --diff
    python .agents/scripts/check_cpp_style.py --diff --repo .worktrees/bug-002
    python .agents/scripts/check_cpp_style.py Injector/Grids/Defines.h
    python .agents/scripts/check_cpp_style.py Injector/Solver/FullImplicit/*.hpp
"""
from __future__ import annotations

import argparse
import glob
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from typing import Iterable, List, Optional, Tuple

CPP_EXTS = {'.h', '.hpp', '.hh', '.cpp', '.cc', '.cxx'}
HEADER_EXTS = {'.h', '.hpp', '.hh'}
MAX_HEADER_LINES = 400

RE_CONST_CAST = re.compile(r'\bconst_cast\s*<')
RE_DYNAMIC_CAST = re.compile(r'\bdynamic_cast\s*<')
RE_TESTS_INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]tests/')
RE_PRAGMA_DISABLE = re.compile(r'^\s*#\s*pragma\s+warning\s*\(\s*disable\b')
RE_USING_NS = re.compile(r'\busing\s+namespace\s+([A-Za-z_][A-Za-z0-9_:]*)\s*;')
RE_C_CAST = re.compile(r'\(\s*(?:RealType|ptrdiff_t|std::ptrdiff_t|size_t|std::size_t|double|int|float)\s*\)\s*[A-Za-z0-9_(]')
RE_ULL_SIZE = re.compile(r'(?:\.\s*(?:size|rows|cols)\s*\(\s*\).*\b\d+ull\b|\b\d+ull\b.*\.\s*(?:size|rows|cols)\s*\(\s*\))')
RE_CONST_RET_OP = re.compile(r'\bconst\s+(?:[A-Za-z_][A-Za-z0-9_:<>]*)\s+operator\s*\(\s*\)')
RE_ASSERT_FALSE = re.compile(r'\bassert\s*\(\s*(?:false|0)\s*\)')
RE_ASSERT_RELEASE_RISK = re.compile(r'\bassert\s*\([^;]*(?:isnan|isinf|allFinite|dt\s*>\s*0|tau\s*>\s*0)')
RE_INCLUDE_LINE = re.compile(r'^\s*#\s*include\s*([<"][^>"]+[>"])')
RE_TEMPLATE_HEADER = re.compile(r'\btemplate\s*<([^>]+)>')
RE_TEMPLATE_ARG = re.compile(r'\b(?:typename|class)\s+([A-Za-z_][A-Za-z0-9_]*)')
RE_STRUCT_OR_CLASS = re.compile(r'\b(?:struct|class)\s+[A-Za-z_][A-Za-z0-9_]*')
RE_EM_DASH = re.compile('\u2014')


@dataclass
class Finding:
    path: str
    line: int
    level: str  # ERROR | WARN
    rule: str
    message: str

    def format(self) -> str:
        return f'{self.path}:{self.line}: [{self.level}] ({self.rule}) {self.message}'


def strip_cpp_comments(line: str, in_block_comment: bool) -> Tuple[str, bool]:
    """Удаляет однострочные и блочные комментарии C/C++ из строки."""
    out: List[str] = []
    i = 0
    n = len(line)
    in_str = False
    str_char = ''
    while i < n:
        ch = line[i]
        nxt = line[i + 1] if i + 1 < n else ''
        if in_block_comment:
            if ch == '*' and nxt == '/':
                in_block_comment = False
                i += 2
            else:
                i += 1
            continue
        if in_str:
            out.append(ch)
            if ch == '\\' and i + 1 < n:
                out.append(nxt)
                i += 2
                continue
            if ch == str_char:
                in_str = False
            i += 1
            continue
        if ch in ('"', "'"):
            in_str = True
            str_char = ch
            out.append(ch)
            i += 1
            continue
        if ch == '/' and nxt == '/':
            break
        if ch == '/' and nxt == '*':
            in_block_comment = True
            i += 2
            continue
        out.append(ch)
        i += 1
    return ''.join(out), in_block_comment


def is_cpp_file(rel_path: str) -> bool:
    ext = os.path.splitext(rel_path)[1].lower()
    return ext in CPP_EXTS


def is_header_file(rel_path: str) -> bool:
    ext = os.path.splitext(rel_path)[1].lower()
    return ext in HEADER_EXTS


def is_prod_or_core_path(rel_path: str) -> bool:
    norm = rel_path.replace('\\', '/').lstrip('./')
    return norm.startswith(('Injector/', 'LowCompressible/', 'GasProducer/', 'InjectorUser/'))


def check_line(
    rel_path: str,
    line_no: int,
    raw_line: str,
    code_line: str,
    findings: List[Finding],
) -> None:
    norm = rel_path.replace('\\', '/')
    if RE_EM_DASH.search(raw_line):
        findings.append(Finding(norm, line_no, 'ERROR', 'em-dash', 'Длинное тире U+2014 запрещено; используйте среднее тире «–» (U+2013)'))

    if not code_line.strip():
        return

    if RE_DYNAMIC_CAST.search(code_line):
        findings.append(Finding(norm, line_no, 'ERROR', 'no-dynamic-cast', 'dynamic_cast запрещён; используйте шаблоны/концепты/if constexpr'))

    if RE_CONST_CAST.search(code_line) and is_prod_or_core_path(norm):
        findings.append(Finding(norm, line_no, 'ERROR', 'no-const-cast', 'const_cast в ядре/DLL запрещён (риск UB); используйте изменяемое приватное поле + const-геттер'))

    if RE_TESTS_INCLUDE.search(code_line) and is_prod_or_core_path(norm):
        findings.append(Finding(norm, line_no, 'ERROR', 'layer-isolation', 'Ядро и продакшн-обёртки не должны включать заголовки из tests/'))

    if RE_PRAGMA_DISABLE.search(code_line):
        findings.append(Finding(norm, line_no, 'ERROR', 'no-warning-disable', 'Запрещено подавление предупреждений MSVC (#pragma warning(disable)); устраните причину'))

    if is_header_file(norm):
        m_ns = RE_USING_NS.search(code_line)
        if m_ns:
            ns_name = m_ns.group(1)
            if ns_name == 'Eigen::placeholders':
                findings.append(Finding(norm, line_no, 'WARN', 'using-ns-header', 'using namespace Eigen::placeholders в заголовке; предпочтительнее явное Eigen::last'))
            else:
                findings.append(Finding(norm, line_no, 'ERROR', 'using-ns-header', f'using namespace {ns_name} в заголовочном файле запрещён'))

    if RE_C_CAST.search(code_line):
        findings.append(Finding(norm, line_no, 'WARN', 'c-style-cast', 'C-style приведение типа; используйте литерал нужного типа или static_cast<T>(...)'))

    if RE_ULL_SIZE.search(code_line):
        findings.append(Finding(norm, line_no, 'WARN', 'signed-unsigned-index', 'Смешение Eigen::Index (.size()/.rows()/.cols()) с беззнаковым литералом *ull; используйте std::ptrdiff_t / Eigen::Index'))

    if RE_CONST_RET_OP.search(code_line):
        findings.append(Finding(norm, line_no, 'WARN', 'const-return-value', 'const на возвращаемом значении operator() блокирует move-семантику; верните значение без const'))

    if RE_ASSERT_FALSE.search(code_line):
        findings.append(Finding(norm, line_no, 'WARN', 'assert-false', 'assert(false) роняет Debug до throw; замените на информативный throw'))
    elif RE_ASSERT_RELEASE_RISK.search(code_line) and is_prod_or_core_path(norm):
        findings.append(Finding(norm, line_no, 'WARN', 'release-safety', 'Проверка NaN/Inf или dt/tau > 0 только через assert вырезается в Release; используйте исключение / allFinite()'))


def check_full_file(abs_path: str, rel_path: str) -> List[Finding]:
    findings: List[Finding] = []
    if not is_cpp_file(rel_path):
        return findings

    try:
        with open(abs_path, 'r', encoding='utf-8', errors='replace') as fh:
            lines = fh.readlines()
    except OSError as exc:
        findings.append(Finding(rel_path, 0, 'ERROR', 'io', f'Не удалось прочитать файл: {exc}'))
        return findings

    norm = rel_path.replace('\\', '/')
    if is_header_file(norm) and len(lines) > MAX_HEADER_LINES:
        findings.append(Finding(norm, 1, 'WARN', 'file-size', f'Заголовок содержит {len(lines)} строк (порог для нового кода: {MAX_HEADER_LINES}); не дописывайте сюда новые сущности'))

    in_block = False
    seen_includes = {}
    brace_depth = 0
    # Стек активных шаблонных классов: [(depth_before_open, {params})]
    tpl_class_stack: List[Tuple[int, set]] = []
    pending_tpl_params: Optional[set] = None
    awaiting_class_brace = False
    pending_class_params: Optional[set] = None

    for idx, raw in enumerate(lines, start=1):
        code, in_block = strip_cpp_comments(raw, in_block)
        check_line(norm, idx, raw, code, findings)

        m_inc = RE_INCLUDE_LINE.match(code)
        if m_inc:
            inc = m_inc.group(1)
            if inc in seen_includes:
                findings.append(Finding(norm, idx, 'WARN', 'duplicate-include', f'Повторный #include {inc} (первое включение на строке {seen_includes[inc]})'))
            else:
                seen_includes[inc] = idx

        m_tpl = RE_TEMPLATE_HEADER.search(code)
        if m_tpl:
            params = set(RE_TEMPLATE_ARG.findall(m_tpl.group(1)))
            active_params = set().union(*(p for _, p in tpl_class_stack)) if tpl_class_stack else set()
            shadowed = sorted(params & active_params)
            if shadowed:
                findings.append(Finding(norm, idx, 'WARN', 'template-shadowing', f'Затенение шаблонного параметра внешнего класса: {", ".join(shadowed)}'))
            pending_tpl_params = params
        if RE_STRUCT_OR_CLASS.search(code) and pending_tpl_params and ';' not in code:
            awaiting_class_brace = True
            pending_class_params = pending_tpl_params
            pending_tpl_params = None
        elif ';' in code and pending_tpl_params:
            pending_tpl_params = None

        for ch in code:
            if ch == '{':
                if awaiting_class_brace and pending_class_params:
                    tpl_class_stack.append((brace_depth, pending_class_params))
                    awaiting_class_brace = False
                    pending_class_params = None
                brace_depth += 1
            elif ch == '}':
                brace_depth = max(0, brace_depth - 1)
                while tpl_class_stack and brace_depth <= tpl_class_stack[-1][0]:
                    tpl_class_stack.pop()

    return findings


def parse_git_diff(repo: str, base: Optional[str]) -> List[Finding]:
    findings: List[Finding] = []
    cmd = ['git', '-C', repo, 'diff', '--unified=0', '--no-color']
    if base:
        cmd.append(base)
    else:
        cmd.append('HEAD')

    proc = subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8', errors='replace')
    if proc.returncode != 0:
        raise RuntimeError(f'git diff failed: {proc.stderr.strip()}')

    current_file: Optional[str] = None
    cur_new_line = 0
    for raw_line in proc.stdout.splitlines():
        if raw_line.startswith('+++ b/'):
            current_file = raw_line[6:].strip()
            continue
        if raw_line.startswith('+++ /dev/null'):
            current_file = None
            continue
        if raw_line.startswith('@@ '):
            m = re.search(r'\+(\d+)(?:,\d+)?', raw_line)
            if m:
                cur_new_line = int(m.group(1))
            continue
        if current_file and is_cpp_file(current_file) and raw_line.startswith('+') and not raw_line.startswith('+++'):
            added = raw_line[1:]
            code, _ = strip_cpp_comments(added, False)
            check_line(current_file, cur_new_line, added, code, findings)
            cur_new_line += 1

    # Также проверить неотслеживаемые (новые) C++ файлы в repo
    untracked_cmd = ['git', '-C', repo, 'ls-files', '--others', '--exclude-standard']
    u_proc = subprocess.run(untracked_cmd, capture_output=True, text=True, encoding='utf-8', errors='replace')
    if u_proc.returncode == 0:
        for rel in u_proc.stdout.splitlines():
            rel = rel.strip()
            if rel and is_cpp_file(rel):
                abs_p = os.path.join(repo, rel)
                findings.extend(check_full_file(abs_p, rel))

    return findings


def expand_targets(patterns: Iterable[str]) -> List[str]:
    files: List[str] = []
    for pat in patterns:
        matched = glob.glob(pat, recursive=True)
        if matched:
            files.extend(matched)
        elif os.path.isfile(pat):
            files.append(pat)
    return sorted(set(files))


def main() -> int:
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')

    parser = argparse.ArgumentParser(description='Статический контроль правил cpp-style для InjectorGPN')
    parser.add_argument('files', nargs='*', help='Пути или маски C++ файлов для полной проверки')
    parser.add_argument('--diff', action='store_true', help='Проверить только изменённые строки git diff и новые файлы')
    parser.add_argument('--repo', default='.', help='Путь к репозиторию или worktree (по умолчанию .)')
    parser.add_argument('--base', default=None, help='Базовая ревизия для --diff (по умолчанию HEAD)')
    parser.add_argument('--strict', action='store_true', help='Возвращать код 1 также при наличии [WARN]')
    args = parser.parse_args()

    findings: List[Finding] = []
    if args.diff:
        try:
            findings.extend(parse_git_diff(args.repo, args.base))
        except RuntimeError as exc:
            print(f'ERROR: {exc}', file=sys.stderr)
            return 2

    if args.files:
        for path in expand_targets(args.files):
            rel = os.path.relpath(path, args.repo)
            findings.extend(check_full_file(path, rel))

    if not args.diff and not args.files:
        parser.print_help()
        return 2

    errors = [f for f in findings if f.level == 'ERROR']
    warns = [f for f in findings if f.level == 'WARN']

    for f in findings:
        print(f.format())

    print(f'Итого cpp-style: {len(errors)} ERROR, {len(warns)} WARN.')
    if errors or (args.strict and warns):
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
