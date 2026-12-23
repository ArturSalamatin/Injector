# -*- coding: utf-8 -*-
"""Проверка английского текста LaTeX-рукописи: кандидаты дефектов для
раздела A навыка review-manuscript. Канонический модуль catalog/writing/check_en.py; в проекте – .agents/scripts/check_en.py.

Находки служат поводом для ручной проверки, а не готовым приговором: пара
(1,2) не десятичная дробь, «let us», «we obtain» в выкладках допустимы
умеренно (CLAUDE.md «Первое лицо»), а связка внутри предложения иногда нужна.
Артиклей, калек и связности скрипт не видит: их находит только чтение.

    python .agents/scripts/check_en.py <каталог рукописи> [флаги]
    (Draft_<id>, submission/<журнал>/latex)

    --glossary FILE        глоссарий терминов; по умолчанию vault/knowledge/glossary.md,
                           ищется вверх от каталога рукописи
    --apa                  журнал требует APA: в тексте только \\citet и \\citep
    --abstract-words N     предел числа слов аннотации
    --keywords N           предел числа ключевых слов
    --highlight-chars N    предел знаков пункта highlights (по умолчанию 85)
    --overlap FILE[:A-B]   английский текст другой работы для сверки пятисловных
                           цепочек: .tex и .md целиком или строки A-B, .pdf
                           целиком. Флаг можно повторять

Читаются корневой .tex (тот, где есть \\documentclass), разделы, подключённые
в нём через \\input (прежние файлы sections/, исключённые из сборки, не читаются),
и *highlights*.tex. Строка запуска с флагами журнала -- в guidelines.md журнала.
Обезличивание и валюта не проверяются (решения пользователя 2026-10-22).
Предметные слова проекта дополняются в NUM_OK_BEFORE и UNITS (блок «проект»).
"""
import argparse
import bisect
import json
import pathlib
import re
import sys
from collections import Counter, defaultdict

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ap = argparse.ArgumentParser(description="Проверка английского текста LaTeX-рукописи")
ap.add_argument("tex_dir", nargs="?", help="каталог с корневым .tex, например reports")
ap.add_argument("--glossary", help="глоссарий терминов (.md с таблицами)")
ap.add_argument("--apa", action="store_true", help="в тексте только \\citet и \\citep (APA)")
ap.add_argument("--abstract-words", type=int, help="предел числа слов аннотации")
ap.add_argument("--keywords", type=int, help="предел числа ключевых слов")
ap.add_argument("--highlight-chars", type=int, default=85,
                help="предел знаков пункта highlights с пробелами")
ap.add_argument("--overlap", action="append", default=[],
                help="FILE[:A-B] -- текст другой работы для сверки цепочек")
ap.add_argument("--skip-glossary-rw", action="store_true",
                help="не проверять термины глоссария в разделе related_work / обзоре литературы (термины чужих работ)")
ap.add_argument("--scope-keywords", default="",
                help="Список ограничений модели word:описание через запятую (иначе читается из .agents/project/passport.json)")
ap.add_argument("--self-test", action="store_true",
                help="Запустить автономную проверку загрузки passport.json/scope_keywords при произвольном cwd")
args = ap.parse_args()


def _load_scope_keywords_from_dir(tex_dir, raw_flag=""):
    kws = []
    if raw_flag.strip():
        for chunk in raw_flag.split(","):
            if ":" in chunk:
                w, desc = chunk.split(":", 1)
                if w.strip():
                    kws.append((w.strip().lower(), desc.strip()))
        return kws
    for p in [tex_dir] + list(tex_dir.parents):
        pp = p / ".agents" / "project" / "passport.json"
        if pp.is_file():
            try:
                data = json.loads(pp.read_text(encoding="utf-8"))
                for item in data.get("domain_profile", {}).get("scope_keywords", []):
                    if isinstance(item, dict) and item.get("keyword"):
                        kws.append((str(item["keyword"]).strip().lower(), str(item.get("ru_desc", ""))))
            except Exception:
                pass
            break
    if kws:
        return kws
    return [
        ("axisymmetric", "осесимметричная цилиндрическая постановка"),
        ("multi-layer", "многопластовый коллектор"),
        ("weakly compressible", "слабосжимаемая жидкость (LC)"),
        ("real gas", "реальный газ (GP)"),
        ("non-isothermal", "неизотермическая постановка"),
        ("conjugate", "сопряжённая тепловая область"),
        ("inclined", "наклонная траектория скважины"),
    ]


if args.self_test:
    import os
    import tempfile
    with tempfile.TemporaryDirectory() as td:
        repo = pathlib.Path(td) / "repo"
        sub = repo / "Submissions" / "2027" / "demo" / "Manuscript"
        pp = repo / ".agents" / "project" / "passport.json"
        sub.mkdir(parents=True)
        pp.parent.mkdir(parents=True)
        pp.write_text(
            json.dumps({"domain_profile": {"scope_keywords": [{"keyword": "thin film", "ru_desc": "тонкая плёнка"}]}}),
            encoding="utf-8",
        )
        other_cwd = pathlib.Path(td) / "other"
        other_cwd.mkdir()
        old_cwd = os.getcwd()
        try:
            os.chdir(str(other_cwd))
            got = _load_scope_keywords_from_dir(sub.resolve())
        finally:
            os.chdir(old_cwd)
        assert got == [("thin film", "тонкая плёнка")], f"unexpected scope_keywords: {got}"
        got_flag = _load_scope_keywords_from_dir(sub.resolve(), "cylindrical:цилиндр")
        assert got_flag == [("cylindrical", "цилиндр")], f"unexpected flag scope_keywords: {got_flag}"
    print("check_en --self-test: PASSED")
    raise SystemExit(0)

if not args.tex_dir:
    ap.error("требуется tex_dir (или --self-test)")

TEX = pathlib.Path(args.tex_dir).resolve()
if not TEX.is_dir():
    raise SystemExit("нет каталога %s" % TEX)


def main_file():
    """Корневой .tex ищем по \\documentclass, как в check_tex.py."""
    for p in sorted(TEX.glob("*.tex")):
        if "highlights" in p.name or "title" in p.name:
            continue
        if "\\documentclass" in p.read_text(encoding="utf-8", errors="ignore"):
            return p.name
    raise SystemExit("в %s нет файла с \\documentclass" % TEX)


ROOT = main_file()
# Разделы -- те, что подключены в корневом файле; без \input -- все sections/*.tex.
_root_code = re.sub(r"(?<!\\)%.*", "", (TEX / ROOT).read_text(encoding="utf-8"))
SECTIONS = [s if s.endswith(".tex") else s + ".tex"
            for s in re.findall(r"\\(?:input|include)\{([^}]+)\}", _root_code)]
