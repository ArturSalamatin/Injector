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
import io
import copy
import shutil
import zipfile
import argparse
import subprocess
import docx
from lxml import etree
from docx.shared import Pt, Cm, Emu, Inches, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

MATH_MARKER_RE = re.compile(r'\uE000(\d+)\uE001')
ESC_DOLLAR_TOKEN = '\uE002'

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

def fatal_math_error(message):
    print(f"Error (math): {message}", file=sys.stderr)
    sys.exit(1)


def normalize_text_dashes_in_math(latex):
    """Replace em-dash and '--' with en-dash (U+2013) strictly inside \\text{...}."""
    out = []
    i = 0
    n = len(latex)
    while i < n:
        if latex.startswith(r'\text{', i):
            out.append(r'\text{')
            i += 6
            depth = 1
            buf = []
            while i < n and depth > 0:
                ch = latex[i]
                if ch == '{':
                    depth += 1
                    buf.append(ch)
                elif ch == '}':
                    depth -= 1
                    if depth == 0:
                        inner = ''.join(buf).replace('\u2014', '\u2013').replace('--', '\u2013')
                        out.append(inner)
                        out.append('}')
                    else:
                        buf.append(ch)
                else:
                    buf.append(ch)
                i += 1
            if depth > 0:
                out.append(''.join(buf))
        else:
            out.append(latex[i])
            i += 1
    return ''.join(out)


def validate_and_prepare_latex(latex, context):
    cleaned = latex.strip()
    if not cleaned:
        fatal_math_error(f"Empty LaTeX formula at {context}.")
    if re.search(r'\\label\s*\{', cleaned):
        fatal_math_error(f"\\label{{...}} is forbidden in Markdown-to-DOCX formulas ({context}): {cleaned}")
    return normalize_text_dashes_in_math(cleaned)


def extract_display_equation_tag(latex, trailing_tag, line_num):
    """Extract \\tag{...} or \\tag*{...} from display LaTeX and merge with trailing (N)."""
    found_tag = None
    out = []
    i = 0
    n = len(latex)
    while i < n:
        is_star = latex.startswith(r'\tag*{', i)
        is_plain = (not is_star) and latex.startswith(r'\tag{', i)
        if is_star or is_plain:
            prefix_len = 6 if is_star else 5
            j = i + prefix_len
            depth = 1
            buf = []
            while j < n and depth > 0:
                ch = latex[j]
                if ch == '{':
                    depth += 1
                    buf.append(ch)
                elif ch == '}':
                    depth -= 1
                    if depth > 0:
                        buf.append(ch)
                else:
                    buf.append(ch)
                j += 1
            if depth != 0:
                fatal_math_error(f"Unclosed \\tag{{...}} at line {line_num}: {latex}")
            raw_tag = ''.join(buf).strip()
            if not raw_tag:
                fatal_math_error(f"Empty \\tag{{...}} at line {line_num}: {latex}")
            formatted = raw_tag if is_star else (raw_tag if (raw_tag.startswith('(') and raw_tag.endswith(')')) else f'({raw_tag})')
            if found_tag is not None:
                fatal_math_error(f"Multiple \\tag commands in one equation at line {line_num}: {latex}")
            found_tag = formatted
            i = j
        else:
            out.append(latex[i])
            i += 1

    if found_tag is not None and trailing_tag is not None:
        fatal_math_error(f"Conflicting equation numbers (both \\tag and trailing {trailing_tag}) at line {line_num}.")
    final_tag = found_tag if found_tag is not None else trailing_tag
    return ''.join(out).strip(), final_tag


def _find_unescaped_delimiter(text, delim, start_pos):
    i = start_pos
    n = len(text)
    while i < n:
        if text[i] == '\\':
            i += 2
            continue
        if text.startswith(delim, i):
            return i
        i += 1
    return -1


