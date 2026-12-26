# SPDX-License-Identifier: LGPL-3.0-or-later
"""Test the CSV validator without a Vita or real timing data."""
import io
from pathlib import Path
import runpy

report = runpy.run_path(str(Path(__file__).resolve().parents[1] / "bench/report.py"))
check = report["read_passes"]
lines = [",".join(report["FIELDS"])]
for p, mode in enumerate(report["MODES"]):
    for frame in range(240):
        b = int(mode in (2, 3, 5, 6, 10, 12, 13, 17))
        row = [p, mode, frame, frame, frame + 1, 512*b, b, int(mode == 11),
               512 if mode in (2, 3) else 0, 0, 0, 6144 if mode in (5, 12) else 0,
               511 if mode == 8 else 0, 512 if mode == 15 else 0, 0]
        lines.append(",".join(map(str, row)))
data = "\n".join(lines)
result = check(io.StringIO(data))
assert len(result) == 36 and result[0][2:] == (119.5, 227, 120.5, 228)
for bad, expected in [(data[:-90], "Incomplete"),
                      (data.replace(",511,0", ",510,0", 1), "skipped_streams"),
                      (data.replace(",512,0\n", ",510,0\n", 1), "skipped_uniforms"),
                      (lines[0] + "\nFrame mismatch pass=0", "Frame mismatch"),
                      (data[:-1] + "1", "gl_error")]:
    try:
        check(io.StringIO(bad))
    except ValueError as error:
        assert expected in str(error), error
    else:
        raise AssertionError(expected)
compare = report["compare_modes"]
pairs = [(9, 9, 100, 0, 200), (10, 10, 60, 0, 240),
         (11, 10, 40, 0, 200), (12, 9, 100, 0, 200)]
assert len(list(compare(result, (11, 12)))) == 2
assert len(list(compare(result, (12, 13)))) == 2
assert len(list(compare(result, (14, 15)))) == 2
assert len(list(compare(result, (16, 17)))) == 2
submit, finish = compare(pairs)
assert "+50.00%" in submit and "-10.00%" in finish
assert "n/a" in next(compare([(0, 9, 0, 0, 0), (1, 10, 1, 1, 1)]))
print("PASS: 8640 simulated frames, percentiles and five error cases")

current = [lines[0] + ",batch_hits,loop_hits"]
for p, mode in enumerate((*range(24), *reversed(range(24)))):
    for frame in range(240):
        b = int(mode in (2, 3, 5, 6, 10, 12, 13, 17, 23))
        row = [p, mode, frame, 100, 200, 512*b, b, int(mode == 11),
               512 if mode in (2, 3) else 0, 0, 0, 6144 if mode in (12, 23) else 0,
               511 if mode in (8, 22) else 0, 512 if mode == 15 else 0, 0,
               int(mode == 5), {20: 1, 21: 512}.get(mode, 0)]
        current.append(",".join(map(str, row)))
assert len(check(io.StringIO("\n".join(current)))) == 48
current[5*240+1] = current[5*240+1][:-3] + "0,0"
try:
    check(io.StringIO("\n".join(current)))
except ValueError as error:
    assert "batch_hits" in str(error)
else:
    raise AssertionError("cache miss ignored")
print("PASS: 11520 simulated frames and incorrect cache counters")
