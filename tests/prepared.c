// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
enum { GL_POINTS, GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES,
       GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN, FLUX_PREPARED, GL_INVALID_OPERATION };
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
static int canBatchArrays(void) { return eligible; }
static void submitBatch(GLenum mode, uint16_t *idx, GLsizei n, GLsizei draws, int src) {
	assert(src == FLUX_PREPARED && mode == GL_TRIANGLE_FAN && n == 9 && draws == 2);
	const uint16_t expected[] = {7,8,9,7,9,10,22,23,24};
	for (int i = 0; i < n; ++i)
		assert(idx[i] == expected[i]);
	++calls;
}
#include "../source/flux_batch.h"
#include "../source/flux_prepared.inc"

int main(void) {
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
