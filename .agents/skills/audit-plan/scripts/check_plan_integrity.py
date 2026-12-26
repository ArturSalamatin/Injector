# -*- coding: utf-8 -*-
"""Проверка целостности и уникальности структуры файлов планов vault/plans/*.md."""
from __future__ import annotations

import argparse
import re
import sys
import tempfile
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

def find_repo_root(start: Path | None = None) -> Path:
    cur = (start or Path(__file__)).resolve()
    if cur.is_file():
        cur = cur.parent
    for cand in (cur, *cur.parents):
        if (cand / ".git").exists() or ((cand / "AGENTS.md").is_file() and (cand / "vault").is_dir()):
            return cand
    return Path.cwd().resolve()


REPO_ROOT = find_repo_root()

# Конкретные нешаблонные ключи YAML frontmatter плана: исключают ложные срабатывания
# на горизонтальные разделители `---` и примеры шаблонов 00-draft.md / review в блоках кода.
CONCRETE_PLAN_FM_RE = re.compile(
    r"^(?:tags:\s*\[план,\s*[^<]"
    r"|date:\s*\d{4}-\d{2}-\d{2}\b"
    r"|issue:\s*[A-Z]+-\d+\b"
    r"|branch:\s*[a-z]+/[a-z]+-\d+/"
    r"|base:\s*[a-zA-Z0-9._/-]+\S*"
    r"|status:\s*(?:готов к реализации(?:\s*\(без аудита\))?|на аудите|заблокирован|реализован|в процессе|отменён)\b)"
)

H1_ANY_RE = re.compile(r"^#\s+")
H1_PLAN_RE = re.compile(r"^#\s+План\s+задачи\b")
START_SEC_RE = re.compile(r"^##\s+(?:\d+\.\s+)?Как\s+начать\s+работу\s+по\s+этому\s+плану\b")
STEP_RE = re.compile(r"^###\s+Шаг\s+(\d+[а-яa-z]?)\s*:")
H2_NUM_RE = re.compile(r"^##\s+([1-8])\.\s+")
FENCE_LINE_RE = re.compile(r"^([ \t]*)(`{3,}|~{3,})(.*)$")

LATEX_ESC_DOLLAR_RE = re.compile(r"\\\\|\\\$")
LATEX_COMMENT_SCAN_RE = re.compile(r"\\\\|\\%|%")
WAS_START_RE = re.compile(r"^\s*(?:\*{0,2})Было\s*(?:\([^)]*\))?:\s*\*{0,2}\s*$")
WAS_END_RE = re.compile(
    r"^(?:\s*\*{0,2}Стало\b|-\s+\*{0,2}Стало\b|#{1,4}\s|---\s*$|\*\*(?:Проверка|Подводные|Зависимости|Оценка|Что сделать|Цель|Контекст))"
)
PS_TOKEN_RE = re.compile(r"'(?:''|[^'])*'|\"(?:`.|\"\"|[^\"])*\"|#.*$")
INLINE_CODE_RE = re.compile(r"`[^`\n]+`")
WIKILINK_RE = re.compile(r"\[\[[^\]\n]+\]\]")
LIT_FILENAME_EM_DASH_RE = re.compile(r"\b(?:19|20)\d{2}\s+\u2014\s+[^|\n`\]]+\.md\b")
QUOTED_EM_DASH_RE = re.compile(r"«\s*\u2014\s*»")


def _strip_ps_strings_and_comments(line: str) -> str:
    """Удаляет строковые литералы и `#`-комментарий из строки PowerShell (лексер слева направо)."""
    return PS_TOKEN_RE.sub("", line)


def _strip_latex_comment(line: str) -> str:
    """Удаляет неэкранированный `%`-комментарий из строки LaTeX с учётом пар `\\\\`."""
    for m in LATEX_COMMENT_SCAN_RE.finditer(line):
        if m.group(0) == "%":
            return line[: m.start()]
    return line


def _strip_escaped_dollar(line: str) -> str:
    """Удаляет литерал `\\$` из строки LaTeX, не ломая `\\\\$x$`."""
    return LATEX_ESC_DOLLAR_RE.sub(lambda m: "" if m.group(0) == r"\$" else m.group(0), line)


def _strip_allowed_em_dashes(line: str) -> str:
    """Удаляет допустимые вхождения U+2014 (имена заметок `Автор Год — тема.md`, wiki-ссылки, `«—»`, inline-code)."""
    cleaned = WIKILINK_RE.sub("", line)
    cleaned = INLINE_CODE_RE.sub("", cleaned)
    cleaned = LIT_FILENAME_EM_DASH_RE.sub("", cleaned)
    cleaned = QUOTED_EM_DASH_RE.sub("", cleaned)
    return cleaned