SECTIONS = [s for s in SECTIONS if (TEX / s).is_file()] or sorted(
    str(p.relative_to(TEX)).replace("\\", "/") for p in (TEX / "sections").glob("*.tex"))
HIGHLIGHTS = sorted(p.name for p in TEX.glob("*highlights*.tex"))
FILES = [ROOT] + SECTIONS + HIGHLIGHTS

problems = []                 # нарушения правил журнала и сборки
manual = defaultdict(list)    # кандидаты по видам, решение -- вручную


def note(kind, where, msg):
    manual[kind].append("%s: %s" % (where, msg))


def snippet(s, a, b, pad=40):
    return " ".join(s[max(0, a - pad):b + pad].split())


# ---------------------------------------------------------------- очистка

MATH_ENV = r"equation|align|gather|multline|eqnarray"


def split_comment(line):
    """Строка -> (код, комментарий). Экранированный \\% комментарий не открывает."""
    m = re.search(r"(?<!\\)%", line)
    return (line[:m.start()], line[m.start():]) if m else (line, "")


def clean(src):
    """Текст без комментариев, формул и команд. Число строк сохраняется,
    чтобы адрес находки указывал на строку исходника."""
    keep = lambda m: "\n" * m.group(0).count("\n")
    s = "\n".join(split_comment(l)[0] for l in src.split("\n"))
    s = s.replace("\\\\", " ")
    s = re.sub(r"\\setlength\{[^}]*\}\{[^}]*\}", "", s)
    s = re.sub(r"\\begin\{(%s)\*?\}.*?\\end\{\1\*?\}" % MATH_ENV, keep, s, flags=re.S)
    s = re.sub(r"\\\[.*?\\\]", keep, s, flags=re.S)
    s = re.sub(r"\$\$.*?\$\$", keep, s, flags=re.S)
    s = re.sub(r"\$\^\{[^}]*\}\$\s*", "", s)
    s = re.sub(r"\$[^$]*\$", lambda m: "X" + keep(m), s)
    # Цитирование заменяется тем, что увидит читатель: число слов не занижается.
    s = re.sub(r"\\citet\*?(?:\[[^\]]*\])*\{[^}]*\}", "Author (2000)", s)
    s = re.sub(r"\\citep\*?(?:\[[^\]]*\])*\{[^}]*\}", "(Author, 2000)", s)
    s = re.sub(r"\\cite\*?(?:\[[^\]]*\])*\{[^}]*\}", "[1]", s)
    # Ссылка -- не цифра: иначе «condition \eqref{eq:fit} holds» читается как
    # «1 holds» и попадает в проверку чисел меньше десяти. Замена -- не «Ref»:
    # «Ref.» в конце предложения совпадало с сокращением из ABBR, граница
    # предложения после «as in \eqref{eq:window}.» терялась, и два предложения
    # считались одним.
    s = re.sub(r"\\(?:eq)?ref\{[^}]*\}", "Xref", s)
    s = re.sub(r"\\(?:label|[a-zA-Z]*cite[a-zA-Z]*\*?|input|include|begin|end|graphicspath|"
               r"addbibresource|includegraphics|usepackage|documentclass)"
               r"(?:\[[^\]]*\])*\{[^}]*\}", "", s)
    s = s.replace("\\%", "%").replace("\\&", "&").replace("\\_", "_").replace("\\$", "$")
    s = re.sub(r"\\[,;:!> ]", " ", s)
    s = re.sub(r"\\[a-zA-Z]+\*?(?:\[[^\]]*\])?", " ", s)
    s = s.replace("~", " ").replace("---", "\u2014").replace("--", "\u2013")
    s = s.replace("``", '"').replace("''", '"').replace("{", "").replace("}", "")
    return s


raw, cln = {}, {}
for f in FILES:
    raw[f] = (TEX / f).read_text(encoding="utf-8").replace("\r", "").split("\n")
    cln[f] = clean("\n".join(raw[f])).split("\n")
    assert len(raw[f]) == len(cln[f]), f

# Строки прозы: тело документа вне таблиц, ключевых слов и шапки авторов.
# Шапка -- от первого \author до \begin{abstract}: ORCID, адреса и названия
# организаций прозой не являются.
FRONT_BEGIN = re.compile(r"^\s*\\author\b")
NONPROSE_BEGIN = re.compile(r"\\begin\{(tabular\w*|longtable|keywords?)\}")
NONPROSE_END = re.compile(r"\\end\{(tabular\w*|longtable|keywords?)\}")
BREAK = re.compile(r"^\s*\\(item|section|subsection|subsubsection|paragraph|caption|"
                   r"title|begin|end)\b")
prose, body = {}, {}
for f in FILES:
    in_body, in_front = f in SECTIONS, False
    depth, flags, bflags = 0, [], []
    for line in raw[f]:
        code = split_comment(line)[0]
        if "\\begin{document}" in code:
            in_body = True
        if "\\end{document}" in code:
            in_body = False
        if FRONT_BEGIN.search(code):
            in_front = True
        if "\\begin{abstract}" in code:
            in_front = False
        depth += len(NONPROSE_BEGIN.findall(code))
        flags.append(in_body and depth == 0 and not in_front)
        bflags.append(in_body)
        depth -= len(NONPROSE_END.findall(code))
    prose[f], body[f] = flags, bflags


def body_line(f, i):
    """Строка i (с единицы) в теле документа, включая таблицы."""
    return body[f][i - 1]


def paragraphs(f):
    """Абзацы прозы: (текст, начала строк в тексте, номера строк)."""
    buf = []

    def flush():
        if buf:
            starts, pos = [], 0
            for _, t in buf:
                starts.append(pos)
                pos += len(t) + 1
            yield " ".join(t for _, t in buf), starts, [n for n, _ in buf]
        buf.clear()

    for i, (r, c, p) in enumerate(zip(raw[f], cln[f], prose[f]), 1):
        if not p or not c.strip() or BREAK.match(r):
            yield from flush()
        if p and c.strip():
            buf.append((i, c.strip()))
    yield from flush()


ADJ_NUM = re.compile(r"\d[\d,.]*(?:\\%)?\$?(?:\s+[A-Za-z~\\{}]+){0,3},\s+(?:[a-z]+\s+){0,2}\$?\d")
ABBR = re.compile(r"\b(?:et al|e\.g|i\.e|cf|vs|Figs?|Eqs?|Sect|No|approx|resp|Refs?)\.")
SENT_END = re.compile(r"[.!?][\"')\]]*\s+(?=[A-Z0-9(\"\[\u201c])")


