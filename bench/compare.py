# SPDX-License-Identifier: LGPL-3.0-or-later
"""Compare the two on-device 1.0 reports. Reject incomplete or different scenes."""
import csv
from pathlib import Path
import sys
from statistics import median

MODES = (0, 1, 2, 3, 3, 2, 1, 0)
LABELS = ("compat", "cached", "batched", "gather")
HEADER = "driver pass mode frame submit_us finish_us rgba_hash gl_error".split()


def read(stream, driver):
    rows = csv.DictReader(stream)
    if rows.fieldnames != HEADER:
        raise ValueError(f"{driver}: missing header, check the device setup log")
    samples = [[[], []] for _ in LABELS]
    hashes = set()
    for p, mode in enumerate(MODES):
        for frame in range(240):
            row = next(rows, None)
            if not row or None in row or None in row.values():
                raise ValueError(f"{driver}: incomplete at pass {p} frame {frame}: {row}")
            if row["driver"] != driver or [int(row[k]) for k in ("pass", "mode", "frame")] != [p, mode, frame]:
                raise ValueError(f"{driver}: wrong driver or frame order at line {rows.line_num}")
            submit, finish = int(row["submit_us"]), int(row["finish_us"])
            if int(row["gl_error"]) or not 0 <= submit <= finish:
                raise ValueError(f"{driver}: GL or timing error at line {rows.line_num}")
            h = row["rgba_hash"]
            if len(h) != 8 or any(c not in "0123456789abcdef" for c in h):
                raise ValueError("Invalid RGBA hash")
            hashes.add(h)
            samples[mode][0].append(submit)
            samples[mode][1].append(finish)
    if next(rows, None) is not None or len(hashes) != 1:
        raise ValueError(f"{driver}: extra samples or inconsistent frames")
    return hashes.pop(), samples


def compare(flux, stock):
    if flux[0] != stock[0]:
        raise ValueError("Different RGBA warmup frames, comparison rejected")
    yield "profile metric vitaGL_med FluxGL_med savings vitaGL_p95 FluxGL_p95"
    for i, label in enumerate(LABELS):
        for j, metric in enumerate(("submit_us", "finish_us")):
            before, after = stock[1][i][j], flux[1][i][j]
            a, b = median(before), median(after)
            delta = f"{100 * (a-b) / a:+.2f}%" if a else "n/a"
            yield f"{label} {metric} {a:g} {b:g} {delta} {sorted(before)[455]} {sorted(after)[455]}"


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python compare.py fluxgl-pair10.csv vitagl-pair10.csv")
    try:
        with Path(sys.argv[1]).open(encoding="utf-8-sig", newline="") as a, Path(sys.argv[2]).open(encoding="utf-8-sig", newline="") as b:
            for line in compare(read(a, "FluxGL"), read(b, "vitaGL")):
                print(line)
    except (OSError, ValueError, csv.Error) as exc:
        sys.exit(str(exc))
