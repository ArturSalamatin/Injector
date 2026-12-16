# -*- coding: utf-8 -*-
"""Audit Round 6 probe: full simulation of TOOL-002 + live execution of Step 1-9 PS5.1 checks."""
import os
import re
import shutil
import subprocess
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../../.."))
PLAN_PATH = os.path.join(ROOT, "vault/plans/tool-002 architecture-map-planning-integration.md")
SIM_DIR = os.path.join(ROOT, "_work/2026-12-16_tool002_sim")

with open(PLAN_PATH, encoding="utf-8") as f:
    plan_text = f.read()

step_matches = list(re.finditer(r"^### Шаг (\d+):.*$", plan_text, re.M))
print(f"Steps found: {len(step_matches)}")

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
                if not m_end:
                    errors.append(f"Step {step_num}: unclosed Стало fence for {new_file}")
                    break
                target_files[new_file] = izm_text[after_start:after_start + m_end.start()]
                total_blocks += 1
                pos = after_start + m_end.end()
                continue
            break

        fence = m_bylo.group(1)
        bylo_start = pos + m_bylo.end()
        m_bylo_end = re.search(rf"^{re.escape(fence)}\s*\nСтало:\s*\n(`{{3,4}})\w*\n", izm_text[bylo_start:], re.M)
        if not m_bylo_end:
            errors.append(f"Step {step_num}: malformed Было/Стало block in {current_file}")
            break
        bylo_text = izm_text[bylo_start:bylo_start + m_bylo_end.start()]
        stalo_fence = m_bylo_end.group(1)
        stalo_start = bylo_start + m_bylo_end.end()
        m_stalo_end = re.search(rf"^{re.escape(stalo_fence)}\s*$", izm_text[stalo_start:], re.M)
        if not m_stalo_end:
            errors.append(f"Step {step_num}: unclosed Стало fence in {current_file}")
            break
        stalo_text = izm_text[stalo_start:stalo_start + m_stalo_end.start()]
        pos = stalo_start + m_stalo_end.end()

        total_blocks += 1
        content = load_file(current_file)
        if content is None:
            errors.append(f"Step {step_num}: file not found {current_file}")
            continue
        content_lf = content.replace("\r\n", "\n")
        bylo_lf = bylo_text.replace("\r\n", "\n").rstrip("\n")
        stalo_lf = stalo_text.replace("\r\n", "\n").rstrip("\n")
        cnt = content_lf.count(bylo_lf)
        if cnt != 1:
            errors.append(f"Step {step_num} ({current_file}): count={cnt} for:\n{bylo_lf[:120]}")
        else:
            target_files[current_file] = content_lf.replace(bylo_lf, stalo_lf, 1)

print(f"Checked blocks: {total_blocks}, errors: {len(errors)}")
assert not errors, f"Block errors: {errors}"

# Materialize simulation tree in _work/2026-12-16_tool002_sim
if os.path.exists(SIM_DIR):
    shutil.rmtree(SIM_DIR)
os.makedirs(SIM_DIR, exist_ok=True)

