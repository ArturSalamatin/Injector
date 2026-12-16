import os
import re
import glob

ROOT = os.path.abspath(".")
PLAN_PATH = os.path.join(ROOT, "vault", "plans", "tool-002 architecture-map-planning-integration.md")

with open(PLAN_PATH, "r", encoding="utf-8") as f:
    plan_text = f.read()

lines = plan_text.splitlines()

# 1. Verify Injector/ header counts
hpp_files = glob.glob(os.path.join(ROOT, "Injector", "**", "*.hpp"), recursive=True)
h_files = glob.glob(os.path.join(ROOT, "Injector", "**", "*.h"), recursive=True)
cpp_files = glob.glob(os.path.join(ROOT, "Injector", "**", "*.cpp"), recursive=True)
test_cpp = glob.glob(os.path.join(ROOT, "tests", "*_test.cpp"))
print(f"Injector: {len(hpp_files)} .hpp + {len(h_files)} .h = {len(hpp_files)+len(h_files)}, {len(cpp_files)} .cpp; tests/*_test.cpp = {len(test_cpp)}")

# 2. Parse steps and extract Было/Стало blocks per file
current_step = None
current_file = None

# File mapping in steps
step_files_map = {
    2: "AGENTS.md",
}

def extract_blocks(text):
    # Match Было: followed by code fence (3 or 4 backticks) and Стало: followed by code fence
    blocks = []
    pos = 0
    lines_list = text.splitlines(keepends=True)
    i = 0
    cur_step = 0
    cur_file = None
    while i < len(lines_list):
        line = lines_list[i].rstrip("\r\n")
        m_step = re.match(r"^### Шаг (\d+):", line)
        if m_step:
            cur_step = int(m_step.group(1))
            if cur_step == 2:
                cur_file = "AGENTS.md"
            else:
                cur_file = None
        m_file = re.match(r"^Файл \d+:\s*`([^`]+)`", line)
        if m_file:
            cur_file = m_file.group(1)
        if line == "Было:":
            if i + 1 < len(lines_list) and lines_list[i+1].startswith("`"):
                fence = re.match(r"^(`+)", lines_list[i+1]).group(1)
                j = i + 2
                was_lines = []
                while j < len(lines_list) and not lines_list[j].rstrip("\r\n") == fence:
                    was_lines.append(lines_list[j])
                    j += 1
                was_text = "".join(was_lines).rstrip("\r\n")
                # Check Стало:
                k = j + 1
                while k < len(lines_list) and lines_list[k].strip() == "":
                    k += 1
                now_text = None
                if k < len(lines_list) and lines_list[k].rstrip("\r\n") == "Стало:":
                    fence2 = re.match(r"^(`+)", lines_list[k+1]).group(1)
                    m = k + 2
                    now_lines = []
                    while m < len(lines_list) and not lines_list[m].rstrip("\r\n") == fence2:
                        now_lines.append(lines_list[m])
                        m += 1
                    now_text = "".join(now_lines).rstrip("\r\n")
                    i = m
                blocks.append((cur_step, cur_file, i + 1, was_text, now_text))
        i += 1
    return blocks

blocks = extract_blocks(plan_text)
print(f"Extracted {len(blocks)} Was/Now blocks")

file_contents_after = {}
for step, rel_path, line_no, was, now in blocks:
    full_path = os.path.join(ROOT, rel_path)
    if not os.path.exists(full_path):
        print(f"[ERROR] Step {step} line {line_no}: file missing: {rel_path}")
        continue
    if rel_path not in file_contents_after:
        with open(full_path, "r", encoding="utf-8") as f:
            file_contents_after[rel_path] = f.read()
    with open(full_path, "r", encoding="utf-8") as f:
        disk_text = f.read().replace("\r\n", "\n")
    was_norm = was.replace("\r\n", "\n")
    cnt = disk_text.count(was_norm)
    if cnt != 1:
        print(f"[ERROR] Step {step} line {line_no} ({rel_path}): Было match count = {cnt}")
        print("  FIRST LINE:", repr(was_norm.splitlines()[0] if was_norm else ""))
    else:
        print(f"[OK] Step {step} line {line_no} ({rel_path}): exact unique match (len={len(was_norm)})")
        if now is not None:
            cur_after = file_contents_after[rel_path].replace("\r\n", "\n")
            if cur_after.count(was_norm) != 1:
                print(f"[ERROR] Step {step} line {line_no} ({rel_path}): sequential apply failed! count={cur_after.count(was_norm)}")
            else:
                file_contents_after[rel_path] = cur_after.replace(was_norm, now.replace("\r\n", "\n"), 1)

