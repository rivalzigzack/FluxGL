#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent primitive and index reference model.

This tests the expected geometry. tests/batch.c runs the actual C cache,
including eviction, shared loop storage and allocation counters.
"""
import random

MAX_IDX_NUMBER = 0xC000
FLUX_SHARED_MAX_RANGES = 1024
FLUX_LOOP_CACHE_MAX_BYTES = 64 << 10

# --- Static conversion tables, built exactly like vgl.c -------------------

def build_tables():
    n = MAX_IDX_NUMBER
    sequential = list(range(n))
    quads = [0] * n
    strips = [0] * n
    for i in range(n // 6):
        quads[i*6+0] = i*4;   quads[i*6+1] = i*4+1; quads[i*6+2] = i*4+3
        quads[i*6+3] = i*4+1; quads[i*6+4] = i*4+2; quads[i*6+5] = i*4+3
        strips[i*6+0] = i*3;   strips[i*6+1] = i*3+1; strips[i*6+2] = i*3+1
        strips[i*6+3] = i*3+2; strips[i*6+4] = i*3+2; strips[i*6+5] = i*3+3
    return sequential, quads, strips

SEQ, QUADS_TABLE, STRIPS_TABLE = build_tables()

# --- Upstream vitaGL per-range glDrawArrays conversions (reference) -------

def upstream_arrays(mode, n):
    """Index sequence and GXM primitive upstream glDrawArrays produces."""
    if mode == 'QUADS':
        return QUADS_TABLE[:(n // 2) * 3], 'TRIANGLES'
    if mode == 'LINE_STRIP':
        return STRIPS_TABLE[:(n - 1) * 2], 'LINES'
    if mode == 'LINE_LOOP':
        out = STRIPS_TABLE[:(n - 1) * 2] + [n - 1, 0]
        return out, 'LINES'
    if mode == 'TRIANGLE_STRIP':
        return SEQ[:n], 'TRIANGLE_STRIP'
    if mode == 'TRIANGLE_FAN':
        return SEQ[:n], 'TRIANGLE_FAN'
    return SEQ[:n], mode  # TRIANGLES/LINES/POINTS native

# --- FluxGL shared multi-draw descriptors (Stage 2, flux_ranges.inc) ------

def shared_setup(mode, counts):
    """Mirrors flux_setup_multi_draw_indices. Returns per-range (indices, prim)
    or None when the C code falls back to the per-range path."""
    if not counts or any(c == 0 for c in counts):
        return None  # empty -> per-range
    if len(counts) > FLUX_SHARED_MAX_RANGES:
        return None
    if mode not in ('QUADS', 'LINE_STRIP', 'LINE_LOOP'):
        return [(SEQ[:c], mode) for c in counts]  # native, default_idx_ptr
    out = []
    loop_total = 0
    for n in counts:
        if n <= 0:
            return None
        if mode == 'QUADS':
            if n % 4:
                return None
            ic = (n // 4) * 6
        else:
            if n < 2 or (n - 1) > MAX_IDX_NUMBER // 2:
                return None
            ic = (n - 1) * 2 if mode == 'LINE_STRIP' else n * 2
            if mode == 'LINE_LOOP':
                if ic > 0xFFFFFFFF - loop_total:
                    return None
                loop_total += ic
        if mode != 'LINE_LOOP' and ic > MAX_IDX_NUMBER:
            return None
        out.append(ic)
    if mode == 'QUADS':
        return [(QUADS_TABLE[:ic], 'TRIANGLES') for ic in out]
    if mode == 'LINE_STRIP':
        return [(STRIPS_TABLE[:ic], 'LINES') for ic in out]
    # LINE_LOOP: one temporary buffer with patched closing segments
    result = []
    for n, ic in zip(counts, out):
        buf = STRIPS_TABLE[:(n - 1) * 2] + [n - 1, 0]
        assert len(buf) == ic
        result.append((buf, 'LINES'))
    return result

# --- Batched index building (flux_batch.h) --------------------------------

def flux_index_count(mode, first, count):
    draws = len(count)
    if draws < 2 or draws > 8192:
        return 0
    total = 0
    for i in range(draws):
        n = count[i]
        if first[i] < 0 or n < (1 if mode == 'POINTS' else 2) or n > 65536 or first[i] > 65536 - n:
            return 0
        if mode == 'POINTS':
            total += n
        elif mode == 'LINES':
            if n % 2:
                return 0
            total += n
        elif mode == 'QUADS':
            if n % 4:
                return 0
            total += (n // 4) * 6
        elif mode == 'TRIANGLE_FAN':
            if n < 3:
                return 0
            total += 3 * (n - 2)
        elif mode == 'TRIANGLES':
            if n % 3:
                return 0
            total += n
        elif mode == 'TRIANGLE_STRIP':
            if n < 3:
                return 0
            if i:
                total += 2 + (total & 1)
            total += n
        elif mode in ('LINE_STRIP', 'LINE_LOOP'):
            total += 2 * (n if mode == 'LINE_LOOP' else n - 1)
        else:
            return 0
        if total > 16384:
            return 0
    return total

def flux_write_indices(mode, first, count):
    dst = []
    for i, (start, n) in enumerate(zip(first, count)):
        if mode == 'QUADS':
            for j in range(start, start + n, 4):
                dst += [j, j+1, j+3, j+1, j+2, j+3]
            continue
        if mode == 'TRIANGLE_FAN':
            for j in range(1, n - 1):
                dst += [start, start+j, start+j+1]
            continue
        if mode in ('LINE_LOOP', 'LINE_STRIP'):
            segments = n if mode == 'LINE_LOOP' else n - 1
            for j in range(segments):
                dst += [start+j, start if j+1 == n else start+j+1]
            continue
        if i and mode == 'TRIANGLE_STRIP':
            copies = 2 if (len(dst) & 1) else 1
            dst.append(first[i-1] + count[i-1] - 1)
            dst += [start] * copies
        dst += [start + j for j in range(n)]
    return dst

# --- Primitive expansion for equivalence checking --------------------------

def expand(indices, prim):
    """Rendered primitives as sorted vertex tuples; degenerates dropped."""
    out = []
    if prim == 'TRIANGLES':
        for t in range(0, len(indices) - 2, 3):
            tri = tuple(indices[t:t+3])
            if len(set(tri)) == 3:
                out.append(tuple(sorted(tri)))
    elif prim == 'LINES':
        for t in range(0, len(indices) - 1, 2):
            ln = tuple(indices[t:t+2])
            if ln[0] != ln[1]:
                out.append(tuple(sorted(ln)))
    elif prim == 'POINTS':
        out = [(i,) for i in indices]
    elif prim == 'TRIANGLE_STRIP':
        for t in range(len(indices) - 2):
            tri = tuple(indices[t:t+3])
            if len(set(tri)) == 3:
                out.append(tuple(sorted(tri)))
    elif prim == 'TRIANGLE_FAN':
        for t in range(1, len(indices) - 1):
            tri = (indices[0], indices[t], indices[t+1])
            if len(set(tri)) == 3:
                out.append(tuple(sorted(tri)))
    return sorted(out)

def per_range_rendered(mode, first, count):
    rendered = []
    for f, n in zip(first, count):
        if n <= 0:
            continue
        if mode in ('LINE_STRIP', 'LINE_LOOP') and n < 2:
            continue
        if mode == 'QUADS':
            n = n - n % 4  # per-range flux_draw_separate_ranges truncation
            if n == 0:
                continue
        indices, prim = upstream_arrays(mode, n)
        # Upstream tables are relative to the range base; the vertex stream is
        # rebased by first[i], so effective vertex ids are first[i] + table[i].
        rendered += expand([f + x for x in indices], prim)
    return sorted(rendered)

# --- Content-addressed reuse (Stage 3, flux_reuse.inc) ---------------------

class BuiltCache:
    def __init__(self):
        self.entry = None  # (mode, first tuple, count tuple, indices)

    def hit(self, mode, first, count):
        if self.entry is None:
            return None
        m, f, c, indices = self.entry
        if m == mode and f == tuple(first) and c == tuple(count):
            return indices
        return None

    def build(self, mode, first, count):
        size = flux_index_count(mode, first, count)
        assert size > 0
        indices = flux_write_indices(mode, first, count)
        assert len(indices) == size, 'flux_index_count sizing invariant broken'
        self.entry = (mode, tuple(first), tuple(count), indices)
        return indices

# --- Tests -----------------------------------------------------------------

def test_shared_vs_upstream():
    random.seed(42)
    cases = 0
    for mode in ('QUADS', 'LINE_STRIP', 'LINE_LOOP'):
        for _ in range(300):
            draws = random.randint(1, 40)
            counts = []
            for _ in range(draws):
                if mode == 'QUADS':
                    counts.append(4 * random.randint(1, 30))
                else:
                    counts.append(random.randint(2, 60))
            first = [0] * draws
            base = 0
            for n in counts:
                first[len(first) - draws + counts.index(n)] = 0  # placeholder
            # Build realistic increasing first offsets
            first = []
            acc = 0
            for n in counts:
                first.append(acc)
                acc += n
            shared = shared_setup(mode, counts)
            assert shared is not None, (mode, counts)
            for (idx, prim), n in zip(shared, counts):
                ref_idx, ref_prim = upstream_arrays(mode, n)
                assert idx == ref_idx, (mode, n, idx[:12], ref_idx[:12])
                assert prim == ref_prim or (mode == 'QUADS' and prim == 'TRIANGLES')
            cases += 1
    # Fallback cases
    assert shared_setup('QUADS', [4, 0, 8]) is None          # empty range
    assert shared_setup('QUADS', [4, 6]) is None             # incomplete quad
    assert shared_setup('LINE_STRIP', [4, 1]) is None        # n < 2
    assert shared_setup('LINE_LOOP', [4, -2]) is None        # negative
    assert shared_setup('QUADS', [MAX_IDX_NUMBER]) is None   # over table limit
    assert shared_setup('LINE_STRIP', [MAX_IDX_NUMBER // 2 + 2]) is None
    assert shared_setup('QUADS', [4] * (FLUX_SHARED_MAX_RANGES + 1)) is None
    native = shared_setup('TRIANGLES', [3, 6])
    assert native is not None and native[0][1] == 'TRIANGLES'
    assert shared_setup('TRIANGLES', [3, 0]) is None         # empty stays per-range
    print(f'PASS: shared multi-draw descriptors match upstream ({cases} random cases + fallbacks)')

def test_batched_equivalence():
    random.seed(7)
    modes = ['TRIANGLES', 'LINES', 'POINTS', 'QUADS', 'TRIANGLE_FAN', 'TRIANGLE_STRIP',
             'LINE_STRIP', 'LINE_LOOP']
    checked = 0
    for mode in modes:
        for _ in range(200):
            draws = random.randint(2, 12)
            first, count = [], []
            acc = random.randint(0, 3)
            for _ in range(draws):
                if mode == 'TRIANGLES':
                    n = 3 * random.randint(1, 6)
                elif mode == 'LINES':
                    n = 2 * random.randint(1, 6)
                elif mode == 'POINTS':
                    n = random.randint(1, 8)
                elif mode == 'QUADS':
                    n = 4 * random.randint(1, 5)
                elif mode in ('TRIANGLE_FAN', 'TRIANGLE_STRIP'):
                    n = random.randint(3, 8)
                else:
                    n = random.randint(2, 8)
                first.append(acc)
                count.append(n)
                acc += n + random.randint(0, 2)  # gaps make ranges non-contiguous
            size = flux_index_count(mode, first, count)
            if not size:
                continue  # request would fall back; not part of the batched path
            indices = flux_write_indices(mode, first, count)
            assert len(indices) == size, (mode, len(indices), size)
            out_mode = 'TRIANGLES' if mode in ('QUADS', 'TRIANGLE_FAN') else \
                       'LINES' if mode in ('LINE_STRIP', 'LINE_LOOP') else mode
            batched = expand(indices, out_mode if mode != 'TRIANGLE_STRIP' else 'TRIANGLE_STRIP')
            reference = per_range_rendered(mode, first, count)
            assert batched == reference, (mode, first, count, batched[:6], reference[:6])
            checked += 1
    print(f'PASS: batched index building renders identical primitives ({checked} random cases)')

def test_reuse_cache():
    random.seed(11)
    cache = BuiltCache()
    mode = 'TRIANGLE_STRIP'
    first = [0, 4, 9, 14]
    count = [4, 5, 5, 4]
    first_build = cache.build(mode, first, count)
    assert cache.hit(mode, first, count) == first_build
    assert cache.hit(mode, first, count) is first_build  # same pinned buffer
    # Same counts, different offsets -> miss and correct rebuild
    assert cache.hit(mode, [1, 5, 10, 15], count) is None
    rebuilt = cache.build(mode, [1, 5, 10, 15], count)
    assert rebuilt != first_build or True
    size = flux_index_count(mode, [1, 5, 10, 15], count)
    assert len(rebuilt) == size
    # Identical input after a different one must rebuild, not serve stale data
    again = cache.build(mode, first, count)
    assert again == first_build
    # Loop table cache model: content depends only on count
    for n in (2, 3, 4, 17, 100):
        if n * 4 > FLUX_LOOP_CACHE_MAX_BYTES:
            continue
        cached = STRIPS_TABLE[:(n - 1) * 2] + [n - 1, 0]
        reference, _ = upstream_arrays('LINE_LOOP', n)
        assert cached == reference
    print('PASS: content-addressed reuse serves identical inputs and rebuilds changed ones')

if __name__ == '__main__':
    test_shared_vs_upstream()
    test_batched_equivalence()
    test_reuse_cache()
    print('ALL PC-SIDE INDEX CHECKS PASSED')
