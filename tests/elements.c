// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void GLvoid;
typedef int32_t GLsizei;
typedef unsigned GLenum;
typedef struct { void *ptr; int32_t size; int mapped; } vbo;
enum { GL_POINTS, GL_LINES, GL_TRIANGLES, GL_UNSIGNED_SHORT, GL_UNSIGNED_INT,
       GL_INVALID_VALUE, GL_INVALID_OPERATION };
#define MAX_IDX_NUMBER 49152
#define SET_GL_ERROR(e) error = e; return;
#define OFFSET(n) ((const void *)(uintptr_t)(n))
static int error, calls;
static struct { unsigned batches, source_draws, submitted_draws, fallbacks; } batch_stats;
static GLsizei sizes[512];
static uintptr_t starts[512];
static void glDrawElements(GLenum mode, GLsizei n, GLenum type, const void *offset) {
	assert(calls < 512 && mode <= GL_TRIANGLES);
	assert(type == GL_UNSIGNED_SHORT || type == GL_UNSIGNED_INT);
	starts[calls] = (uintptr_t)offset;
	sizes[calls++] = n;
}
#define THREAD_SAFE()
enum { FLUX_TEMP, FLUX_TEMP32 };
static _Alignas(4) uint8_t pool[32768];
static uint8_t *circular_data_pool_ptr[1], *circular_data_pool_limit[1];
static int vgl_circular_idx, gathered;
static unsigned saved_count, saved_width;
static uint8_t captured[32768];
static uint8_t *vgl_reserve_data_pool(uint32_t n) {
	uint8_t *p = circular_data_pool_ptr[0];
	assert(p + n <= circular_data_pool_limit[0]);
	circular_data_pool_ptr[0] += n;
	return p;
}
static void submit_batch(GLenum mode, uint16_t *idx, GLsizei n, GLsizei ranges, int source) {
	assert(mode <= GL_TRIANGLES && ranges > 1 && ((uintptr_t)idx % 4) == 0);
	saved_width = source == FLUX_TEMP32 ? 4 : 2;
	saved_count = n;
	memcpy(captured, idx, n * saved_width);
	gathered++;
}
#include "../source/flux_elements.inc"

static void reset(void) {
	error = calls = gathered = 0;
	circular_data_pool_ptr[0] = pool;
	circular_data_pool_limit[0] = pool + sizeof(pool);
	memset(&batch_stats, 0, sizeof(batch_stats));
}

static uint32_t seed = 42;
static unsigned pick(unsigned bound) {
	seed = seed * 1664525u + 1013904223u;
	return (seed >> 8) % bound;
}

static void testBenchmark(void) {
	uint16_t src[512][6];
	const void *offsets[512];
	GLsizei counts[512];
	const unsigned order[] = {0, 1, 2, 2, 1, 3};
	for (int i = 0; i < 512; i++) {
		for (int j = 0; j < 6; j++)
			src[i][j] = 4*i + order[j];
		offsets[i] = OFFSET((511-i) * sizeof(src[0]));
		counts[i] = 6;
	}
	vbo b = {src, sizeof(src), 0};
	reset();
	vglSetElementCopyBudget(0);
	flux_draw_elements_runs(&b, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, offsets, 512);
	assert(!error && !gathered && calls == 512 && batch_stats.fallbacks == 1);
	reset();
	vglSetElementCopyBudget(8192);
	flux_draw_elements_runs(&b, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, offsets, 512);
	assert(!error && !calls && gathered == 1 && saved_count == 3072 && saved_width == 2);
	assert(circular_data_pool_ptr[0] == pool + 6144);
	for (int i = 0; i < 512; ++i)
		assert(!memcmp(captured + i * sizeof(src[0]), src[511-i], sizeof(src[0])));
	// Two contiguous blocks, a repeated span and halfword-only alignment.
	const void *mixed[] = {OFFSET(26), OFFSET(38), OFFSET(2), OFFSET(14), OFFSET(14)};
	reset();
	flux_draw_elements_runs(&b, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, mixed, 5);
	assert(!error && !calls && gathered == 1 && saved_count == 30);
	for (int i = 0; i < 5; ++i)
		assert(!memcmp(captured + i * 12, (uint8_t *)src + (uintptr_t)mixed[i], 12));
	puts("PASS: mirrored benchmark, 512 -> 1 submissions, all 3072 indices verified");
}

