# SPDX-License-Identifier: LGPL-3.0-or-later
from pathlib import Path
from io import StringIO
import runpy

m = runpy.run_path(str(Path(__file__).resolve().parents[1] / "bench/compare.py"))
read, compare = m["read"], m["compare"]
text = ",".join(m["HEADER"]) + "\n"
for p, mode in enumerate(m["MODES"]):
    for f in range(240):
        text += f"FluxGL,{p},{mode},{f},50,125,deadbeef,0\n"
flux = read(StringIO(text), "FluxGL")
stock = read(StringIO(text.replace("FluxGL", "vitaGL").replace(",50,125,", ",100,100,")), "vitaGL")
lines = list(compare(flux, stock))
assert len(lines) == 9 and "+50.00%" in lines[1] and "-25.00%" in lines[2]
for bad in (text[:-60], text.replace("FluxGL","vitaGL",1), text + text,
            text.replace("deadbeef,0","deadbeef,1",1), text.replace("deadbeef","abcd1234")):
    try:
        list(compare(read(StringIO(bad), "FluxGL"), stock))
    except ValueError:
        continue
    raise AssertionError("Invalid report accepted")
print("PASS: paired timing deltas, truncated, switched, duplicate, GL error and pixel mismatch")