def extract_inline_math_segments(text, math_bucket, line_num):
    """
    Isolates inline ($...$, \\(...\\)) and inline-block ($$...$$, \\[...\\]) math
    into PUA markers \\uE000<idx>\\uE001 before any prose normalization runs.
    """
    out = []
    i = 0
    n = len(text)
    while i < n:
        if text.startswith(r'\$', i):
            out.append(ESC_DOLLAR_TOKEN)
            i += 2
        elif text.startswith('$$', i):
            end = _find_unescaped_delimiter(text, '$$', i + 2)
            if end == -1:
                fatal_math_error(f"Unclosed '$$' delimiter at line {line_num}.")
            body = validate_and_prepare_latex(text[i + 2:end], f"line {line_num}")
            mid = len(math_bucket)
            math_bucket.append(('inline', body))
            out.append(f'\uE000{mid}\uE001')
            i = end + 2
        elif text.startswith(r'\[', i):
            end = text.find(r'\]', i + 2)
            if end == -1:
                fatal_math_error(f"Unclosed '\\[' delimiter at line {line_num}.")
            body = validate_and_prepare_latex(text[i + 2:end], f"line {line_num}")
            mid = len(math_bucket)
            math_bucket.append(('inline', body))
            out.append(f'\uE000{mid}\uE001')
            i = end + 2
        elif text.startswith(r'\(', i):
            end = text.find(r'\)', i + 2)
            if end == -1:
                fatal_math_error(f"Unclosed '\\(' delimiter at line {line_num}.")
            body = validate_and_prepare_latex(text[i + 2:end], f"line {line_num}")
            mid = len(math_bucket)
            math_bucket.append(('inline', body))
            out.append(f'\uE000{mid}\uE001')
            i = end + 2
        elif text[i] == '$':
            end = _find_unescaped_delimiter(text, '$', i + 1)
            # Treat single '$' in prose (no closing '$') safely as literal text
            if end == -1:
                out.append('$')
                i += 1
            else:
                body = validate_and_prepare_latex(text[i + 1:end], f"line {line_num}")
                mid = len(math_bucket)
                math_bucket.append(('inline', body))
                out.append(f'\uE000{mid}\uE001')
                i = end + 1
        else:
            out.append(text[i])
            i += 1
    return ''.join(out)


def clean_text_only(text):
    """
    Cleans plain prose (already isolated from LaTeX math markers):
    en-dashes, bare CO_2/T_c/кг/м^3 sub/superscripts, negative numbers, and numeric ranges.
    """
    text = text.replace('\u2014', '\u2013')
    text = text.replace('--', '\u2013')

    # Bare degree/TeX remnants outside math (compatibility)
    text = re.sub(r'\\text\{\s*\}\s*\^\\circ\s*\\text\{C\}', ' °C', text)
    text = re.sub(r'\^\\circ\s*\\text\{C\}', '°C', text)
    text = re.sub(r'\^\\circ\s*C', '°C', text)
    text = re.sub(r'\^\{?\\circ\}?', '°', text)
    text = re.sub(r'\\text\{([^}]+)\}', r'\1', text)
    text = re.sub(r'\\mathrm\{([^}]+)\}', r'\1', text)
    for cmd, repl in GREEK_AND_MATH.items():
        text = text.replace(cmd, repl)

    # Bare subscripts and superscripts in plain text (e.g. CO_2, T_c, P_c, кг/м^3)
    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)_\{([^}]+)\}', r'\1<sub>\2</sub>', text)
    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)_([0-9a-zA-Zа-яА-Я])', r'\1<sub>\2</sub>', text)

    def repl_bare_sup(m):
        base = m.group(1)
        exp = m.group(2).replace('-', '−')
        return f'{base}<sup>{exp}</sup>'

    text = re.sub(r'([A-Za-zА-Яа-я0-9]+)\^\{([^}]+)\}', repl_bare_sup, text)
    text = re.sub(
        r'([A-Za-zА-Яа-я0-9]+)\^([0-9a-zA-Zа-яА-Я\-+])',
        lambda m: f"{m.group(1)}<sup>{m.group(2).replace('-', '−')}</sup>",
        text,
    )

    # Negative numbers and numeric ranges in prose
    text = re.sub(r'(^|[\s(])\-([0-9])', r'\1−\2', text)
    text = re.sub(r'([0-9])\-([0-9])', r'\1–\2', text)
    text = text.replace(r'\,', ' ')
    text = text.replace(ESC_DOLLAR_TOKEN, '$')
    return text