def sentences(text):
    """Границы предложений; точки в сокращениях границей не считаются."""
    masked = ABBR.sub(lambda m: m.group(0)[:-1] + "\x01", text)
    start = 0
    for m in SENT_END.finditer(masked):
        yield start, m.end()
        start = m.end()
    if start < len(text):
        yield start, len(text)


# ------------------------------------------------------- проверки по строкам

CYR = re.compile(r"[\u0400-\u04ff]")
DECIMAL_COMMA = re.compile(r"(?<![\w{_^,.\[(])\d+,\d{1,2}(?![\d}])")
BIG_NUMBER = re.compile(r"(?<![\w.,\u2013-])\d{4,}(?![\w.,])")
FROM_RANGE = re.compile(r"\b(?:from|between)\s+\d+(?:\.\d+)?\s*\u2013\s*\d+(?:\.\d+)?")
SMALL_NUMBER = re.compile(r"(?<![\w.,$\u2013-])([1-9])\s+([a-z]+)")
NUM_OK_BEFORE = {"section", "sections", "table", "tables", "fig", "figs", "figure", "figures",
                 "eq", "eqs", "equation", "step", "steps", "level", "levels", "appendix",
                 "stage", "phase", "run", "runs", "instance", "scenario", "case", "item",
                 "column", "row", "algorithm", "line", "lines", "and", "to", "or"}
UNITS = {"t", "km", "day", "days", "h", "hour", "hours", "min", "s", "percent", "m", "kg",
         "g", "mm", "cm", "k", "x"}
# Проект (InjectorGPN): объекты с номерами и единицы предметной области.
NUM_OK_BEFORE |= {"layer", "layers", "well", "wells", "zone", "zones", "grid", "node", "nodes", "pass", "passes"}
UNITS |= {"mpa", "kpa", "pa", "bar", "atm", "md", "darcy", "mw", "kw", "j", "kj", "kg", "mol"}

# Британская орфография. Окончание -ise проверяется по основе: precise,
# exercise, otherwise и подобные пишутся так и в американском английском.
ISE_OK = set("""rise arise raise wise otherwise likewise clockwise pairwise stepwise piecewise
elementwise noise poise precise concise exercise expertise premise promise compromise
comprise surprise enterprise advise devise revise supervise televise franchise merchandise
disguise demise praise cruise bruise guise excise incise treatise reprise despise apprise
improvise paradise chastise advertise surmise valise anise mortise porpoise tortoise
turquoise""".split())
ELL_OK = set("""compelled compelling propelled propelling propeller excelled excelling
expelled expelling dispelled dispelling repelled repelling rebelled rebelling quelled
spelled spelling misspelled misspelling smelled smelling swelled swelling dwelled dwelling
dweller yelled shelled felled welled selling seller sellers telling teller retelling
foretelling impelled impelling speller reselling reseller bestselling bestseller""".split())
BRIT = [
    (re.compile(r"\b[a-z]+isations?\b", re.I), None),
    (re.compile(r"\b([a-z]+)is(?:e|es|ed|ing)\b", re.I),
     lambda m: (m.group(1) + "ise").lower() not in ISE_OK and
     not (m.group(1) + "ise").lower().endswith("wise")),
    (re.compile(r"\b[a-z]+ys(?:e|ed|ing)\b", re.I), None),
    (re.compile(r"\b(?:behavio|colo|neighbo|favo|labo|hono|harbo|rumo|vapo|odo|humo|tumo|vigo|"
                r"rigo|endeavo|armo|flavo|savo|valo)ur[a-z]*\b", re.I), None),
    (re.compile(r"\b[a-z]+mmes?\b", re.I), None),
    (re.compile(r"\b[a-z]+ell(?:ed|ing|er|ers)\b", re.I), lambda m: m.group(0).lower() not in ELL_OK),
    (re.compile(r"\b(?:signall|totall|equall|diall|marshall)(?:ed|ing)\b", re.I), None),
    (re.compile(r"\b(?:cent|met|lit|fib|theat|calib|lust|spect|somb|meag)res?\b", re.I), None),
    (re.compile(r"\b(?:whilst|amongst|learnt|grey|catalogue|analogue|ageing|judgement|"
                r"acknowledgement|artefacts?|enrol|fulfil|fulfils|focuss(?:ed|ing)|"
                r"manoeuvres?|practise[sd]?|licence|defence|offence)\b", re.I), None),
]


def phrase_rx(words):
    """Фраза глоссария с любыми пробелами между словами. Последнее слово
    находится и во множественном числе (particle – particles, boundary –
    boundaries, process – processes): запрет в единственном числе ловит обе
    формы. Неправильное множественное число (analysis – analyses, criterion –
    criteria) записывается в глоссарии отдельным вариантом. Многоточие –
    заполнитель оборота («in the limit of small …») и в поиск не входит.
    Границы – (?<!\\w) и (?!\\w), а не \\b: \\b после запятой или многоточия
    в конце фразы («thus,») не срабатывает."""
    words = [w for w in words.split() if w not in ("…", "...")]
    if not words:
        return re.compile(r"(?!x)x")
    parts = [re.escape(w) for w in words]
    last = words[-1]
    if re.search(r"[^aeiou]y$", last, re.I):
        parts[-1] = re.escape(last[:-1]) + "(?:y|ies)"
    elif re.search(r"(?:s|x|z|ch|sh)$", last, re.I):
        parts[-1] += "(?:es)?"
    elif re.search(r"[a-z]$", last, re.I):
        parts[-1] += "s?"
    return re.compile(r"(?<!\w)%s(?!\w)" % r"\s+".join(parts), re.I)


