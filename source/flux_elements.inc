// SPDX-License-Identifier: LGPL-3.0-or-later
#include "flux_indices.h"
static uint32_t element_copy_budget;

void vglSetElementCopyBudget(uint32_t bytes) {
	THREAD_SAFE()
	element_copy_budget = bytes > 32768u ? 32768u : bytes;
}

#if !defined(DISABLE_CIRCULAR_POOL) && !defined(CIRCULAR_POOL_SPEEDHACK)
// All EBO offsets have already been checked. Use only remaining frame space.
// Avoid both the heap fallback and any wrapping of an in-flight allocation.
static int flux_gather_elements(const vbo *ebo, GLenum mode, const GLsizei *count,
                                const GLvoid *const *indices, GLsizei draws,
                                unsigned index_shift, int indices_per_primitive) {
	const unsigned index_bytes = 1u << index_shift;
	uint32_t total = 0, ranges = 0;
	const unsigned capacity = element_copy_budget >> index_shift;
	uintptr_t end = 0;
	int scattered = 0;
	for (GLsizei i = 0; i < draws; i++) {
		if (!count[i]) {
			continue;
		}
		if (flux_trailing_vertices(count[i], indices_per_primitive) || (unsigned)count[i] > capacity - total) {
			return 0;
		}
		if (ranges && end != (uintptr_t)indices[i]) {
			scattered = 1;
		}
		end = (uintptr_t)indices[i] + index_bytes * count[i];
		total += count[i];
		ranges++;
	}
	if (!scattered) {
		return 0;
	}
	uintptr_t base = (uintptr_t)circular_data_pool_ptr[vgl_circular_idx];
	uintptr_t limit = (uintptr_t)circular_data_pool_limit[vgl_circular_idx];
	uint32_t padding = (0u - base) & 3u;
	uint32_t bytes = padding + ((total * index_bytes + 3u) & ~3u);
	if (!base || base >= limit || bytes > limit - base || bytes > element_copy_budget) {
		return 0;
	}
	uint8_t *dst = vgl_reserve_data_pool(bytes);
	if (!dst) {
		return 0;
	}
	dst += padding;
	uint32_t dst_offset = 0;
	for (GLsizei i = 0; i < draws; i++) {
		if (!count[i]) {
			continue;
		}
		uint32_t span_bytes = index_bytes * count[i];
		uintptr_t offset = (uintptr_t)indices[i];
		// Copy adjacent spans together, preserving the original draw order.
		while (i + 1 < draws && count[i + 1] && (uintptr_t)indices[i + 1] == offset + span_bytes) {
			++i;
			span_bytes += index_bytes * count[i];
		}
		const uint8_t *src = (const uint8_t *)ebo->ptr + offset;
		// A sprite uses six U16 or six U32 indices. Constant sizes let
		// the compiler inline these copies without assuming word alignment.
		if (span_bytes == 12) {
			memcpy(dst + dst_offset, src, 12);
		} else if (span_bytes == 24) {
			memcpy(dst + dst_offset, src, 24);
		} else {
			memcpy(dst + dst_offset, src, span_bytes);
		}
		dst_offset += span_bytes;
	}
	submit_batch(mode, (uint16_t *)dst, total, ranges, index_bytes == 4 ? FLUX_TEMP32 : FLUX_TEMP);
	return 1;
}
#endif

// Included once by draw.c. Offsets refer to a single bound EBO, in bytes.
static void flux_draw_elements_runs(const vbo *ebo, GLenum mode, const GLsizei *count,
                                    GLenum type, const GLvoid *const *indices, GLsizei draws) {
	const unsigned index_shift = type == GL_UNSIGNED_SHORT ? 1u : 2u;
	const unsigned index_bytes = 1u << index_shift;
	const int indices_per_primitive = mode == GL_TRIANGLES ? 3 : mode == GL_LINES ? 2 : 1;
	// Validate the full request before submitting anything. Never add an
	// unchecked byte offset to the buffer address, even on a 32-bit host.
	for (GLsizei i = 0; i < draws; i++) {
		if (!count[i]) {
			continue;
		}
		if (count[i] < 0) {
			SET_GL_ERROR(GL_INVALID_VALUE)
		}
		uintptr_t offset = (uintptr_t)indices[i];
		if (!ebo->ptr || ebo->mapped || ebo->size <= 0 ||
		    offset > (uintptr_t)ebo->size || (offset & (index_bytes - 1u)) ||
		    (unsigned)count[i] > (((uintptr_t)ebo->size - offset) >> index_shift)) {
			SET_GL_ERROR(GL_INVALID_OPERATION)
		}
	}

#if !defined(DISABLE_CIRCULAR_POOL) && !defined(CIRCULAR_POOL_SPEEDHACK)
	if (element_copy_budget && flux_gather_elements(ebo, mode, count, indices, draws, index_shift, indices_per_primitive)) {
		return;
	}
#endif
	GLsizei merged = 0, nonempty = 0;
	for (GLsizei i = 0; i < draws;) {
		GLsizei start = i++;
		GLsizei total = count[start];
		if (!total) {
			continue;
		}
		GLsizei ranges = 1;
		if (flux_trailing_vertices(total, indices_per_primitive) == 0 && total <= MAX_IDX_NUMBER) {
			while (i < draws) {
				if (!count[i]) {
					++i;
					continue;
				}
				if (flux_trailing_vertices(count[i], indices_per_primitive) || count[i] > MAX_IDX_NUMBER - total ||
				    (uintptr_t)indices[i] != (uintptr_t)indices[start] + index_bytes * total) {
					break;
				}
				total += count[i++];
				++ranges;
			}
		}
		glDrawElements(mode, total, type, indices[start]);
		nonempty += ranges;
		if (ranges > 1) {
			batch_stats.batches++;
			batch_stats.source_draws += ranges;
			batch_stats.submitted_draws++;
			merged += ranges;
		}
	}
	if (nonempty > 1 && merged != nonempty) {
		batch_stats.fallbacks++;
	}
}