def tokenize_inline_text(text, math_bucket, line_num=0):
    """
    Tokenizes text with inline OMML math placeholders, Markdown bold/italic,
    HTML sub/sup, and Unicode sub/superscripts into:
    [{'type': 'text', 'text': str, 'bold': bool, 'italic': bool, 'sub': bool, 'sup': bool}
     | {'type': 'math', 'math_id': int}]
    """
    text = extract_inline_math_segments(text, math_bucket, line_num)
    text = clean_text_only(text)

    chars = []
    for c in text:
        if c in UNICODE_SUBSCRIPTS:
            chars.append(f'<sub>{UNICODE_SUBSCRIPTS[c]}</sub>')
        elif c in UNICODE_SUPERSCRIPTS:
            chars.append(f'<sup>{UNICODE_SUPERSCRIPTS[c]}</sup>')
        else:
            chars.append(c)
    text = "".join(chars)

    text = re.sub(r'</sub><sub>', '', text)
    text = re.sub(r'</sup><sup>', '', text)

    text = re.sub(r'\*\*\*([^*]+)\*\*\*', r'<b><i>\1</i></b>', text)
    text = re.sub(r'\*\*([^*]+)\*\*', r'<b>\1</b>', text)
    text = re.sub(r'\*([^*]+)\*', r'<i>\1</i>', text)

    tokens = re.split(r'(</?[bi]>|</?sub>|</?sup>|\uE000\d+\uE001)', text)

    runs = []
    is_bold = False
    is_italic = False
    is_sub = False
    is_sup = False

    for tok in tokens:
        if not tok:
            continue
        m_math = MATH_MARKER_RE.fullmatch(tok)
        if m_math:
            runs.append({'type': 'math', 'math_id': int(m_math.group(1))})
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
                'type': 'text',
                'text': tok,
                'bold': is_bold,
                'italic': is_italic,
                'sub': is_sub,
                'sup': is_sup,
            })

    return runs


def parse_display_block(lines, start_idx, math_bucket):
    """
    Detects single-line or multi-line display equation blocks ($$...$$ or \\[...\\])
    starting at start_idx. Returns (block_dict, next_idx) or (None, start_idx).
    """
    stripped = lines[start_idx].strip()
    if stripped.startswith('$$'):
        open_delim, close_delim = '$$', '$$'
    elif stripped.startswith(r'\['):
        open_delim, close_delim = r'\[', r'\]'
    else:
        return None, start_idx

    line_num = start_idx + 1
    after_open = stripped[len(open_delim):]

    close_pat = re.escape(close_delim)
    m_single = re.match(
        rf'^(.*){close_pat}\s*([.,;:])?(?:\s*(\([^()\n]+\)))?$',
        after_open,
    )
    if m_single and close_delim not in m_single.group(1):
        raw_body = m_single.group(1)
        punct = m_single.group(2) or ''
        trailing_tag = m_single.group(3)
        next_idx = start_idx + 1
    else:
        if close_delim in after_open:
            return None, start_idx
        body_lines = [after_open] if after_open.strip() else []
        j = start_idx + 1
        found_close = False
        punct = ''
        trailing_tag = None
        while j < len(lines):
            cur = lines[j].strip()
            m_close = re.match(
                rf'^(.*){close_pat}\s*([.,;:])?(?:\s*(\([^()\n]+\)))?$',
                cur,
            )
            if m_close:
                if m_close.group(1).strip():
                    body_lines.append(m_close.group(1))
                punct = m_close.group(2) or ''
                trailing_tag = m_close.group(3)
                found_close = True
                next_idx = j + 1
                break
            body_lines.append(lines[j].rstrip())
            j += 1
        if not found_close:
            fatal_math_error(f"Unclosed display math block '{open_delim}' starting at line {line_num}.")
        raw_body = '\n'.join(body_lines)

    body_no_tag, eq_tag = extract_display_equation_tag(raw_body, trailing_tag, line_num)
    if punct:
        body_no_tag = f"{body_no_tag}{punct}"
    prepared = validate_and_prepare_latex(body_no_tag, f"display block line {line_num}")
    mid = len(math_bucket)
    math_bucket.append(('display', prepared))
    return {'kind': 'display_math', 'math_id': mid, 'tag': eq_tag, 'line_num': line_num}, next_idx

