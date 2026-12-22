# SPDX-License-Identifier: LGPL-3.0-or-later
from pathlib import Path
import runpy

report = runpy.run_path(str(Path(__file__).resolve().parents[1] / "bench/report3d.py"))
rows = [report["HEADER"]]
for p, mode in enumerate(report["ORDER"]):
    rows.extend(f"{p},{mode},{i},5,8,abc12345,0" for i in range(240))
assert [len(g) for g in report["read"](rows)] == [480]*4
for bad in (rows[:-1], rows + ["extra"], rows[:-1] + ["7,0,239,5,8,abc12346,0"],
            rows[:-1] + ["7,0,239,5,8,abc12345,1"], rows[:-1] + [rows[-2]]):
    try:
        report["read"](bad)
    except ValueError:
        continue
    raise AssertionError("Invalid input accepted")
print("PASS: 1920 3D frames, truncation, duplicates, GL errors and changed pixels")