# Check Step 1 architecture-map.md
# Extract Step 1 Стало:
m_s1 = re.search(r"### Шаг 1:.*?Стало:\r?\n````markdown\r?\n(.*?)\r?\n````", plan_text, re.S)
if m_s1:
    arch_map = m_s1.group(1).replace("\r\n", "\n")
    file_contents_after[".agents/project/architecture-map.md"] = arch_map
    print(f"Step 1 architecture-map.md extracted: {len(arch_map)} bytes, {len(arch_map.splitlines())} lines")
else:
    print("[ERROR] Could not extract Step 1 architecture-map.md")

# Check AGENTS.md size after
if "AGENTS.md" in file_contents_after:
    agents_after = file_contents_after["AGENTS.md"]
    # Note CRLF vs LF on disk
    with open(os.path.join(ROOT, "AGENTS.md"), "rb") as f:
        raw = f.read()
    print(f"AGENTS.md disk bytes={len(raw)} (CRLF={raw.count(b'\\r\\n')}), simulated LF bytes={len(agents_after.encode('utf-8'))}, est CRLF bytes={len(agents_after.replace(chr(10), chr(13)+chr(10)).encode('utf-8'))}")

# Check all paths in architecture-map.md
if ".agents/project/architecture-map.md" in file_contents_after:
    am = file_contents_after[".agents/project/architecture-map.md"]
    # Find paths like Grids/..., Model/..., Solver/..., Properties/..., History/..., LowCompressible/..., GasProducer/...
    rel_paths = set()
    for m in re.finditer(r"`((?:Injector/|LowCompressible/|GasProducer/|Grids/|Properties/|History/|Model/|Solver/|Collector/|Phases/|Hydrodynamic/|ReservoirProduction/|Well/|GasWell/|Heat/|FullImplicit/|SplittingMethod/|Map/)[^`\s*,{}]+)`", am):
        p = m.group(1)
        rel_paths.add(p)
    print(f"\nChecking {len(rel_paths)} path references in architecture-map.md:")
    for p in sorted(rel_paths):
        if "*" in p:
            continue
        candidates = [p, os.path.join("Injector", p), os.path.join("Injector/Model", p), os.path.join("Injector/Model/Well", p), os.path.join("Injector/Model/Hydrodynamic", p)]
        found = any(os.path.exists(os.path.join(ROOT, c)) for c in candidates)
        if not found:
            print(f"  [MISSING PATH] {p}")

# Check foreign traces and em-dash in ALL target files AFTER simulation
patterns = [
    r"1\.1\.9", r"плёнк", r"Bi_m", r"Draft/", r"выводые", r"защит", r"диссертац",
    r"автореферат", r"achievement_fig", r"Figs/src", r"/review-math", r"/review-formal",
    r"/review-content", r"manuscript", r"checklist:", r"text-check\.py",
    r"глав", r"положен", r"аннотац", r"оппонент", r"рукопис", r"монодисперс",
    r"t_\{sc\}", r"a_\{sc\}", r"\\mathrm\{Pe\}", r"M \\to \\infty", r"\\sigma \\to 0",
    r"\u2014"
]
combined = re.compile("|".join(patterns))

all_skill_files = (
    [".agents/skills/plan-task/SKILL.md"] +
    glob.glob(".agents/skills/plan-task/references/*.md") +
    [".agents/skills/audit-plan/SKILL.md"] +
    glob.glob(".agents/skills/audit-plan/references/*.md") +
    glob.glob("vault/atlas/*.md") +
    ["AGENTS.md"]
)
print("\nChecking remaining patterns AFTER simulation across all files:")
for rel in sorted(all_skill_files):
    rel_norm = rel.replace("\\", "/")
    txt = file_contents_after.get(rel_norm)
    if txt is None:
        with open(os.path.join(ROOT, rel_norm), "r", encoding="utf-8") as f:
            txt = f.read()
    hits = []
    for idx, ln in enumerate(txt.splitlines(), 1):
        for m in combined.finditer(ln):
            hits.append((idx, m.group(0), ln.strip()[:120]))
    if hits:
        print(f"  [{rel_norm}] {len(hits)} hits:")
        for idx, tok, preview in hits:
            print(f"    L{idx} ({tok}): {preview}")

# Check wikilinks in updated vault/atlas/*.md
vault_md = {os.path.splitext(os.path.basename(p))[0]: p for p in glob.glob(os.path.join(ROOT, "vault", "**", "*.md"), recursive=True)}
print("\nChecking wikilinks in simulated vault/atlas/*.md:")
for rel in sorted(glob.glob("vault/atlas/*.md")):
    rel_norm = rel.replace("\\", "/")
    txt = file_contents_after[rel_norm]
    for m in re.finditer(r"\[\[([^\]|]+)(?:\|[^\]]+)?\]\]", txt):
        target = m.group(1).strip()
        if target not in vault_md:
            print(f"  [BROKEN WIKILINK] in {rel_norm}: [[{target}]]")
print("Done.")
