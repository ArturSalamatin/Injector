import glob
import os
import re
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../../.."))
PLAN_PATH = os.path.join(ROOT, "vault/plans/tool-002 architecture-map-planning-integration.md")

with open(PLAN_PATH, encoding="utf-8") as f:
    plan_text = f.read()

# Split plan into steps
step_matches = list(re.finditer(r"^### Шаг (\d+):.*$", plan_text, re.M))
print(f"Found {len(step_matches)} steps")

# Extract Было/Стало pairs per step and target file
# Pattern: either "Файл N: `<path>`" or single "**Файлы:** `<path>`"
target_files_content = {}

def load_file(rel_path):
    if rel_path not in target_files_content:
        full = os.path.join(ROOT, rel_path)
        if os.path.exists(full):
            with open(full, encoding="utf-8") as f:
                target_files_content[rel_path] = f.read()
        else:
            target_files_content[rel_path] = None
    return target_files_content[rel_path]

total_blocks = 0
errors = []

for idx, sm in enumerate(step_matches):
    step_num = int(sm.group(1))
    start = sm.start()
    end = step_matches[idx + 1].start() if idx + 1 < len(step_matches) else len(plan_text)
    step_body = plan_text[start:end]

    # Find **Изменения:** section and the step's trailing **Проверка после шага:**
    izm = re.search(r"^\*\*Изменения:\*\*.*$", step_body, re.M)
    if not izm:
        continue
    chk_matches = list(re.finditer(r"^\*\*Проверка после шага:\*\*.*$", step_body, re.M))
    chk_pos = chk_matches[-1].start() if chk_matches else len(step_body)
    izm_text = step_body[izm.end():chk_pos]

    # Determine default file if no "Файл N:"
    files_field = re.search(r"^\*\*Файлы:\*\*\s*`([^`]+)`", step_body, re.M)
    current_file = files_field.group(1) if files_field else None

    # Parse tokens in izm_text: Файл N: `path` and Было:/Стало: blocks
    pos = 0
    while pos < len(izm_text):
        m_file = re.search(r"^Файл \d+:\s*`([^`]+)`", izm_text[pos:], re.M)
        m_bylo = re.search(r"^Было:\s*\n(`{3,4})\w*\n", izm_text[pos:], re.M)
        if m_file and (not m_bylo or m_file.start() < m_bylo.start()):
            current_file = m_file.group(1)
            pos += m_file.end()
            continue
        if not m_bylo:
            # Check Step 1 special case: *(файл ... отсутствует на диске)*
            m_new = re.search(r"^Было:\s*\n\*\(файл `([^`]+)` отсутствует на диске\)\*\s*\nСтало:\s*\n(`{3,4})\w*\n", izm_text[pos:], re.M)
            if m_new:
                new_file = m_new.group(1)
                fence = m_new.group(2)
                after_start = pos + m_new.end()
                m_end = re.search(rf"^{re.escape(fence)}\s*$", izm_text[after_start:], re.M)
                if not m_end:
                    errors.append(f"Step {step_num}: unclosed Стало fence for new file {new_file}")
                    break
                new_content = izm_text[after_start:after_start + m_end.start()]
                target_files_content[new_file] = new_content
                total_blocks += 1
                print(f"Step {step_num}: NEW FILE {new_file} ({len(new_content)} chars)")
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
        # normalize CRLF -> LF just in case
        content_lf = content.replace("\r\n", "\n")
        bylo_lf = bylo_text.replace("\r\n", "\n").rstrip("\n")
        stalo_lf = stalo_text.replace("\r\n", "\n").rstrip("\n")
        cnt = content_lf.count(bylo_lf)
        if cnt == 0:
            errors.append(f"Step {step_num} ({current_file}): Было NOT FOUND:\n{bylo_lf[:120]}")
        elif cnt > 1:
            errors.append(f"Step {step_num} ({current_file}): Было NOT UNIQUE (count={cnt}):\n{bylo_lf[:120]}")
        else:
            target_files_content[current_file] = content_lf.replace(bylo_lf, stalo_lf, 1)

print(f"Total Было/Стало blocks checked: {total_blocks}")
if errors:
    print("BLOCK ERRORS:")
    for e in errors:
        print("  ERROR:", e)
else:
    print("ALL Было/Стало BLOCKS MATCHED 100% AND APPLIED CLEANLY!")

# Post-simulation checks
print("\n--- Post-simulation checks ---")
agents_len = len(target_files_content["AGENTS.md"].encode("utf-8"))
print(f"Simulated AGENTS.md UTF-8 bytes: {agents_len} (with CRLF approx: {agents_len + target_files_content['AGENTS.md'].count(chr(10))})")

