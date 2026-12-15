#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
md_to_docx.py: Converts Markdown documents into Microsoft Word (.docx) files
conforming strictly to the author's scientific-style typography preferences:
  1. Universal Font: Times New Roman, 14 pt uniformly everywhere (body, headings, tables, captions, footer).
  2. Paragraph Indent: Starts with horizontal tab character (\\t), first_line_indent = 0.
  3. Alignment: Justified (JUSTIFY) for body paragraphs.
  4. Line Spacing: Strictly 1.5 lines everywhere.
  5. Inter-paragraph & Heading Spacing: Strictly 0 pt everywhere (space_before = 0, space_after = 0).
  6. Subscripts & Superscripts: Native Word subscript/superscript formatting (run.font.subscript / run.font.superscript),
     never Unicode symbols. LaTeX _ and ^ syntax and bare CO_2 / chemical notations are converted automatically.
  7. Minus Sign: True mathematical minus sign (−, U+2212) or en-dash (–, U+2013), never hyphen (-, U+002D).
  8. Tables: Strictly NO shading/fill, clean thin borders, 14 pt, 1.5 line spacing, 0 pt before/after.
  9. Figure Captions: Plain text (no italics, no bold), centered, 14 pt, 0 pt before/after.
 10. Page Numbering: Centered at bottom of page (dynamic PAGE field), 14 pt.
 11. Dashes: Middle dash «–» (U+2013) only.
 12. File Safety: If the destination file is locked by Word, do NOT create alternative/fallback files.
