// SPDX-License-Identifier: LGPL-3.0-or-later
// Counts and offsets have already been checked by glMultiDrawArrays.
static void fluxDrawSeparateRanges(GLenum mode, const GLint *first, const GLsizei *count, GLsizei draws) {
	GLsizei limit = MAX_IDX_NUMBER;
	GLsizei width = 1;
	if (mode == GL_QUADS) {
		width = 4;
		limit = (MAX_IDX_NUMBER / 6) * 4;
	} else if (mode == GL_LINE_STRIP || mode == GL_LINE_LOOP) {
		limit = MAX_IDX_NUMBER / 2 + 1;
	} else if (mode == GL_TRIANGLES) {
		width = 3;
	} else if (mode == GL_LINES) {
		width = 2;
	}
	for (GLsizei i = 0; i < draws; ++i) {
		if (count[i] - count[i] % width > limit) {
			SET_GL_ERROR(GL_INVALID_VALUE)
		}
	}
	for (GLsizei i = 0; i < draws; ++i) {
		GLsizei n = count[i] - count[i] % width;
		if (n && !(n < 2 && (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP)))
			glDrawArrays(mode, first[i], n);
	}
}
