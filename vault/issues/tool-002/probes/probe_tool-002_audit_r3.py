import glob
import os
import re
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = os.path.abspath(".")
PLAN_PATH = os.path.join(ROOT, "vault", "plans", "tool-002 architecture-map-planning-integration.md")

with open(PLAN_PATH, "r", encoding="utf-8") as f:
    plan_text = f.read()

# 1. Extract Step 1 (architecture-map.md)
m_s1 = re.search(r"### Шаг 1:.*?Стало:\r?\n````markdown\r?\n(.*?)\r?\n````", plan_text, re.S)
assert m_s1, "Cannot extract Step 1"
arch_map = m_s1.group(1).replace("\r\n", "\n")

# Compare regex in Step 9 vs all .hpp/.h/.cpp paths in architecture-map.md
step9_regex = re.compile(r"(Injector|LowCompressible|GasProducer)/[A-Za-z0-9_/]+\.(?:hpp|h|cpp)")
step9_matches = sorted(set(m.group(0) for m in step9_regex.finditer(arch_map)))
print(f"=== 1. STEP 9 $mapPaths COVERAGE ===")
print(f"Step 9 regex matches ({len(step9_matches)}): {step9_matches}")

all_cpp_paths = sorted(set(re.findall(r"[A-Za-z0-9_./*-]+\.(?:hpp|h|cpp)", arch_map)))
bases = [
    "",
    "Injector",
    "Injector/Model",
    "Injector/Model/Collector",
    "Injector/Model/Phases",
    "Injector/Model/Hydrodynamic",
    "Injector/Model/ReservoirProduction",
    "Injector/Model/Well",
    "Injector/Model/Heat",
    "Injector/Grids",
    "Injector/Properties",
    "Injector/History",
    "Injector/Solver",
]

def resolve_cpp(p):
    if "*" in p:
        return "GLOB"
    for b in bases:
        cand = os.path.join(ROOT, b, p) if b else os.path.join(ROOT, p)
        if os.path.exists(cand):
            return os.path.relpath(cand, ROOT).replace("\\", "/")
    return None

unresolved_cpp = []
resolved_cpp = []
for p in all_cpp_paths:
    r = resolve_cpp(p)
    if r is None:
        unresolved_cpp.append(p)
    else:
        resolved_cpp.append((p, r))

print(f"Total C++ path tokens in architecture-map.md: {len(all_cpp_paths)}")
print(f"Resolved: {len(resolved_cpp)}, Unresolved: {len(unresolved_cpp)}")
if unresolved_cpp:
    print("  UNRESOLVED:", unresolved_cpp)

# Check .md paths in architecture-map.md
all_md_paths = sorted(set(re.findall(r"(?:\.agents|vault)/[A-Za-z0-9_./-]+\.md", arch_map)))
missing_md = [p for p in all_md_paths if not os.path.exists(os.path.join(ROOT, p))]
print(f"MD paths in architecture-map.md: {len(all_md_paths)}, Missing: {missing_md}")

# 2. Simulate all 53 blocks and check ALL skill files & vault/atlas for subtle leftovers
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
file_after = {}
for step, rel_path, line_no, was, now in blocks:
    full_path = os.path.join(ROOT, rel_path)
    if rel_path not in file_after:
        with open(full_path, "r", encoding="utf-8") as f:
            file_after[rel_path] = f.read().replace("\r\n", "\n")
    was_n = was.replace("\r\n", "\n")
    now_n = now.replace("\r\n", "\n")
    assert file_after[rel_path].count(was_n) == 1, f"Failed block at Step {step} {rel_path}"
    file_after[rel_path] = file_after[rel_path].replace(was_n, now_n, 1)

print("\n=== 2. EXTENDED SCAN OF SKILLS AFTER SIMULATION ===")
suspicious_patterns = [
    r"6 сло",
    r"5 реестр",
    r"0\.115",
    r"11\.5",
    r"неразрешённых ссылок",
    r"страницы лога",
    r"разбор лога",
    r"сравнение stdout",
    r"глав[аыуе]",
    r"рукопис",
    r"защит",
    r"положен",
    r"аннотац",
    r"специальност",
    r"плёнк",
    r"text-check\.py",
    r"build\\",
    r"ctest --test-dir build\b",
    r"scripts/\*\.py",
    r"biblio/\*\.py",
    r"Draft/",
    r"manuscript",
]
comb_re = re.compile("|".join(suspicious_patterns), re.I)

skill_files = (
    [".agents/skills/plan-task/SKILL.md", ".agents/skills/audit-plan/SKILL.md"] +
    sorted(glob.glob(".agents/skills/plan-task/references/*.md")) +
    sorted(glob.glob(".agents/skills/audit-plan/references/*.md"))
)

for p in skill_files:
    pn = p.replace("\\", "/")
    txt = file_after.get(pn) or open(os.path.join(ROOT, pn), encoding="utf-8").read()
    hits = []
    for idx, ln in enumerate(txt.splitlines(), 1):
        for m in comb_re.finditer(ln):
            hits.append((idx, m.group(0), ln.strip()[:120]))
    if hits:
        print(f"[{pn}] ({len(hits)} hits):")
        for idx, tok, snippet in hits:
            print(f"  L{idx} ({tok}): {snippet}")

print("\n=== 3. CHECK SPECIFIC SYMBOLS IN INJECTOR ===")
sym_checks = [
    ("Injector/Model/Well/Well.hpp", "IWellDesign"),
    ("Injector/Model/Well/Well.hpp", "Well_Explicit"),
    ("Injector/Model/Well/Well.hpp", "Well_KH"),
    ("Injector/Model/Well/DefaultWellNmerics.hpp", "DefaultWellNumerics"),
    ("Injector/Model/Phases/GasPhaseProperties.hpp", "VolumetricHeatcapacity"),
    ("Injector/Model/Well/GasWell/WellBottomHolePressureControl.hpp", "WellBHPControl"),
    ("Injector/Model/Well/GasWell/WellSurfacePressureControl.hpp", "pressure_bc_type"),
    ("Injector/Solver/EquationView.hpp", "BaseSolverData"),
    ("Injector/Solver/EquationView.hpp", "BaseNonlinearSolver"),
    ("Injector/Model/ReservoirProduction/SolverUtils.hpp", "make_corrected_capacity_term"),
    ("Injector/Grids/Defines.h", "cMapGridNodeValues2D"),
]
for fp, sym in sym_checks:
    txt = open(os.path.join(ROOT, fp), encoding="utf-8").read()
    ok = sym in txt
    print(f"  {fp} :: {sym} -> {'OK' if ok else 'MISSING!'}")
    assert ok, f"Missing {sym} in {fp}"

print("\n=== 4. CHECK RELATIVE LINKS IN SKILLS & VAULT ===")
# Verify markdown links [text](./path) in plan-task and audit-plan
for p in skill_files:
    pn = p.replace("\\", "/")
    txt = file_after.get(pn) or open(os.path.join(ROOT, pn), encoding="utf-8").read()
    base_dir = os.path.dirname(os.path.join(ROOT, pn))
    for m in re.finditer(r"\[[^\]]+\]\((\./[^)]+)\)", txt):
        rel = m.group(1)
        tgt = os.path.normpath(os.path.join(base_dir, rel))
        assert os.path.exists(tgt), f"Broken relative link in {pn}: {rel}"

print("PROBE R3 ASSERT OK")