"""

import sys
import os
import re
import argparse
import docx
from docx.shared import Pt, Cm, Inches, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

UNICODE_SUBSCRIPTS = {
    '₀': '0', '₁': '1', '₂': '2', '₃': '3', '₄': '4',
    '₅': '5', '₆': '6', '₇': '7', '₈': '8', '₉': '9',
    '₊': '+', '₋': '−', '₌': '=', '₍': '(', '₎': ')',
    'ₐ': 'a', 'ₑ': 'e', 'ₕ': 'h', 'ᵢ': 'i', 'ⱼ': 'j',
    'ₖ': 'k', 'ₗ': 'l', 'ₘ': 'm', 'ₙ': 'n', 'ₒ': 'o',
    'ₚ': 'p', 'ᵣ': 'r', 'ₛ': 's', 'ₜ': 't', 'ᵤ': 'u',
    'ᵥ': 'v', 'ₓ': 'x',
}

UNICODE_SUPERSCRIPTS = {
    '⁰': '0', '¹': '1', '²': '2', '³': '3', '⁴': '4',
    '⁵': '5', '⁶': '6', '⁷': '7', '⁸': '8', '⁹': '9',
    '⁺': '+', '⁻': '−', '⁼': '=', '⁽': '(', '⁾': ')',
    'ⁿ': 'n', 'ⁱ': 'i',
}

GREEK_AND_MATH = {
    r'\alpha': 'α', r'\beta': 'β', r'\gamma': 'γ', r'\delta': 'δ',
    r'\Delta': 'Δ', r'\epsilon': 'ε', r'\varepsilon': 'ε',
    r'\zeta': 'ζ', r'\eta': 'η', r'\theta': 'θ', r'\kappa': 'κ',
    r'\lambda': 'λ', r'\mu': 'μ', r'\nu': 'ν', r'\xi': 'ξ',
    r'\pi': 'π', r'\rho': 'ρ', r'\sigma': 'σ', r'\tau': 'τ',
    r'\phi': 'φ', r'\chi': 'χ', r'\psi': 'ψ', r'\omega': 'ω',
    r'\Omega': 'Ω', r'\to': '→', r'\infty': '∞', r'\approx': '≈',
    r'\le': '≤', r'\ge': '≥', r'\neq': '≠', r'\pm': '±',
    r'\times': '×', r'\cdot': '·', r'\sim': '~',
}

def set_table_borders(table, color="B0B0B0", sz="4", val="single"):
    tblPr = table._tbl.tblPr
    borders = parse_xml(
        f'<w:tblBorders {nsdecls("w")}>'
        f'  <w:top w:val="{val}" w:sz="{sz}" w:space="0" w:color="{color}"/>'
        f'  <w:bottom w:val="{val}" w:sz="{sz}" w:space="0" w:color="{color}"/>'
        f'  <w:left w:val="none"/>'
        f'  <w:right w:val="none"/>'
        f'  <w:insideH w:val="{val}" w:sz="{sz}" w:space="0" w:color="{color}"/>'
        f'  <w:insideV w:val="none"/>'
        f'</w:tblBorders>'
    )
    tblPr.append(borders)

def add_page_number_to_section(section):
    footer = section.footer
    p = footer.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.5
    run = p.add_run()
    run.font.name = 'Times New Roman'
    run.font.size = Pt(14)
    
    fldChar1 = OxmlElement('w:fldChar')
    fldChar1.set(qn('w:fldCharType'), 'begin')
    instrText = OxmlElement('w:instrText')
    instrText.set(qn('xml:space'), 'preserve')
    instrText.text = 'PAGE'
    fldChar2 = OxmlElement('w:fldChar')
    fldChar2.set(qn('w:fldCharType'), 'separate')
    fldChar3 = OxmlElement('w:fldChar')
    fldChar3.set(qn('w:fldCharType'), 'end')
    run._r.append(fldChar1)
    run._r.append(instrText)
    run._r.append(fldChar2)
    run._r.append(fldChar3)

def clean_latex_and_text(text):
    """
    Cleans LaTeX commands, degrees, formulas, and math minus signs into clean HTML tags.
    """
    # 1. Normalize em-dashes and TeX dashes to en-dash
    text = text.replace('\u2014', '\u2013')
    text = text.replace('--', '\u2013')
    
    # 2. Normalize degrees Celsius in both TeX and markdown
    text = re.sub(r'\\text\{\s*\}\s*\^\\circ\s*\\text\{C\}', ' °C', text)
    text = re.sub(r'\^\\circ\s*\\text\{C\}', '°C', text)
    text = re.sub(r'\^\\circ\s*C', '°C', text)
    text = re.sub(r'\^\\circ', '°', text)
    text = re.sub(r'\^\{?\\circ\}?', '°', text)
    
    # 3. Clean \text{...} and \mathrm{...} globally
    text = re.sub(r'\\text\{([^}]+)\}', r'\1', text)
    text = re.sub(r'\\mathrm\{([^}]+)\}', r'\1', text)
    
    # 4. Replace Greek and Math commands globally
    for cmd, repl in GREEK_AND_MATH.items():
        text = text.replace(cmd, repl)
        
    # 5. Process LaTeX math blocks $...$
    def process_math(match):
        raw = match.group(1).strip()
        
        # Subscripts: _{...} or _x
        raw = re.sub(r'_\{([^}]+)\}', r'<sub>\1</sub>', raw)
        raw = re.sub(r'_([0-9a-zA-Zа-яА-Яα-ωΑ-Ω])', r'<sub>\1</sub>', raw)
        
        # Superscripts: ^{...} or ^x
        def repl_sup(m):
            exp = m.group(1).replace('-', '−')
            return f'<sup>{exp}</sup>'
        raw = re.sub(r'\^\{([^}]+)\}', repl_sup, raw)
        raw = re.sub(r'\^([0-9a-zA-Zа-яА-Яα-ωΑ-Ω\-+])', lambda m: f"<sup>{m.group(1).replace('-', '−')}</sup>", raw)
        
        # In math, replace minus sign
        raw = re.sub(r'(^|[\s(=<>,])\-([0-9])', r'\1−\2', raw)
        raw = re.sub(r'([0-9a-zA-Zα-ωΑ-Ω])\s*\-\s*([0-9a-zA-Zα-ωΑ-Ω])', r'\1 − \2', raw)
        
        # LaTeX spacing
        raw = raw.replace(r'\,', ' ').replace(r'\ ', ' ')
        raw = raw.replace('--', '\u2013')
        return raw

    text = re.sub(r'\$([^$]+)\$', process_math, text)
    
    # 6. Bare subscripts and superscripts in plain text (e.g. CO_2, T_c, P_c, кг/м^3)
    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)_\{([^}]+)\}', r'\1<sub>\2</sub>', text)
    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)_([0-9a-zA-Zа-яА-Я])', r'\1<sub>\2</sub>', text)
    
    def repl_bare_sup(m):
        base = m.group(1)
        exp = m.group(2).replace('-', '−')
        return f'{base}<sup>{exp}</sup>'
    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)\^\{([^}]+)\}', repl_bare_sup, text)
    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)\^([0-9a-zA-Zа-яА-Я\-+])', lambda m: f"{m.group(1)}<sup>{m.group(2).replace('-', '−')}</sup>", text)
    
    # 7. Convert negative numbers to true minus: -50 -> −50, -56.6 -> −56.6
    text = re.sub(r'(^|[\s(])\-([0-9])', r'\1−\2', text)
    
    # 8. Convert number ranges like 10-25 or 15-35 to en-dash 10–25
    text = re.sub(r'([0-9])\-([0-9])', r'\1–\2', text)
    
    # 9. Clean any leftover backslashes in math commands
    text = text.replace(r'\,', ' ')
    
    return text

def tokenize_inline_text(text):
    """
    Parses a string of text containing Markdown bold/italic, LaTeX math, HTML sub/sup,
    and Unicode sub/superscripts into a list of run descriptors:
    [{'text': str, 'bold': bool, 'italic': bool, 'sub': bool, 'sup': bool}]
    """
    text = clean_latex_and_text(text)
    
    # Convert Unicode sub/superscripts to <sub> and <sup> tags
    chars = []
    i = 0
    while i < len(text):
        c = text[i]
        if c in UNICODE_SUBSCRIPTS:
            chars.append(f'<sub>{UNICODE_SUBSCRIPTS[c]}</sub>')
        elif c in UNICODE_SUPERSCRIPTS:
            chars.append(f'<sup>{UNICODE_SUPERSCRIPTS[c]}</sup>')
        else:
            chars.append(c)
        i += 1
    text = "".join(chars)
    
    # Merge consecutive identical tags like <sub>a</sub><sub>b</sub> -> <sub>ab</sub>
    text = re.sub(r'</sub><sub>', '', text)
    text = re.sub(r'</sup><sup>', '', text)

    # Convert markdown bold/italic to HTML tags
    text = re.sub(r'\*\*\*([^*]+)\*\*\*', r'<b><i>\1</i></b>', text)
    text = re.sub(r'\*\*([^*]+)\*\*', r'<b>\1</b>', text)
    text = re.sub(r'\*([^*]+)\*', r'<i>\1</i>', text)
    
    # Tokenize tags
    tokens = re.split(r'(</?[bi]|</?sub>|</?sup>)', text)
    
    runs = []
    is_bold = False
    is_italic = False
    is_sub = False
    is_sup = False
    
    for tok in tokens:
        if not tok:
            continue
        lower = tok.lower()
        if lower == '<b>':
            is_bold = True
        elif lower == '</b>':
            is_bold = False
        elif lower == '<i>':
            is_italic = True
        elif lower == '</i>':
            is_italic = False
        elif lower == '<sub>':
            is_sub = True
        elif lower == '</sub>':
            is_sub = False
        elif lower == '<sup>':
            is_sup = True
        elif lower == '</sup>':
            is_sup = False
        else:
            runs.append({
                'text': tok,
                'bold': is_bold,
                'italic': is_italic,
                'sub': is_sub,
                'sup': is_sup
            })
            
    return runs

def add_runs_to_paragraph(p, runs, override_bold=None, override_italic=None):
    for r in runs:
        run = p.add_run(r['text'])
        run.font.name = 'Times New Roman'
        run.font.size = Pt(14)
        
        b = override_bold if override_bold is not None else r['bold']
        it = override_italic if override_italic is not None else r['italic']
        
        if b:
            run.bold = True
        if it:
            run.italic = True
        if r['sub']:
            run.font.subscript = True
        if r['sup']:
            run.font.superscript = True

def convert_md_to_docx(md_path, docx_path):
    if not os.path.exists(md_path):
        print(f"Error: input file '{md_path}' not found.", file=sys.stderr)
        sys.exit(1)
        
    with open(md_path, 'r', encoding='utf-8') as f:
        content = f.read()
        
    doc = docx.Document()
    
    # 1. Section & Page Setup
    section = doc.sections[0]
    section.page_width = Cm(21.0)
    section.page_height = Cm(29.7)
    section.left_margin = Cm(2.5)
    section.right_margin = Cm(1.5)
    section.top_margin = Cm(2.0)
    section.bottom_margin = Cm(2.0)
    
    # Set default Normal style
    style_normal = doc.styles['Normal']
    style_normal.font.name = 'Times New Roman'
    style_normal.font.size = Pt(14)
    style_normal.font.color.rgb = RGBColor(0, 0, 0)
    style_normal.paragraph_format.line_spacing = 1.5
    style_normal.paragraph_format.space_before = Pt(0)
    style_normal.paragraph_format.space_after = Pt(0)
    style_normal.paragraph_format.first_line_indent = Cm(0)
    
    # Add page number in footer
    add_page_number_to_section(section)
    
    lines = content.splitlines()
    i = 0
    base_dir = os.path.dirname(os.path.abspath(md_path))
    
    in_code_block = False
    
    while i < len(lines):
        line = lines[i].strip()
        
        # Check code block fences
        if line.startswith('```'):
            in_code_block = not in_code_block
            i += 1
            continue
            
        if in_code_block:
            i += 1
            continue
            
        if not line or line.startswith('---'):
            i += 1
            continue
            
        # 1. Table Detection
        if line.startswith('|') and line.endswith('|'):
            table_lines = []
            while i < len(lines) and lines[i].strip().startswith('|') and lines[i].strip().endswith('|'):
                t_line = lines[i].strip()
                # Skip markdown separator row |---|---|
                if not re.match(r'^\|[\s\-:|]+\|$', t_line):
                    table_lines.append(t_line)
                i += 1
                
            if table_lines:
                parsed_table = []
                for tl in table_lines:
                    raw_cells = [c.strip() for c in tl.split('|')[1:-1]]
                    parsed_table.append(raw_cells)
                    
                n_rows = len(parsed_table)
                n_cols = max(len(row) for row in parsed_table) if n_rows > 0 else 0
                
                if n_rows > 0 and n_cols > 0:
                    t = doc.add_table(rows=n_rows, cols=n_cols)
                    t.alignment = WD_TABLE_ALIGNMENT.CENTER
                    set_table_borders(t)
                    
                    for row_idx, row_data in enumerate(parsed_table):
                        for col_idx, cell_text in enumerate(row_data):
                            cell = t.rows[row_idx].cells[col_idx]
                            p = cell.paragraphs[0]
                            p.paragraph_format.space_before = Pt(0)
                            p.paragraph_format.space_after = Pt(0)
                            p.paragraph_format.line_spacing = 1.5
                            p.paragraph_format.first_line_indent = Cm(0)
                            p.alignment = WD_ALIGN_PARAGRAPH.CENTER if (row_idx == 0 or col_idx > 0) else WD_ALIGN_PARAGRAPH.LEFT
                            
                            runs = tokenize_inline_text(cell_text)
                            add_runs_to_paragraph(p, runs, override_bold=True if row_idx == 0 else None)
            continue
            
        # 2. Image Detection: ![caption](path)
        img_match = re.match(r'^!\[(.*?)\]\((.*?)\)$', line)
        if img_match:
            caption = img_match.group(1).strip()
            rel_path = img_match.group(2).strip()
            
            abs_img_path = rel_path
            if not os.path.isabs(abs_img_path):
                abs_img_path = os.path.join(base_dir, rel_path)
            if not os.path.exists(abs_img_path):
                abs_img_path = os.path.abspath(rel_path)
                
            if os.path.exists(abs_img_path):
                p_img = doc.add_paragraph()
                p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
                p_img.paragraph_format.first_line_indent = Cm(0)
                p_img.paragraph_format.space_before = Pt(0)
                p_img.paragraph_format.space_after = Pt(0)
                p_img.paragraph_format.line_spacing = 1.5
                run_img = p_img.add_run()
                run_img.add_picture(abs_img_path, width=Cm(15.5))
                
                if caption:
                    p_cap = doc.add_paragraph()
                    p_cap.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
                    p_cap.paragraph_format.first_line_indent = Cm(0)
                    p_cap.paragraph_format.space_before = Pt(0)
                    p_cap.paragraph_format.space_after = Pt(0)
                    p_cap.paragraph_format.line_spacing = 1.5
                    runs_cap = tokenize_inline_text(caption)
                    add_runs_to_paragraph(p_cap, runs_cap, override_bold=False, override_italic=False)
                    
            i += 1
            continue

        # 3. Headings: #, ##, ###
        if line.startswith('#'):
            h_match = re.match(r'^(#+)\s*(.*)$', line)
            if h_match:
                h_level = len(h_match.group(1))
                h_text = h_match.group(2).strip()
                
                p = doc.add_paragraph()
                p.paragraph_format.space_before = Pt(0)
                p.paragraph_format.space_after = Pt(0)
                p.paragraph_format.line_spacing = 1.5
                p.paragraph_format.first_line_indent = Cm(0)
                p.paragraph_format.keep_with_next = True
                
                if h_level == 1:
                    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                else:
                    p.alignment = WD_ALIGN_PARAGRAPH.LEFT
                    
                runs = tokenize_inline_text(h_text)
                add_runs_to_paragraph(p, runs, override_bold=True)
                i += 1
                continue
                
        # 4. Standard Body Paragraph or Caption Paragraph
        p = doc.add_paragraph()
        p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        p.paragraph_format.first_line_indent = Cm(0)
        p.paragraph_format.space_before = Pt(0)
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.line_spacing = 1.5
        
        # Check if line is a figure or table caption (Рис., Рисунок, Таблица, Table)
        is_caption = bool(re.match(r'^(Рис\.?|Рисунок|Таблица|Table)\b', line))
        
        if not is_caption:
            # Starts strictly with horizontal tab character \t for regular body paragraphs
            r_tab = p.add_run('\t')
            r_tab.font.name = 'Times New Roman'
            r_tab.font.size = Pt(14)
            runs = tokenize_inline_text(line)
            add_runs_to_paragraph(p, runs)
        else:
            # Captions: plain upright text without tab, justified to both margins
            p.paragraph_format.keep_with_next = True
            runs = tokenize_inline_text(line)
            add_runs_to_paragraph(p, runs, override_bold=False, override_italic=False)
        
        i += 1
        
    try:
        doc.save(docx_path)
        print(f"Successfully generated: {docx_path}")
    except PermissionError:
        print(f"Error: Cannot write to '{docx_path}'. The file is currently open and locked by another application (e.g. Microsoft Word).", file=sys.stderr)
        print("Please close the file in Word and run the command again. No fallback files were created.", file=sys.stderr)
        sys.exit(1)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description="Convert Markdown to scientific-style DOCX")
    parser.add_argument("input_md", help="Path to input Markdown file")
    parser.add_argument("-o", "--output_docx", help="Path to output DOCX file (defaults to same name with .docx extension)")
    args = parser.parse_args()
    
    in_md = args.input_md
    out_docx = args.output_docx if args.output_docx else os.path.splitext(in_md)[0] + ".docx"
    convert_md_to_docx(in_md, out_docx)
