// SPDX-License-Identifier: LGPL-3.0-or-later
// DrawArrays already offsets the vertex streams by first. All indices here
// must therefore be relative to vertex zero, including the closing edge.
static inline uint16_t *flux_array_indices(GLenum mode, GLsizei *count) {
	const GLsizei n = *count;
	switch (mode) {
	case GL_QUADS:
		*count = (n / 4) * 6;
		return default_quads_idx_ptr;
	case GL_LINE_STRIP:
		*count = (n - 1) * 2;
		return default_line_strips_idx_ptr;
	case GL_LINE_LOOP: {
		uint16_t *ptr = flux_get_loop_indices(n);
		if (!ptr) {
			ptr = gpu_alloc_mapped_temp(n * 2 * sizeof(*ptr));
			if (!ptr)
				return NULL;
			flux_write_loop_indices(ptr, n);
		}
		*count = n * 2;
		return ptr;
	}
	default:
		return default_idx_ptr;
	}
}

// GXM takes the total number of indices and the wrap per instance as U32.
// Calculate the expanded count before allocating or touching client memory.
static inline uint32_t flux_output_count(GLenum mode, GLsizei n) {
	if (n <= 0)
		return 0;
	switch (mode) {
	case GL_QUADS: return ((uint32_t)n / 4) * 6;
	case GL_LINE_LOOP: return n < 2 ? 0 : (uint32_t)n * 2;
	case GL_LINE_STRIP: return (uint32_t)(n - 1) * 2;
	default: return (uint32_t)n;
	}
}

static inline GLboolean flux_instances_fit(uint32_t wrap, GLsizei instances) {
	return instances > 0 && wrap && (uint64_t)wrap * (uint32_t)instances <= UINT32_MAX;
}

#define FLUX_INDEX uint16_t
#define FLUX_CONVERT flux_convert_u16
#include "flux_convert.inc"
#undef FLUX_INDEX
#undef FLUX_CONVERT
#define FLUX_INDEX uint32_t
#define FLUX_CONVERT flux_convert_u32
#include "flux_convert.inc"
#undef FLUX_INDEX
#undef FLUX_CONVERT
