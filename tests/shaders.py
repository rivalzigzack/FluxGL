# SPDX-License-Identifier: LGPL-3.0-or-later
"""Check template consistency and algebra on the host. VitaShaRK runs on Vita."""
from math import isclose, sqrt
from pathlib import Path
from random import Random

root = Path(__file__).resolve().parents[1] / "source/shaders"
for name in ("ffp_v", "ffp_ext_v", "ffp_f", "ffp_ext_f"):
    source = (root / (name + ".h")).read_text(encoding="utf8")
    assert "rsqrt(max(d2, 1.0e-30f))" in source and "length(VP)" not in source
    assert "normalize(Dlights_positions" not in source
    assert "xyz / Dlights_positions" not in source
    if name.endswith("_v"):
        assert "mul(Jwvp, modelpos)" in source and "mul(Jwvp, Imodelview)" not in source


def mv(matrix, vector):
    return [sum(x*y for x, y in zip(row, vector)) for row in matrix]


rng = Random(120)
for i in range(1000):
    a, b = [[[rng.uniform(-5, 5) for _ in range(4)] for _ in range(4)] for _ in range(2)]
    v = [rng.uniform(-10, 10) for _ in range(4)]
    ab = list(zip(*(mv(a, col) for col in zip(*b))))
    assert all(isclose(x, y, abs_tol=1e-10) for x, y in zip(mv(ab, v), mv(a, mv(b, v))))
    d2 = sum(x*x for x in v[:3]) if i else 0
    assert isclose(d2 / sqrt(max(d2, 1e-30)), sqrt(d2), abs_tol=1e-12)
print("PASS: four Cg templates, 1000 matrix and light distance cases")
