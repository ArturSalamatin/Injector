"""
Generate CSV property tables for FieldGas integration test.

Properties are linear in P, constant in T:
  f(T, P) = base + slope * P

CSV format expected by GasFieldFactory::parse_file:
  first row: 0, P0, P1, ..., Pn
  row i>0:   T_i, f(T_i, P0), f(T_i, P1), ..., f(T_i, Pn)
"""

import numpy as np
import os

# Axes
T_axis = np.array([250.0, 350.0])   # 2 nodes, step=100
P_axis = np.array([1e5, 2e5, 3e5, 4e5, 5e5])  # 5 nodes, step=1e5

# Property definitions: f(T,P) = base + slope * P  (constant in T)
PROPERTIES = {
    "density_field": {
        "base": 1.0,
        "slope_P": 3.0e-7,  # density(P) = 1.0 + 3e-7 * P
        "slope_T": 0.0,
    },
    "viscosity_field": {
        "base": 1.0,
        "slope_P": 1.0e-7,  # viscosity(P) = 1.0 + 1e-7 * P
        "slope_T": 0.0,
    },
    "specific_heat_capacity_field": {
        "base": 1.0,
        "slope_P": 2.0e-7,  # cp(P) = 1.0 + 2e-7 * P
        "slope_T": 0.0,
    },
}

def make_table(base, slope_P, slope_T, T_axis, P_axis):
    """Returns 2D array (nT x nP) with f(T_i, P_j)."""
    nT, nP = len(T_axis), len(P_axis)
    table = np.zeros((nT, nP))
    for i, T in enumerate(T_axis):
        for j, P in enumerate(P_axis):
            table[i, j] = base + slope_P * P + slope_T * T
    return table

out_dir = os.path.join(os.path.dirname(__file__), "input")
os.makedirs(out_dir, exist_ok=True)

for name, params in PROPERTIES.items():
    table = make_table(params["base"], params["slope_P"], params["slope_T"], T_axis, P_axis)
    nT, nP = len(T_axis), len(P_axis)

    rows = []
    # header row: 0, P0, P1, ...
    header = [0.0] + list(P_axis)
    rows.append(",".join(f"{v:.6g}" for v in header))
    # data rows: Ti, f(Ti, P0), f(Ti, P1), ...
    for i in range(nT):
        row = [T_axis[i]] + list(table[i, :])
        rows.append(",".join(f"{v:.10g}" for v in row))

    path = os.path.join(out_dir, f"{name}.csv")
    with open(path, "w") as fh:
        fh.write("\n".join(rows) + "\n")
    print(f"Written: {path}")

print("Done.")
print()
print("Property values for reference:")
for name, params in PROPERTIES.items():
    for P in P_axis:
        val = params["base"] + params["slope_P"] * P
        print(f"  {name}(P={P:.0f}) = {val:.6g}")