def load_glossary():
    """Запрещённые слова из таблиц со столбцом «Не использовать» и разрешённые
    термины. Термин может содержать запрещённое слово (pad release date и
    release date, overall extraction curve и extraction curve): такое вхождение
    не находка."""
    if args.glossary:
        path = pathlib.Path(args.glossary)
    else:
        # Единое место во всех проектах; каталог рукописи лежит на 1-3 уровня ниже корня.
        cand = [p / "vault" / "knowledge" / "glossary.md" for p in [TEX] + list(TEX.parents)]
        path = next((p for p in cand if p.is_file()), cand[1] if len(cand) > 1 else cand[0])
    if not path.is_file():
        return None, [], path
    banned, allowed, cols = [], [], None
    for line in path.read_text(encoding="utf-8-sig").split("\n"):
        if not line.startswith("|"):
            cols = None
            continue
        cells = [c.strip().replace("`", "") for c in line.strip().strip("|").split("|")]
        if "Не использовать" in cells:
            if "Термин" not in cells:
                # Таблица без разрешённого термина: запреты не к чему отнести.
                print("глоссарий %s: таблица без столбца «Термин» пропущена" % path.name, file=sys.stderr)
                cols = None
                continue
            cols = cells.index("Термин"), cells.index("Не использовать")
            continue
        if cols is None or set(line) <= set("|-: ") or len(cells) <= max(cols):
            continue
        term = cells[cols[0]]
        for part in re.split(r"[,;()]", re.sub(r"[Ѐ-ӿ]+", " ", term)):
            if part.strip():
                allowed.append(phrase_rx(part.strip()))
        for word in re.split(r"[,;]", cells[cols[1]]):
            word = word.strip()
            if word and word not in ("\u2013", "\u2014", "-") and re.search(r"[a-zA-Z]", word) and not CYR.search(word):
                banned.append((phrase_rx(word), word, term))
    return banned, allowed, path


def load_editorial_agreements():
    """Поиск guidelines.md и извлечение категорически запрещённых терминов (never "...")."""
    cand = [p / "guidelines.md" for p in [TEX] + list(TEX.parents)[:3]]
    g_path = next((p for p in cand if p.is_file()), None)
    if not g_path:
        return []
    banned = []
    text = g_path.read_text(encoding="utf-8", errors="ignore")
    for m in re.finditer(r"\bnever\s+([^\n.]+)", text, re.I):
        phrase_block = m.group(1)
        for q in re.findall(r'["\u201c\u201d\']([^"\u201c\u201d\']+)["\u201c\u201d\']', phrase_block):
            q = q.strip()
            if q and not CYR.search(q):
                banned.append((phrase_rx(q), q, g_path.name))
    return banned


GLOSSARY, ALLOWED, GLOSSARY_PATH = load_glossary()
EDITORIAL_BANNED = load_editorial_agreements()
PSEUDO_LIST = re.compile(r"^\s*\d+\.\s+[A-Z]")
MATH_BLOCK_START = re.compile(r"^\s*(?:\\begin\{(?:equation|align|gather|multline|eqnarray)\*?\}|\\\[|\$\$)")
RE_DIRECT_PREDICATE_COLON = re.compile(
    r"\b(yields?|gives?|becomes?|satisf(?:y|ies)|reads?|(?:is|are)\s+given\s+by|leads?\s+to)\s*:$", re.I)
RE_PARAM_LEADIN_COLON = re.compile(
    r"\b(parameter|variable|factor|ratio|coordinate)\s*(?:~\$?|\$)[^$]+(?:\$|~)?\s*:$", re.I)

for f in FILES:
    block = None          # серия строк с русским комментарием
    for i, (r, c, p) in enumerate(zip(raw[f], cln[f], prose[f]), 1):
        where = "%s:%d" % (f, i)
        code, comment = split_comment(r)

        if CYR.search(comment) and not CYR.search(code):
            if block is None:
                block = [i, 0]
            block[1] += 1
        elif block is not None:
            note("Русские комментарии", "%s:%d" % (f, block[0]),
                 "строк: %d -- удалить или перевести до подачи, редактор видит исходник" % block[1])
            block = None
        if CYR.search(code):
            problems.append("%s: кириллица в тексте | %s" % (where, code.strip()[:70]))

        # Неэкранированный % после числа открывает комментарий: сборка проходит,
        # а остаток строки молча пропадает из PDF.
        if comment and re.search(r"\d$", code):
            problems.append("%s: %% после числа без \\ -- остаток строки уходит в комментарий" % where)

        # Два числа рядом через запятую, если это не перечень, читаются как одно
        # («the next largest number, 15, finishes on day 476, 669 days
        # earlier»; CLAUDE.md «Числа»). Строки таблиц пропускаются. Перечни
        # («5--7 at 0.03, and 9--13 at 0.05») тоже попадают сюда и отсеиваются при чтении.
        if "&" not in code:
            for m in ADJ_NUM.finditer(code):
                note("Числа через запятую", where, "два числа рядом, не перечень? | %s"
                     % snippet(code, m.start(), m.end()))

        if args.apa:
            for m in re.finditer(r"\\([a-zA-Z]*cite[a-zA-Z]*)", code):
                if m.group(1) not in ("citet", "citep"):
                    problems.append("%s: \\%s -- в тексте только \\citet и \\citep" % (where, m.group(1)))

        # Страница в ссылке нужна только при прямой цитате в кавычках (CLAUDE.md
        # «Страницы в ссылках»); при пересказе страница -- в комментарии % src:.
        for m in re.finditer(r"\\cite[a-zA-Z]*\*?\[[^\]]*\b(?:pp?|с|стр)\.", code):
            note("Цитирование", where, "страница в ссылке -- только при прямой цитате | %s"
                 % snippet(code, m.start(), m.end()))

        if re.search(r"\\footnote(?![a-zA-Z])", code):
            note("Сноски", where, "сноска -- перенести в текст")

        # Тире только среднее (CLAUDE.md «Тире»): в LaTeX --, не ---.
        if body_line(f, i) and re.search(r"(?<!-)---(?!-)|\u2014", code):
            note("Тире", where, "длинное тире -- заменить средним: --")

        if not (p or f in SECTIONS):
            continue

        for m in DECIMAL_COMMA.finditer(re.sub(r"\\(?:label|ref|eqref|cite\w*)\{[^}]*\}", "", code)):
            note("Числа", where, "десятичная запятая? «%s» -- в английском точка" % m.group(0))
        for m in BIG_NUMBER.finditer(c):
            if not (len(m.group(0)) == 4 and 1900 <= int(m.group(0)) <= 2099):
                note("Числа", where, "«%s» -- разделитель тысяч: 15,000" % m.group(0))
        for m in FROM_RANGE.finditer(c):
            note("Числа", where, "«%s» -- from 5 to 16, between 5 and 16" % m.group(0))
        if p:
            for m in SMALL_NUMBER.finditer(c):
                before = re.findall(r"[A-Za-z]+", c[:m.start()])
                prev = before[-1].lower() if before else ""
                if prev not in NUM_OK_BEFORE and m.group(2).lower() not in UNITS:
                    note("Числа", where, "«%s» -- число меньше десяти словами, "
                                         "кроме величин с единицами" % m.group(0))

        for rx, keep_it in BRIT:
            for m in rx.finditer(c):
                if keep_it is None or keep_it(m):
                    note("Орфография", where, "«%s» -- британское написание?" % m.group(0))

        if GLOSSARY and p:
            if args.skip_glossary_rw and any(k in f.lower() for k in ("related_work", "literature", "review", "background")):
                continue
            spans = [m.span() for rx in ALLOWED for m in rx.finditer(c)]
            for rx, word, term in GLOSSARY:
                for m in rx.finditer(c):
                    if any(a <= m.start() and m.end() <= b for a, b in spans):
                        continue
                    # Часть составного слова (site-dependent) -- другой термин.
                    if c[m.end():m.end() + 1] == "-" or c[max(0, m.start() - 1):m.start()] == "-":
                        continue
                    note("Глоссарий", where, "«%s» -> %s | %s" % (word, term, snippet(c, m.start(), m.end(), 30)))

        if p and PSEUDO_LIST.match(code):
            note("Синтаксис", where, "псевдо-список в сплошном тексте: цифра с точкой в начале абзаца или строки | %s"
                 % code.strip()[:60])

        if EDITORIAL_BANNED and p:
            for rx, word, gname in EDITORIAL_BANNED:
                if rx.search(c):
                    problems.append("%s: запрещённый редакцией термин (%s): «%s»" % (where, gname, word))

        # Аудит подводок к выносным формулам (TOOL-048).
        if MATH_BLOCK_START.match(code):
            j = i - 2
            while j >= 0:
                p_code, _ = split_comment(raw[f][j])
                p_code_str = p_code.strip()
                if p_code_str:
                    m_pred = RE_DIRECT_PREDICATE_COLON.search(p_code_str)
                    if m_pred:
                        note("Синтаксис", "%s:%d" % (f, j + 1),
                             "двоеточие перед выносной формулой после предиката прямого управления «%s» -- "
                             "формула грамматически продолжает предложение без знака препинания" % m_pred.group(1))
                    m_param = RE_PARAM_LEADIN_COLON.search(p_code_str)
                    if m_param:
                        note("Синтаксис", "%s:%d" % (f, j + 1),
                             "выносная формула предваряется объявлением параметра/переменной «%s» -- "
                             "если формула задаёт уравнение, а не определение параметра, скорректируйте вводный предикат"
                             % m_param.group(0))
                    break
                j -= 1
    if block is not None:
        note("Русские комментарии", "%s:%d" % (f, block[0]),
             "строк: %d -- удалить или перевести до подачи" % block[1])

