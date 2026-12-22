# SPDX-License-Identifier: LGPL-3.0-or-later
"""Validate both passes of each index path in the 3D benchmark."""
import csv
from statistics import median
import sys

ORDER = (0, 1, 2, 3, 3, 2, 1, 0)
NAMES = ("client-U8", "client-U16", "EBO-U8", "EBO-U16")
HEADER = "pass,mode,frame,submit_us,finish_us,reference_hash,gl_error"


def read(stream):
    rows = csv.reader(stream)
    if next(rows, []) != HEADER.split(","):
        raise ValueError("Missing header. Check the first line for a setup error.")
    groups = [[] for _ in NAMES]
    reference = None
    for p, mode in enumerate(ORDER):
        for frame in range(240):
            row = next(rows, [])
            if len(row) != 7:
                raise ValueError(f"Missing or invalid data at pass {p} frame {frame}: {row}")
            actual, path, number, submit, finish = map(int, row[:5])
            if (actual, path, number) != (p, mode, frame) or int(row[6]) or not 0 <= submit <= finish:
                raise ValueError(f"Invalid frame or GL error at pass {p} frame {frame}")
            h = int(row[5], 16)
            if reference is None:
                reference = h
            if h != reference or not 0 <= h <= 0xffffffff:
                raise ValueError(f"Reference image changed at pass {p} frame {frame}")
            groups[mode].append((submit, finish))
    if next(rows, None) is not None:
        raise ValueError("Unexpected rows after 1920 samples")
    return groups


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python report3d.py fluxgl104-3d.csv")
    try:
        with open(sys.argv[1], newline="") as stream:
            groups = read(stream)
    except (ValueError, OSError) as exc:
        sys.exit(str(exc))
    print("path submit_med_us finish_med_us finish_p95_us forward_med_us reverse_med_us")
    for name, group in zip(NAMES, groups):
        submit, finish = zip(*group)
        print(name, median(submit), median(finish), sorted(finish)[455],
              median(finish[:240]), median(finish[240:]))
