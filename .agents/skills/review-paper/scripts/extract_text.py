# -*- coding: utf-8 -*-
"""Обёртка обратной совместимости: делегирует вызов каноническому .agents/scripts/extract_text.py."""
import runpy
from pathlib import Path

_here = Path(__file__).resolve()
_target = None
for _p in _here.parents:
    for _rel in (("scripts", "extract_text.py"), ("writing", "extract_text.py")):
        _cand = _p.joinpath(*_rel)
        if _cand.is_file() and _cand.resolve() != _here:
            _target = _cand
            break
    if _target is not None:
        break
if _target is None:
    raise SystemExit("ОШИБКА: канонический скрипт extract_text.py не найден")
runpy.run_path(str(_target), run_name="__main__")
