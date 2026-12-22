// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <sgxl/gl2.h>
#ifdef __cplusplus
extern "C" {
#endif

// Zero-initialize before first use. Owns the index buffer until destruction.
typedef struct {
	GLuint buffer;
	GLenum mode;
	GLsizei indices;
} FluxSgxlBatch;

GLboolean fluxSgxlPrepare(FluxSgxlBatch *batch, GLenum mode, const GLint *first,
                          const GLsizei *count, GLsizei draws);
void fluxSgxlDraw(const FluxSgxlBatch *batch);
void fluxSgxlDestroy(FluxSgxlBatch *batch);

#ifdef __cplusplus
}
#endif
