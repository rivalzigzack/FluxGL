// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
typedef int GLboolean;
enum { GL_FALSE, GL_TRUE };
typedef struct { int attr_num; unsigned attr_map[2]; } program;
typedef struct { void *ptr; int last_frame; } vbo;
static struct {
	unsigned vertex_attrib_state, vertex_attrib_offsets[4];
	vbo *vertex_attrib_vbo[4];
	float vertex_attrib_value[4][4];
	struct { unsigned stride; } vertex_stream_config[4];
} vao, *cur_vao = &vao;
static int vgl_framecount = 8;
#include "../source/flux_single.inc"
int main(void) {
	program p = {1, {3}};
	uint8_t bytes[64];
	void *out = NULL;
	assert(flux_single_stream(&p, 1, &out) && out == vao.vertex_attrib_value[3]);
	vao.vertex_attrib_state = 8;
	assert(!flux_single_stream(&p, 1, &out));
	vbo b = {bytes, 0};
	vao.vertex_attrib_vbo[3] = &b;
	vao.vertex_attrib_offsets[3] = 4;
	vao.vertex_stream_config[3].stride = 12;
	assert(flux_single_stream(&p, 2, &out) && out == bytes+28 && b.last_frame == 8);
	b.ptr = bytes+8;
	++vgl_framecount;
	assert(flux_single_stream(&p, 0, &out) && out == bytes+12 && b.last_frame == 9);
	p.attr_num = 2;
	assert(!flux_single_stream(&p, 0, &out));
	p.attr_num = 0;
	assert(!flux_single_stream(&p, 0, &out));
	puts("PASS: live VBO, offsets, constants, storage replacement and fallback");
}
