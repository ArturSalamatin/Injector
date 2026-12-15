#!/usr/bin/env python3
# -*- coding: utf-8 -*-
r"""Универсальный каркас символьной верификации правых частей ОДУ и якобианов (SymPy -> Код).

Назначение:
  Символьно задаёт систему дифференциальных уравнений по формулам проекта,
  вычисляет аналитический оператор / матрицу Якоби через SymPy
  и сравнивает её с численной реализацией в коде в наборе контрольных точек.

Адаптация под проект:
  Замените демонстрационную систему в build_symbolic_system() на уравнения
  вашей модели (из .agents/project/models-and-notation.md, vault/atlas/ и vault/knowledge/) и передайте функцию вычисления якобиана из Injector/.

Использование:
  python verify_ode_symbolic.py --self-test
"""

from __future__ import annotations

import argparse
import sys

try:
    import numpy as np
    import sympy as sp
except ImportError as exc:
    print(f"[ERROR] Для работы скрипта требуются пакеты numpy и sympy: {exc}", file=sys.stderr)
    sys.exit(1)


def build_symbolic_system():
    """Эталонная демонстрационная модель: затухающий гармонический осциллятор.

    Уравнения:
      dy1/dt = y2
      dy2/dt = -2 * zeta * omega * y2 - omega**2 * y1
    Замените эту функцию уравнениями целевой модели проекта.
    """
    y1, y2, omega, zeta = sp.symbols("y1 y2 omega zeta", real=True)
    state = sp.Matrix([y1, y2])
    rhs = sp.Matrix([y2, -2 * zeta * omega * y2 - (omega ** 2) * y1])
    jacobian = rhs.jacobian(state)
    return (omega, zeta), state, rhs, jacobian


def compare_with_numerical_jacobian(get_jac_func, n_samples: int = 25, tol: float = 1e-12) -> float:
    """Сравнивает символьный якобиан SymPy с численной функцией в случайных точках."""
    params, _, _, jac_sym = build_symbolic_system()
    jac_lambdified = sp.lambdify(params, jac_sym, modules="numpy")

    rng = np.random.default_rng(42)
    max_diff = 0.0

    print("--- Символьная сверка якобиана (SymPy <-> Код) ---")
    for _ in range(n_samples):
        omega_val = float(rng.uniform(0.1, 20.0))
        zeta_val = float(rng.uniform(0.01, 2.0))

        j_exact = np.array(jac_lambdified(omega_val, zeta_val), dtype=float)
        j_code = np.array(get_jac_func(omega_val, zeta_val), dtype=float)

        diff = float(np.max(np.abs(j_exact - j_code)))
        if diff > max_diff:
            max_diff = diff

    print(f"Максимальная невязка между символьным якобианом и кодом: {max_diff:.2e}")
    if max_diff >= tol:
        raise AssertionError(f"Символьное и численное представления расходятся: {max_diff} >= {tol}")
    print("  [PASSED] Численный оператор точно соответствует символьной постановке.")
    return max_diff


def run_self_test() -> int:
    """Самотестирование каркаса SymPy на эталонной линейной ОДУ-системе."""
    def sample_oscillator_jacobian(omega_val: float, zeta_val: float):
        return np.array([
            [0.0, 1.0],
            [-(omega_val ** 2), -2.0 * zeta_val * omega_val],
        ], dtype=float)

    compare_with_numerical_jacobian(sample_oscillator_jacobian, n_samples=25, tol=1e-12)
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Символьная верификация ОДУ и якобианов через SymPy.")
    parser.add_argument("--self-test", action="store_true", help="Запустить эталонную самопроверку каркаса")
    args = parser.parse_args()

    if args.self_test or True:
        return run_self_test()


if __name__ == "__main__":
    sys.exit(main())