# ------------------------------------------------- проверки по предложениям

CONN = ["thus", "therefore", "hence", "however", "moreover", "furthermore",
        "in addition", "in turn", "note that", "also"]
INVERSION = ["thus", "therefore", "hence", "however", "moreover", "furthermore"]
CLAUSE_START = re.compile(r"(?:^|[;:]|\b(?:and|but|or|so)|\u2014|\()\s*$", re.I)

PHRASES = [
    (r"\ballow(?:s|ed|ing)?\s+to\b", "Кальки", "allow to -> makes it possible to или глагол"),
    (r"\bthe (?:considered|obtained|given) [a-z]+", "Кальки",
     "the considered problem -> the problem considered here, the obtained results -> the results"),
    (r"\b(?:it should be noted|it is known that|it is necessary to note|in the present (?:work|paper|study)|"
     r"in this connection|with the help of|in the framework of|on the basis of|"
     r"(?:is|are|was|were) (?:carried out|performed|realized))\b", "Кальки",
     "штамп или пустой глагол: снять, деятеля -- в подлежащее"),
    (r"\b(?:actual|realiz(?:e|es|ed|ation)|scheme|control points?|exploitation|perspectives?|"
     r"conception|concrete|obligatory|methodics?|regime|decision of the problem)\b", "Кальки",
     "псевдоинтернационализм (межъязыковая омонимия)? actual -> current, realize -> implement, scheme -> approach, "
     "perspectives -> future work"),
    (r"\bso-called\b", "Кальки", "so-called в английском пренебрежительно -- снять или known as"),
    (r"\b(?:the authors|the present (?:work|paper)|this work of ours)\b", "Голос",
     "-> this paper или страдательный залог"),
    # Первое лицо (CLAUDE.md «Первое лицо»): в выкладках let us, we obtain допустимы умеренно.
    (r"\b(?:[Ww]e|us|[Oo]urs?|[Oo]urselves)\b", "Голос",
     "первое лицо: страдательный залог или подлежащее-объект (Section 3 derives, the solutions show); "
     "в выкладках let us / we obtain -- умеренно, лучше Define…, Substituting … gives"),
    (r"\b(?:etc|and so on)\b", "Синтаксис", "etc. -> перечень полностью или such as"),
    (r"\b(?:e\.g|i\.e)\.(?=\s)", "Синтаксис", "e.g., i.e. -- с запятой после"),
    (r"\brespectively\b", "Синтаксис", "respectively -- только при двух параллельных перечнях"),
    (r";", "Синтаксис", "точка с запятой -- только внутри перечня"),
    (r"\b\w+n't\b|\b(?:it|that|there|we|they)'(?:s|re|ll|ve|d)\b", "Регистр", "сокращённая форма"),
    (r"\b(?:significant(?:ly)?|very|quite|clearly|obviously|essentially|dramatically|remarkably|"
     r"substantially|considerably|extremely|highly|greatly|huge|tremendous(?:ly)?)\b", "Регистр",
     "усилитель: число вместо оценки; significant -- только при проверке значимости"),
    (r"\b(?:novel|for the first time|first time|to the best of our knowledge|state-of-the-art|"
     r"promising|powerful|robust(?! statistics?\b)|innovative|unique)\b", "Регистр",
     "оценка или первенство -- нужно измеримое основание или проверка по первоисточнику"),
    # Типичная ошибка антропоморфизма («the algorithm / solver / fluid tries / wants»).
    (r"\b(?:algorithm|method|model|equation|solution|solvent|optimizer|heuristic|procedure|scheme|"
     r"criterion|penalty)\s+"
     r"(?:tries|try|seeks|wants|prefers|decides|forbids|forces|strives|attempts|aims|likes|"
     r"knows|learns|refuses|punishes|rewards)\b", "Регистр", "антропоморфизм"),
    # Разговорные и тяжёлые обороты (CLAUDE.md «Регистр», английская часть).
    (r"\b(?:too \w+ an? \w+|works? through|keeps? \w+ from|stands? in for|costs? nothing|"
     r"takes? (?:it|them)\b|the bulk of|a lot of|lots of|gets?|got|make sure|figure out|"
     r"come up with|ends? up|a travel|here, too|pretty|kind of|sort of)\b|\beither\.",
     "Регистр", "разговорный или тяжёлый оборот: переписать нейтрально"),
    (r"^(?:This|These|That|It)\s+(?:is|are|was|were|shows?|means?|leads?|results?|increases?|"
     r"decreases?|allows?|makes?|gives?|reduces?|indicates?|suggests?|implies?)\b", "Синтаксис",
     "размытое This/It -- This + существительное"),
    # Вводные фразы разделов (CLAUDE.md «Пустые обороты»), предлог перед which
    # (CLAUDE.md «Кальки в тексте на английском»).
    (r"\b(?:this|the present|the following|the next) (?:section|subsection)\b|"
     r"\bthe (?:remainder|rest) of this (?:section|subsection|paper|article)\b", "Структура",
     "вводная фраза раздела -- начинать сразу с содержания, строение статьи -- в конце введения"),
    (r"\b(?:on|by|in|under|at|for|from|with|through|to|over|during|into|upon|via|among|between|"
     r"after|before) which\b", "Синтаксис",
     "предлог + which -- перестроить: именная группа, глагол или отдельное предложение"),
    (r"\bwhich\b.*\bwhich\b", "Синтаксис", "два which -- цепочка придаточных или косвенных вопросов?"),
    # Математические выкладки, подводки и управление глаголов (TOOL-048).
    (r"\b(?:substitut|integrat|differentiat|insert|combin)(?:ing|ed|es)?\b[^;]*?\b(?:introduces?|defines?|governs?)\b",
     "Синтаксис",
     "семантическое рассогласование выкладки: действие алгебраического преобразования (substituting/integrating/...) "
     "не вводит и не определяет понятия (introduces/defines/governs); используйте yields, gives, leads to или перестройте: "
     "The scaling introduces parameter B"),
    (r"\bsubstitut(?:e|es|ed|ing)\b(?:(?!\binto\b)[^;])+?\bin\b(?!\s+(?:the\s+limit|terms?\s+of|accordance))",
     "Синтаксис",
     "substitute X in Y -> substitute X into Y"),
    (r"\bequations?\s+on\b(?!\s+(?:the\s+right|the\s+left|an?\s+equal|pages?|lines?|(?:the\s+)?boundary|(?:the\s+)?interface|(?:the\s+)?surface|(?:the\s+)?wall))",
     "Синтаксис",
     "equation on -> equation for"),
    (r"\bdependenc(?:e|es)\s+from\b",
     "Синтаксис",
     "dependence from -> dependence on (или as a function of)"),
    (r"\bintegrat(?:e|es|ed|ing)\s+by\b(?!\s+parts\b)",
     "Синтаксис",
     "integrate by -> integrate with respect to / over (кроме integration by parts)"),
    (r"\bproportional\s+with\b",
     "Синтаксис",
     "proportional with -> proportional to"),
    (r"\bdivid(?:e|es|ed|ing)\b(?:(?!\bby\b)[^;])+?\bon\b",
     "Синтаксис",
     "divide X on Y -> divide X by Y"),
    # Категориальная и размерная однородность качественных сравнений (TOOL-049).
    (r"\b(?:instantaneous(?:ly)?|rapid(?:ly)?|fast|slow(?:ly)?)\b[^.!?\n]{0,40}\b(?:compared (?:with|to)|relative to|than|as compared (?:with|to))\b[^.!?\n]{0,40}\b(?:rates?|speeds?|velocit(?:y|ies))\b",
     "Размерность",
     "категориальная размерная нестыковка: свойство времени (instantaneous/rapid/slow) сопоставляется со скоростью (rate/speed/velocity). Время сопоставляется со временем (on the time scale of / compared with duration), скорость -- со скоростью (faster than the propagation speed)"),
]
PHRASES = [(re.compile(rx, re.I if not rx.startswith("^") else 0), k, msg) for rx, k, msg in PHRASES]

