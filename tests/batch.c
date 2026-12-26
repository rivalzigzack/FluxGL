// SPDX-License-Identifier: LGPL-3.0-or-later
#define GL_QUADS 0x0007
#include <assert.h>
#include <stdio.h>
#define GL_POINTS 0
#define GL_LINES 1
#define GL_LINE_LOOP 2
#define GL_LINE_STRIP 3
#define GL_TRIANGLES 4
#define GL_TRIANGLE_STRIP 5
#define GL_TRIANGLE_FAN 6
#include "../source/flux_batch.h"

static uint16_t indices[16385];

typedef int32_t GLint, GLsizei;
typedef uint32_t GLenum;
enum { GL_INVALID_VALUE = 1, MAX_IDX_NUMBER = 49152 };
static int error, calls, offsets[4], lengths[4];
#define SET_GL_ERROR(e) error = e; return;
static void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
	assert(mode <= GL_QUADS && calls < 4);
	offsets[calls] = first;
	lengths[calls++] = count;
}
#include <stdlib.h>
#include <string.h>
typedef int GLboolean;
enum { GL_FALSE, GL_TRUE, FRAME_PURGE_LIST_SIZE = 8 };
typedef struct { uint32_t batch_hits, loop_hits, allocations, fallbacks; } VglIndexCacheStats;
static uint32_t vgl_framecount, frame_elem_purge_idx, allocations, temp_bytes;
static uint16_t default_idx_ptr[MAX_IDX_NUMBER], default_line_strips_idx_ptr[MAX_IDX_NUMBER];
static uint16_t default_quads_idx_ptr[MAX_IDX_NUMBER], scratch[MAX_IDX_NUMBER + 2];
#define THREAD_SAFE()
#define vgl_fast_memcpy memcpy
#define vgl_malloc(n, kind) (++allocations, malloc(n))
#define mark_as_dirty(p) do { ++frame_elem_purge_idx; free(p); } while (0)
#define gpu_alloc_mapped_temp(n) (temp_bytes += (n), scratch)
#include "../source/flux_reuse.inc"
#include "../source/flux_ranges.inc"

static void testCache(void) {
	GLint a[] = {0, 4};
	GLsizei n[] = {4, 4};
	for (int i = 0; i < 1000; i++) {
		a[0] = i % 2;
		uint16_t *idx;
		FluxIndexEntry *hit = flux_find_index_batch(GL_TRIANGLE_FAN, a, n, 2);
		idx = hit ? hit->indices : flux_cache_index_batch(GL_TRIANGLE_FAN, a, n, 2, 12);
		assert(idx && idx[0] == a[0]);
		vgl_framecount++;
	}
	assert(allocations == 2 && !frame_elem_purge_idx && index_stats.batch_hits == 998);
	printf("1000 alternating batches: %u allocations, %u deferred frees\n", allocations, frame_elem_purge_idx);
	for (int i = 2; i < FLUX_BATCH_SLOTS; i++) {
		a[0] = i;
		assert(flux_cache_index_batch(GL_TRIANGLE_FAN, a, n, 2, 12));
		vgl_framecount++;
	}
	n[1] = 3;
	assert(!flux_find_index_batch(GL_TRIANGLE_FAN, a, n, 2));
	frame_elem_purge_idx = FRAME_PURGE_LIST_SIZE;
	assert(!flux_cache_index_batch(GL_TRIANGLE_FAN, a, n, 2, 9) && allocations == FLUX_BATCH_SLOTS);
	frame_elem_purge_idx = 0;
	assert(flux_cache_index_batch(GL_TRIANGLE_FAN, a, n, 2, 9) && frame_elem_purge_idx == 1);
	for (int k = 4; k <= 16; k += 4)
		assert(flux_get_loop_indices(k)[2*k-2] == k-1);
	assert(!flux_get_loop_indices(20) && !flux_get_loop_indices(INT32_MAX));
	GLsizei sizes[512];
	for (int k = 0; k < 512; k++) sizes[k] = 4;
	uint16_t *base = NULL;
	const GLsizei *counts;
	const uint16_t *const *ptrs;
	assert(flux_setup_multi_draw_indices(GL_LINE_LOOP, sizes, 512, 0, &base, &counts, &ptrs));
	assert(base && !ptrs && counts[511] == 8 && !temp_bytes);
	vglSetIndexCache(0);
	assert(flux_setup_multi_draw_indices(GL_LINE_LOOP, sizes, 512, 0, &base, &counts, &ptrs));
	assert(ptrs[0] == ptrs[511] && temp_bytes == 16);
	for (int i = 0; i < 512; i++) {
		sizes[i] = (i & 1) ? 8 : 4;
	}
	temp_bytes = 0;
	assert(flux_setup_multi_draw_indices(GL_LINE_LOOP, sizes, 512, 0, &base, &counts, &ptrs));
	assert(temp_bytes == 48 && ptrs[0] == ptrs[510] && ptrs[1] == ptrs[511]);
	assert(ptrs[0][6] == 3 && ptrs[1][14] == 7 && ptrs[1][15] == 0);
	sizes[0] = INT32_MAX;
	assert(!flux_setup_multi_draw_indices(GL_QUADS, sizes, 512, 0, &base, &counts, &ptrs));
	assert(!flux_setup_multi_draw_indices(GL_POINTS, sizes, 512, 0, &base, &counts, &ptrs));
	for (int k = 0; k < FLUX_LOOP_SLOTS; k++) free(loop_cache[k].indices);
	for (int k = 0; k < FLUX_BATCH_SLOTS; k++) free(batch_cache[k].indices);
	fluxResetIndexCaches();
	assert(!index_stats.allocations && !loop_cache[0].indices);
}

