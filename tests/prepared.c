// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
typedef void GLvoid;
typedef struct { void *ptr; int32_t size; int mapped; } vbo;
static struct TestVAO { uintptr_t index_array_unit; } vao, *cur_vao = &vao;
#define OFF(x) ((const void *)(uintptr_t)(x))
enum { GL_POINTS, GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES,
       GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN, GL_QUADS, FLUX_PREPARED, FLUX_PREPARED32, GL_UNSIGNED_SHORT, GL_UNSIGNED_INT, GL_UNSIGNED_BYTE, GL_INVALID_OPERATION };
#define GL_TRUE 1
#define GL_FALSE 0
#define THREAD_SAFE()
#define SET_GL_ERROR(x) error = x; return;
#define FRAME_PURGE_LIST_SIZE 1
#define mark_as_dirty(p) pending = (p)
#define vgl_malloc(n, pool) (fail ? NULL : malloc(n))
typedef int32_t GLint, GLsizei, GLboolean;
typedef uint32_t GLenum;
typedef struct VglPreparedBatch VglPreparedBatch;
static int recording, frame_elem_purge_idx, fail, error, calls, eligible = 1;
static void *pending;
static int flux_can_replay(void) { return eligible; }
static void submit_batch(GLenum mode, uint16_t *idx, GLsizei n, GLsizei draws, int src) {
	if (mode == GL_POINTS) {
		assert(src == FLUX_PREPARED && n == 256 && draws == 1);
		for (int i = 0; i < n; ++i)
			assert(idx[i] == i);
		++calls;
		return;
	}
	if (mode == GL_TRIANGLES) {
		assert(draws == 3 && n == 9);
		const uint32_t ids[] = {3,4,5,0,1,2,3,4,5};
		for (int i = 0; i < n; i++) {
			if (src == FLUX_PREPARED32) {
				uint32_t word;
				memcpy(&word, idx + 2*i, 4);
				assert(word == 70000u + ids[i]);
			} else {
				assert(src == FLUX_PREPARED && idx[i] == 100u + ids[i]);
			}
		}
		calls++;
		return;
	}
	assert(src == FLUX_PREPARED && mode == GL_TRIANGLE_FAN && n == 9 && draws == 2);
	const uint16_t expected[] = {7,8,9,7,9,10,22,23,24};
	for (int i = 0; i < n; ++i)
		assert(idx[i] == expected[i]);
	++calls;
}
#include "../source/flux_batch.h"
#include "../source/flux_widen.inc"
#include "../source/flux_prepared.inc"

static void testSnapshot(unsigned width) {
	unsigned type = width == 4 ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT;
	const unsigned bytes = width == 4 ? 52 : 36;
	uint32_t wide[] = {70000,70001,70002,70003,70004,70005};
	uint16_t narrow[] = {100,101,102,103,104,105};
	vbo ebo = {width == 4 ? (void *)wide : (void *)narrow, 6 * (int)width, 0};
	GLsizei counts[] = {3,0,3,3};
	const void *off[] = {OFF(3*width), OFF(UINTPTR_MAX), OFF(0), OFF(3*width)};
	#define PREPARE(budget) vglPrepareElementBatch(GL_TRIANGLES, counts, type, off, 4, budget)
	assert(!PREPARE(bytes));
	vao.index_array_unit = (uintptr_t)&ebo;
	assert(!PREPARE(bytes-1));
	ebo.mapped = 1;
	assert(!PREPARE(bytes));
	ebo.mapped = 0;
	off[3] = OFF(UINTPTR_MAX - width + 1);
	assert(!PREPARE(bytes));
	off[3] = OFF(1);
	assert(!PREPARE(bytes));
	off[3] = OFF(3*width);
	counts[0] = 2;
	assert(!PREPARE(bytes));
	counts[0] = 3;
	fail = 1;
	assert(!PREPARE(bytes));
	fail = 0;
	VglPreparedBatch *b = PREPARE(bytes);
	#undef PREPARE
	assert(b && vglPreparedBatchBytes(b) == bytes);
	memset(ebo.ptr, 0, ebo.size);
	memset(counts, 0, sizeof(counts));
	memset(off, 0, sizeof(off));
	vao.index_array_unit = 0;
	for (int i = 0; i < 1000; ++i)
		vglDrawPreparedBatch(b);
	assert(calls == 1000 && !error);
	assert(vglDestroyPreparedBatch(&b) && !vglPreparedBatchBytes(b));
	free(pending);
	pending = NULL;
	calls = 0;
}