try:
    # Copy relevant subtrees so PS5.1 script runs against realistic files
    for sub in [".agents/project", ".agents/skills/plan-task", ".agents/skills/audit-plan", "vault/atlas", "vault/roadmap"]:
        src = os.path.join(ROOT, sub)
        dst = os.path.join(SIM_DIR, sub)
        if os.path.exists(src):
            shutil.copytree(src, dst)
    for top in ["Injector", "LowCompressible", "GasProducer"]:
        src = os.path.join(ROOT, top)
        dst = os.path.join(SIM_DIR, top)
        shutil.copytree(src, dst)

    # Write simulated modified files (LF or CRLF? Keep LF for .md except AGENTS.md check both)
    for rel, content in target_files.items():
        dst = os.path.join(SIM_DIR, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, "w", encoding="utf-8", newline="\n") as f:
            f.write(content)

    # Run Step 9 PS script in SIM_DIR (AS-IS from the updated plan!)
    assert step9_ps_script, "Step 9 PS script not extracted!"
    ps_file = os.path.join(SIM_DIR, "run_step9.ps1")
    with open(ps_file, "w", encoding="utf-8-sig", newline="\n") as f:
        f.write("$ErrorActionPreference = 'Stop'\n" + step9_ps_script)

    proc = subprocess.run(
        ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps_file],
        cwd=SIM_DIR,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    print("\n--- Step 9 PowerShell output (AS-IS from plan) ---")
    print("EXIT:", proc.returncode)
    print(proc.stdout)
    if proc.stderr:
        print("STDERR:", proc.stderr)
    assert proc.returncode == 0, f"Step 9 script failed with rc={proc.returncode}"

    # Check Step 1-8 post-step checks in SIM_DIR
    step_checks = {
        "Step1_arch": 'Test-Path .agents/project/architecture-map.md; (Select-String -Path .agents/project/architecture-map.md -Pattern "\\u2014").Count',
        "Step2_agents": '(Get-Item AGENTS.md).Length; (Get-Item AGENTS.md).Length -le 24000; (Select-String -Path AGENTS.md -Pattern "\\u2014").LineNumber',
        "Step4_atlas": 'python -c "import glob, re; print(sum(re.sub(r\'\\[\\[[^\\]]+\\]\\]\',\'\',open(p,encoding=\'utf-8\').read()).count(\'\\u2014\') for p in glob.glob(\'vault/atlas/*.md\')))"',
        "Step5_neg": 'Select-String -Path ".agents/skills/plan-task/SKILL.md",".agents/skills/plan-task/references/common.md" -Pattern "checklist:|manuscripts|chapters:|6 сло|в 5 реестрах|выводы глав|затронутые главы|biblio/\\*\\.py|текста работы"',
        "Step5_pos": '(Select-String -Path ".agents/skills/plan-task/SKILL.md",".agents/skills/plan-task/references/common.md" -Pattern "architecture-map|check_cpp_style").Count',
        "Step6_neg": 'Select-String -Path ".agents/skills/plan-task/references/type-feat.md",".agents/skills/plan-task/references/type-debt.md" -Pattern "Draft/|\\u2014"',
        "Step6_pos": '(Select-String -Path ".agents/skills/plan-task/references/type-feat.md",".agents/skills/plan-task/references/type-debt.md" -Pattern "architecture-map|check_cpp_style").Count',
        "Step7_neg": 'Select-String -Path ".agents/skills/plan-task/references/type-bug.md",".agents/skills/plan-task/references/type-val.md",".agents/skills/plan-task/references/type-res.md" -CaseSensitive -Pattern "1\\.1\\.9|плёнк|Bi_m|выводые|защит|\\bположени|achievement_fig|Figs/src|/review-math|/review-formal|/review-content|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП|\\u2014"',
        "Step8_pos": '(Select-String -Path ".agents/skills/audit-plan/SKILL.md",".agents/skills/audit-plan/references/*.md" -Pattern "architecture-map|check_cpp_style|cpp-style").Count',
        "Step8_neg": 'Select-String -Path ".agents/skills/audit-plan/references/*.md" -Pattern "text-check\\.py|рукописи статей|\\u2014"',
    }
    print("--- Step 1-8 checks (SIM_DIR) ---")
    for name, cmd in step_checks.items():
        p = subprocess.run(["powershell", "-NoProfile", "-Command", cmd], cwd=SIM_DIR, capture_output=True, text=True, encoding="utf-8", errors="replace")
        print(f"{name}: rc={p.returncode}, out={p.stdout.strip()!r}, err={p.stderr.strip()!r}")
        assert p.returncode == 0

    # Extra wide scan on modified .agents/skills/ files for ANY leftover suspicious words
    print("\n--- Wide scan of modified .agents/skills/ files ---")
    wide_re = re.compile(
        r"6 сло|5 реестр|глав[аеуыи]|защит|диссертац|автореферат|рукопис|положен|оппонент|"
        r"t_\{?sc\}?|a_\{?sc\}?|плёнк|Bi_m|Draft/|achievement_fig|Figs/src|text-check\.py|manuscript|checklist:"
    )
    for rel, content in sorted(target_files.items()):
        if rel.startswith(".agents/skills/"):
            for ln, line in enumerate(content.splitlines(), 1):
                for m in wide_re.finditer(line):
                    print(f"  HIT {rel}:{ln} [{m.group(0)}]: {line.strip()[:120]}")
finally:
    shutil.rmtree(SIM_DIR, ignore_errors=True)
print("PROBE_R6_DONE")