static void testQuads(void) {
	int32_t starts[512], sizes[512];
	for (int i = 0; i < 512; ++i) {
		starts[i] = 2048 + i * 4;
		sizes[i] = 4;
	}
	assert(flux_contiguous_count(GL_QUADS, starts, sizes, 512, MAX_IDX_NUMBER) == 2048);

	int32_t f[] = {65532, 1, 50, 71}, c[] = {4, 8, 4, 4};
	const int order[] = {0, 1, 3, 1, 2, 3};
	assert(flux_output_mode(GL_QUADS) == GL_TRIANGLES);
	assert(flux_index_count(GL_QUADS, f, c, 4) == 30);
	indices[30] = 1234;
	flux_write_indices(indices, GL_QUADS, f, c, 4);
	int k = 0;
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < c[i]; j += 4)
			for (int t = 0; t < 6; ++t)
				assert(indices[k++] == f[i] + j + order[t]);
	assert(k == 30 && indices[k] == 1234);
	c[1] = 7;
	assert(!flux_index_count(GL_QUADS, f, c, 4));
	c[2] = 0;
	flux_draw_separate_ranges(GL_QUADS, f, c, 4);
	assert(!error && calls == 3 && offsets[1] == 1 && lengths[1] == 4 && offsets[2] == 71);
	f[0] = 0;
	f[1] = 4;
	c[1] = 32764;
	assert(flux_contiguous_count(GL_QUADS, f, c, 2, MAX_IDX_NUMBER) == 32768);
	c[1] += 4;
	assert(!flux_contiguous_count(GL_QUADS, f, c, 2, MAX_IDX_NUMBER));
	c[1] += 4;
	calls = 0;
	flux_draw_separate_ranges(GL_QUADS, f, c, 2);
	assert(error == GL_INVALID_VALUE && !calls);
	error = 0;
	c[1] = 7;
	c[3] = 1;
	for (int mode = GL_LINE_LOOP; mode <= GL_LINE_STRIP; ++mode) {
		calls = 0;
		flux_draw_separate_ranges(mode, f, c, 4);
		assert(!error && calls == 2 && lengths[0] == 4 && lengths[1] == 7);
	}
	puts("PASS: quad winding, 16-bit boundary, static capacity and separate loop lengths");
}

