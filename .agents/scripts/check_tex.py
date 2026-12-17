# -*- coding: utf-8 -*-
"""Статическая проверка LaTeX-рукописи перед сборкой: парность $, скобок и
окружений, разрешимость \\ref и ссылок на литературу (\\bibitem или .bib),
пустые строки вокруг выключных формул и финальная пунктуация формул,
закомментированные фрагменты, наращения при числах, файлы рисунков и
вложение шрифтов в их PDF.

Адаптировано для проектов (поддержка общих баз biblio/author.bib и biblio/external.bib):
- поддержка общих баз biblio/author.bib и biblio/external.bib (не требовать
  цитирования всех записей общей базы в одной статье через --allow-uncited-bib);
- автоопределение структуры Submissions/<year>/<slug>/Manuscript и Draft_<id>.

    python .agents/scripts/check_tex.py <каталог или .tex файл> [флаги]

    --bilingual-bib           каждый \\bibitem встречается дважды: журнал
                              требует русский и английский списки литературы
    --allow-numeral-suffixes  не искать наращения при числах: редакция их
                              приняла (раздел «Решения редакции» в guidelines.md)
    --allow-unused-labels     не считать неиспользуемые метки критической ошибкой
    --allow-uncited-bib       не требовать, чтобы каждая запись .bib была процитирована
                              (по умолчанию включено для общих author.bib и external.bib)
    --figs-src DIR            каталог исходников рисунков, по папке на рисунок
                              (Submissions/<year>/<slug>/Figs): сверить с \\includegraphics
"""
import argparse
import pathlib
import re
import shutil
import subprocess
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ap = argparse.ArgumentParser(description="Статическая проверка LaTeX-рукописи")
ap.add_argument("tex_dir", help="каталог с корневым .tex или путь к корневому .tex (например reports/lc_formulation.tex, plans-2027)")
ap.add_argument("--bilingual-bib", action="store_true",
                help="каждый \\bibitem должен встречаться ровно дважды")
ap.add_argument("--allow-numeral-suffixes", action="store_true",
                help="не искать наращения при числах")
ap.add_argument("--allow-unused-labels", action="store_true",
                help="не считать неиспользуемые метки критической ошибкой")
ap.add_argument("--allow-uncited-bib", action="store_true",
                help="не считать непроцитированные записи .bib ошибкой")
ap.add_argument("--figs-src", metavar="DIR",
                help="каталог исходников рисунков")
args = ap.parse_args()

TARGET = pathlib.Path(args.tex_dir).resolve()
if TARGET.is_file():
    TEX = TARGET.parent
    ROOT_FILES = [TARGET.name]
elif TARGET.is_dir():
    TEX = TARGET
    ROOT_FILES = []
    for p in sorted(TEX.glob("*.tex")):
        if "highlights" in p.name or "title" in p.name:
            continue
        if "\\documentclass" in p.read_text(encoding="utf-8", errors="ignore"):
            ROOT_FILES.append(p.name)
    if not ROOT_FILES:
        raise SystemExit("в %s нет файла с \\documentclass" % TEX)
else:
    raise SystemExit("нет файла или каталога %s" % TARGET)


def collect_doc_files(root_name):
    """Собирает корневой .tex и подключённые \\input/\\include (плюс sections/*.tex)."""
    collected = [root_name]
    seen = {root_name}
    queue = [root_name]
    while queue:
        cur = queue.pop(0)
        cur_path = TEX / cur
        if not cur_path.is_file():
            continue
        cur_code = re.sub(r"(?<!\\)%.*", "", cur_path.read_text(encoding="utf-8", errors="ignore"))
        for inc in re.findall(r"\\(?:input|include)\{([^}]+)\}", cur_code):
            inc = inc.strip()
            if not inc.endswith(".tex"):
                inc += ".tex"
            if (TEX / inc).is_file() and inc not in seen:
                seen.add(inc)
                collected.append(inc)
                queue.append(inc)
    section_dir = TEX / "sections"
    if section_dir.is_dir():
        for p in sorted(section_dir.glob("*.tex")):
            rel = str(p.relative_to(TEX)).replace("\\", "/")
            if rel not in seen:
                seen.add(rel)
                collected.append(rel)
    return collected


PROBLEMS_ALL = []
MANUAL_ALL = []
TOTAL_DOCS = 0
TOTAL_FILES = 0
TOTAL_LABELS = 0
TOTAL_KEYS = 0
TOTAL_FIGS = 0


def strip_comments(s):
    return re.sub(r"(?<!\\)%.*", "", s)