static void testLimits(void) {
	uint16_t src[16384];
	GLsizei counts[512];
	const void *offsets[512];
	for (unsigned i = 0; i < 16384; ++i)
		src[i] = i;
	for (unsigned i = 0; i < 512; ++i) {
		counts[i] = 6;
		offsets[i] = OFF((511-i)*12);
	}
	vbo ebo = {src,sizeof(src),0};
	vao.index_array_unit = (uintptr_t)&ebo;
	VglPreparedBatch *b = vglPrepareElementBatch(GL_TRIANGLES, counts, GL_UNSIGNED_SHORT,
	                                            offsets, 512, 6160);
	assert(b && vglPreparedBatchBytes(b) == 6160 && b->size == 3072 && b->draws == 512);
	for (int i = 0; i < 512; ++i)
		assert(!memcmp(b->indices + i*6, src + (511-i)*6, 12));
	assert(vglDestroyPreparedBatch(&b));
	free(pending);
	pending = NULL;
	offsets[0] = offsets[1] = OFF(0);
	counts[0] = counts[1] = 8192;
	b = vglPrepareElementBatch(GL_POINTS, counts, GL_UNSIGNED_SHORT, offsets, 2, 32784);
	assert(b && vglPreparedBatchBytes(b) == 32784);
	assert(vglDestroyPreparedBatch(&b));
	free(pending);
	pending = NULL;
	counts[1]++;
	assert(!vglPrepareElementBatch(GL_POINTS, counts, GL_UNSIGNED_SHORT, offsets, 2, UINT32_MAX));
	assert(!vglPrepareElementBatch(GL_TRIANGLE_STRIP, counts, GL_UNSIGNED_SHORT, offsets, 2, UINT32_MAX));
	vao.index_array_unit = 0;
	puts("PASS: 512 reversed spans, 6160 bytes, full and oversized snapshots");
}

static void testBytes(void) {
	uint8_t bytes[257] = {0};
	for (int i = 0; i < 256; ++i)
		bytes[i+1] = i;
	vbo ebo = {bytes, sizeof(bytes), 0};
	vao.index_array_unit = (uintptr_t)&ebo;
	GLsizei n[] = {256,0,3};
	const void *off[] = {OFF(1), OFF(UINTPTR_MAX), OFF(254)};
	#define SNAP(k,b) vglPrepareElementBatch(GL_POINTS,n,GL_UNSIGNED_BYTE,off,k,b)
	assert(!SNAP(0,528) && !SNAP(1,527));
	n[0] = 257;
	assert(!SNAP(1,1024));
	n[0] = 256;
	VglPreparedBatch *b = SNAP(3,536);
	assert(b && b->draws == 2 && b->size == 259 && b->indices[256] == 253 && b->indices[258] == 255);
	assert(vglDestroyPreparedBatch(&b));
	free(pending);
	pending = NULL;
	b = SNAP(1,528);
	assert(b && vglPreparedBatchBytes(b) == 528);
	#undef SNAP
	memset(bytes,0,sizeof(bytes));
	vao.index_array_unit = 0;
	vglDrawPreparedBatch(b);
	assert(calls == 1 && !error);
	calls = 0;
	assert(vglDestroyPreparedBatch(&b));
	free(pending);
	pending = NULL;
	puts("PASS: expanded U8 budget, odd offsets, single range, immutable replay");
}

int main(void) {
	testBytes();
	testLimits();
	testSnapshot(2);
	testSnapshot(4);
	puts("PASS: U16/U32 EBO snapshots, repeated ranges, source overwritten, 2000 replays");
	GLint first[] = {7,22}, count[] = {4,3};
	assert(!vglPrepareArrayBatch(GL_TRIANGLE_FAN, first, count, 2, 35));
	assert(!vglPrepareArrayBatch(GL_TRIANGLE_FAN, NULL, count, 2, 4096));
	fail = 1;
	assert(!vglPrepareArrayBatch(GL_TRIANGLE_FAN, first, count, 2, 36));
	fail = 0;
	VglPreparedBatch *b = vglPrepareArrayBatch(GL_TRIANGLE_FAN, first, count, 2, 36);
	assert(b);
	first[0] = count[0] = 0;
	for (int i = 0; i < 1000; ++i)
		vglDrawPreparedBatch(b);
	eligible = 0;
	vglDrawPreparedBatch(b);
	assert(error == GL_INVALID_OPERATION && calls == 1000);
	eligible = 1;
	recording = 1;
	error = 0;
	vglDrawPreparedBatch(b);
	assert(error == GL_INVALID_OPERATION && !vglDestroyPreparedBatch(&b));
	recording = 0;
	frame_elem_purge_idx = 1;
	assert(!vglDestroyPreparedBatch(&b) && b && !pending);
	frame_elem_purge_idx = 0;
	void *original = b;
	assert(vglDestroyPreparedBatch(&b) && !b && pending == original);
	assert(vglDestroyPreparedBatch(&b));
	free(pending);
	puts("PASS: prepared batch budget, allocation failure, 1000 replays, state and purge queue");
}