static void testRanges(void) {
	int32_t f[] = {65533, 12, 0}, c[] = {3, 4, 5};
	assert(flux_output_mode(GL_TRIANGLE_FAN) == GL_TRIANGLES);
	assert(flux_output_mode(GL_POINTS) == GL_POINTS);
	assert(flux_output_mode(GL_LINES) == GL_LINES);
	for (int n = 3; n <= 256; ++n) {
		c[1] = n;
		unsigned total = flux_index_count(GL_TRIANGLE_FAN, f, c, 3);
		assert(total == 3u * (n + 2));
		indices[total] = 123;
		flux_write_indices(indices, GL_TRIANGLE_FAN, f, c, 3);
		unsigned k = 0;
		for (int i = 0; i < 3; ++i)
			for (int j = 2; j < c[i]; ++j) {
				assert(indices[k++] == f[i]);
				assert(indices[k++] == f[i]+j-1);
				assert(indices[k++] == f[i]+j);
			}
		assert(k == total && indices[k] == 123);
	}
	c[1] = 5462;
	assert(flux_index_count(GL_TRIANGLE_FAN, f, c, 2) == 16383);
	c[1]++;
	assert(!flux_index_count(GL_TRIANGLE_FAN, f, c, 2));
	c[1] = 2;
	assert(!flux_index_count(GL_TRIANGLE_FAN, f, c, 2));
	assert(!flux_index_count(GL_LINES, f, c, 2));
	c[0] = 2;
	assert(flux_index_count(GL_LINES, f, c, 2) == 4);
	flux_write_indices(indices, GL_LINES, f, c, 2);
	assert(indices[0] == 65533 && indices[1] == 65534 && indices[2] == 12 && indices[3] == 13);
	f[0] = 65535;
	c[0] = 1;
	assert(flux_index_count(GL_POINTS, f, c, 2) == 3);
	flux_write_indices(indices, GL_POINTS, f, c, 2);
	assert(indices[0] == 65535 && indices[1] == 12 && indices[2] == 13);
	assert(!flux_sprite_range(GL_TRIANGLE_STRIP, NULL, NULL, 2));
}

static void test_dynamic_batches(void) {
	GLint first[512];
	GLsizei count[512];
	for (int i = 0; i < 512; i++) {
		first[i] = i * 4;
		count[i] = 4;
	}
	const unsigned layouts[] = {1, 2, 3, 4, 1000};
	for (unsigned j = 0; j < sizeof(layouts) / sizeof(*layouts); j++) {
		fluxResetIndexCaches();
		for (int frame = 0; frame < 1000; frame++) {
			vgl_framecount++;
			frame_elem_purge_idx = 0;
			first[511] = 2044 + 4 * (frame % layouts[j]);
			FluxIndexEntry *hit = flux_find_index_batch(GL_TRIANGLE_FAN, first, count, 512);
			uint16_t *idx = hit ? hit->indices : flux_cache_index_batch(GL_TRIANGLE_FAN, first, count, 512, 3072);
			if (!idx) {
				flux_write_indices(scratch, GL_TRIANGLE_FAN, first, count, 512);
				idx = scratch;
			}
			assert(idx[3066] == first[511] && idx[3071] == first[511] + 3);
		}
		if (layouts[j] <= FLUX_BATCH_SLOTS) {
			assert(index_stats.allocations == layouts[j]);
			assert(index_stats.batch_hits == 1000 - layouts[j]);
		} else {
			assert(index_stats.allocations < 120 && index_stats.batch_hits == 0);
		}
		printf("PASS: %u layouts, %u hits, %u allocations\n", layouts[j], index_stats.batch_hits, index_stats.allocations);
		for (unsigned i = 0; i < FLUX_BATCH_SLOTS; i++) {
			free(batch_cache[i].indices);
		}
	}
	fluxResetIndexCaches();
}

