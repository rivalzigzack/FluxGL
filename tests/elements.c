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
#include "../source/flux_elements.inc"

static void reset(void) {
	error = calls = 0;
	memset(&batch_stats, 0, sizeof(batch_stats));
}

static uint32_t seed = 42;
static unsigned pick(unsigned bound) {
	seed = seed * 1664525u + 1013904223u;
	return (seed >> 8) % bound;
}

int main(void) {
	vbo buffer = {&buffer, 1024*1024, 0};
	GLsizei counts[512];
	const void *offsets[512];
	for (int i = 0; i < 512; i++) {
		counts[i] = 6;
		offsets[i] = OFFSET(i * 12);
	}
	fluxDrawElementsRuns(&buffer, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, offsets, 512);
	assert(!error && calls == 1 && sizes[0] == 3072 && starts[0] == 0);
	assert(batch_stats.batches == 1 && batch_stats.source_draws == 512);
	assert(batch_stats.submitted_draws == 1 && !batch_stats.fallbacks);
	reset();
	counts[0] = MAX_IDX_NUMBER - 3;
	counts[1] = counts[2] = 3;
	offsets[1] = OFFSET(4 * counts[0]);
	offsets[2] = OFFSET(4 * MAX_IDX_NUMBER);
	fluxDrawElementsRuns(&buffer, GL_TRIANGLES, counts, GL_UNSIGNED_INT, offsets, 3);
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
		fluxDrawElementsRuns(&buffer, GL_TRIANGLES, counts, GL_UNSIGNED_SHORT, offsets, 3);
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
		fluxDrawElementsRuns(&buffer, primitive - 1, counts,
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