def _find_initial_frontmatter_end(lines: list[str]) -> int:
    """Возвращает 1-based номер строки закрытия начального YAML frontmatter или -1."""
    if not lines or lines[0].strip() != "---":
        return -1
    for i in range(1, min(len(lines), 60)):
        if lines[i].strip() == "---":
            return i + 1
    return -1


def analyze_plan(path: Path, allow_legacy: bool = False) -> dict:
    """Анализирует файл плана и возвращает словарь с ошибками и метриками."""
    lines = path.read_text(encoding="utf-8-sig").splitlines()
    initial_fm_end = _find_initial_frontmatter_end(lines)

    # 1. Разбор оград кода (со стеком вложенных оград) и сбор заголовков вне оград
    h1_any_lines: list[int] = []
    h1_plan_lines: list[int] = []
    start_lines: list[int] = []
    step_ids: list[tuple[int, str]] = []
    h2_nums: list[tuple[int, str]] = []
    fence_stack: list[tuple[int, str, int, int, str]] = []
    closed_fenced_lines: set[int] = set()
    ps_and_lines: list[int] = []
    latex_odd_blocks: list[tuple[int, int]] = []
    latex_backtick_lines: list[int] = []
    em_dash_lines: list[int] = []
    latex_dollar_acc = 0
    in_was_block = False

    for idx, line in enumerate(lines, start=1):
        m_fence = FENCE_LINE_RE.match(line)
        if m_fence:
            indent = len(m_fence.group(1).expandtabs(4))
            f_seq = m_fence.group(2)
            f_char = f_seq[0]
            f_len = len(f_seq)
            f_info = m_fence.group(3).strip().lower()
            if not fence_stack:
                fence_stack.append((indent, f_char, f_len, idx, f_info))
                latex_dollar_acc = 0
                continue
            top_indent, top_char, top_len, open_idx, top_info = fence_stack[-1]
            # Любая строка ограды с info-меткой (```yaml, ```text и т.п.) внутри блока – вложенное открытие
            if f_info:
                fence_stack.append((indent, f_char, f_len, idx, f_info))
                continue
            if f_char == top_char and f_len >= top_len and (
                indent == top_indent or (indent <= top_indent and len(fence_stack) == 1)
            ):
                top_lang = top_info.split()[0] if top_info else ""
                if top_lang in ("latex", "tex") and len(fence_stack) == 1 and latex_dollar_acc % 2 != 0:
                    latex_odd_blocks.append((open_idx, idx))
                fence_stack.pop()
                if not fence_stack:
                    closed_fenced_lines.update(range(open_idx, idx + 1))
                    latex_dollar_acc = 0
                continue
            continue

        if fence_stack:
            cur_lang = fence_stack[-1][4].split()[0] if fence_stack[-1][4] else ""
            if cur_lang in ("powershell", "pwsh", "ps1"):
                if "&&" in _strip_ps_strings_and_comments(line):
                    ps_and_lines.append(idx)
            elif cur_lang in ("latex", "tex"):
                no_comment = _strip_latex_comment(line)
                if len(fence_stack) == 1:
                    no_esc = _strip_escaped_dollar(no_comment)
                    latex_dollar_acc += no_esc.replace("$$", "").count("$")
                if "`" in no_comment:
                    latex_backtick_lines.append(idx)
            elif not in_was_block and "\u2014" in _strip_allowed_em_dashes(line):
                em_dash_lines.append(idx)
            continue
        if initial_fm_end != -1 and idx <= initial_fm_end:
            continue

        if WAS_START_RE.match(line):
            in_was_block = True
        elif in_was_block and WAS_END_RE.match(line):
            in_was_block = False

        if not in_was_block and "\u2014" in _strip_allowed_em_dashes(line):
            em_dash_lines.append(idx)

        if H1_ANY_RE.match(line):
            h1_any_lines.append(idx)
        if H1_PLAN_RE.match(line):
            h1_plan_lines.append(idx)
        if START_SEC_RE.match(line):
            start_lines.append(idx)
        m_step = STEP_RE.match(line)
        if m_step:
            step_ids.append((idx, m_step.group(1)))
        m_h2 = H2_NUM_RE.match(line)
        if m_h2:
            h2_nums.append((idx, m_h2.group(1)))

    # 2. Повторный конкретный YAML frontmatter плана (игнорируем только внутри закрытых оград кода)
    extra_fm: list[tuple[int, list[str]]] = []
    scan_start = max(2, initial_fm_end + 1)
    for idx in range(scan_start, len(lines) + 1):
        if idx in closed_fenced_lines:
            continue
        if lines[idx - 1].strip() == "---":
            matched_keys: list[str] = []
            for j in range(idx, min(len(lines), idx + 15)):
                cand = lines[j]
                if cand.strip() == "---":
                    break
                if CONCRETE_PLAN_FM_RE.match(cand):
                    matched_keys.append(cand)
            if len(matched_keys) >= 2:
                extra_fm.append((idx, matched_keys))

    steps_only = [s for _, s in step_ids]
    dup_steps = sorted({s for s in steps_only if steps_only.count(s) > 1})
    h2_only = [h for _, h in h2_nums]
    dup_h2 = sorted({h for h in h2_only if h2_only.count(h) > 1})

    errors: list[str] = []
    warnings: list[str] = []
    if initial_fm_end == -1:
        errors.append("MISSING_INITIAL_FRONTMATTER: отсутствует начальный YAML frontmatter (--- ... ---)")
    for fm_line, fm_keys in extra_fm:
        errors.append(
            f"DUPLICATE_FRONTMATTER: повторный YAML frontmatter плана на строке {fm_line} ({fm_keys[0]})"
        )
    if len(h1_any_lines) > 1 or len(h1_plan_lines) > 1:
        errors.append(
            f"DUPLICATE_H1: найдено несколько заголовков H1 (строки {h1_any_lines})"
        )
    if not allow_legacy and len(h1_plan_lines) == 0:
        errors.append("MISSING_H1_PLAN: отсутствует заголовок '# План задачи <ID>: ...'")
    if len(start_lines) > 1:
        errors.append(
            f"DUPLICATE_START_SECTION: раздел '## Как начать работу по этому плану' встречается {len(start_lines)} раз(а) (строки {start_lines})"
        )
    if not allow_legacy and len(start_lines) == 0:
        errors.append("MISSING_START_SECTION: отсутствует раздел '## Как начать работу по этому плану'")
    if dup_steps:
        dup_info = {s: [ln for ln, num in step_ids if num == s] for s in dup_steps}
        errors.append(f"DUPLICATE_STEPS: дублируются номера шагов {dup_info}")
    if dup_h2:
        dup_h2_info = {h: [ln for ln, num in h2_nums if num == h] for h in dup_h2}
        errors.append(f"DUPLICATE_H2: дублируются верхнеуровневые разделы {dup_h2_info}")
    if ps_and_lines:
        errors.append(
            f"PS_BASH_AND_OPERATOR: оператор '&&' в блоке powershell (строки {ps_and_lines})"
        )
    target_bucket = warnings if allow_legacy else errors
    if latex_odd_blocks:
        target_bucket.append(
            f"LATEX_ODD_DOLLAR: нечётное число '$' в блоке latex/tex (диапазоны {latex_odd_blocks})"
        )
    if latex_backtick_lines:
        target_bucket.append(
            f"LATEX_BACKTICK: обратные кавычки в блоке latex/tex (строки {latex_backtick_lines})"
        )
    if em_dash_lines:
        target_bucket.append(
            f"EM_DASH_FOUND: длинное тире U+2014 вне исключений (строки {em_dash_lines[:10]})"
        )

    return {
        "path": str(path),
        "lines": len(lines),
        "ok": len(errors) == 0,
        "errors": errors,
        "warnings": warnings,
        "h1_count": len(h1_any_lines),
        "start_count": len(start_lines),
        "step_count": len(step_ids),
    }