# Check broad foreign traces on all modified files
broad_pattern = re.compile(
    r"1\.1\.9|плёнк|Bi_m|Draft/|выводые|защит|диссертац|автореферат|achievement_fig|Figs/src|"
    r"/review-math|/review-formal|/review-content|manuscript|checklist:|text-check\.py|"
    r"biblio/\*\.py|текста работы|CPR|GMRES|BiCGStab|LGMRES|IMPES|ОФП|"
    r"положен|оппонент|монодисперс|Пекле|массообмен|t_\{?sc\}?|a_\{?sc\}?|"
    r"\bглав[аеуыи]\b|рукопис"
)

for rel, text in sorted(target_files_content.items()):
    if text is None:
        continue
    for i, line in enumerate(text.splitlines(), 1):
        m = broad_pattern.search(line)
        if m:
            print(f"TRACE HIT {rel}:{i} [{m.group(0)}]: {line.strip()[:120]}")
        if "\u2014" in line:
            line_no_wiki = re.sub(r"\[\[[^\]]+\]\]", "", line)
            if "\u2014" in line_no_wiki:
                print(f"EM-DASH {rel}:{i}: {line.strip()[:120]}")

# Check all relative .md / .py / .hpp / .h / .cpp links in modified files
print("\n--- Checking referenced paths in architecture-map.md and skills ---")
arch = target_files_content[".agents/project/architecture-map.md"]
# Check all .hpp/.h/.cpp paths in architecture-map.md
all_repo_headers = set()
for base_dir in ["Injector", "LowCompressible", "GasProducer"]:
    for dp, _, fns in os.walk(os.path.join(ROOT, base_dir)):
        for fn in fns:
            if fn.endswith((".hpp", ".h", ".cpp")):
                rel_p = os.path.relpath(os.path.join(dp, fn), ROOT).replace("\\", "/")
                all_repo_headers.add(rel_p)

map_paths = sorted(set(m.group(0) for m in re.finditer(r"[A-Za-z0-9_./*-]+\.(?:hpp|h|cpp)", arch) if "*" not in m.group(0)))
missing_map = [p for p in map_paths if not any(h == p or h.endswith("/" + p) for h in all_repo_headers)]
print(f"architecture-map.md paths: {len(map_paths)}, missing: {missing_map}")

# Also check if any path in architecture-map.md matches MULTIPLE headers ambiguously when written short
ambig = [p for p in map_paths if sum(1 for h in all_repo_headers if h == p or h.endswith("/" + p)) > 1]
print(f"architecture-map.md ambiguous short paths: {ambig}")

# Check wikilinks in vault/atlas/*.md
all_vault_notes = set()
for dp, _, fns in os.walk(os.path.join(ROOT, "vault")):
    for fn in fns:
        if fn.endswith(".md"):
            all_vault_notes.add(fn[:-3])

for rel, text in sorted(target_files_content.items()):
    if rel.startswith("vault/atlas/") and text:
        for m in re.finditer(r"\[\[([^\]|]+)(?:\|[^\]]+)?\]\]", text):
            target = m.group(1).strip()
            if target not in all_vault_notes and not os.path.exists(os.path.join(ROOT, target)):
                print(f"BROKEN WIKILINK in {rel}: [[{target}]]")

# Check markdown links [text](relpath) in modified .agents/ files
for rel, text in sorted(target_files_content.items()):
    if rel.startswith(".agents/") and text:
        base_dir = os.path.dirname(os.path.join(ROOT, rel))
        for m in re.finditer(r"\[[^\]]+\]\(([^)#]+)(?:#[^)]+)?\)", text):
            link = m.group(1).strip()
            if link.startswith(("http://", "https://")):
                continue
            resolved = os.path.normpath(os.path.join(base_dir, link))
            if not os.path.exists(resolved):
                print(f"BROKEN MD LINK in {rel}: {link} -> {resolved}")

# Check .agents/project/... or .agents/scripts/... paths mentioned in backticks in modified .agents/ and AGENTS.md
for rel, text in sorted(target_files_content.items()):
    if (rel.startswith(".agents/") or rel == "AGENTS.md") and text:
        for m in re.finditer(r"`(\.agents/[A-Za-z0-9_./-]+\.(?:md|py))`", text):
            p = m.group(1)
            # exclude architecture-map.md which is created in step 1 (already in target_files_content)
            if p not in target_files_content and not os.path.exists(os.path.join(ROOT, p)):
                print(f"MISSING .agents/ PATH in {rel}: `{p}`")
