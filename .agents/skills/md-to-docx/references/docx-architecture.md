# OpenXML Architecture and Technical Reference for md-to-docx

This document provides technical background on Word OpenXML generation via python-docx used by the `md-to-docx` skill.

---

## 1. Document Structure & Package Model

Word `.docx` packages follow the ECMA-376 / ISO/IEC 29500 standard:
* `word/document.xml`: Contains document body `<w:body>` consisting of `<w:p>` (paragraphs) and `<w:tbl>` (tables).
* `word/footer1.xml`: Connected via `r:id` in `word/_rels/document.xml.rels` to render page footers.
* `word/media/`: Embedded raster or vector images.

---

## 2. Dynamic Page Numbering in Footers

Word calculates page numbers on rendering using complex field characters (`<w:fldChar>`):

```python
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
```

---

## 3. Table Borders and Zero-Shading Enforcement

In ECMA-376 OpenXML, table background shading is controlled by `<w:shd>` elements in cell property tags `<w:tcPr>`.
* To enforce **no shading**, `<w:shd>` is omitted entirely.
* Borders are injected directly into `<w:tblPr>` via `<w:tblBorders>`:

```python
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
```

---

## 4. Subscript and Superscript Runs

Word runs store vertical alignment overrides in run properties `<w:rPr>` via `<w:vertAlign w:val="subscript"/>` or `<w:vertAlign w:val="superscript"/>`.
In python-docx:
```python
run.font.subscript = True   # generates <w:vertAlign w:val="subscript"/>
run.font.superscript = True # generates <w:vertAlign w:val="superscript"/>
```

---

## 5. File Locking Handling

On Windows, Microsoft Word obtains an exclusive write lock on open `.docx` files.
Attempts to save to an open document raise `PermissionError`.
The skill enforces a strict no-duplication policy:
```python
try:
    doc.save(docx_path)
    print(f"Successfully generated: {docx_path}")
except PermissionError:
    print(f"Error: Cannot write to '{docx_path}'. The file is currently open and locked by another application (e.g. Microsoft Word).", file=sys.stderr)
    print("Please close the file in Word and run the command again. No fallback files were created.", file=sys.stderr)
    sys.exit(1)
```
No `*_new.docx` or `copy.docx` files are generated.

---

## 6. Native Word OMML Equations & MathType Compatibility

* **Batch Conversion Pipeline:** All unique inline (`$...$`, `\(...\)`) and display (`$$...$$`, `\[...\]`) formulas are collected during block parsing and converted in a single `pandoc -f markdown-raw_tex+tex_math_dollars -t docx -o -` pass via `stdin`/`BytesIO`. If `pandoc` is absent from `PATH` and standard install paths, `md_to_docx.py` falls back to `latex2mathml` + `MML2OMML.XSL` (`lxml.etree.XSLT`) with strict checks against unparsed `\` commands. Syntax or conversion errors from `pandoc` always terminate execution with code `1` (never falling back to text).
* **Inline vs. Display OMML:**
  * Inline math and numbered display equations inject `<m:oMath>` directly into `<w:p>` (wrapping `<m:oMathPara>` around tab-positioned equations breaks single-line tab alignment in Word).
  * Unnumbered display equations inject `<m:oMathPara><m:oMathParaPr><m:jc m:val="center"/></m:oMathParaPr><m:oMath>...</m:oMath></m:oMathPara>` into a centered `<w:p>`.
* **14 pt Size Enforcement:** Word defaults OMML nodes without run properties to 11 pt. `enforce_omml_14pt()` deep-copies each OMML element and injects `<w:rPr><w:rFonts w:ascii="Cambria Math" w:hAnsi="Cambria Math"/><w:sz w:val="28"/><w:szCs w:val="28"/></w:rPr>` into every `<m:r>` (after `<m:rPr>`) and as `<m:ctrlPr>` inside all 19 structural OMML container property tags (`<m:fPr>`, `<m:naryPr>`, `<m:sSubPr>`, `<m:sSupPr>`, `<m:dPr>`, `<m:mPr>`, etc.).
* **Tab Stops for Numbered Equations:** Computed dynamically from `section.page_width - section.left_margin - section.right_margin` (`17.0 cm` / `9639 dxa` under standard A4 margins), adding `WD_TAB_ALIGNMENT.CENTER` at `text_width // 2` (`4819 dxa`) and `WD_TAB_ALIGNMENT.RIGHT` at `text_width` (`9639 dxa`).