W_NS = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
M_NS = "http://schemas.openxmlformats.org/officeDocument/2006/math"
W_TAG = f"{{{W_NS}}}"
M_TAG = f"{{{M_NS}}}"
MML2OMML_XSL = os.environ.get("MML2OMML_XSL", r"C:\Program Files\Microsoft Office\root\Office16\MML2OMML.XSL")

OMML_CONTAINER_TO_PR = {
    f"{M_TAG}f": f"{M_TAG}fPr",
    f"{M_TAG}nary": f"{M_TAG}naryPr",
    f"{M_TAG}d": f"{M_TAG}dPr",
    f"{M_TAG}rad": f"{M_TAG}radPr",
    f"{M_TAG}func": f"{M_TAG}funcPr",
    f"{M_TAG}limLow": f"{M_TAG}limLowPr",
    f"{M_TAG}limUpp": f"{M_TAG}limUppPr",
    f"{M_TAG}sPre": f"{M_TAG}sPrePr",
    f"{M_TAG}sSub": f"{M_TAG}sSubPr",
    f"{M_TAG}sSup": f"{M_TAG}sSupPr",
    f"{M_TAG}sSubSup": f"{M_TAG}sSubSupPr",
    f"{M_TAG}bar": f"{M_TAG}barPr",
    f"{M_TAG}acc": f"{M_TAG}accPr",
    f"{M_TAG}box": f"{M_TAG}boxPr",
    f"{M_TAG}borderBox": f"{M_TAG}borderBoxPr",
    f"{M_TAG}eqArr": f"{M_TAG}eqArrPr",
    f"{M_TAG}groupChr": f"{M_TAG}groupChrPr",
    f"{M_TAG}m": f"{M_TAG}mPr",
    f"{M_TAG}phant": f"{M_TAG}phantPr",
}


def _find_pandoc():
    exe = shutil.which("pandoc")
    if exe and os.path.exists(exe):
        return exe
    win_default = os.path.expandvars(r"%LOCALAPPDATA%\Pandoc\pandoc.exe")
    if os.path.exists(win_default):
        return win_default
    return None


def _collapse_display_latex_for_pandoc(latex):
    cleaned_lines = []
    for raw_line in latex.splitlines():
        # Strip unescaped LaTeX % comments
        line = re.sub(r'(?<!\\)%.*$', '', raw_line).strip()
        if line:
            cleaned_lines.append(line)
    return ' '.join(cleaned_lines)


def _make_omml_rpr_14pt(font_name="Cambria Math", sz_half_pt="28"):
    rpr = etree.Element(f"{W_TAG}rPr")
    rfonts = etree.SubElement(rpr, f"{W_TAG}rFonts")
    rfonts.set(f"{W_TAG}ascii", font_name)
    rfonts.set(f"{W_TAG}hAnsi", font_name)
    sz = etree.SubElement(rpr, f"{W_TAG}sz")
    sz.set(f"{W_TAG}val", sz_half_pt)
    sz_cs = etree.SubElement(rpr, f"{W_TAG}szCs")
    sz_cs.set(f"{W_TAG}val", sz_half_pt)
    return rpr


