# SPDX-License-Identifier: LGPL-3.0-or-later
"""Read one or more Cg110 logs. Python 3, no dependencies."""
import csv
from pathlib import Path
from statistics import median
import sys

DRIVERS = ("FluxGL", "vitaGL", "VitaRender", "SGXL")
HEADER = "driver,pass,mode,frame,submit_us,finish_us,reference_hash,gl_error"
ORDER = tuple(range(8)) + tuple(reversed(range(8)))


def read(stream):
    rows = csv.reader(stream)
    head = next(rows, [])
    if head != HEADER.split(","):
        raise ValueError(f"setup failed or unexpected header: {head}")
    groups = [[] for _ in range(8)]
    refs = {}
    driver = None
    for p, m in enumerate(ORDER):
        for i in range(240):
            row = next(rows, [])
            if len(row) != 8:
                raise ValueError(f"incomplete at pass {p} frame {i}: {row}")
            if driver is None:
                driver = row[0]
            if driver not in DRIVERS or row[0] != driver:
                raise ValueError("unexpected driver")
            if tuple(map(int, row[1:4])) != (p,m,i):
                raise ValueError(f"out of order at line {rows.line_num}")
            submit, finish = map(int, row[4:6])
            if not 0 <= submit <= finish or int(row[7]):
                raise ValueError(f"invalid timing or GL error at line {rows.line_num}")
            h = int(row[6],16)
            scene = 48 if m < 4 else 192
            if len(row[6]) != 8 or not 0 <= h <= 0xffffffff or refs.setdefault(scene,h) != h:
                raise ValueError(f"inconsistent reference at pass {p}")
            groups[m].append((submit,finish))
    if next(rows,None) is not None or refs[48] == refs[192]:
        raise ValueError("extra data or identical scenes")
    return driver, refs, groups


def summarize(runs):
    for m in range(8):
        scene = 48 if m < 4 else 192
        for driver in DRIVERS:
            if driver not in runs:
                continue
            refs, groups = runs[driver]
            cpu, total = zip(*groups[m])
            base = runs.get("FluxGL")
            if not base:
                status = "NO_BASELINE"
            elif base[0][scene] != refs[scene]:
                status = "IMAGE_DIFFERS"
            else:
                status = "MATCH" if driver != "FluxGL" else "BASELINE"
            gain = ""
            if status == "MATCH" and median(total):
                flux = median(x[1] for x in base[1][m])
                gain = round(100*(1-flux/median(total)),2)
            yield [driver,scene,"EBO" if m&2 else "client","U16" if m&1 else "U8",
                   median(cpu),median(total),sorted(total)[455],median(total[:240]),
                   median(total[240:]),f"{refs[scene]:08x}",status,gain]


if __name__ == "__main__":
    paths = [Path(p) for p in sys.argv[1:]] or sorted(Path(".").glob("*-cg110.csv"))
    if not paths:
        sys.exit("Run this script in the folder with the four *-cg110.csv files.")
    runs = {}
    for path in paths:
        try:
            with path.open(encoding="utf-8-sig", newline="") as stream:
                driver, refs, groups = read(stream)
            if driver in runs:
                raise ValueError("duplicate driver")
            runs[driver] = refs, groups
        except (ValueError, OSError, csv.Error) as exc:
            sys.exit(f"{path}: {exc}")
    out = Path("Cg110-summary.csv")
    if any(p.resolve() == out.resolve() for p in paths):
        sys.exit("Output conflicts with input")
    with out.open("w", newline="", encoding="utf-8-sig") as file:
        writer = csv.writer(file)
        writer.writerow("driver cubes storage type submit_us finish_us p95_us forward_us reverse_us hash image FluxGL_savings_pct".split())
        for row in summarize(runs):
            writer.writerow(row)
            print(*row)
    print("Saved",out)
