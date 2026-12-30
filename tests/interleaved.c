// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define VERTEX_ATTRIBS_NUM 16
typedef int GLboolean;
enum { GL_FALSE, GL_TRUE };
typedef struct { int id; } vbo;
typedef struct { unsigned stride, indexSource; } SceGxmVertexStream;
typedef struct { unsigned streamIndex, offset, regIndex; } SceGxmVertexAttribute;
typedef struct { unsigned attr_num, attr_map[5]; vbo *vshader; int vprog; } program;
static struct { unsigned vertex_attrib_state; vbo *vertex_attrib_vbo[5]; } state, *cur_vao = &state;
static void patch_vertex_program(int id, SceGxmVertexAttribute *a, unsigned count,
                                 const SceGxmVertexStream *streams, unsigned n, int *out) {
	assert(id == 1 && count == 5 && n == 1 && streams[0].stride == 68);
	for (unsigned i = 0; i < count; ++i)
		assert(a[i].streamIndex == 0 && a[i].offset == i * 12 && a[i].regIndex == 4-i);
	*out = 42;
}
#include "../source/flux_interleaved.inc"

int main(void) {
	vbo buffer = {1}, other = {2};
	program p = {5, {4,2,1,3,0}, &buffer, 0};
	SceGxmVertexStream s[5];
	SceGxmVertexAttribute a[5];
	state.vertex_attrib_state = 31;
	for (unsigned i = 0; i < 5; ++i) {
		state.vertex_attrib_vbo[i] = &buffer;
		s[i] = (SceGxmVertexStream){68, 0};
		a[i] = (SceGxmVertexAttribute){i, i*12, 4-i};
	}
#ifndef FLUX_SHARED_STREAMS
	assert(!flux_share_stream(&p, s));
	puts("PASS: opt-out keeps independent GXM streams on a compatible packed VBO");
	return 0;
#endif
	assert(flux_share_stream(&p, s));
	flux_patch_shared_stream(&p, a, s);
	assert(p.vprog == 42 && a[4].streamIndex == 4);
	s[2].indexSource = 2;
	assert(!flux_share_stream(&p, s));
	s[2].indexSource = 0;
	s[1].stride = 32;
	assert(!flux_share_stream(&p, s));
	s[1].stride = 68;
	state.vertex_attrib_vbo[0] = &other;
	assert(!flux_share_stream(&p, s));
	state.vertex_attrib_vbo[0] = NULL;
	assert(!flux_share_stream(&p, s));
	state.vertex_attrib_vbo[0] = &buffer;
	state.vertex_attrib_state = 15;
	assert(!flux_share_stream(&p, s));
	puts("PASS: shared stream, preserved VAO, stride, instance source, constants and mixed buffers");
}
