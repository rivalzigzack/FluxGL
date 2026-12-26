// SPDX-License-Identifier: LGPL-3.0-or-later
// Included once in draw.c. One GPU-visible allocation owns header and indices.
struct VglPreparedBatch {
	GLenum mode;
	GLsizei draws, size;
	uint32_t width;
	uint16_t indices[];
};

static uint32_t flux_prepared_size(uint32_t n, unsigned width) {
	return sizeof(VglPreparedBatch) + ((n * width + 3u) & ~3u);
}

uint32_t vglPreparedBatchBytes(const VglPreparedBatch *batch) {
	return batch ? flux_prepared_size(batch->size, batch->width) : 0;
}

static VglPreparedBatch *flux_allocate_batch(GLenum mode, GLsizei draws, uint32_t n,
                                             unsigned width, uint32_t budget) {
	uint32_t bytes = flux_prepared_size(n, width);
	if (bytes > budget) {
		return NULL;
	}
	VglPreparedBatch *batch = vgl_malloc(bytes, VGL_MEM_RAM);
	if (batch) {
		batch->mode = mode;
		batch->draws = draws;
		batch->size = n;
		batch->width = width;
	}
	return batch;
}

VglPreparedBatch *vglPrepareArrayBatch(GLenum mode, const GLint *first, const GLsizei *count,
                                       GLsizei draws, uint32_t byte_budget) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread) {
		return NULL;
	}
#endif
#ifdef CIRCULAR_POOL_SPEEDHACK
	return NULL;
#endif
	if (recording) {
		return NULL;
	}
	uint32_t n = flux_index_count(mode, first, count, draws);
	if (!n) {
		return NULL;
	}
	VglPreparedBatch *batch = flux_allocate_batch(mode, draws, n, 2, byte_budget);
	if (batch) {
		flux_write_indices(batch->indices, mode, first, count, draws);
	}
	return batch;
}

VglPreparedBatch *vglPrepareElementBatch(GLenum mode, const GLsizei *count, GLenum type,
                                         const GLvoid *const *offsets, GLsizei draws, uint32_t byte_budget) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread) {
		return NULL;
	}
#endif
#ifdef CIRCULAR_POOL_SPEEDHACK
	return NULL;
#endif
	if (recording || !cur_vao || !count || !offsets || draws < 1 || draws > 8192 ||
	    (mode != GL_TRIANGLES && mode != GL_LINES && mode != GL_POINTS) ||
	    (type != GL_UNSIGNED_BYTE && type != GL_UNSIGNED_SHORT && type != GL_UNSIGNED_INT)) {
		return NULL;
	}
	const vbo *ebo = (const vbo *)(uintptr_t)cur_vao->index_array_unit;
	if (!ebo || !ebo->ptr || ebo->mapped || ebo->size <= 0) {
		return NULL;
	}
	const uint32_t width = type == GL_UNSIGNED_INT ? 4 : 2;
	const unsigned input_shift = type == GL_UNSIGNED_BYTE ? 0u : type == GL_UNSIGNED_SHORT ? 1u : 2u;
	const unsigned input_mask = (1u << input_shift) - 1u;
	const unsigned capacity = type == GL_UNSIGNED_INT ? 8192u : 16384u;
	const int primitive = mode == GL_TRIANGLES ? 3 : mode == GL_LINES ? 2 : 1;
	uint32_t n = 0, ranges = 0;
	for (GLsizei i = 0; i < draws; i++) {
		if (!count[i]) {
			continue;
		}
		uintptr_t off = (uintptr_t)offsets[i];
		if (count[i] < 0 || flux_trailing_vertices(count[i], primitive) || (off & input_mask) ||
		    off > (uintptr_t)ebo->size || (unsigned)count[i] > (((uintptr_t)ebo->size - off) >> input_shift) ||
		    (unsigned)count[i] > capacity - n) {
			return NULL;
		}
		n += count[i];
		++ranges;
	}
	if (!ranges) {
		return NULL;
	}
	VglPreparedBatch *batch = flux_allocate_batch(mode, ranges, n, width, byte_budget);
	if (!batch) {
		return NULL;
	}
	uint8_t *dst = (uint8_t *)batch->indices;
	for (GLsizei i = 0; i < draws; i++) {
		if (!count[i]) {
			continue;
		}
		uint32_t bytes = count[i] * width;
		const uint8_t *src = (const uint8_t *)ebo->ptr + (uintptr_t)offsets[i];
		if (type == GL_UNSIGNED_BYTE) {
			flux_expand_u8_indices((uint16_t *)dst, src, count[i]);
		} else {
			memcpy(dst, src, bytes);
		}
		dst += bytes;
	}
	return batch;
}

void vglDrawPreparedBatch(const VglPreparedBatch *batch) {
	THREAD_SAFE()
	if (!batch || recording || !flux_can_replay()) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	}
	submit_batch(batch->mode, (uint16_t *)batch->indices, batch->size, batch->draws,
	            batch->width == 4 ? FLUX_PREPARED32 : FLUX_PREPARED);
}

GLboolean vglDestroyPreparedBatch(VglPreparedBatch **owner) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread) {
		return GL_FALSE;
	}
#endif
	if (!owner || !*owner) {
		return GL_TRUE;
	}
	// Never overwrite an in-flight allocation or overflow vitaGL's purge list.
	if (recording || frame_elem_purge_idx >= FRAME_PURGE_LIST_SIZE) {
		return GL_FALSE;
	}
	mark_as_dirty(*owner);
	*owner = NULL;
	return GL_TRUE;
}
