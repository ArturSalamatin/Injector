# -*- coding: utf-8 -*-
"""Обёртка обратной совместимости: делегирует вызов каноническому .agents/scripts/check_registries.py."""
import runpy
from pathlib import Path

_here = Path(__file__).resolve()
_target = None
for _p in _here.parents:
    for _rel in (("scripts", "check_registries.py"), ("writing", "check_registries.py")):
        _cand = _p.joinpath(*_rel)
        if _cand.is_file() and _cand.resolve() != _here:
            _target = _cand
            break
    if _target is not None:
        break
if _target is None:
    raise SystemExit("ОШИБКА: канонический скрипт check_registries.py не найден")
if __name__ == "__main__":
    runpy.run_path(str(_target), run_name="__main__")
else:
    _ns = runpy.run_path(str(_target), run_name=__name__)
    globals().update({k: v for k, v in _ns.items() if not k.startswith("__")})
