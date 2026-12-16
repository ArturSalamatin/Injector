# -*- coding: utf-8 -*-
"""Audit Round 7 probe: verify all #L line refs, symbols, wikilinks, relative links, and Step 1-9 PS checks."""
import os
import re
import shutil
import subprocess
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../../.."))
PLAN_PATH = os.path.join(ROOT, "vault/plans/tool-002 architecture-map-planning-integration.md")
SIM_DIR = os.path.join(ROOT, "_work/2026-12-16_tool002_r7_sim")

with open(PLAN_PATH, encoding="utf-8") as f:
    plan_text = f.read()

# 1. Check all #L references across plan (excluding future-line references inside Стало of plan-task/audit-plan if any, check repo files)
line_refs = re.findall(r"([A-Za-z0-9_./*-]+\.(?:hpp|h|cpp|md))#L(\d+)(?:-L?(\d+))?", plan_text)
print(f"Found #L references in plan: {len(line_refs)}")

def resolve_repo_file(frag):
    if os.path.exists(os.path.join(ROOT, frag)):
        return os.path.join(ROOT, frag)
    for base in ["Injector", "Injector/Model", "Injector/Model/Well", "Injector/Solver", "Injector/Grids", "Injector/Properties", "Injector/History", "LowCompressible", "GasProducer", ".agents/skills/cpp-style/references", ".agents/skills/plan-task", ".agents/skills/audit-plan", ".agents/project"]:
        cand = os.path.join(ROOT, base, frag)
        if os.path.exists(cand):
            return cand
    # recursive search in Injector
    for dp, _, fns in os.walk(os.path.join(ROOT, "Injector")):
        for fn in fns:
            p = os.path.join(dp, fn).replace("\\", "/")
            if p.endswith("/" + frag) or fn == frag:
                return os.path.join(dp, fn)
    return None

print("\n--- Checking #L line references ---")
for frag, l1_s, l2_s in sorted(set(line_refs)):
    if "*" in frag:
        continue
    path = resolve_repo_file(frag)
    if not path:
        print(f"  MISSING FILE for {frag}#L{l1_s}")
        continue
    with open(path, encoding="utf-8", errors="replace") as f:
        lines = f.read().splitlines()
    l1 = int(l1_s)
    l2 = int(l2_s) if l2_s else l1
    if l1 < 1 or l2 > len(lines):
        print(f"  OUT OF RANGE: {frag}#L{l1}-L{l2} (total {len(lines)})")
    else:
        snippet = " | ".join(lines[l1 - 1 : min(l2, l1 + 2)]).strip()
        print(f"  OK {os.path.relpath(path, ROOT)}#L{l1}" + (f"-L{l2}" if l2_s else "") + f" -> {snippet[:95]}")

# 2. Simulate all 54 blocks
step_matches = list(re.finditer(r"^### Шаг (\d+):.*$", plan_text, re.M))
target_files = {}

def load_file(rel_path):
    if rel_path not in target_files:
        full = os.path.join(ROOT, rel_path)
        if os.path.exists(full):
            with open(full, encoding="utf-8") as f:
                target_files[rel_path] = f.read()
        else:
            target_files[rel_path] = None
    return target_files[rel_path]

total_blocks = 0
errors = []
step9_ps_script = None

