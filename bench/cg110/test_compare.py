# SPDX-License-Identifier: LGPL-3.0-or-later
from compare_cg import DRIVERS, HEADER, ORDER, read, summarize


def log(name):
    t = 20 if name == "FluxGL" else 40
    return [HEADER] + [f"{name},{p},{m},{i},5,{t},{1 + m//4:08x},0"
                      for p,m in enumerate(ORDER) for i in range(240)]


runs = {}
for d in DRIVERS:
    name, refs, groups = read(log(d))
    runs[name] = refs,groups
rows = list(summarize(runs))
assert len(rows) == 32 and rows[1][-1] == 50 and rows[-1][-1] == 50
runs["SGXL"][0][192] = 3
assert list(summarize(runs))[-1][-2:] == ["IMAGE_DIFFERS",""]
good = log("FluxGL")
for bad in (good[:-1],good+[good[-1]],good[:-1]+[good[-2]],good[:-1]+[good[-1][:-1]+"1"],
            good[:-1]+[good[-1].replace("00000001","11111111")], good[:-1]+[log("vitaGL")[-1]]):
    try:
        read(bad)
    except ValueError:
        continue
    raise AssertionError("invalid log accepted")
print("PASS: four drivers, 15360 samples, scene mismatch, timing savings, six error cases")