def enforce_omml_14pt(omml_elem):
    """Deep-copies an OMML element and sets Cambria Math 14 pt on all <m:r> and <m:ctrlPr>."""
    cloned = copy.deepcopy(omml_elem)
    for mr in cloned.xpath(".//m:r", namespaces={"m": M_NS}):
        for old in mr.findall(f"{W_TAG}rPr"):
            mr.remove(old)
        mr_pr = mr.find(f"{M_TAG}rPr")
        new_rpr = _make_omml_rpr_14pt()
        if mr_pr is not None:
            idx = list(mr).index(mr_pr) + 1
            mr.insert(idx, new_rpr)
        else:
            mr.insert(0, new_rpr)

    for elem in cloned.iter():
        pr_tag = OMML_CONTAINER_TO_PR.get(elem.tag)
        if pr_tag:
            pr_elem = elem.find(pr_tag)
            if pr_elem is None:
                pr_elem = etree.Element(pr_tag)
                elem.insert(0, pr_elem)
            ctrl_pr = pr_elem.find(f"{M_TAG}ctrlPr")
            if ctrl_pr is None:
                ctrl_pr = etree.SubElement(pr_elem, f"{M_TAG}ctrlPr")
            for old in ctrl_pr.findall(f"{W_TAG}rPr"):
                ctrl_pr.remove(old)
            ctrl_pr.insert(0, _make_omml_rpr_14pt())
    return cloned


def _convert_via_pandoc_batch(unique_requests, pandoc_exe):
    md_blocks = []
    for idx, (kind, latex) in enumerate(unique_requests):
        marker = f"EQMARKER_{idx}:"
        if kind == 'inline':
            md_blocks.append(f"{marker} ${latex.strip()}$")
        else:
            collapsed = _collapse_display_latex_for_pandoc(latex)
            if not collapsed:
                fatal_math_error(f"Empty display formula at batch index {idx}.")
            md_blocks.append(f"{marker}\n\n$${collapsed}$$")
    md_payload = "\n\n".join(md_blocks) + "\n"

    proc = subprocess.run(
        [pandoc_exe, "-f", "markdown-raw_tex+tex_math_dollars", "-t", "docx", "-o", "-"],
        input=md_payload.encode("utf-8"),
        capture_output=True,
        timeout=60,
    )
    stderr_txt = proc.stderr.decode("utf-8", errors="replace").strip()
    if proc.returncode != 0 or not proc.stdout:
        fatal_math_error(f"Pandoc failed (rc={proc.returncode}): {stderr_txt}")
    if "Could not convert TeX math" in stderr_txt:
        fatal_math_error(f"Pandoc TeX math conversion error:\n{stderr_txt}")

    with zipfile.ZipFile(io.BytesIO(proc.stdout), "r") as zf:
        root = etree.fromstring(zf.read("word/document.xml"))

    ns = {"w": W_NS, "m": M_NS}
    paras = root.findall(".//w:body/w:p", ns)
    marker_to_idx = {f"EQMARKER_{idx}:": idx for idx in range(len(unique_requests))}
    results = {}

    p_i = 0
    while p_i < len(paras):
        p = paras[p_i]
        txt = "".join(p.xpath(".//w:t/text()", namespaces=ns)).strip()
        matched_idx = None
        for m_prefix, m_idx in marker_to_idx.items():
            if txt.startswith(m_prefix):
                matched_idx = m_idx
                break
        if matched_idx is not None:
            kind, latex = unique_requests[matched_idx]
            if kind == 'inline':
                omaths = p.findall(".//m:oMath", ns)
                if len(omaths) != 1 or p.findall(".//m:oMathPara", ns):
                    fatal_math_error(f"Inline formula #{matched_idx} failed OMML conversion: {latex}")
                results[(kind, latex)] = omaths[0]
            else:
                if p_i + 1 >= len(paras):
                    fatal_math_error(f"Missing display paragraph for formula #{matched_idx}: {latex}")
                next_p = paras[p_i + 1]
                omath_paras = next_p.findall(".//m:oMathPara", ns)
                if len(omath_paras) != 1 or len(omath_paras[0].findall(f"{M_TAG}oMath")) != 1:
                    fatal_math_error(f"Display formula #{matched_idx} failed OMML conversion: {latex}")
                results[(kind, latex)] = omath_paras[0]
                p_i += 1
        p_i += 1

    if len(results) != len(unique_requests):
        missing = [req for req in unique_requests if req not in results]
        fatal_math_error(f"Missing converted OMML for {len(missing)} formula(s): {missing[0]}")
    return results


