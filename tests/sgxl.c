// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#include "../sgxl/flux_sgxl.h"

static GLuint binding = 37;
static int bytes, deleted, calls;
void glGetIntegerv(GLenum name, GLint *out) {
	assert(name == GL_ELEMENT_ARRAY_BUFFER_BINDING);
	*out = binding;
}
void glGenBuffers(GLsizei n, GLuint *id) {
	assert(n == 1);
	*id = 8;
}
void glBindBuffer(GLenum target, GLuint id) {
	assert(target == GL_ELEMENT_ARRAY_BUFFER);
	binding = id;
}
void glBufferData(GLenum target, GLsizei size, const GLvoid *data, GLenum usage) {
	assert(target == GL_ELEMENT_ARRAY_BUFFER && usage == GL_STATIC_DRAW && binding == 8);
	const uint16_t *idx = data;
	assert(size == 24 && idx[0] == 4 && idx[11] == 11);
	assert(idx[3] == (deleted == 2 ? 5 : deleted ? 4 : 6));
	assert(idx[6] == 8 && idx[9] == (deleted == 2 ? 9 : deleted ? 8 : 10));
	bytes = size;
}
void glGetBufferParameteriv(GLenum target, GLenum name, GLint *out) {
	assert(target == GL_ELEMENT_ARRAY_BUFFER && name == GL_BUFFER_SIZE);
	*out = bytes;
}
void glDrawElements(GLenum mode, GLsizei n, GLenum type, const GLvoid *data) {
	assert(binding == 8 && mode == GL_TRIANGLES && n == 12 && type == GL_UNSIGNED_SHORT && !data);
	++calls;
}
void glDeleteBuffers(GLsizei n, const GLuint *id) {
	assert(n == 1 && *id == 8);
	++deleted;
}
int main(void) {
	FluxSgxlBatch batch = {0};
	GLint first[] = {4,8};
	GLsizei count[] = {4,4};
	assert(fluxSgxlPrepare(&batch, GL_TRIANGLE_STRIP, first, count, 2));
	assert(binding == 37);
	assert(!fluxSgxlPrepare(&batch, GL_TRIANGLE_STRIP, first, count, 2));
	fluxSgxlDraw(&batch);
	assert(binding == 37);
	fluxSgxlDraw(&batch);
	fluxSgxlDestroy(&batch);
	fluxSgxlDestroy(&batch);
	assert(binding == 37 && deleted == 1 && calls == 2 && !batch.buffer);
	assert(fluxSgxlPrepare(&batch, GL_TRIANGLE_FAN, first, count, 2));
	fluxSgxlDraw(&batch);
	fluxSgxlDestroy(&batch);
	assert(binding == 37 && deleted == 2 && calls == 3);
	assert(fluxSgxlPrepare(&batch, GL_QUADS, first, count, 2));
	assert(batch.mode == GL_TRIANGLES && batch.indices == 12);
	fluxSgxlDraw(&batch);
	fluxSgxlDestroy(&batch);
	assert(binding == 37 && deleted == 3 && calls == 4);
	puts("PASS: SGXL quads, fans, offset, draw reuse, EBO restore, destruction");
}