int main(void) {
	testCache();
	test_dynamic_batches();
	testQuads();
	testRanges();
	uint16_t sprites[6 * FLUX_SPRITES];
	flux_build_sprites(sprites);
	for (int i = 0; i < FLUX_SPRITES; ++i) {
		const int order[] = {0, 1, 2, 2, 1, 3};
		for (int j = 0; j < 6; ++j)
			assert(sprites[6*i+j] == 4*i + order[j]);
	}
	int32_t positions[] = {4, 8, 12};
	int32_t sizes[] = {4, 4, 4};
	assert(flux_sprite_range(GL_TRIANGLE_STRIP, positions, sizes, 3));
	assert(!flux_sprite_range(GL_TRIANGLES, positions, sizes, 3));
	positions[2]++;
	assert(!flux_sprite_range(GL_TRIANGLE_STRIP, positions, sizes, 3));
	positions[0] = 4 * (FLUX_SPRITES - 1);
	assert(!flux_sprite_range(GL_TRIANGLE_STRIP, positions, sizes, 3));
	int32_t starts[] = {7, 13, 19};
	int32_t lengths[] = {6, 6, 3};
	assert(flux_contiguous_count(GL_TRIANGLES, starts, lengths, 3, 15) == 15);
	assert(!flux_contiguous_count(GL_TRIANGLES, starts, lengths, 3, 14));
	assert(!flux_contiguous_count(GL_LINES, starts, lengths, 3, 15));
	assert(flux_contiguous_count(GL_LINES, starts, lengths, 2, 15) == 12);
	assert(!flux_contiguous_count(GL_TRIANGLE_STRIP, starts, lengths, 2, 15));
	starts[2]++;
	assert(!flux_contiguous_count(GL_POINTS, starts, lengths, 3, 15));
	starts[0] = INT32_MAX;
	assert(!flux_contiguous_count(GL_POINTS, starts, lengths, 3, 15));
	int32_t first[] = {7, 42, 0, 65532};
	int32_t count[] = {3, 5, 6, 4};
	for (int a = 3; a <= 30; ++a) {
		for (int b = 3; b <= 30; ++b) {
			count[0] = a;
			count[1] = b;
			uint32_t n = flux_index_count(GL_TRIANGLE_STRIP, first, count, 4);
			assert(n > 0);
			indices[n] = 1234;
			flux_write_indices(indices, GL_TRIANGLE_STRIP, first, count, 4);
			assert(indices[n] == 1234);
			int strip = 0, offset = 0;
			for (uint32_t j = 0; j + 2 < n; ++j) {
				uint16_t x = indices[j], y = indices[j+1], z = indices[j+2];
				if (x == y || y == z || x == z)
					continue;
				assert(strip < 4 && (j & 1) == (offset & 1));
				assert(x == first[strip]+offset && y == x+1 && z == y+1);
				if (++offset == count[strip]-2) {
					++strip;
					offset = 0;
				}
			}
			assert(strip == 4);
		}
	}
	for (int mode = GL_LINE_LOOP; mode <= GL_TRIANGLES; ++mode) {
		uint32_t n = flux_index_count(mode, first, count, 3);
		flux_write_indices(indices, mode, first, count, 3);
		uint32_t k = 0;
		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < count[i] - (mode == GL_LINE_STRIP); ++j) {
				assert(indices[k++] == first[i]+j);
				if (mode != GL_TRIANGLES)
					assert(indices[k++] == first[i]+(j+1)%count[i]);
			}
		}
		assert(k == n);
	}
	assert(!flux_index_count(GL_TRIANGLES, first, count, 4));
	count[3] = 5;
	assert(!flux_index_count(GL_TRIANGLE_STRIP, first, count, 4));
	count[0] = 8192;
	assert(!flux_index_count(GL_LINE_LOOP, first, count, 2));
	count[0] = 8162;
	assert(flux_index_count(GL_LINE_LOOP, first, count, 2) == 16384);
	first[0] = -1;
	assert(!flux_index_count(GL_LINE_STRIP, first, count, 2));
	assert(!flux_index_count(GL_TRIANGLES, NULL, NULL, 0));
	puts("PASS: 784 strip combinations, 254 fan cases, points, lines, winding and limits");
}