static void testGather(void) {
	uint32_t src[8192];
	for (unsigned i = 0; i < 8192; ++i)
		src[i] = 0x10000u + i;
	vbo b = {src, sizeof(src), 0};
	GLsizei n[] = {3,0,3,3};
	const void *off[] = {OFFSET(24), OFFSET(UINTPTR_MAX), OFFSET(0), OFFSET(24)};
	reset();
	vglSetElementCopyBudget(36);
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_INT, off, 4);
	assert(gathered == 1 && !calls && !error && saved_width == 4 && saved_count == 9);
	assert(!memcmp(captured, src+6, 12) && !memcmp(captured+12, src, 12));
	assert(!memcmp(captured+24, src+6, 12));
	reset();
	vglSetElementCopyBudget(35);
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_INT, off, 4);
	assert(!gathered && calls == 3 && circular_data_pool_ptr[0] == pool);
	reset();
	vglSetElementCopyBudget(UINT32_MAX);
	assert(element_copy_budget == 32768);
	circular_data_pool_ptr[0] = pool + 1;
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_SHORT, off, 4);
	assert(gathered == 1 && saved_width == 2 && saved_count == 9);
	assert(circular_data_pool_ptr[0] == pool + 24);
	assert(!memcmp(captured, src+6, 6) && !memcmp(captured+6, src, 6));
	reset();
	circular_data_pool_limit[0] = pool + 19;
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_SHORT, off, 4);
	assert(!gathered && calls == 3 && circular_data_pool_ptr[0] == pool);
	reset();
	n[0] = 2;
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_SHORT, off, 4);
	assert(!gathered && calls == 3);
	reset();
	n[0] = 3;
	off[3] = OFFSET(sizeof(src));
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_SHORT, off, 4);
	assert(!calls && !gathered && error == GL_INVALID_OPERATION);
	reset();
	off[0] = OFFSET(0);
	off[2] = OFFSET(6);
	off[3] = OFFSET(12);
	flux_draw_elements_runs(&b, GL_TRIANGLES, n, GL_UNSIGNED_SHORT, off, 4);
	assert(!gathered && calls == 1 && sizes[0] == 9);
	reset();
	n[0] = n[2] = 4096;
	off[0] = OFFSET(16384);
	off[2] = OFFSET(0);
	flux_draw_elements_runs(&b, GL_POINTS, n, GL_UNSIGNED_INT, off, 3);
	assert(gathered && saved_count == 8192 && circular_data_pool_ptr[0] == pool + 32768);
	reset();
	flux_draw_elements_runs(&b, GL_POINTS, n, GL_UNSIGNED_INT, off, 4);
	assert(!gathered && calls == 3);
	vglSetElementCopyBudget(0);
	reset();
	puts("PASS: scattered U16/U32, repeated offsets, byte caps, alignment and fallback");
}

int main(void) {
	testBenchmark();
	testGather();
	vbo buffer = {&buffer, 1024*1024, 0};
	GLsizei counts[512];
	const void *offsets[512];
	for (int i = 0; i < 512; i++) {
		counts[i] = 6;
		offsets[i] = OFFSET(i * 12);
	}
	flux_draw_elements_runs(&buffer, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, offsets, 512);
	assert(!error && calls == 1 && sizes[0] == 3072 && starts[0] == 0);
	assert(batch_stats.batches == 1 && batch_stats.source_draws == 512);
	assert(batch_stats.submitted_draws == 1 && !batch_stats.fallbacks);
	reset();
	counts[0] = MAX_IDX_NUMBER - 3;
	counts[1] = counts[2] = 3;
	offsets[1] = OFFSET(4 * counts[0]);
	offsets[2] = OFFSET(4 * MAX_IDX_NUMBER);
	flux_draw_elements_runs(&buffer, GL_TRIANGLES, counts, GL_UNSIGNED_INT, offsets, 3);
	assert(!error && calls == 2 && sizes[0] == MAX_IDX_NUMBER && sizes[1] == 3);
	assert(batch_stats.fallbacks == 1);
	reset();
	counts[0] = counts[1] = 3;
	offsets[1] = OFFSET(6);
	for (int i = 0; i < 5; ++i) {
		reset();
		buffer.mapped = i == 3;
		offsets[2] = i == 0 ? OFFSET(UINTPTR_MAX - 1) :
		             i == 1 ? OFFSET(buffer.size - 4) : i == 2 ? OFFSET(13) : OFFSET(12);
		counts[2] = i == 4 ? -1 : 3;
		flux_draw_elements_runs(&buffer, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, offsets, 3);
		assert(!calls && error == (i == 4 ? GL_INVALID_VALUE : GL_INVALID_OPERATION));
	}
	// Reconstruct each output span from whole inputs. No draw may cross a
	// gap, change order, or join an incomplete primitive to the next range.
	for (int trial = 0; trial < 12000; ++trial) {
		reset();
		int primitive = 1 + pick(3);
		unsigned width = pick(2) ? 2 : 4;
		unsigned cursor = width * pick(50);
		for (int i = 0; i < 64; ++i) {
			if (!pick(5))
				cursor = width * pick(100);
			counts[i] = pick(10);
			offsets[i] = counts[i] ? OFFSET(cursor) : OFFSET(UINTPTR_MAX);
			cursor += counts[i] * width;
		}
		flux_draw_elements_runs(&buffer, primitive - 1, counts,
		                     width == 2 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, offsets, 64);
		assert(!error);
		int pos = 0;
		for (int i = 0; i < calls; ++i) {
			int consumed = 0;
			while (consumed < sizes[i]) {
				while (pos < 64 && !counts[pos])
					++pos;
				assert(pos < 64 && (uintptr_t)offsets[pos] == starts[i] + width * consumed);
				if (counts[pos] != sizes[i])
					assert(counts[pos] % primitive == 0);
				consumed += counts[pos++];
			}
			assert(consumed == sizes[i]);
		}
		while (pos < 64)
			assert(!counts[pos++]);
	}
	puts("PASS: EBO 512 -> 1, 12000 randomized runs, byte bounds, alignment, mapped storage");
}