# Набор по строкам исходника: номера строк нужны, чтобы правку можно было
# внести, не перечитывая файл.
MATH_ENV_NAMES = r"equation|align|gather|multline|eqnarray"
MATH_BEGIN = re.compile(r"^\s*(\\begin\{(?:%s)\*?\}|\\\[)" % MATH_ENV_NAMES)
MATH_END = re.compile(r"(\\end\{(?:%s)\*?\}|\\\])\s*$" % MATH_ENV_NAMES)
INNER_MATH_END_RE = re.compile(
    r"\\end\{(?:aligned|gathered|cases|split|array|pmatrix|bmatrix|Bmatrix|vmatrix|Vmatrix|matrix|smallmatrix)\*?\}\s*$"
)
TRAILING_MATH_CMD_RE = re.compile(
    r"(?:\\label\{[^}]*\}|\\tag\*?\{[^}]*\}|\\nonumber|\\notag|\\qquad|\\quad|\\[,;:!]|~|\\\\\*?(?:\[[^\]]*\])?)\s*$"
)
STRUCTURAL_CMD_RE = re.compile(
    r"^\\(?:end\{(?:document|itemize|enumerate)\}|begin\{(?:figure|table|itemize|enumerate)\}|"
    r"chapter\b|section\b|subsection\b|subsubsection\b|paragraph\b|item\b)"
)
LEAD_STYLE_CMD_RE = re.compile(
    r"^(?:\\noindent\b\s*|\\(?:textbf|textit|emph|textrm|text)\{|~?--+\s*)"
)
# Количественное числительное с наращением: «46-ти», «3-х». Шаблон «-х» ловит и
# порядковые («1990-х»), поэтому находки идут в ручную проверку.
SUFFIX = re.compile(r"\b\d+-(?:ти|х|и|ми)\b")


def extract_braced_text_tail(s):
    """Если строка заканчивается на \\text{...}/\\mbox{...}/\\textrm{...}, возвращает содержимое скобок."""
    if not s.endswith("}"):
        return None
    depth = 0
    open_idx = -1
    for idx in range(len(s) - 1, -1, -1):
        ch = s[idx]
        if ch == "}" and (idx == 0 or s[idx - 1] != "\\"):
            depth += 1
        elif ch == "{" and (idx == 0 or s[idx - 1] != "\\"):
            depth -= 1
            if depth == 0:
                open_idx = idx
                break
    if open_idx <= 0:
        return None
    prefix = s[:open_idx].rstrip()
    if re.search(r"\\(?:text|mbox|textrm)$", prefix):
        return s[open_idx + 1:-1]
    return None


def extract_math_end_punct(block_lines):
    """Возвращает (kind, token) для финальной пунктуации выносной формулы.
    kind in ('comma', 'period', 'terminal', 'ellipsis', 'none', 'empty')."""
    body = "\n".join(block_lines)
    body = re.sub(r"^\s*(?:\\begin\{(?:%s)\*?\}|\\\[)" % MATH_ENV_NAMES, "", body)
    body = re.sub(r"(?:\\end\{(?:%s)\*?\}|\\\])\s*$" % MATH_ENV_NAMES, "", body)
    # Заменяем невидимые разделители (\right., \bigl., \Biggr. и т.п.), чтобы '.' не считалась точкой.
    s = re.sub(r"\\(?:left|right|[Bb]igg?[lr]?)\.", "<DELIM>", body).strip()
    while s:
        s_new = TRAILING_MATH_CMD_RE.sub("", s).strip()
        s_new = INNER_MATH_END_RE.sub("", s_new).strip()
        if s_new == s:
            break
        s = s_new
    if not s:
        return "empty", ""
    if re.search(r"\\(?:l|c|v|d)?dots\s*$", s):
        return "ellipsis", "..."
    if s.endswith("<DELIM>"):
        return "none", r"\right."
    if s.endswith("}"):
        inner = extract_braced_text_tail(s)
        if inner is not None:
            inner_s = inner.strip()
            if not inner_s:
                return "none", "}"
            if inner_s.endswith("...") or re.search(r"\\(?:l|c|v|d)?dots\s*$", inner_s):
                return "ellipsis", "..."
            s_check = inner_s
        else:
            s_check = s
    else:
        s_check = s
    ch = s_check[-1]
    if ch in (",", ";"):
        return "comma", ch
    if ch == ".":
        return "period", ch
    if ch in ("!", "?", ":"):
        return "terminal", ch
    return "none", ch


