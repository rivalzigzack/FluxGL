# SPDX-License-Identifier: LGPL-3.0-or-later
"""Validate a cube log or compare matched FluxGL and vitaGL runs."""
import csv
from statistics import median
import sys

ORDER = (0, 1, 2, 3, 3, 2, 1, 0)  # 1.0.4
COMMON = (0, 1, 2, 3, 4, 5, 5, 4, 3, 2, 1, 0)
ORDERS = {"FluxGL": COMMON + (6, 7, 7, 6), "vitaGL": COMMON}
NAMES = ("48-client-U8", "48-client-U16", "48-EBO-U8", "48-EBO-U16",
         "192-EBO-U8", "192-EBO-U16", "192-prepared-U8", "192-prepared-U16")
HEADER = "pass,mode,frame,submit_us,finish_us,reference_hash,gl_error"


def parse(stream):
    rows = csv.reader(stream)
    header = next(rows, [])
    legacy = header == HEADER.split(",")
    if not legacy and header != ("driver," + HEADER).split(","):
        raise ValueError(f"Missing header or setup error: {header}")
    first = next(rows, [])
    driver = "1.0.4" if legacy else (first[0] if first else "")
    if not legacy and driver not in ORDERS:
        raise ValueError("Missing or invalid driver")
    order = ORDER if legacy else ORDERS[driver]
    groups = [[] for _ in range(max(order) + 1)]
    reference = {}
    for p, mode in enumerate(order):
        for frame in range(240):
            row = first if not (p or frame) else next(rows, [])
            if not legacy:
                if not row or row[0] != driver:
                    raise ValueError(f"{driver} missing or mixed data at pass {p} frame {frame}: {row}")
                row = row[1:]
            if len(row) != 7:
                raise ValueError(f"Invalid data at pass {p} frame {frame}: {row}")
            actual, path, number, submit, finish = map(int, row[:5])
            if (actual, path, number) != (p, mode, frame) or int(row[6]) or not 0 <= submit <= finish:
                raise ValueError(f"Invalid frame or GL error at pass {p} frame {frame}")
            h = int(row[5], 16)
            scene = 48 if mode < 4 else 192
            if len(row[5]) != 8 or not 0 <= h <= 0xffffffff or reference.setdefault(scene, h) != h:
                raise ValueError(f"Reference image changed at pass {p} frame {frame}")
            groups[mode].append((submit, finish))
    if next(rows, None) is not None:
        raise ValueError("Unexpected rows after last pass")
    if len(reference) > 1 and reference[48] == reference[192]:
        raise ValueError("Both scene sizes have the same image")
    return driver, reference, groups


def read(stream):
    return parse(stream)[2]


def compare(a, b):
    if (a[0], b[0]) != ("FluxGL", "vitaGL"):
        raise ValueError("Expected FluxGL first and vitaGL second")
    if a[1] != b[1]:
        raise ValueError("Different reference images. Timing comparison cancelled.")
    return [(NAMES[i], stats(a[2][i]), stats(b[2][i])) for i in range(6)]


def stats(group):
    submit, finish = zip(*group)
    return (median(submit), median(finish), sorted(finish)[455],
            median(finish[:240]), median(finish[240:]))


def savings(a, b):
    return f"{100 * (b-a) / b:+.2f}%" if b else "n/a"


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("Usage: python report3d.py fluxgl110-3d.csv [vitagl110-3d.csv]")
    runs = []
    try:
        for path in sys.argv[1:]:
            with open(path, newline="", encoding="utf-8-sig") as stream:
                runs.append(parse(stream))
        matched = compare(*runs) if len(runs) == 2 else []
    except (ValueError, OSError, csv.Error) as exc:
        sys.exit(str(exc))
    for driver, hashes, groups in runs:
        print(driver, "path submit_med_us finish_med_us finish_p95_us forward_med_us reverse_med_us")
        for name, group in zip(NAMES, groups):
            print(name, *stats(group))
    if matched:
        print("FluxGL savings vs vitaGL: path submit finish p95 forward reverse")
        for name, a, b in matched:
            print(name, *(savings(x, y) for x, y in zip(a, b)))
