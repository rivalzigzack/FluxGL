# SPDX-License-Identifier: LGPL-3.0-or-later
import csv
import sys
from statistics import median

MODES = (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)
FIELDS = "pass mode frame submit_us finish_us merged_ranges batches fallbacks sprites skipped_programs skipped_textures index_bytes skipped_streams skipped_uniforms gl_error".split()


def read_passes(stream):
    rows = csv.DictReader(stream)
    current = rows.fieldnames == FIELDS + ["batch_hits", "loop_hits"]
    if not current and rows.fieldnames != FIELDS:
        raise ValueError("Expected a FluxGL 1.0.2 through 1.2.0 CSV header. Check the setup log.")
    results = []
    modes = (*range(24), *reversed(range(24))) if current else MODES
    for p, mode in enumerate(modes):
        submit, finish = [], []
        merged = int(mode in (2, 3, 5, 6, 10, 12, 13, 17, 23))
        for frame in range(240):
            row = next(rows, None)
            if row and row.get("pass", "").startswith("Frame mismatch"):
                raise ValueError(row["pass"])
            if not row or None in row or None in row.values():
                raise ValueError(f"Incomplete data at pass {p}, frame {frame}")
            r = {k: int(v) for k, v in row.items()}
            expected = dict(mode=mode, frame=frame, gl_error=0, fallbacks=int(mode == 11),
                            batches=merged, merged_ranges=512 * merged,
                            sprites=512 if mode in (2, 3) else 0,
                            index_bytes=6144 if mode in ((12, 23) if current else (5, 12)) else 0,
                            skipped_streams=511 if mode in (8, 22) else 0,
                            skipped_uniforms=512 if mode == 15 else 0)
            if current:
                expected.update(batch_hits=int(mode == 5), loop_hits={20: 1, 21: 512}.get(mode, 0))
            expected["pass"] = p
            for key, value in expected.items():
                if r[key] != value:
                    raise ValueError(f"Pass {p}, frame {frame}: {key}={r[key]}, expected {value}")
            if not 0 <= r["submit_us"] <= r["finish_us"]:
                raise ValueError(f"Invalid timing at pass {p}, frame {frame}")
            submit.append(r["submit_us"])
            finish.append(r["finish_us"])
        results.append((p, mode, median(submit), sorted(submit)[227],
                        median(finish), sorted(finish)[227]))
    if next(rows, None) is not None:
        raise ValueError("Unexpected extra rows")
    return results


def compare_modes(passes, pair=(9, 10)):
    """Compare medians of both mirrored passes. Negative savings mean a regression."""
    for column, metric in ((2, "submit_us"), (4, "finish_us")):
        before, after = (median(row[column] for row in passes if row[1] == mode)
                         for mode in pair)
        percent = f"{100 * (before - after) / before:+.2f}%" if before else "n/a"
        yield f"{metric} mode {pair[0]} -> {pair[1]}: {before:g} -> {after:g} us, savings {percent}"


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python report.py fluxgl120.csv")
    try:
        with open(sys.argv[1], newline="", encoding="utf-8-sig") as file:
            passes = read_passes(file)
    except (OSError, ValueError, csv.Error) as error:
        sys.exit(str(error))
    print("pass mode submit_med_us submit_p95_us finish_med_us finish_p95_us")
    for result in passes:
        print(*result)
    pairs = [(9, 10), (11, 12), (12, 13), (14, 15), (16, 17)]
    if len(passes) == 48:
        pairs.extend([(23, 5), (21, 20), (18, 22)])
    for pair in pairs:
        for line in compare_modes(passes, pair):
            print(line)