def classify_next_after_math(lines, start_idx):
    """Определяет характер продолжения после выносной формулы: (kind, line_num, snippet)."""
    j = start_idx
    blank = False
    while j < len(lines):
        raw_line = lines[j]
        st = raw_line.strip()
        if not st:
            blank = True
            j += 1
            continue
        if st.startswith("%"):
            j += 1
            continue
        code = strip_comments(raw_line).strip()
        if not code:
            j += 1
            continue
        if re.match(r"^(?:\\end\{subequations\}|\\label\{[^}]*\})+$", code):
            j += 1
            continue
        break

    if j >= len(lines):
        return "structural", len(lines), "<EOF>"

    nxt_code = strip_comments(lines[j]).strip()
    if STRUCTURAL_CMD_RE.match(nxt_code):
        return "structural", j + 1, nxt_code[:50]
    if MATH_BEGIN.match(nxt_code) or nxt_code.startswith(r"\begin{subequations}"):
        return "math", j + 1, nxt_code[:50]

    # Снимаем ведущие команды оформления, чтобы добраться до первой значимой буквы текста.
    probe = nxt_code
    while True:
        probe_new = LEAD_STYLE_CMD_RE.sub("", probe).lstrip()
        if probe_new == probe:
            break
        probe = probe_new
    first_ch = probe[:1]

    if blank:
        if re.match(r"[a-zа-яё]", first_ch):
            return "lower_blank", j + 1, nxt_code[:50]
        return "new_para", j + 1, nxt_code[:50]
    if re.match(r"[A-ZА-ЯЁ]", first_ch):
        return "upper", j + 1, nxt_code[:50]
    if re.match(r"[a-zа-яё]", first_ch):
        return "lower", j + 1, nxt_code[:50]
    return "other", j + 1, nxt_code[:50]


PDFFONTS = shutil.which("pdffonts")


def fig_file(name, gpaths):
    for d in gpaths:
        for ext in ("", ".pdf", ".png", ".jpg", ".jpeg", ".eps"):
            p = (TEX / d / (name + ext)).resolve()
            if p.is_file():
                return p
    return None


def fonts_not_embedded(pdf):
    """Шрифты со значением no в столбце emb вывода pdffonts."""
    out = subprocess.run([PDFFONTS, str(pdf)], capture_output=True,
                          encoding="utf-8", errors="replace").stdout.splitlines()
    bad = []
    for ln in out[2:]:
        t = ln.split()
        if len(t) >= 6 and t[-5] == "no":
            bad.append(t[0])
    return bad


