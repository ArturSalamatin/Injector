"""Скрипт проверки инвариантов реестров литературы, bib-покрытия и wiki-ссылок."""
import argparse
import re
import sys
from pathlib import Path

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")


def find_repo_root(start: Path) -> Path:
    """Ищет корень проекта вверх по наличию .git или vault/."""
    curr = start.resolve()
    for p in [curr, *curr.parents]:
        if (p / ".git").exists() or (p / "vault").is_dir():
            return p
    return curr


def parse_args():
    parser = argparse.ArgumentParser(description="Проверка инвариантов литературы vault.")
    parser.add_argument("--note", type=str, default="", help="Имя или путь конкретной заметки для проверки")
    parser.add_argument("--root", type=str, default="", help="Корневой каталог проекта (по умолчанию определяется автоматически)")
    return parser.parse_args()


def extract_wiki_links(text: str):
    return set(re.findall(r"\[\[(.*?)\]\]", text))


def check_registries(repo_root: Path, target_note: str = ""):
    errors = []
    lit_dir = repo_root / "vault" / "knowledge" / "literature"
    idx_path = lit_dir / "index-literature.md"
    cited_path = lit_dir / "cited-references.md"
    bib_path = repo_root / "biblio" / "external.bib"

    if not idx_path.is_file():
        print(f"ОШИБКА: файл реестра не найден: {idx_path}", file=sys.stderr)
        sys.exit(1)
    if not cited_path.is_file():
        print(f"ОШИБКА: файл реестра не найден: {cited_path}", file=sys.stderr)
        sys.exit(1)

    idx_text = idx_path.read_text(encoding="utf-8")
    cited_text = cited_path.read_text(encoding="utf-8")

    idx_links = extract_wiki_links(idx_text)
    cited_links = extract_wiki_links(cited_text)

    # 1. Взаимоисключение реестров
    overlap = idx_links & cited_links
    if overlap:
        errors.append(f"Инвариант 1 нарушен: заметки присутствуют в ОБОИХ реестрах: {overlap}")
    else:
        print("Инвариант 1 (взаимоисключение): OK (пересечений нет)")

    # 2. Bib-покрытие для расширенных заметок (external.bib опционален)
    expanded_notes = list(idx_links)
    if not bib_path.is_file():
        print("[ИНФО] biblio/external.bib не найден – проверка bib-покрытия пропущена")
    else:
        bib_text = bib_path.read_text(encoding="utf-8")
        dois_in_bib = set(re.findall(r"doi\s*=\s*\{([^}]+)\}", bib_text, re.IGNORECASE))
        bib_keys = set(re.findall(r"@\w+\{([^,]+),", bib_text))

        for note_name in expanded_notes:
            note_file = lit_dir / f"{note_name}.md"
            if not note_file.exists():
                errors.append(f"Файл заметки из index-literature не найден: {note_file.name}")
                continue
            content = note_file.read_text(encoding="utf-8")
            doi_match = re.search(r'doi:\s*["\']?([^\s"\']+)["\']?', content)
            if doi_match:
                doi = doi_match.group(1).strip()
                if doi not in dois_in_bib:
                    first_word = note_name.split()[0].replace("-", "")
                    year_match = re.search(r"\b(19\d\d|20\d\d)\b", note_name)
                    year = year_match.group(1) if year_match else ""
                    key_found = any(first_word.lower() in k.lower() and year in k for k in bib_keys)
                    if not key_found:
                        errors.append(f"Bib-запись для '{note_name}' (DOI: {doi}) не найдена в external.bib")
            else:
                first_word = note_name.split()[0].replace("-", "")
                year_match = re.search(r"\b(19\d\d|20\d\d)\b", note_name)
                year = year_match.group(1) if year_match else ""
                key_found = any(first_word.lower() in k.lower() and year in k for k in bib_keys)
                if not key_found:
                    errors.append(f"Bib-запись для '{note_name}' (без DOI) не найдена в external.bib")

        print(f"Инвариант 2 (bib-покрытие): OK ({len(expanded_notes)} расширенных заметок проверено)")

    # 3. Проверка ссылок на science/*.md в References/Cited in + контроль среднего тире по всему vault/
    em_dash_notes = list((repo_root / "vault").rglob("*\u2014*.md"))
    for bad in em_dash_notes:
        errors.append(f"Файл заметки содержит длинное тире (U+2014) вместо среднего '–': {bad.relative_to(repo_root).as_posix()}")

    notes_to_check = [lit_dir / f"{Path(target_note).stem}.md"] if target_note else list(lit_dir.glob("* – *.md"))
    for f in notes_to_check:
        if not f.exists():
            errors.append(f"Целевой файл заметки не найден: {f.name}")
            continue
        txt = f.read_text(encoding="utf-8")
        for sec_name in ["References", "Ссылается на", "Cited in", "Цитируется в"]:
            sec = re.search(rf"## {sec_name}\s*\n(.*?)(?=\n## |\Z)", txt, re.DOTALL)
            if sec:
                links = extract_wiki_links(sec.group(1))
                for l in links:
                    clean_l = l.split("|")[0].strip()
                    is_internal_note = any(
                        (repo_root / "vault" / sub / f"{clean_l}.md").exists()
                        for sub in ("knowledge/science", "knowledge/math", "knowledge/physics-to-code", "atlas")
                    )
                    if is_internal_note and not clean_l.startswith("src_"):
                        errors.append(f"В заметке '{f.name}' в секции {sec_name} ссылка на внутреннюю заметку [[{clean_l}]] (должна быть в See also)")

    # 4. Проверка конкретной заметки при передаче --note
    if target_note:
        clean_target = Path(target_note).stem
        in_idx = clean_target in idx_links
        in_cited = clean_target in cited_links
        if not in_idx and not in_cited:
            errors.append(f"Заметка '{clean_target}' отсутствует в обоих реестрах (index-literature.md и cited-references.md)")
        elif in_idx and in_cited:
            errors.append(f"Заметка '{clean_target}' присутствует в обоих реестрах сразу")
        else:
            reg_name = "index-literature.md" if in_idx else "cited-references.md"
            print(f"Проверка заметки '{clean_target}': зарегистрирована в {reg_name}")

    if errors:
        print("\nОБНАРУЖЕНЫ ОШИБКИ:")
        for err in errors:
            print(f"  - {err}")
        sys.exit(1)
    else:
        print("Все инварианты реестров и связей успешно проверены!")


def main():
    args = parse_args()
    if args.root:
        repo_root = Path(args.root).resolve()
    else:
        repo_root = find_repo_root(Path(__file__).resolve().parent)
    check_registries(repo_root, args.note)


if __name__ == "__main__":
    main()
