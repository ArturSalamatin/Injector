import os
import re
import glob
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = os.path.abspath(".")
PLAN_PATH = os.path.join(ROOT, "vault", "plans", "tool-002 architecture-map-planning-integration.md")

with open(PLAN_PATH, "r", encoding="utf-8") as f:
    plan_text = f.read()

def extract_blocks(text):
    blocks = []
    lines_list = text.splitlines(keepends=True)
    i = 0
    cur_step = 0
    cur_file = None
    while i < len(lines_list):
        line = lines_list[i].rstrip("\r\n")
        m_step = re.match(r"^### Шаг (\d+):", line)
        if m_step:
            cur_step = int(m_step.group(1))
            cur_file = "AGENTS.md" if cur_step == 2 else None
        m_file = re.match(r"^Файл \d+:\s*`([^`]+)`", line)
        if m_file:
            cur_file = m_file.group(1)
        if line == "Было:":
            if i + 1 < len(lines_list) and lines_list[i+1].startswith("`"):
                fence = re.match(r"^(`+)", lines_list[i+1]).group(1)
                j = i + 2
                was_lines = []
                while j < len(lines_list) and lines_list[j].rstrip("\r\n") != fence:
                    was_lines.append(lines_list[j])
                    j += 1
                was_text = "".join(was_lines).rstrip("\r\n")
                k = j + 1
                while k < len(lines_list) and lines_list[k].strip() == "":
                    k += 1
                now_text = None
                if k < len(lines_list) and lines_list[k].rstrip("\r\n") == "Стало:":
                    fence2 = re.match(r"^(`+)", lines_list[k+1]).group(1)
                    m = k + 2
                    now_lines = []
                    while m < len(lines_list) and lines_list[m].rstrip("\r\n") != fence2:
                        now_lines.append(lines_list[m])
                        m += 1
                    now_text = "".join(now_lines).rstrip("\r\n")
                    i = m
                blocks.append((cur_step, cur_file, i + 1, was_text, now_text))
        i += 1
    return blocks

blocks = extract_blocks(plan_text)
print(f"=== 1. BLOCKS CHECK ({len(blocks)} blocks) ===")
file_after = {}
errors = 0
for step, rel_path, line_no, was, now in blocks:
    full_path = os.path.join(ROOT, rel_path)
    if not os.path.exists(full_path):
        print(f"[ERR] Step {step} L{line_no}: missing file {rel_path}")
        errors += 1
        continue
    if rel_path not in file_after:
        with open(full_path, "r", encoding="utf-8") as f:
            file_after[rel_path] = f.read().replace("\r\n", "\n")
    with open(full_path, "r", encoding="utf-8") as f:
        disk = f.read().replace("\r\n", "\n")
    was_n = was.replace("\r\n", "\n")
    cnt_disk = disk.count(was_n)
    cnt_seq = file_after[rel_path].count(was_n)
    if cnt_disk != 1 or cnt_seq != 1:
        print(f"[ERR] Step {step} L{line_no} ({rel_path}): disk_cnt={cnt_disk}, seq_cnt={cnt_seq}")
        errors += 1
    else:
        file_after[rel_path] = file_after[rel_path].replace(was_n, now.replace("\r\n", "\n"), 1)
print(f"Blocks check complete. Errors: {errors}")

m_s1 = re.search(r"### Шаг 1:.*?Стало:\r?\n````markdown\r?\n(.*?)\r?\n````", plan_text, re.S)
assert m_s1, "Cannot extract Step 1"
arch_map = m_s1.group(1).replace("\r\n", "\n")
file_after[".agents/project/architecture-map.md"] = arch_map

def resolve_path(p):
    bases = [
        "",
        "Injector",
        "Injector/Grids",
        "Injector/Grids/Map",
        "Injector/Properties",
        "Injector/History",
        "Injector/Model",
        "Injector/Model/Collector",
        "Injector/Model/Phases",
        "Injector/Model/Hydrodynamic",
        "Injector/Model/Hydrodynamic/Compressible",
        "Injector/Model/Hydrodynamic/Compressible/Gas",
        "Injector/Model/ReservoirProduction",
        "Injector/Model/Well",
        "Injector/Model/Well/GasWell",
        "Injector/Model/Heat",
        "Injector/Solver",
        "Injector/Solver/FullImplicit",
        "Injector/Solver/SplittingMethod",
        "LowCompressible",
        "GasProducer",
        ".agents/skills/cpp-style/references",
        ".agents/skills/cpp-style",
        ".agents/project",
        "vault/knowledge/decisions",
    ]
    for b in bases:
        cand = os.path.join(ROOT, b, p) if b else os.path.join(ROOT, p)
        if os.path.exists(cand):
            return os.path.relpath(cand, ROOT).replace("\\", "/")
    return None