# Однокоренные слова в одном предложении (CLAUDE.md «Повторы»):
# «the solvent dissolves the solute», «extraction extracts the oil». Основа -- слово без
# суффикса, без удвоенной конечной согласной, первые шесть букв. Одно и то же
# слово в разных числах повтором не считается: термин повторять правильно.
ROOT_STOP = set("""that this with from which each their there these those when than then also into
only other over such same have been were does more most must both after before between where
while under above below about since until upon within without through during given using based
author""".split())
SUFFIXES = ("ations", "ation", "ments", "ment", "ings", "ing", "ions", "ion", "ers", "er",
            "ed", "es", "ly", "s")


def word_root(w):
    for suf in SUFFIXES:
        if w.endswith(suf) and len(w) - len(suf) >= 3:
            w = w[:-len(suf)]
            break
    if len(w) > 3 and w[-1] == w[-2] and w[-1] not in "aeioulsz":
        w = w[:-1]
    return w[:6]


def singular(w):
    if w.endswith("ies") and len(w) > 4:
        return w[:-3] + "y"
    if w.endswith(("shes", "ches", "xes", "sses", "zes")):
        return w[:-2]
    return w[:-1] if w.endswith("s") and not w.endswith(("ss", "us", "is")) else w


def root_groups(sent):
    groups = defaultdict(set)
    for w in re.findall(r"[a-z]+", sent.lower()):
        if len(w) >= 3 and w not in ROOT_STOP:
            groups[word_root(w)].add(singular(w))
    return groups


freq, total, inversions = Counter(), 0, 0
para_list = []    # (файл, строка, текст) для сверки цепочек
for f in FILES:
    for text, starts, nums in paragraphs(f):
        line_of = lambda off: nums[bisect.bisect_right(starts, off) - 1]
        para_list.append((f, nums[0], text))
        prev = {}
        for a, b in sentences(text):
            sent = text[a:b].strip()
            if not sent:
                continue
            total += 1
            where = "%s:%d" % (f, line_of(a))
            cur = root_groups(sent)
            for forms in cur.values():
                if len(forms) > 1:
                    note("Однокоренные слова", where, "%s | %s" % (", ".join(sorted(forms)), sent[:80]))
            for r in set(cur) & set(prev):
                if cur[r] != prev[r] and len(cur[r] | prev[r]) > 1:
                    note("Однокоренные соседние", where, "%s / %s | %s" % (
                        ", ".join(sorted(prev[r])), ", ".join(sorted(cur[r])), sent[:60]))
            prev = cur
            n = len(sent.split())
            if n > 35:
                note("Длина предложения", where, "%d слов | %s" % (n, sent[:90]))
            if re.match(r"[\"(\[]?(?:\d|X\b)", sent):
                note("Синтаксис", where, "предложение начинается с числа или формулы | %s" % sent[:60])
            matches = []
            for rx, kind, msg in PHRASES:
                for m in rx.finditer(sent):
                    matches.append((m, kind, msg))
            if matches:
                spans = [m.span() for rx in ALLOWED for m in rx.finditer(sent)] if ALLOWED else []
                for m, kind, msg in matches:
                    if any(a <= m.start() and m.end() <= b for a, b in spans):
                        continue
                    note(kind, where, "%s | %s" % (msg, snippet(sent, m.start(), m.end(), 30)))
            for c in CONN:
                for m in re.finditer(r"\b%s\b" % c, sent, re.I):
                    if c == "in addition" and re.match(r"\s+to\b", sent[m.end():]):
                        continue
                    freq[c] += 1
                    before = sent[:m.start()].rstrip(" ,")
                    if c in INVERSION and before and not CLAUSE_START.search(before):
                        inversions += 1
                        note("Связка внутри предложения", where, "%s | %s" % (c, snippet(sent, m.start(), m.end(), 50)))