def _convert_via_latex2mathml_fallback(unique_requests):
    try:
        import latex2mathml.converter
    except ImportError:
        fatal_math_error("Neither 'pandoc' executable nor Python package 'latex2mathml' is available.")
    if not os.path.exists(MML2OMML_XSL):
        fatal_math_error(f"Fallback XSLT stylesheet not found: '{MML2OMML_XSL}'.")

    transform = etree.XSLT(etree.parse(MML2OMML_XSL))
    results = {}
    for kind, latex in unique_requests:
        try:
            mml_str = latex2mathml.converter.convert(latex)
            mml_tree = etree.fromstring(mml_str.encode("utf-8"))
            omml_doc = transform(mml_tree)
            omml_root = omml_doc.getroot()
        except Exception as exc:
            fatal_math_error(f"Fallback LaTeX->OMML conversion failed for '{latex}': {exc}")

        if omml_root is None or omml_root.tag != f"{M_TAG}oMath":
            fatal_math_error(f"Fallback XSLT produced invalid OMML root for '{latex}'.")
        # Guard against silently passed unknown commands like \nonexistentcmd
        for mt in omml_root.xpath(".//m:t/text()", namespaces={"m": M_NS}):
            if "\\" in mt:
                fatal_math_error(f"Unrecognized LaTeX command '{mt}' in fallback OMML for '{latex}'.")

        if kind == 'inline':
            results[(kind, latex)] = omml_root
        else:
            omp = etree.Element(f"{M_TAG}oMathPara", nsmap={"m": M_NS})
            omp_pr = etree.SubElement(omp, f"{M_TAG}oMathParaPr")
            jc = etree.SubElement(omp_pr, f"{M_TAG}jc")
            jc.set(f"{M_TAG}val", "center")
            omp.append(omml_root)
            results[(kind, latex)] = omp
    return results


def batch_convert_math_to_omml(math_bucket):
    if not math_bucket:
        return []
    unique_requests = []
    seen = set()
    for req in math_bucket:
        if req not in seen:
            seen.add(req)
            unique_requests.append(req)

    pandoc_exe = _find_pandoc()
    if pandoc_exe is not None:
        omml_map = _convert_via_pandoc_batch(unique_requests, pandoc_exe)
    else:
        omml_map = _convert_via_latex2mathml_fallback(unique_requests)

    return [omml_map[req] for req in math_bucket]


def add_runs_to_paragraph(p, runs, math_elements, override_bold=None, override_italic=None):
    for r in runs:
        if r['type'] == 'math':
            omml_node = enforce_omml_14pt(math_elements[r['math_id']])
            p._p.append(omml_node)
            continue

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


def _configure_base_paragraph(p):
    p.paragraph_format.first_line_indent = Cm(0)
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.5


