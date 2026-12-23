#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock
import zipfile
from lxml import etree

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

def find_repo_root(start: Path) -> Path:
    for cand in (start, *start.parents):
        if (cand / ".git").exists() or (cand / "AGENTS.md").is_file():
            return cand
    raise RuntimeError(f"Repository root not found from {start}")


SCRIPT_PATH = Path(__file__).resolve().parent / "md_to_docx.py"
REPO_ROOT = find_repo_root(SCRIPT_PATH.parent)
W_NS = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
M_NS = "http://schemas.openxmlformats.org/officeDocument/2006/math"
NS = {"w": W_NS, "m": M_NS}
W_TAG = f"{{{W_NS}}}"
M_TAG = f"{{{M_NS}}}"

sys.path.insert(0, str(SCRIPT_PATH.parent))
import md_to_docx  # noqa: E402


def _read_doc_xml(docx_path):
    with zipfile.ZipFile(docx_path, "r") as zf:
        return etree.fromstring(zf.read("word/document.xml"))


def _run_cli(md_text, tmp_dir, name="sample.md"):
    md_path = Path(tmp_dir) / name
    docx_path = Path(tmp_dir) / (Path(name).stem + ".docx")
    md_path.write_text(md_text, encoding="utf-8", newline="\n")
    proc = subprocess.run(
        [sys.executable, str(SCRIPT_PATH), str(md_path), "-o", str(docx_path)],
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    return proc, docx_path


class TestMdToDocxOmml(unittest.TestCase):
    def test_01_inline_omml_and_14pt(self):
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(r"Температура $T_c = 31.0\text{ }^\circ\text{C}$ и формула \(a^2 + b^2 = c^2\).", tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            omaths = root.findall(".//m:oMath", NS)
            self.assertEqual(len(omaths), 2)
            for om in omaths:
                mrs = om.findall(".//m:r", NS)
                self.assertGreater(len(mrs), 0)
                for mr in mrs:
                    sz = mr.find("./w:rPr/w:sz", NS)
                    sz_cs = mr.find("./w:rPr/w:szCs", NS)
                    self.assertIsNotNone(sz)
                    self.assertEqual(sz.get(f"{W_TAG}val"), "28")
                    self.assertIsNotNone(sz_cs)
                    self.assertEqual(sz_cs.get(f"{W_TAG}val"), "28")
                for ctrl in om.findall(".//m:ctrlPr", NS):
                    sz = ctrl.find("./w:rPr/w:sz", NS)
                    self.assertIsNotNone(sz)
                    self.assertEqual(sz.get(f"{W_TAG}val"), "28")

    def test_02_bare_formulas_stay_text(self):
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli("Свойства CO_2 при T_c и P_c, плотность кг/м^3.", tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            self.assertEqual(len(root.findall(".//m:oMath", NS)), 0)
            self.assertGreaterEqual(len(root.findall(".//w:vertAlign[@w:val='subscript']", NS)), 3)
            self.assertGreaterEqual(len(root.findall(".//w:vertAlign[@w:val='superscript']", NS)), 1)

    def test_03_display_unnumbered_and_multiline(self):
        md = (
            "$$E = mc^2$$\n\n"
            "\\[a + b = c\\]\n\n"
            "$$\n\\begin{cases}\nx + y = 1, \\\\\nx - y = 0\n\\end{cases}\n$$\n\n"
            "$$\nA = \\begin{pmatrix} 1 & 2 \\\\ 3 & 4 \\end{pmatrix}\n$$\n\n"
            "$$\n\\begin{aligned}\nu &= v + 1, \\\\\nw &= z + 2\n\\end{aligned}\n$$\n"
        )
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(md, tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            omps = root.findall(".//w:body/w:p/m:oMathPara", NS)
            self.assertEqual(len(omps), 5)
            for omp in omps:
                p = omp.getparent()
                jc = p.find("./w:pPr/w:jc", NS)
                self.assertIsNotNone(jc)
                self.assertEqual(jc.get(f"{W_TAG}val"), "center")
                self.assertEqual("".join(p.xpath("./w:r/w:t/text()", namespaces=NS)), "")

    def test_04_display_numbered_tab_stops(self):
        md = "$$E = mc^2 \\tag{1}$$\n\n\\[a + b = c\\] (2.1)\n"
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(md, tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            paras = root.findall(".//w:body/w:p", NS)
            self.assertEqual(len(paras), 2)
            self.assertEqual(len(root.findall(".//m:oMathPara", NS)), 0)
            for p, expected_tag in zip(paras, ["(1)", "(2.1)"]):
                tabs = p.findall("./w:pPr/w:tabs/w:tab", NS)
                self.assertEqual(len(tabs), 2)
                self.assertEqual(tabs[0].get(f"{W_TAG}val"), "center")
                self.assertEqual(tabs[1].get(f"{W_TAG}val"), "right")
                self.assertEqual(len(p.findall("./m:oMath", NS)), 1)
                texts = "".join(p.xpath("./w:r/w:t/text()", namespaces=NS))
                self.assertIn(expected_tag, texts)

    def test_05_continuation_no_tab_only_immediate(self):
        md = "Уравнение имеет вид\n$$P V = n R T$$\nгде $P$ – давление.\n\nНовый абзац после пустой строки.\n"
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(md, tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            paras = root.findall(".//w:body/w:p", NS)
            self.assertEqual(len(paras), 4)
            self.assertTrue(len(paras[0].findall("./w:r/w:tab", NS)) == 1)
            self.assertEqual(len(paras[1].findall("./w:r/w:tab", NS)), 0)
            self.assertEqual(len(paras[2].findall("./w:r/w:tab", NS)), 0)
            self.assertEqual(len(paras[3].findall("./w:r/w:tab", NS)), 1)

    def test_06_text_dash_in_math(self):
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(r"Диапазон ($-50\text{--}0\text{ }^\circ\text{C}$).", tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            om_texts = "".join(root.xpath(".//m:oMath//m:t/text()", namespaces=NS))
            self.assertIn("–", om_texts)
            self.assertNotIn("--", om_texts)
            self.assertNotIn("−−", om_texts)

    def test_07_escaped_and_single_dollar(self):
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(r"Цена \$100 и \$200, итог $50.", tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            self.assertEqual(len(root.findall(".//m:oMath", NS)), 0)
            txt = "".join(root.xpath(".//w:body/w:p//w:t/text()", namespaces=NS))
            self.assertIn("$100", txt)
            self.assertIn("$200", txt)
            self.assertIn("$50", txt)

    def test_08_bold_headers_table_headers_and_inline_bold(self):
        md = (
            "# Заголовок $T_c$\n\n"
            "| Параметр | Условие ($P < P_c$) |\n"
            "|---|---|\n"
            "| Давление | $P > 0$ |\n\n"
            "**Важное значение $x^*$ в расчёте.**\n"
        )
        with tempfile.TemporaryDirectory() as tmp:
            proc, out = _run_cli(md, tmp)
            self.assertEqual(proc.returncode, 0, proc.stderr)
            root = _read_doc_xml(out)
            self.assertEqual(len(root.findall(".//m:oMath", NS)), 4)
            self.assertEqual(len(root.findall(".//w:tbl//w:shd", NS)), 0)
            for om in root.findall(".//m:oMath", NS):
                self.assertEqual(len(om.findall(".//w:b", NS)), 0)
            body_ps = root.findall(".//w:body/w:p", NS)
            self.assertGreaterEqual(len(body_ps[-1].findall("./w:r/w:rPr/w:b", NS)), 2)

    def test_09_strict_fail_on_errors(self):
        bad_cases = [
            r"Сломана дробь $\frac{1}{$.",
            r"Неизвестная команда $\nonexistentcmd{x}$.",
            r"Запрещена метка $$x = 1 \label{eq:1}$$.",
            "Незакрытый блок\n$$\nx = 1\n",
        ]
        for idx, md in enumerate(bad_cases):
            with tempfile.TemporaryDirectory() as tmp:
                proc, out = _run_cli(md, tmp, name=f"bad_{idx}.md")
                self.assertEqual(proc.returncode, 1, f"Case {idx} unexpectedly succeeded")
                self.assertFalse(out.exists(), f"Case {idx} created output file despite error")

    def test_10_permission_error_no_fallback_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            md_path = Path(tmp) / "locked.md"
            docx_path = Path(tmp) / "locked.docx"
            md_path.write_text("Простой текст $x = 1$.", encoding="utf-8")
            with mock.patch("docx.document.Document.save", side_effect=PermissionError("locked")):
                with self.assertRaises(SystemExit) as cm:
                    md_to_docx.convert_md_to_docx(str(md_path), str(docx_path))
            self.assertEqual(cm.exception.code, 1)
            self.assertEqual(list(Path(tmp).glob("*.docx")), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