print("\n=== 2. #L LINE NUMBER REFERENCES ===")
oob_count = 0
for name in [".agents/project/architecture-map.md"] + sorted(glob.glob("vault/atlas/*.md")):
    key = name.replace("\\", "/")
    txt = file_after[key]
    for m in re.finditer(r"([A-Za-z0-9_./-]+?\.(?:hpp|h|cpp|md))#L(\d+)(?:-L(\d+))?", txt):
        fp, l1, l2 = m.group(1), int(m.group(2)), m.group(3)
        res = resolve_path(fp)
        if not res:
            print(f"  [UNRESOLVED #L] in {key}: {m.group(0)}")
            oob_count += 1
            continue
        with open(os.path.join(ROOT, res), "r", encoding="utf-8") as f:
            flines = f.read().splitlines()
        if l1 > len(flines) or (l2 and int(l2) > len(flines)):
            print(f"  [OOB #L] in {key}: {m.group(0)} (file {res} has {len(flines)} lines)")
            oob_count += 1
        else:
            print(f"  [OK #L] {key} -> {res}#L{l1}: {flines[l1 - 1].strip()[:80]}")
print(f"Line refs errors: {oob_count}")

print("\n=== 3. FOREIGN TRACES & EM-DASH ACROSS ALL TARGETS AFTER SIMULATION ===")
trace_re = re.compile(r"1\.1\.9|плёнк|Bi_m|Draft/|выводые|защит|диссертац|автореферат|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|manuscript|checklist:|text-check\.py|глав|\bположен|аннотац|оппонент|рукопис|монодисперс|t_\{sc\}|a_\{sc\}|\\mathrm\{Pe\}|M \\to \\infty|\\sigma \\to 0|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП|biblio/\*\.py|текста работы|\u2014")
all_files = (
    [".agents/project/architecture-map.md", "AGENTS.md", ".agents/skills/plan-task/SKILL.md", ".agents/skills/audit-plan/SKILL.md"] +
    sorted(glob.glob(".agents/skills/plan-task/references/*.md")) +
    sorted(glob.glob(".agents/skills/audit-plan/references/*.md")) +
    sorted(glob.glob("vault/atlas/*.md"))
)
unexpected = 0
for p in all_files:
    pn = p.replace("\\", "/")
    txt = file_after[pn] if pn in file_after else open(os.path.join(ROOT, pn), "r", encoding="utf-8").read()
    for i, ln in enumerate(txt.splitlines(), 1):
        ln_clean = re.sub(r"\[\[[^\]]+\]\]", "", ln) if pn.startswith("vault/atlas/") else ln
        for m in trace_re.finditer(ln):
            tok = m.group(0)
            if tok == "\u2014" and pn.startswith("vault/atlas/") and "\u2014" not in ln_clean:
                continue
            # Known legitimate rules:
            if pn == "AGENTS.md" and (i == 54 or "journal manuscripts" in ln or "manuscript" in ln):
                continue
            if pn == ".agents/skills/plan-task/SKILL.md" and tok == "\u2014" and i == 120:
                continue
            if pn == ".agents/skills/audit-plan/references/checklists.md" and i == 43:
                continue
            print(f"  [UNEXPECTED {pn}:L{i}] ({tok}): {ln.strip()[:120]}")
            unexpected += 1
print(f"Unexpected foreign traces/em-dash: {unexpected}")

agents_lf = len(file_after["AGENTS.md"].encode("utf-8"))
agents_crlf = len(file_after["AGENTS.md"].replace("\n", "\r\n").encode("utf-8"))
print(f"\n=== 4. AGENTS.MD SIZE === LF={agents_lf} B, CRLF={agents_crlf} B (limit 24000)")
assert agents_crlf <= 24000

print("\n=== 5. WIKILINKS IN SIMULATED VAULT/ATLAS ===")
vault_md = {os.path.splitext(os.path.basename(p))[0]: p for p in glob.glob(os.path.join(ROOT, "vault", "**", "*.md"), recursive=True)}
broken = 0
for p in sorted(glob.glob("vault/atlas/*.md")):
    pn = p.replace("\\", "/")
    txt = file_after[pn]
    for m in re.finditer(r"\[\[([^\]|]+)(?:\|[^\]]+)?\]\]", txt):
        tgt = m.group(1).strip()
        if tgt not in vault_md:
            print(f"  [BROKEN WIKILINK] {pn}: [[{tgt}]]")
            broken += 1
print(f"Broken wikilinks: {broken}")
assert errors == 0 and oob_count == 0 and unexpected == 0 and broken == 0
print("ASSERT OK")