def check_document(root_name):
    """Проверяет один корневой документ и подключённые к нему файлы."""
    files = collect_doc_files(root_name)
    problems = []
    manual = []
    prefix_tag = f"[{root_name}] " if len(ROOT_FILES) > 1 else ""

    def note(f, msg):
        problems.append("%s%s: %s" % (prefix_tag, f, msg))

    def add_manual(msg):
        manual.append("%s%s" % (prefix_tag, msg))

    raw = {}
    text = {}
    for f in files:
        raw[f] = (TEX / f).read_text(encoding="utf-8").replace("\r", "")
        text[f] = strip_comments(raw[f])

    for f, s in text.items():
        if s.count("$") % 2:
            note(f, "нечётное число $ -- незакрытая формула")
        depth = 0
        for ch in re.sub(r"\\[{}$%&#_]", "", s):
            depth += (ch == "{") - (ch == "}")
            if depth < 0:
                break
        if depth:
            note(f, "несбалансированные фигурные скобки (баланс %+d)" % depth)
        for env in set(re.findall(r"\\begin\{(\w+\*?)\}", s)):
            o = len(re.findall(r"\\begin\{%s\}" % re.escape(env), s))
            c = len(re.findall(r"\\end\{%s\}" % re.escape(env), s))
            if o != c:
                note(f, "окружение %s: \\begin x%d, \\end x%d" % (env, o, c))
        for pat, what in ((r"\*\*", "жирный markdown"), (r"!\[", "картинка markdown"),
                          (r"^\|", "таблица markdown"), (r"\\eqno", "\\eqno")):
            if re.search(pat, s, re.M):
                note(f, "остался %s" % what)
        for cell in re.findall(r"^.*&.*\\\\\s*$", s, re.M):
            if cell.count("&") > 12:
                note(f, "строка таблицы с %d разделителями" % cell.count("&"))

    for f in files:
        lines = raw[f].split("\n")
        # В корневом файле преамбула -- код шаблона, комментарии в ней не проверяем.
        # Подключаемые файлы -- целиком тело документа.
        in_body = f != files[0]
        block = None
        in_math = False
        math_buf = []
        math_start = 0
        for i, line in enumerate(lines, 1):
            st = line.strip()
            if "\\begin{document}" in st:
                in_body = True
            if "\\end{document}" in st:
                in_body = False

            # Закомментированные фрагменты. Служебные строки шаблона вида
            # «%%% Сведения об авторах %%%» не трогаем.
            draft = in_body and st.startswith("%") and not st.startswith("%%%")
            if draft and block is None:
                block = [i, 0, st]
            if draft:
                block[1] += 1
            elif block is not None:
                add_manual("%s:%d: закомментированный фрагмент, строк: %d -- удалить "
                           "до отправки в редакцию | %s" % (f, block[0], block[1], block[2][:70]))
                block = None

            code_line = strip_comments(line)

            # Пустая строка начинает абзац: перед выключной формулой её быть не должно.
            if MATH_BEGIN.match(code_line) and i > 1 and not lines[i - 2].strip():
                note(f, "строка %d: пустая строка перед выключной формулой" % i)

            if in_body and not in_math and MATH_BEGIN.match(code_line):
                in_math = True
                math_start = i
                math_buf = [code_line]
            elif in_math:
                math_buf.append(code_line)

            # После формулы: \noindent, пустая строка и финальная пунктуация формулы.
            if MATH_END.search(code_line):
                j, blank = i, False
                while j < len(lines) and (not lines[j].strip() or lines[j].lstrip().startswith("%")):
                    blank = blank or not lines[j].strip()
                    j += 1
                nxt = lines[j].lstrip() if j < len(lines) else ""
                if nxt.startswith("\\noindent"):
                    note(f, "строка %d: \\noindent после выключной формулы -- убрать вместе "
                            "с пустой строкой" % (j + 1))
                elif blank and re.match(r"[а-яёa-z]", nxt):
                    note(f, "строка %d: пустая строка после формулы, а предложение "
                            "продолжается" % (j + 1))

                if in_math:
                    punct_kind, punct_tok = extract_math_end_punct(math_buf)
                    nxt_kind, nxt_ln, nxt_snip = classify_next_after_math(lines, i)
                    if punct_kind == "comma" and nxt_kind in ("upper", "new_para", "structural", "lower_blank"):
                        note(f, "строки %d–%d: знак «%s» в конце выносной формулы перед новым предложением/разрывом (%s:%d: %s)"
                             % (math_start, i, punct_tok, f, nxt_ln, nxt_snip))
                    elif punct_kind == "period" and nxt_kind in ("lower", "lower_blank"):
                        note(f, "строки %d–%d: точка в конце выносной формулы перед продолжением предложения (%s:%d: %s)"
                             % (math_start, i, f, nxt_ln, nxt_snip))
                    elif punct_kind == "none":
                        if nxt_kind in ("upper", "new_para", "structural"):
                            note(f, "строки %d–%d: отсутствует знак препинания в конце выносной формулы перед новым предложением/разрывом (%s:%d: %s)"
                                 % (math_start, i, f, nxt_ln, nxt_snip))
                        else:
                            add_manual("%s:%d–%d: в конце выносной формулы отсутствует знак препинания (перед «%s»)"
                                       % (f, math_start, i, nxt_snip))
                    in_math = False
                    math_buf = []

            if not args.allow_numeral_suffixes:
                for m in SUFFIX.finditer(strip_comments(line)):
                    add_manual("%s:%d: наращение «%s» -- количественные числительные "
                               "цифрами пишутся без наращений, порядковые («1990-х») -- норма"
                               % (f, i, m.group(0)))
        if block is not None:
            add_manual("%s:%d: закомментированный фрагмент, строк: %d | %s"
                       % (f, block[0], block[1], block[2][:70]))

    whole = "\n".join(text.values())
    labels = set(re.findall(r"\\label\{([^}]+)\}", whole))
    for ref in set(re.findall(r"\\(?:eq)?ref\{([^}]+)\}", whole)):
        if ref not in labels:
            note("ссылки", "\\ref{%s} -- нет такой метки" % ref)
    unused = labels - set(re.findall(r"\\(?:eq)?ref\{([^}]+)\}", whole))
    for lab in sorted(unused):
        if args.allow_unused_labels:
            add_manual("ссылки: метка %s объявлена, но не используется в \\ref/\\eqref" % lab)
        else:
            note("ссылки", "метка %s объявлена, но не используется" % lab)

    # Список из .bib (biblatex: \addbibresource, BibTeX: \bibliography) сверяется
    # со всеми командами цитирования: \citet, \citep, \cite и прочими.
    bibs = re.findall(r"\\addbibresource(?:\[[^\]]*\])?\{([^}]+)\}", whole)
    for group in re.findall(r"\\bibliography\{([^}]+)\}", whole):
        bibs += [b.strip() if b.strip().endswith(".bib") else b.strip() + ".bib"
                 for b in group.split(",")]

    shared_bib_detected = False
    if bibs:
        keys = set()
        for b in bibs:
            p = (TEX / b).resolve()
            if not p.is_file():
                note("литература", "нет файла %s" % b)
                continue
            if p.name in ("author.bib", "external.bib"):
                shared_bib_detected = True
            bib_text = strip_comments(p.read_text(encoding="utf-8", errors="replace"))
            keys.update(re.findall(r"@(?!string|preamble|comment)\w+\s*\{\s*([^,\s]+)\s*,", bib_text, re.I))
        cited = set()
        for group in re.findall(r"\\[a-zA-Z]*cite[a-zA-Z]*\*?(?:\[[^\]]*\])*\{([^}]+)\}", whole):
            cited.update(k.strip() for k in group.split(","))
        for k in sorted(cited - keys - {"*"}):
            note("литература", "ссылка %s -- нет такой записи в .bib" % k)
        # Проверка непроцитированных записей выполняется только если .bib локальный
        # и не включен флаг разрешения непроцитированных записей.
        if "*" not in cited and not args.allow_uncited_bib and not shared_bib_detected:
            for k in sorted(keys - cited):
                note("литература", "запись %s в локальном .bib не процитирована" % k)
    else:
        keys = set(re.findall(r"\\bibitem\{([^}]+)\}", whole))
        cited = set()
        for group in re.findall(r"\\cite\{([^}]+)\}", whole):
            cited.update(k.strip() for k in group.split(","))
        for k in sorted(cited - keys):
            note("литература", "\\cite{%s} -- нет такого \\bibitem" % k)
        for k in sorted(keys - cited):
            note("литература", "\\bibitem{%s} не процитирован" % k)

    if args.bilingual_bib:
        # Каждый bibitem должен встречаться ровно дважды: русский и английский списки.
        counts = {}
        for k in re.findall(r"\\bibitem\{([^}]+)\}", whole):
            counts[k] = counts.get(k, 0) + 1
        for k, n in sorted(counts.items()):
            if n != 2:
                note("литература", "%s встречается %d раз(а), ожидалось 2" % (k, n))

    # Рисунки.
    gpaths = [""]
    for group in re.findall(r"\\graphicspath\{((?:\{[^{}]*\})+)\}", whole):
        gpaths += re.findall(r"\{([^{}]*)\}", group)
    figs = {}
    for f, s in text.items():
        for name in re.findall(r"\\includegraphics(?:\[[^\]]*\])?\{([^}]+)\}", s):
            figs.setdefault(name.strip(), f)

    fig_pdfs = 0
    for name, f in sorted(figs.items()):
        p = fig_file(name, gpaths)
        if p is None:
            note(f, "рисунок %s: нет файла в graphicspath" % name)
        elif p.suffix.lower() == ".pdf":
            fig_pdfs += 1
            bad = fonts_not_embedded(p) if PDFFONTS else []
            if bad:
                note("рисунки", "%s: шрифты не вложены: %s" % (p.name, ", ".join(bad)))
    if fig_pdfs and not PDFFONTS:
        add_manual("pdffonts не найден: вложение шрифтов в PDF рисунков не проверено")

    return len(files), len(labels), len(keys), len(figs), problems, manual


for root_name in ROOT_FILES:
    n_files, n_labels, n_keys, n_figs, doc_problems, doc_manual = check_document(root_name)
    TOTAL_DOCS += 1
    TOTAL_FILES += n_files
    TOTAL_LABELS += n_labels
    TOTAL_KEYS += n_keys
    TOTAL_FIGS += n_figs
    PROBLEMS_ALL.extend(doc_problems)
    MANUAL_ALL.extend(doc_manual)

print("документов: %d, проверено файлов: %d, меток: %d, источников: %d, рисунков: %d"
      % (TOTAL_DOCS, TOTAL_FILES, TOTAL_LABELS, TOTAL_KEYS, TOTAL_FIGS))
if MANUAL_ALL:
    print("\nК ПРОВЕРКЕ ВРУЧНУЮ:")
    for p in MANUAL_ALL:
        print("  -", p)
if PROBLEMS_ALL:
    print("\nПРОБЛЕМЫ:")
    for p in PROBLEMS_ALL:
        print("  -", p)
    sys.exit(1)
print("\nзамечаний нет" if not MANUAL_ALL else "\nпроблем нет, есть пункты к ручной проверке")
