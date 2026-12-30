// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef int32_t GLsizei;
typedef unsigned GLenum;
typedef int GLboolean;
enum { GL_FALSE, GL_TRUE, GL_QUADS, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES };
static uint16_t default_idx_ptr[6], default_quads_idx_ptr[6], default_line_strips_idx_ptr[6];
static uint16_t cached[8];
static uint32_t scratch[8];
static size_t allocated;
static int fail, use_cache;
static void *gpu_alloc_mapped_temp(size_t n) {
	allocated = n;
	assert(n <= sizeof scratch);
	return fail ? NULL : scratch;
}
static uint16_t *flux_get_loop_indices(GLsizei n) {
	assert(n == 4);
	return use_cache ? cached : NULL;
}
static void flux_write_loop_indices(uint16_t *dst, GLsizei n) {
	for (int i = 0; i < n; ++i) {
		dst[2*i] = i;
		dst[2*i+1] = (i+1) % n;
	}
}
#define vgl_fast_memcpy memcpy
#include "../source/flux_draw_indices.inc"

int main(void) {
	const uint32_t wide[] = {70000, 80000, 90000, 100000};
	const uint32_t quad[] = {70000,80000,100000,80000,90000,100000};
	const uint32_t loop[] = {70000,80000,80000,90000,90000,100000,100000,70000};
	const uint16_t narrow[] = {3,1,7,9}, expected[] = {3,1,9,1,7,9};
	GLsizei n = 4;
	const uint32_t *p = flux_convert_u32(GL_QUADS, wide, &n, GL_TRUE);
	assert(n == 6 && allocated == sizeof quad && !memcmp(p, quad, sizeof quad));
	n = 4;
	p = flux_convert_u32(GL_LINE_STRIP, wide, &n, GL_FALSE);
	assert(n == 6 && !memcmp(p, loop, 6*sizeof(*p)));
	n = 4;
	p = flux_convert_u32(GL_LINE_LOOP, wide, &n, GL_TRUE);
	assert(n == 8 && !memcmp(p, loop, sizeof loop));
	n = 4;
	const uint16_t *q = flux_convert_u16(GL_QUADS, narrow, &n, GL_FALSE);
	assert(n == 6 && allocated == sizeof expected && !memcmp(q, expected, sizeof expected));
	n = 4;
	assert(flux_convert_u16(GL_TRIANGLES, narrow, &n, GL_TRUE) == narrow);
	q = flux_array_indices(GL_LINE_LOOP, &n);
	assert(n == 8 && q[0] == 0 && q[6] == 3 && q[7] == 0);
	n = 4;
	fail = 1;
	assert(!flux_convert_u32(GL_QUADS, wide, &n, GL_FALSE) && n == 4);
	assert(!flux_array_indices(GL_LINE_LOOP, &n) && n == 4);
	use_cache = 1;
	assert(flux_array_indices(GL_LINE_LOOP, &n) == cached && n == 8);
	assert(!flux_instances_fit(6, -1) && !flux_instances_fit(6, 0));
	assert(flux_instances_fit(6, 715827882) && !flux_instances_fit(6, 715827883));
	assert(!flux_instances_fit(flux_output_count(GL_LINE_LOOP, 4), 536870912));
	assert(!flux_output_count(GL_LINE_STRIP, 1));
	n = INT32_MAX;
	assert(!flux_convert_u32(GL_LINE_LOOP, wide, &n, GL_FALSE));
	puts("PASS: U32 primitive conversion, exact allocation, loop reuse, OOM and instance limits");
}
