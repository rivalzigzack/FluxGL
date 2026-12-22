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
        b = int(mode in (2, 3, 5, 6))
        row = [p, mode, frame, frame, frame + 1, 512*b, b, 0,
               512 if mode in (2, 3) else 0, 0, 0, 6144 if mode == 5 else 0,
               511 if mode == 8 else 0, 0]
        lines.append(",".join(map(str, row)))
data = "\n".join(lines)
result = check(io.StringIO(data))
assert len(result) == 18 and result[0][2:] == (119.5, 227, 120.5, 228)
for bad, expected in [(data[:-90], "Incomplete"),
                      (data.replace(",511,0", ",510,0", 1), "skipped_streams"),
                      (lines[0] + "\nFrame mismatch pass=0", "Frame mismatch"),
                      (data[:-1] + "1", "gl_error")]:
    try:
        check(io.StringIO(bad))
    except ValueError as error:
        assert expected in str(error), error
    else:
        raise AssertionError(expected)
print("PASS: 4320 simulated frames, percentiles and four error cases")
