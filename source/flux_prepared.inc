// SPDX-License-Identifier: LGPL-3.0-or-later
// Included once in draw.c. One GPU-visible allocation owns header and indices.
struct VglPreparedBatch {
	GLenum mode;
	GLsizei draws, size;
	uint32_t reserved;
	uint16_t indices[];
};

VglPreparedBatch *vglPrepareArrayBatch(GLenum mode, const GLint *first, const GLsizei *count,
                                        GLsizei draws, uint32_t byte_budget) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread)
		return NULL;
#endif
#ifdef CIRCULAR_POOL_SPEEDHACK
	return NULL;
#endif
	if (recording)
		return NULL;
	uint32_t n = fluxIndexCount(mode, first, count, draws);
	if (!n)
		return NULL;
	uint32_t bytes = sizeof(VglPreparedBatch) + ((n * sizeof(uint16_t) + 3u) & ~3u);
	if (bytes > byte_budget)
		return NULL;
	VglPreparedBatch *batch = vgl_malloc(bytes, VGL_MEM_RAM);
	if (!batch)
		return NULL;
	batch->mode = mode;
	batch->draws = draws;
	batch->size = n;
	batch->reserved = 0;
	fluxWriteIndices(batch->indices, mode, first, count, draws);
	return batch;
}

void vglDrawPreparedBatch(const VglPreparedBatch *batch) {
	THREAD_SAFE()
	if (!batch || recording || !canBatchArrays()) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	}
	submitBatch(batch->mode, (uint16_t *)batch->indices, batch->size, batch->draws, FLUX_PREPARED);
}

GLboolean vglDestroyPreparedBatch(VglPreparedBatch **owner) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread)
		return GL_FALSE;
#endif
	if (!owner || !*owner)
		return GL_TRUE;
	// Never overwrite an in-flight allocation or overflow vitaGL's purge list.
	if (recording || frame_elem_purge_idx >= FRAME_PURGE_LIST_SIZE)
		return GL_FALSE;
	mark_as_dirty(*owner);
	*owner = NULL;
	return GL_TRUE;
}