for idx, sm in enumerate(step_matches):
    step_num = int(sm.group(1))
    start = sm.start()
    end = step_matches[idx + 1].start() if idx + 1 < len(step_matches) else len(plan_text)
    step_body = plan_text[start:end]
    if step_num == 9:
        m_ps = re.search(r"```powershell\n(.*?)```", step_body, re.S)
        if m_ps:
            step9_ps_script = m_ps.group(1)

    izm = re.search(r"^\*\*Изменения:\*\*.*$", step_body, re.M)
    if not izm:
        continue
    chk_matches = list(re.finditer(r"^\*\*Проверка после шага:\*\*.*$", step_body, re.M))
    chk_pos = chk_matches[-1].start() if chk_matches else len(step_body)
    izm_text = step_body[izm.end():chk_pos]

    files_field = re.search(r"^\*\*Файлы:\*\*\s*`([^`]+)`", step_body, re.M)
    current_file = files_field.group(1) if files_field else None

    pos = 0
    while pos < len(izm_text):
        m_file = re.search(r"^Файл \d+:\s*`([^`]+)`", izm_text[pos:], re.M)
        m_bylo = re.search(r"^Было:\s*\n(`{3,4})\w*\n", izm_text[pos:], re.M)
        if m_file and (not m_bylo or m_file.start() < m_bylo.start()):
            current_file = m_file.group(1)
            pos += m_file.end()
            continue
        if not m_bylo:
            m_new = re.search(
                r"^Было:\s*\n\*\(файл `([^`]+)` отсутствует на диске\)\*\s*\nСтало:\s*\n(`{3,4})\w*\n",
                izm_text[pos:],
                re.M,
            )
            if m_new:
                new_file = m_new.group(1)
                fence = m_new.group(2)
                after_start = pos + m_new.end()
                m_end = re.search(rf"^{re.escape(fence)}\s*$", izm_text[after_start:], re.M)
                target_files[new_file] = izm_text[after_start:after_start + m_end.start()]
                total_blocks += 1
                pos = after_start + m_end.end()
                continue
            break

        fence = m_bylo.group(1)
        bylo_start = pos + m_bylo.end()
        m_bylo_end = re.search(rf"^{re.escape(fence)}\s*\nСтало:\s*\n(`{{3,4}})\w*\n", izm_text[bylo_start:], re.M)
        bylo_text = izm_text[bylo_start:bylo_start + m_bylo_end.start()]
        stalo_fence = m_bylo_end.group(1)
        stalo_start = bylo_start + m_bylo_end.end()
        m_stalo_end = re.search(rf"^{re.escape(stalo_fence)}\s*$", izm_text[stalo_start:], re.M)
        stalo_text = izm_text[stalo_start:stalo_start + m_stalo_end.start()]
        pos = stalo_start + m_stalo_end.end()

        total_blocks += 1
        content = load_file(current_file)
        content_lf = content.replace("\r\n", "\n")
        bylo_lf = bylo_text.replace("\r\n", "\n").rstrip("\n")
        stalo_lf = stalo_text.replace("\r\n", "\n").rstrip("\n")
        cnt = content_lf.count(bylo_lf)
        if cnt != 1:
            errors.append(f"Step {step_num} ({current_file}): count={cnt}")
        else:
            target_files[current_file] = content_lf.replace(bylo_lf, stalo_lf, 1)

print(f"\nSimulated blocks: {total_blocks}, errors: {len(errors)}")
assert not errors, errors

# 3. Check wikilinks in simulated vault/atlas/*.md against vault/ files
vault_stems = set()
for dp, _, fns in os.walk(os.path.join(ROOT, "vault")):
    for fn in fns:
        if fn.endswith(".md"):
            vault_stems.add(fn[:-3])

print("\n--- Checking wikilinks in simulated vault/atlas/*.md ---")
missing_wiki = []
for rel, content in sorted(target_files.items()):
    if rel.startswith("vault/atlas/"):
        for m in re.finditer(r"\[\[([^\]]+)\]\]", content):
            tgt = m.group(1).split("|")[0].split("#")[0].strip()
            if tgt not in vault_stems:
                missing_wiki.append((rel, tgt))
print(f"Missing wikilinks: {missing_wiki}")

# 4. Check relative markdown links in simulated .agents/ files
print("\n--- Checking relative markdown links in simulated .agents/ files ---")
missing_rel = []
for rel, content in sorted(target_files.items()):
    if rel.startswith(".agents/"):
        base_dir = os.path.dirname(os.path.join(ROOT, rel))
        for m in re.finditer(r"\[[^\]]+\]\(([^)#]+)(?:#[^)]*)?\)", content):
            href = m.group(1).strip()
            if href.startswith("http"):
                continue
            cand = os.path.normpath(os.path.join(base_dir, href))
            rel_cand = os.path.relpath(cand, ROOT).replace("\\", "/")
            if not os.path.exists(cand) and rel_cand not in target_files:
                missing_rel.append((rel, href))
print(f"Missing relative links: {missing_rel}")