# ------------------------------------------- аннотация, ключевые слова, highlights

root_code = "\n".join(split_comment(l)[0] for l in raw[ROOT])
stats = []
m = re.search(r"\\begin\{abstract\}(.*?)\\end\{abstract\}", root_code, re.S)
if m:
    abstract_text = m.group(1)
    words = len(clean(abstract_text).split())
    stats.append("аннотация: %d слов%s" % (words, " (предел %d)" % args.abstract_words
                                            if args.abstract_words else ""))
    if not words:
        note("Аннотация и highlights", ROOT, "аннотация пуста")
    elif args.abstract_words and words > args.abstract_words:
        problems.append("%s: аннотация %d слов, предел %d" % (ROOT, words, args.abstract_words))
    if re.search(r"\\cite", abstract_text):
        note("Аннотация и highlights", ROOT, "ссылка в аннотации -- аннотация самодостаточна")

    # TOOL-026: Гигиена аннотации (Blind Abstract Test и внутренние переменные модели)
    math_chunks = re.findall(r"\$([^$]+)\$", abstract_text)
    for mc in math_chunks:
        # Уравнения подобия вида \zeta_2(\tau) = \sqrt{2\tau} или \sigma = -2
        if re.search(r"\\(?:zeta|sigma|tau|xi|eta)\b.*=", mc) or re.search(r"=\s*-\\?2\b", mc):
            note("Аннотация и highlights", ROOT,
                 "формула подобия $%s$ в аннотации: читателю без текста статьи не ясен смысл, "
                 "передавать физический качественный/количественный результат" % mc.strip())
        # Локальные переменные модели читаются из passport.json (domain_profile.var_requirements),
        # чтобы в общем чекере не смешивались чужие обозначения.
        var_requirements = []
        for _base in (TEX, pathlib.Path(__file__).resolve().parent):
            for _cur in (_base, *_base.parents):
                _pp = _cur / ".agents" / "project" / "passport.json"
                if _pp.is_file():
                    try:
                        _data = json.loads(_pp.read_text(encoding="utf-8"))
                        for _it in _data.get("domain_profile", {}).get("var_requirements", []):
                            if isinstance(_it, dict) and _it.get("pattern") and _it.get("words"):
                                var_requirements.append((re.compile(str(_it["pattern"])), [str(w).lower() for w in _it["words"]]))
                    except Exception:
                        pass
                    break
            if var_requirements:
                break
        pos = abstract_text.find("$" + mc + "$")
        pre_text = abstract_text[max(0, pos - 60):pos].lower()
        for rx_var, req_words in var_requirements:
            vm = rx_var.search(mc)
            if vm and not any(rw in pre_text for rw in req_words):
                note("Аннотация и highlights", ROOT,
                     "внутренняя переменная $%s$ в аннотации без поясняющего слова "
                     "(%s): читатель не знает обезразмеривания"
                     % (vm.group(0), ", ".join(req_words)))

    # TOOL-026: Триада соответствия «Заголовок -- Аннотация»
    m_title = re.search(r"\\title(?:\[[^\]]*\])?\{((?:[^{}]|\{[^{}]*\})+)\}", root_code)
    SCOPE_KEYWORDS = _load_scope_keywords_from_dir(TEX, args.scope_keywords)
    if m_title and SCOPE_KEYWORDS:
        title_clean = clean(m_title.group(1)).lower()
        abs_clean = clean(abstract_text).lower()
        for skw, skw_desc in SCOPE_KEYWORDS:
            in_title = bool(re.search(r"\b" + skw + r"\b", title_clean))
            in_abs = bool(re.search(r"\b" + skw + r"\b", abs_clean))
            if in_title and not in_abs:
                note("Аннотация и highlights", ROOT,
                     "модельное ограничение «%s» (%s) заявлено в \\title, но не отражено в аннотации"
                     % (skw, skw_desc))
            elif in_abs and not in_title:
                note("Аннотация и highlights", ROOT,
                     "модельное ограничение «%s» (%s) названо в аннотации, но отсутствует в \\title"
                     % (skw, skw_desc))
m = re.search(r"\\begin\{keywords?\}(.*?)\\end\{keywords?\}", root_code, re.S)
if m:
    kws = [" ".join(clean(k).split()) for k in m.group(1).split("\\sep")]
    kws = [k for k in kws if k]
    stats.append("ключевых слов: %d%s" % (len(kws), " (предел %d)" % args.keywords if args.keywords else ""))
    if args.keywords and len(kws) > args.keywords:
        problems.append("%s: ключевых слов %d, предел %d" % (ROOT, len(kws), args.keywords))
    for k in kws:
        if re.search(r"\b(?:and|of)\b", k):
            note("Аннотация и highlights", ROOT, "ключевое слово с and/of: «%s»" % k)

for f in HIGHLIGHTS:
    code = "\n".join(split_comment(l)[0] for l in raw[f])
    body = re.search(r"\\begin\{itemize\}(.*?)\\end\{itemize\}", code, re.S)
    items = [" ".join(clean(t).split()) for t in body.group(1).split("\\item")[1:]] if body else []
    stats.append("%s: пунктов %d, знаков %s" % (f, len(items), ", ".join(str(len(t)) for t in items)))
    if not 3 <= len(items) <= 5:
        problems.append("%s: пунктов %d, нужно от 3 до 5" % (f, len(items)))
    for k, t in enumerate(items, 1):
        if not t:
            note("Аннотация и highlights", f, "пункт %d пуст" % k)
        elif len(t) > args.highlight_chars:
            problems.append("%s: пункт %d -- %d знаков, предел %d | %s"
                            % (f, k, len(t), args.highlight_chars, t[:60]))

