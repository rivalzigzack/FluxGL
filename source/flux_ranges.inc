// SPDX-License-Identifier: LGPL-3.0-or-later
// Max ranges handled by the shared-setup multi-draw path. Static descriptor
// arrays avoid any heap churn; larger requests use the per-range fallback.
#define FLUX_SHARED_MAX_RANGES 1024
static GLsizei flux_shared_idx_counts[FLUX_SHARED_MAX_RANGES];
static const uint16_t *flux_shared_idx_ptrs[FLUX_SHARED_MAX_RANGES];

// Use one table for all draws when possible. Only line loops of different
// lengths need separate pointers because each loop ends with (last, 0).
// Return GL_FALSE to let glDrawArrays validate and draw individual ranges.
static GLboolean flux_setup_multi_draw_indices(GLenum mode, const GLsizei *count, GLsizei drawcount, GLboolean empty,
                                               uint16_t **out_idx_ptr, const GLsizei **out_idx_counts, const uint16_t *const **out_idx_ptrs) {
	*out_idx_counts = NULL;
	*out_idx_ptrs = NULL;
	if (empty || drawcount < 1) {
		return GL_FALSE; // keep skipping empty ranges through the per-range path
	}
	if (mode != GL_QUADS && mode != GL_LINE_STRIP && mode != GL_LINE_LOOP) {
		for (GLsizei i = 0; i < drawcount; i++) {
			GLsizei vertices = count[i];
			if (vertices <= 0 || vertices > MAX_IDX_NUMBER || (mode == GL_TRIANGLES && vertices % 3) ||
			    (mode == GL_LINES && vertices % 2) ||
			    ((mode == GL_TRIANGLE_STRIP || mode == GL_TRIANGLE_FAN) && vertices < 3)) {
				return GL_FALSE;
			}
		}
		*out_idx_ptr = default_idx_ptr; // native topologies use the sequential table as upstream
		return GL_TRUE;
	}
	if (drawcount > FLUX_SHARED_MAX_RANGES) {
		return GL_FALSE;
	}
	// Direct-mapped table. Check the length on collisions. Store the draw
	// index plus one so that zero denotes an empty slot.
	uint16_t recent[64];
	uint32_t loop_indices = 0;
	if (mode == GL_LINE_LOOP) {
		memset(recent, 0, sizeof(recent));
	}
	const GLsizei limit = flux_vertex_limit(mode);
	for (GLsizei i = 0; i < drawcount; i++) {
		GLsizei vertices = count[i];
		if (vertices < 2 || vertices > limit) {
			return GL_FALSE;
		}
		if (mode == GL_QUADS) {
			if (vertices % 4) {
				return GL_FALSE;
			}
			flux_shared_idx_counts[i] = (vertices / 4) * 6;
		} else if (mode == GL_LINE_STRIP) {
			flux_shared_idx_counts[i] = (vertices - 1) * 2;
		} else {
			flux_shared_idx_counts[i] = vertices * 2;
			unsigned slot = vertices & 63;
			int previous = (int)recent[slot] - 1;
			if (previous < 0 || count[previous] != vertices) {
				recent[slot] = i + 1;
				loop_indices += vertices * 2;
			}
		}
	}
	if (mode == GL_LINE_LOOP) {
		if (loop_indices == (uint32_t)count[0] * 2) {
			uint16_t *shared = flux_get_loop_indices(count[0]);
			if (shared) {
				*out_idx_ptr = shared;
				*out_idx_counts = flux_shared_idx_counts;
				return GL_TRUE;
			}
		}
		if (loop_indices > MAX_IDX_NUMBER + 2u) {
			return GL_FALSE;
		}
		uint16_t *dst = gpu_alloc_mapped_temp(loop_indices * sizeof(uint16_t));
		if (!dst) {
			return GL_FALSE;
		}
		memset(recent, 0, sizeof(recent));
		for (GLsizei i = 0; i < drawcount; i++) {
			GLsizei vertices = count[i];
			unsigned slot = vertices & 63;
			int previous = (int)recent[slot] - 1;
			if (previous >= 0 && count[previous] == vertices) {
				flux_shared_idx_ptrs[i] = flux_shared_idx_ptrs[previous];
				continue;
			}
			recent[slot] = i + 1;
			flux_write_loop_indices(dst, vertices);
			flux_shared_idx_ptrs[i] = dst;
			dst += vertices * 2;
		}
		*out_idx_ptrs = flux_shared_idx_ptrs;
	} else {
		*out_idx_ptr = (mode == GL_QUADS) ? default_quads_idx_ptr : default_line_strips_idx_ptr;
	}
	*out_idx_counts = flux_shared_idx_counts;
	return GL_TRUE;
}

// Counts and offsets have already been checked by glMultiDrawArrays.
static void flux_draw_separate_ranges(GLenum mode, const GLint *first, const GLsizei *count, GLsizei draws) {
	const GLsizei limit = flux_vertex_limit(mode);
	GLsizei width = 1;
	if (mode == GL_QUADS) {
		width = 4;
	} else if (mode == GL_TRIANGLES) {
		width = 3;
	} else if (mode == GL_LINES) {
		width = 2;
	}
	for (GLsizei i = 0; i < draws; i++) {
		if (count[i] - flux_trailing_vertices(count[i], width) > limit) {
			SET_GL_ERROR(GL_INVALID_VALUE)
		}
	}
	for (GLsizei i = 0; i < draws; i++) {
		GLsizei vertices = count[i] - flux_trailing_vertices(count[i], width);
		if (vertices && !(vertices < 2 && (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP))) {
			glDrawArrays(mode, first[i], vertices);
		}
	}
}