# 5. Check C++ identifiers mentioned inside architecture-map.md and vault/atlas/*.md
all_cpp = ""
for top in ["Injector", "LowCompressible", "GasProducer"]:
    for dp, _, fns in os.walk(os.path.join(ROOT, top)):
        for fn in fns:
            if fn.endswith((".hpp", ".h", ".cpp")):
                with open(os.path.join(dp, fn), encoding="utf-8", errors="replace") as f:
                    all_cpp += "\n" + f.read()

arch = target_files[".agents/project/architecture-map.md"]
# extract backticked C++ tokens that look like CamelCase or snake_case symbols
tokens = set(re.findall(r"`([A-Za-z_][A-Za-z0-9_:]*)`", arch))
# ignore non-C++ / markdown / command / generic tokens
ignore = {
    "GPN", "Eigen", "SparseLU", "ArrayXX", "ArrayXXd", "Map", "Index", "shared_ptr",
    "is_same_v", "conditional_t", "ptrdiff_t", "size_t", "std", "InjectorGPN",
    "LowCompressible", "GasProducer", "LowCompressibleGPN", "GasProducerGPN",
    "BUG-002", "DEBT-002", "DEBT-003", "DEBT-004", "DEBT-005", "DEBT-006", "DEBT-007",
    "PointTD", "ColumnTD", "FieldTD", "ConstTD", "LiquidLogs", "GasHydrodynamic",
    "EqSolver", "PhasePointProperties", "PhaseFieldProperties", "GasProperties",
    "GasFaceProperties", "LiquidProperties", "LiquidFaceProperties", "IterativeSolvers",
    "BoundaryConditions", "BoundaryCondition", "CoordinateTypes", "Heat", "FullImplicit",
    "SplittingMethod", "Grids", "Properties", "Phases", "Wells", "GasWells",
    "FaceProperties", "ReservoirProduction", "Utils", "Copy", "Move", "Release",
    "BHP", "RFP", "BHR", "THP", "LC", "GP", "JT", "ZKC", "Q", "P", "T", "K", "Z", "R",
    "A", "rhs", "tau", "dt", "record", "guess", "added_unknowns_map", "r_stencils",
    "r_min", "r_max", "rows", "cols", "row", "col", "linear", "nodes", "ring",
    "p_m", "d", "f", "rho_s", "rho_m", "left_margin", "added_vars", "verticle_flux",
    "IGrid2D", "INonlinearTerm", "IJTComponent",  # concepts from cpp-style docs
}
missing_syms = []
for tok in sorted(tokens):
    if tok in ignore or len(tok) <= 2:
        continue
    leaf = tok.split("::")[-1]
    if leaf not in all_cpp:
        missing_syms.append(tok)
print(f"\nBackticked C++ tokens in architecture-map.md checked: {len(tokens)}, not found verbatim in C++: {missing_syms}")

# 6. Check Step 9 PS script in SIM_DIR
if os.path.exists(SIM_DIR):
    shutil.rmtree(SIM_DIR)
os.makedirs(SIM_DIR, exist_ok=True)
try:
    for sub in [".agents/project", ".agents/skills/plan-task", ".agents/skills/audit-plan", "vault/atlas", "vault/roadmap"]:
        shutil.copytree(os.path.join(ROOT, sub), os.path.join(SIM_DIR, sub))
    for top in ["Injector", "LowCompressible", "GasProducer"]:
        shutil.copytree(os.path.join(ROOT, top), os.path.join(SIM_DIR, top))
    for rel, content in target_files.items():
        dst = os.path.join(SIM_DIR, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, "w", encoding="utf-8", newline="\n") as f:
            f.write(content)
    ps_file = os.path.join(SIM_DIR, "run_step9.ps1")
    with open(ps_file, "w", encoding="utf-8-sig", newline="\n") as f:
        f.write("$ErrorActionPreference = 'Stop'\n" + step9_ps_script)
    proc = subprocess.run(
        ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps_file],
        cwd=SIM_DIR, capture_output=True, text=True, encoding="utf-8", errors="replace"
    )
    print(f"\nStep 9 PS script exit={proc.returncode}:\n{proc.stdout.strip()}")
    if proc.stderr:
        print("STDERR:", proc.stderr.strip())
finally:
    shutil.rmtree(SIM_DIR, ignore_errors=True)