def convert_md_to_docx(md_path, docx_path):
    if not os.path.exists(md_path):
        print(f"Error: input file '{md_path}' not found.", file=sys.stderr)
        sys.exit(1)

    with open(md_path, 'r', encoding='utf-8-sig') as f:
        content = f.read()

    lines = content.splitlines()
    base_dir = os.path.dirname(os.path.abspath(md_path))
    math_bucket = []
    blocks = []

    i = 0
    in_code_block = False
    after_display_no_blank = False

    while i < len(lines):
        line = lines[i].strip()

        if line.startswith('```'):
            in_code_block = not in_code_block
            after_display_no_blank = False
            i += 1
            continue

        if in_code_block:
            i += 1
            continue

        if not line or line.startswith('---'):
            after_display_no_blank = False
            i += 1
            continue

        # 1. Display Math Block ($$...$$ or \[...\])
        disp_block, next_i = parse_display_block(lines, i, math_bucket)
        if disp_block is not None:
            blocks.append(disp_block)
            after_display_no_blank = True
            i = next_i
            continue

        # 2. Table Detection
        if line.startswith('|') and line.endswith('|'):
            after_display_no_blank = False
            table_start_line = i + 1
            table_lines = []
            while i < len(lines) and lines[i].strip().startswith('|') and lines[i].strip().endswith('|'):
                t_line = lines[i].strip()
                if not re.match(r'^\|[\s\-:|]+\|$', t_line):
                    table_lines.append(t_line)
                i += 1

            if table_lines:
                parsed_rows = []
                for row_idx, tl in enumerate(table_lines):
                    raw_cells = [c.strip() for c in tl.split('|')[1:-1]]
                    parsed_rows.append([tokenize_inline_text(c, math_bucket, table_start_line + row_idx) for c in raw_cells])
                blocks.append({'kind': 'table', 'rows': parsed_rows})
            continue

        # 3. Image Detection: ![caption](path)
        img_match = re.match(r'^!\[(.*?)\]\((.*?)\)$', line)
        if img_match:
            after_display_no_blank = False
            caption = img_match.group(1).strip()
            rel_path = img_match.group(2).strip()
            abs_img_path = rel_path
            if not os.path.isabs(abs_img_path):
                abs_img_path = os.path.join(base_dir, rel_path)
            if not os.path.exists(abs_img_path):
                abs_img_path = os.path.abspath(rel_path)

            cap_runs = tokenize_inline_text(caption, math_bucket, i + 1) if caption else None
            blocks.append({'kind': 'image', 'path': abs_img_path, 'caption_runs': cap_runs})
            i += 1
            continue

        # 4. Headings: #, ##, ###
        if line.startswith('#'):
            h_match = re.match(r'^(#+)\s*(.*)$', line)
            if h_match:
                after_display_no_blank = False
                h_level = len(h_match.group(1))
                h_text = h_match.group(2).strip()
                blocks.append({
                    'kind': 'heading',
                    'level': h_level,
                    'runs': tokenize_inline_text(h_text, math_bucket, i + 1),
                })
                i += 1
                continue

        # 5. Standard Body Paragraph or Caption Paragraph
        is_caption = bool(re.match(r'^(Рис\.?|Рисунок|Таблица|Table)\b', line))
        no_indent = False if is_caption else after_display_no_blank
        after_display_no_blank = False
        blocks.append({
            'kind': 'paragraph',
            'is_caption': is_caption,
            'no_indent': no_indent,
            'runs': tokenize_inline_text(line, math_bucket, i + 1),
        })
        i += 1

    # Batch convert all collected LaTeX formulas into OMML (fails fast with exit(1) on error)
    math_elements = batch_convert_math_to_omml(math_bucket)

    doc = docx.Document()
    section = doc.sections[0]
    section.page_width = Cm(21.0)
    section.page_height = Cm(29.7)
    section.left_margin = Cm(2.5)
    section.right_margin = Cm(1.5)
    section.top_margin = Cm(2.0)
    section.bottom_margin = Cm(2.0)

    style_normal = doc.styles['Normal']
    style_normal.font.name = 'Times New Roman'
    style_normal.font.size = Pt(14)
    style_normal.font.color.rgb = RGBColor(0, 0, 0)
    style_normal.paragraph_format.line_spacing = 1.5
    style_normal.paragraph_format.space_before = Pt(0)
    style_normal.paragraph_format.space_after = Pt(0)
    style_normal.paragraph_format.first_line_indent = Cm(0)

    add_page_number_to_section(section)
    text_width = Emu(section.page_width - section.left_margin - section.right_margin)

    for blk in blocks:
        kind = blk['kind']
        if kind == 'display_math':
            p = doc.add_paragraph()
            _configure_base_paragraph(p)
            omml_para = math_elements[blk['math_id']]
            if blk['tag'] is None:
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                p._p.append(enforce_omml_14pt(omml_para))
            else:
                p.alignment = WD_ALIGN_PARAGRAPH.LEFT
                p.paragraph_format.tab_stops.add_tab_stop(Emu(text_width // 2), WD_TAB_ALIGNMENT.CENTER)
                p.paragraph_format.tab_stops.add_tab_stop(text_width, WD_TAB_ALIGNMENT.RIGHT)

                r_tab1 = p.add_run('\t')
                r_tab1.font.name = 'Times New Roman'
                r_tab1.font.size = Pt(14)

                inner_omath = omml_para.find(f"{M_TAG}oMath")
                if inner_omath is None:
                    inner_omath = omml_para
                p._p.append(enforce_omml_14pt(inner_omath))

                r_tab2 = p.add_run(f"\t{blk['tag']}")
                r_tab2.font.name = 'Times New Roman'
                r_tab2.font.size = Pt(14)
        elif kind == 'table':
            parsed_rows = blk['rows']
            n_rows = len(parsed_rows)
            n_cols = max(len(row) for row in parsed_rows) if n_rows > 0 else 0
            if n_rows > 0 and n_cols > 0:
                t = doc.add_table(rows=n_rows, cols=n_cols)
                t.alignment = WD_TABLE_ALIGNMENT.CENTER
                set_table_borders(t)
                for row_idx, row_cells in enumerate(parsed_rows):
                    for col_idx, cell_runs in enumerate(row_cells):
                        cell = t.rows[row_idx].cells[col_idx]
                        p = cell.paragraphs[0]
                        _configure_base_paragraph(p)
                        p.alignment = WD_ALIGN_PARAGRAPH.CENTER if (row_idx == 0 or col_idx > 0) else WD_ALIGN_PARAGRAPH.LEFT
                        add_runs_to_paragraph(p, cell_runs, math_elements, override_bold=True if row_idx == 0 else None)
        elif kind == 'image':
            if os.path.exists(blk['path']):
                p_img = doc.add_paragraph()
                p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
                _configure_base_paragraph(p_img)
                run_img = p_img.add_run()
                run_img.add_picture(blk['path'], width=Cm(15.5))
                if blk['caption_runs']:
                    p_cap = doc.add_paragraph()
                    p_cap.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
                    _configure_base_paragraph(p_cap)
                    add_runs_to_paragraph(p_cap, blk['caption_runs'], math_elements, override_bold=False, override_italic=False)
        elif kind == 'heading':
            p = doc.add_paragraph()
            _configure_base_paragraph(p)
            p.paragraph_format.keep_with_next = True
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER if blk['level'] == 1 else WD_ALIGN_PARAGRAPH.LEFT
            add_runs_to_paragraph(p, blk['runs'], math_elements, override_bold=True)
        elif kind == 'paragraph':
            p = doc.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
            _configure_base_paragraph(p)
            if blk['is_caption']:
                p.paragraph_format.keep_with_next = True
                add_runs_to_paragraph(p, blk['runs'], math_elements, override_bold=False, override_italic=False)
            else:
                if not blk['no_indent']:
                    r_tab = p.add_run('\t')
                    r_tab.font.name = 'Times New Roman'
                    r_tab.font.size = Pt(14)
                add_runs_to_paragraph(p, blk['runs'], math_elements)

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