def _make_clean_plan(with_fences_and_hr: bool = False) -> str:
    extra_block = ""
    if with_fences_and_hr:
        extra_block = (
            "\n---\n\n"
            "Пример вложенного блока кода как в tool-029/debt-017:\n"
            "```markdown\n"
            "---\n"
            "tags: [черновик, план, <BUG|DEBT|FEAT|VAL>, <тема>]\n"
            "date: YYYY-MM-DD\n"
            "status: черновик\n"
            "---\n"
            "   ```powershell\n"
            "   Write-Output ok\n"
            "   ```\n"
            "```\n"
        )
    return (
        "---\n"
        "tags: [план, TOOL, тест]\n"
        "date: 2026-11-28\n"
        "issue: TOOL-999\n"
        "github: 999\n"
        "branch: tool/tool-999/test-plan\n"
        "base: paper/2026/pof-stability\n"
        "chapters: []\n"
        "checklist: null\n"
        "status: готов к реализации\n"
        "---\n\n"
        "# План задачи TOOL-999: Тестовый план\n\n"
        "## 1. Текущее состояние (Baseline) и границы задачи\n\nТекст.\n"
        f"{extra_block}\n"
        "## 5. Пошаговый план реализации\n\n"
        "### Шаг 1: Первый шаг\n\nОписание.\n\n"
        "### Шаг 2: Второй шаг\n\nОписание.\n\n"
        "## Как начать работу по этому плану\n\n1. Начни с Шага 1.\n"
    )