# Аббревиатура раскрывается при первом упоминании в аннотации и ещё раз при
# первом упоминании в основном тексте: «simulated annealing (SA)» или
# «SA (simulated annealing)». Основной текст читается в порядке \input.
ACRO = re.compile(r"\b[A-Z][A-Z0-9]*[A-Z]s?\b")
# Обозначение, набранное в формуле (\mathrm{MAD}), определено формулой и
# таблицей обозначений, а не раскрытием в скобках.
NOT_ACRO = {"II", "III", "IV", "VI", "VII", "VIII", "IX", "XI", "XII", "NP"} | set(
    re.findall(r"\\(?:mathrm|text|operatorname)\{([A-Z][A-Z0-9]*[A-Z])\}",
               "\n".join("\n".join(raw[f]) for f in FILES)))


def acronyms(chunks, scope):
    """chunks -- пары (функция адреса по смещению, текст) в порядке чтения."""
    seen, expanded = set(), set()
    for where_of, text in chunks:
        for m in ACRO.finditer(text):
            a = m.group(0)
            a = a[:-1] if a.endswith("s") else a
            if a in NOT_ACRO:
                continue
            defined = (text[:m.start()].rstrip().endswith("(")
                       or re.match(r"\s*\([a-z]", text[m.end():]) is not None)
            if a not in seen and not defined:
                note("Аббревиатуры", where_of(m.start()),
                     "%s -- первое упоминание %s без раскрытия" % (a, scope))
            elif a in seen and defined:
                note("Аббревиатуры", where_of(m.start()), "%s -- раскрыта %s (%s)" % (
                    a, "повторно" if a in expanded else "после первого упоминания", scope))
            seen.add(a)
            if defined:
                expanded.add(a)


m = re.search(r"\\begin\{abstract\}\s*(.*?)\\end\{abstract\}", root_code, re.S)
if m:
    line = root_code[:m.start(1)].count("\n") + 1
    acronyms([(lambda off: "%s:%d" % (ROOT, line), " ".join(clean(m.group(1)).split()))],
             "в аннотации")
order = [s if s.endswith(".tex") else s + ".tex" for s in re.findall(r"\\input\{([^}]+)\}", root_code)]
order = [s for s in order if s in SECTIONS] + [s for s in SECTIONS if s not in order]
chunks = []
for f in order:
    for text, starts, nums in paragraphs(f):
        chunks.append((lambda off, f=f, s=starts, n=nums:
                       "%s:%d" % (f, n[bisect.bisect_right(s, off) - 1]), text))
acronyms(chunks, "в основном тексте")

for f in SECTIONS:
    n = sum(len(c.split()) for c, p in zip(cln[f], prose[f]) if p)
    stats.append("%s: %d слов" % (f, n))

# ------------------------------------------------------ сверка цепочек

N = 5


def en_words(t):
    return re.findall(r"[a-z]+(?:['-][a-z]+)*", t.lower())


def shingles(ws):
    return {" ".join(ws[k:k + N]) for k in range(len(ws) - N + 1)}


def load_source(spec):
    m = re.match(r"^(.*?)(?::(\d+)-(\d+))?$", spec)
    path, a, b = pathlib.Path(m.group(1)), m.group(2), m.group(3)
    if not path.is_file():
        raise SystemExit("--overlap: нет файла %s" % path)
    if path.suffix.lower() == ".pdf":
        from pypdf import PdfReader
        text = "\n".join(pg.extract_text() or "" for pg in PdfReader(str(path)).pages)
        text = re.sub(r"-\n(?=[a-z])", "", text)
    else:
        lines = path.read_text(encoding="utf-8").replace("\r", "").split("\n")
        if a:
            lines = lines[int(a) - 1:int(b)]
        text = "\n".join(lines)
        if path.suffix.lower() == ".tex":
            text = clean(text)
    return path.name + (":%s-%s" % (a, b) if a else ""), shingles(en_words(text))


for spec in args.overlap:
    name, src = load_source(spec)
    shared = 0
    for f, line, text in para_list:
        common = shingles(en_words(text)) & src
        if common:
            shared += len(common)
            note("Совпадения с " + name, "%s:%d" % (f, line),
                 "цепочек %d: %s" % (len(common), " / ".join(sorted(common)[:3])))
    stats.append("совпадений с %s: %d цепочек из %d" % (name, shared, len(src)))

# ------------------------------------------------------------- проверка .bbl на кириллицу

bbl_files = sorted(set(TEX.glob("*.bbl")) | set(TEX.glob("**/*.bbl")))
for bbl in bbl_files:
    for line_idx, line in enumerate(bbl.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
        if CYR.search(line):
            rel = str(bbl.relative_to(TEX)).replace("\\", "/") if bbl != TEX else bbl.name
            problems.append("%s:%d: кириллица в библиографии (.bbl) | %s"
                            % (rel, line_idx, line.strip()[:70]))

# ------------------------------------------------------------- вывод

print("проверено файлов: %d (%s), предложений: %d" % (len(FILES), ", ".join(FILES), total))
if GLOSSARY is None:
    print("глоссарий не найден: %s -- термины не сверялись" % GLOSSARY_PATH)
for s in stats:
    print("  " + s)

print("\nСвязки (норма -- не чаще одного предложения из 15, то есть не больше %d):" % (total // 15))
for c, n in freq.most_common():
    print("  %-12s %3d%s" % (c, n, "  <<<" if n > total / 15 else ""))
print("  связок внутри предложения: %d (норма -- 2-3 на рукопись)" % inversions)

ORDER = ["Русские комментарии", "Аннотация и highlights", "Кальки", "Голос",
         "Структура", "Синтаксис", "Однокоренные слова", "Однокоренные соседние", "Длина предложения",
         "Связка внутри предложения", "Регистр", "Глоссарий", "Аббревиатуры", "Орфография",
         "Числа", "Числа через запятую", "Тире", "Цитирование", "Сноски"]
kinds = ORDER + sorted(k for k in manual if k not in ORDER)
if manual:
    print("\nК ПРОВЕРКЕ ВРУЧНУЮ:")
    for k in kinds:
        if manual.get(k):
            print("\n== %s: %d" % (k, len(manual[k])))
            for item in manual[k]:
                print("  - " + item)
if problems:
    print("\nПРОБЛЕМЫ:")
    for p in problems:
        print("  - " + p)
    sys.exit(1)
print("\nпроблем нет" + (", есть пункты к ручной проверке" if manual else ", замечаний нет"))
