// SPDX-License-Identifier: LGPL-3.0-or-later
// Alternative SGXL backend for precomputed ranges. Never link both GL drivers.
#include "flux_sgxl.h"
#include "../source/flux_batch.h"
#include <stdlib.h>

GLboolean fluxSgxlPrepare(FluxSgxlBatch *batch, GLenum mode, const GLint *first,
                          const GLsizei *count, GLsizei draws) {
	if (!batch || batch->buffer || !first || !count)
		return GL_FALSE;
	int sprites = fluxSpriteRange(mode, first, count, draws);
	uint32_t n = sprites ? 6u * draws : fluxIndexCount(mode, first, count, draws);
	if (!n)
		return GL_FALSE;
	uint16_t *data = malloc((sprites ? 6u * FLUX_SPRITES : n) * sizeof(*data));
	if (!data)
		return GL_FALSE;
	if (sprites)
		fluxBuildSprites(data);
	else
		fluxWriteIndices(data, mode, first, count, draws);
	GLint saved = 0, bytes = 0;
	GLuint id = 0;
	glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &saved);
	glGenBuffers(1, &id);
	if (id) {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id);
		const uint16_t *start = sprites ? data + first[0] / 4 * 6 : data;
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(*data), start, GL_STATIC_DRAW);
		glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &bytes);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, saved);
	}
	free(data);
	if (!id || bytes != (GLint)(n * sizeof(uint16_t))) {
		if (id)
			glDeleteBuffers(1, &id);
		return GL_FALSE;
	}
	batch->buffer = id;
	batch->mode = sprites ? GL_TRIANGLES : mode;
	if (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP)
		batch->mode = GL_LINES;
	batch->indices = n;
	return GL_TRUE;
}

void fluxSgxlDraw(const FluxSgxlBatch *batch) {
	if (!batch || !batch->buffer)
		return;
	GLint saved = 0;
	glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &saved);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, batch->buffer);
	glDrawElements(batch->mode, batch->indices, GL_UNSIGNED_SHORT, NULL);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, saved);
}

void fluxSgxlDestroy(FluxSgxlBatch *batch) {
	if (batch && batch->buffer) {
		glDeleteBuffers(1, &batch->buffer);
		*batch = (FluxSgxlBatch){0};
	}
}