def run_test_suite() -> int:
    """Автономные тесты детектора (8 сценариев)."""
    with tempfile.TemporaryDirectory() as tmp:
        tmp_dir = Path(tmp)

        # Тест 1: чистый современный план
        p1 = tmp_dir / "clean.md"
        p1.write_text(_make_clean_plan(), encoding="utf-8")
        r1 = analyze_plan(p1)
        assert r1["ok"] and r1["step_count"] == 2, f"Test 1 failed: {r1}"

        # Тест 2: синтетический дубль хвоста (паттерн TOOL-061)
        p2 = tmp_dir / "dup_tool061.md"
        clean_txt = _make_clean_plan()
        p2.write_text(clean_txt + "\n" + clean_txt, encoding="utf-8")
        r2 = analyze_plan(p2)
        codes2 = " | ".join(r2["errors"])
        assert not r2["ok"], f"Test 2 must fail: {r2}"
        for expected in (
            "DUPLICATE_FRONTMATTER",
            "DUPLICATE_H1",
            "DUPLICATE_START_SECTION",
            "DUPLICATE_STEPS",
            "DUPLICATE_H2",
        ):
            assert expected in codes2, f"Test 2 missing {expected}: {codes2}"

        # Тест 3: синтетический дубль со старым audit-блоком (паттерн VAL-011 / TOOL-028)
        p3 = tmp_dir / "dup_val011.md"
        old_tail = (
            "---\n"
            "tags: [план, VAL, старая-версия]\n"
            "date: 2026-11-23\n"
            "issue: VAL-011\n"
            "branch: val/val-011/old\n"
            "base: paper/2026/pof-stability\n"
            "audit:\n"
            "  round: 1\n"
            "---\n\n"
            "# План задачи VAL-011: Старый хвост\n\n"
            "## 6. Как начать работу по этому плану\n"
        )
        p3.write_text(clean_txt + "\n" + old_tail, encoding="utf-8")
        r3 = analyze_plan(p3)
        codes3 = " | ".join(r3["errors"])
        assert not r3["ok"] and "DUPLICATE_FRONTMATTER" in codes3, f"Test 3 failed: {r3}"

        # Тест 4: чистый план с горизонтальными разделителями ---, вложенными оградками и шаблоном 00-draft.md
        p4 = tmp_dir / "clean_hr_nested.md"
        p4.write_text(_make_clean_plan(with_fences_and_hr=True), encoding="utf-8")
        r4 = analyze_plan(p4)
        assert r4["ok"], f"Test 4 false positive: {r4}"

        # Тест 5: дубль только шага ### Шаг 2: без второго frontmatter
        p5 = tmp_dir / "dup_step_only.md"
        p5.write_text(clean_txt + "\n### Шаг 2: Повторный шаг\n", encoding="utf-8")
        r5 = analyze_plan(p5)
        assert not r5["ok"] and any("DUPLICATE_STEPS" in e for e in r5["errors"]), f"Test 5 failed: {r5}"

        # Тест 6: дубль только верхнеуровневого раздела ## 1.
        p6 = tmp_dir / "dup_h2_only.md"
        p6.write_text(clean_txt + "\n## 1. Повтор секции\n", encoding="utf-8")
        r6 = analyze_plan(p6)
        assert not r6["ok"] and any("DUPLICATE_H2" in e for e in r6["errors"]), f"Test 6 failed: {r6}"

        # Тест 7: конкретный YAML frontmatter внутри закрытой ограды ```yaml не даёт ложного срабатывания
        p7 = tmp_dir / "clean_yaml_in_fence.md"
        yaml_example = (
            "\n```yaml\n"
            "---\n"
            "tags: [план, BUG, тест]\n"
            "date: 2026-12-17\n"
            "issue: BUG-999\n"
            "status: готов к реализации\n"
            "---\n"
            "```\n"
        )
        p7.write_text(clean_txt + yaml_example, encoding="utf-8")
        r7 = analyze_plan(p7)
        assert r7["ok"], f"Test 7 false positive: {r7}"

        # Тест 8: вложенная ограда одинаковой длины (```markdown -> ```text) на отступе 0
        p8 = tmp_dir / "clean_same_indent_nested.md"
        nested_same = (
            "\n```markdown\n"
            "```text\n"
            "### Шаг 2: Внутри вложенного блока\n"
            "```\n"
            "### Шаг 1: Всё ещё внутри внешнего markdown-блока\n"
            "```\n"
        )
        p8.write_text(clean_txt + nested_same, encoding="utf-8")
        r8 = analyze_plan(p8)
        assert r8["ok"], f"Test 8 false positive: {r8}"

        # Тест 9: status: на аудите (валидный план и дубль frontmatter)
        p9_ok = tmp_dir / "status_audit_ok.md"
        p9_ok.write_text(clean_txt.replace("status: готов к реализации", "status: на аудите"), encoding="utf-8")
        r9_ok = analyze_plan(p9_ok)
        assert r9_ok["ok"], f"Test 9a failed: {r9_ok}"
        p9_dup = tmp_dir / "status_audit_dup.md"
        p9_dup.write_text(
            clean_txt + "\n---\nissue: TOOL-998\nstatus: на аудите\n---\n",
            encoding="utf-8",
        )
        r9_dup = analyze_plan(p9_dup)
        assert not r9_dup["ok"] and any("DUPLICATE_FRONTMATTER" in e for e in r9_dup["errors"]), f"Test 9b failed: {r9_dup}"

        # Тест 10: PS_BASH_AND_OPERATOR (&& вне строк и комментариев powershell)
        p10_bad = tmp_dir / "ps_and_bad.md"
        p10_bad.write_text(clean_txt + "\n```powershell\ngit status && git diff\n```\n", encoding="utf-8")
        r10_bad = analyze_plan(p10_bad)
        assert not r10_bad["ok"] and any("PS_BASH_AND_OPERATOR" in e for e in r10_bad["errors"]), f"Test 10a failed: {r10_bad}"
        p10_ok = tmp_dir / "ps_and_ok.md"
        p10_ok.write_text(
            clean_txt
            + "\n```powershell\nWrite-Host 'a && b' # && ignored\nif ($LASTEXITCODE -eq 0) { Write-Host \"c && d\" }\n```\n",
            encoding="utf-8",
        )
        r10_ok = analyze_plan(p10_ok)
        assert r10_ok["ok"], f"Test 10b failed: {r10_ok}"

        # Тест 11: LATEX_ODD_DOLLAR (по всему блоку, многострочная формула разрешена)
        p11_bad = tmp_dir / "latex_odd_bad.md"
        p11_bad.write_text(clean_txt + "\n```latex\nПусть $a = 1 и $b = 2$ (ошибка).\n```\n", encoding="utf-8")
        r11_bad = analyze_plan(p11_bad)
        assert not r11_bad["ok"] and any("LATEX_ODD_DOLLAR" in e for e in r11_bad["errors"]), f"Test 11a failed: {r11_bad}"
        p11_ok = tmp_dir / "latex_odd_ok.md"
        p11_ok.write_text(
            clean_txt + "\n```latex\n$a =\n b$ цена \\$5 и $$c = 1$$ % $ignored\n```\n",
            encoding="utf-8",
        )
        r11_ok = analyze_plan(p11_ok)
        assert r11_ok["ok"], f"Test 11b failed: {r11_ok}"

        # Тест 12: LATEX_BACKTICK
        p12_bad = tmp_dir / "latex_bt_bad.md"
        p12_bad.write_text(clean_txt + "\n```latex\nЗдесь `<placeholder>` лишний.\n```\n", encoding="utf-8")
        r12_bad = analyze_plan(p12_bad)
        assert not r12_bad["ok"] and any("LATEX_BACKTICK" in e for e in r12_bad["errors"]), f"Test 12a failed: {r12_bad}"
        p12_ok = tmp_dir / "latex_bt_ok.md"
        p12_ok.write_text(clean_txt + "\n```latex\n% комментарий с `tick`\n$x = 1$\n```\n", encoding="utf-8")
        r12_ok = analyze_plan(p12_ok)
        assert r12_ok["ok"], f"Test 12b failed: {r12_ok}"

        # Тест 13: EM_DASH_FOUND с допустимыми исключениями
        p13_bad = tmp_dir / "em_dash_bad.md"
        p13_bad.write_text(clean_txt + "\nТекст с длинным тире \u2014 запрещён.\n", encoding="utf-8")
        r13_bad = analyze_plan(p13_bad)
        assert not r13_bad["ok"] and any("EM_DASH_FOUND" in e for e in r13_bad["errors"]), f"Test 13a failed: {r13_bad}"
        p13_ok = tmp_dir / "em_dash_ok.md"
        p13_ok.write_text(
            clean_txt
            + "\nИмя файла Author 2020 \u2014 test.md и [[Author 2021 \u2014 обзор]] и «\u2014» и `\u2014`.\n"
            + "\nБыло:\n    Старый текст \u2014 цитата из файла.\nСтало:\n    Новый текст – норма.\n",
            encoding="utf-8",
        )
        r13_ok = analyze_plan(p13_ok)
        assert r13_ok["ok"], f"Test 13b failed: {r13_ok}"

        # Тест 14: --allow-legacy переводит style/latex предупреждения в warnings, но сохраняет PS_BASH_AND_OPERATOR ошибкой
        p14 = tmp_dir / "legacy_mixed.md"
        p14.write_text(
            clean_txt + "\nТире \u2014 старое.\n```latex\n`<x>` $unclosed\n```\n",
            encoding="utf-8",
        )
        r14_leg = analyze_plan(p14, allow_legacy=True)
        assert r14_leg["ok"] and len(r14_leg["warnings"]) == 3, f"Test 14a failed: {r14_leg}"
        r14_ps = analyze_plan(p10_bad, allow_legacy=True)
        assert not r14_ps["ok"] and any("PS_BASH_AND_OPERATOR" in e for e in r14_ps["errors"]), f"Test 14b failed: {r14_ps}"

    print("check_plan_integrity --test-suite: 14/14 PASS")
    return 0


