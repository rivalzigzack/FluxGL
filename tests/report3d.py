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


def make_log(driver, dense="22222222"):
    lines = ["driver," + report["HEADER"]]
    for p, mode in enumerate(report["ORDERS"][driver]):
        h = "11111111" if mode < 4 else dense
        lines.extend(f"{driver},{p},{mode},{i},5,8,{h},0" for i in range(240))
    return lines


parse, compare = report["parse"], report["compare"]
a, b = make_log("FluxGL"), make_log("vitaGL")
assert len(a) == 3841 and len(b) == 2881
assert len(compare(parse(a), parse(b))) == 6
assert report["savings"](2, 4) == "+50.00%"
assert report["savings"](4, 0) == "n/a"
for x, y in ((b, a), (a, a), (a, b[:-1]), (a, make_log("vitaGL","33333333")),
             (a, make_log("vitaGL","11111111")), (a[:-1]+[b[-1]], b), (a, rows)):
    try:
        compare(parse(x), parse(y))
    except ValueError:
        continue
    raise AssertionError("Mismatched or incomplete logs accepted")
print("PASS: six matched modes, two scenes, swapped paths and mismatched images")
