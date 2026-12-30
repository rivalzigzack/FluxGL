// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define VERTEX_ATTRIBS_NUM 16
#define vgl_fast_memcpy memcpy
typedef int GLboolean, SceGxmVertexProgram, SceGxmVertexStream;
typedef struct { uint32_t vertex_layout_version; } vao;
typedef struct {
	uint32_t vertex_layout_version, attr_num;
	SceGxmVertexProgram *vprog;
} program;
static vao *cur_vao;
#include "../source/flux_layout.inc"

int main(void) {
	vao arrays[4] = {{0}};
	program p = {++vertex_program_layout_current_ver, 1, NULL};
	int programs[8], stride = 28;
	for (unsigned i = 0; i < 8; i++) {
		cur_vao = &arrays[i / 2];
		p.vprog = &programs[i];
		vertex_layout_cache_insert(&p, VERTEX_LAYOUT_ELEMENTS, i & 1, 0, 1, i & 1, NULL);
	}
	for (unsigned i = 0; i < 1000; i++) {
		cur_vao = &arrays[(i / 2) % 4];
		vertex_layout_cache_entry *hit = vertex_layout_lookup(&p, VERTEX_LAYOUT_ELEMENTS, i & 1);
		assert(hit && hit->vprog == &programs[i % 8]);
#ifdef FLUX_SHARED_STREAMS
		assert(hit->shared_stream == (i & 1));
#endif
	}
	cur_vao->vertex_layout_version++;
	assert(!vertex_layout_lookup(&p, VERTEX_LAYOUT_ELEMENTS, 1));
	vertex_layout_cache_insert(&p, VERTEX_LAYOUT_MULTI_DRAW, 0, 0, 0, 0, &stride);
	stride = 12;
	assert(vertex_layout_lookup(&p, VERTEX_LAYOUT_MULTI_DRAW, 0)->stream[0] == 28);
	p.vertex_layout_version++;
	assert(!vertex_layout_lookup(&p, VERTEX_LAYOUT_MULTI_DRAW, 0));
	puts("PASS: 1000 alternating U16/U32 layouts, VAO and program invalidation");
}