def run_corpus(corpus_dir: Path) -> int:
    """Проверяет все планы *.md в каталоге в режиме обратной совместимости."""
    files = sorted(corpus_dir.glob("*.md"))
    if not files:
        print(f"FAIL: не найдены файлы *.md в {corpus_dir}")
        return 1
    failed = []
    warn_files = 0
    for f in files:
        res = analyze_plan(f, allow_legacy=True)
        if res["warnings"]:
            warn_files += 1
        if not res["ok"]:
            failed.append(res)
    print(f"Корпус планов ({corpus_dir}): проверено {len(files)}, ошибок {len(failed)}, с предупреждениями legacy {warn_files}")
    for item in failed:
        print(f"FAIL: {item['path']}")
        for err in item["errors"]:
            print(f"  - {err}")
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Проверка уникальности структуры и отсутствия дублирования в файлах планов."
    )
    parser.add_argument("plan_path", nargs="?", help="Путь к файлу плана *.md")
    parser.add_argument(
        "--allow-legacy",
        action="store_true",
        help="Не требовать современного заголовка '# План задачи' и секции '## Как начать работу' (запрет дублей сохраняется)",
    )
    parser.add_argument(
        "--corpus",
        nargs="?",
        const=str(REPO_ROOT / "vault" / "plans"),
        help="Проверить все файлы *.md в каталоге планов (по умолчанию vault/plans)",
    )
    parser.add_argument(
        "--test-suite",
        action="store_true",
        help="Запустить встроенный набор из 14 автономных тестов",
    )
    args = parser.parse_args()

    if args.test_suite:
        return run_test_suite()
    if args.corpus:
        return run_corpus(Path(args.corpus))
    if not args.plan_path:
        parser.print_help()
        return 2

    target = Path(args.plan_path)
    if not target.is_file():
        print(f"FAIL: файл плана не найден: {target}")
        return 1

    res = analyze_plan(target, allow_legacy=args.allow_legacy)
    if res["ok"]:
        print(
            f"PASS: {target} (lines={res['lines']}, h1={res['h1_count']}, "
            f"start={res['start_count']}, steps={res['step_count']})"
        )
        for warn in res["warnings"]:
            print(f"  WARN: {warn}")
        return 0

    print(f"FAIL: {target}")
    for err in res["errors"]:
        print(f"  - {err}")
    for warn in res["warnings"]:
        print(f"  WARN: {warn}")
    return 1


if __name__ == "__main__":
    sys.exit(main())
