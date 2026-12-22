// SPDX-License-Identifier: LGPL-3.0-or-later
static uint32_t element_copy_budget;

void vglSetElementCopyBudget(uint32_t bytes) {
	THREAD_SAFE()
	element_copy_budget = bytes > 32768u ? 32768u : bytes;
}

#if !defined(DISABLE_CIRCULAR_POOL) && !defined(CIRCULAR_POOL_SPEEDHACK)
// All EBO offsets have already been checked. Use only remaining frame space.
// Avoid both the heap fallback and any wrapping of an in-flight allocation.
static int fluxGatherElements(const vbo *ebo, GLenum mode, const GLsizei *count,
                              const GLvoid *const *indices, GLsizei draws,
                              unsigned width, int primitive) {
	uint32_t total = 0, ranges = 0;
	const unsigned capacity = element_copy_budget / width;
	uintptr_t end = 0;
	int scattered = 0;
	for (GLsizei i = 0; i < draws; ++i) {
		if (!count[i])
			continue;
		if (count[i] % primitive || (unsigned)count[i] > capacity - total)
			return 0;
		if (ranges && end != (uintptr_t)indices[i])
			scattered = 1;
		end = (uintptr_t)indices[i] + width * count[i];
		total += count[i];
		ranges++;
	}
	if (!scattered)
		return 0;
	uintptr_t base = (uintptr_t)circular_data_pool_ptr[vgl_circular_idx];
	uintptr_t limit = (uintptr_t)circular_data_pool_limit[vgl_circular_idx];
	uint32_t pad = (0u - base) & 3u;
	uint32_t bytes = pad + ((total * width + 3u) & ~3u);
	if (!base || base >= limit || bytes > limit - base || bytes > element_copy_budget)
		return 0;
	uint8_t *dst = vgl_reserve_data_pool(bytes);
	if (!dst)
		return 0;
	dst += pad;
	uint32_t at = 0;
	for (GLsizei i = 0; i < draws; ++i) {
		if (!count[i])
			continue;
		uint32_t n = width * count[i];
		uintptr_t offset = (uintptr_t)indices[i];
		// Copy adjacent spans together, preserving the original draw order.
		while (i + 1 < draws && count[i + 1] && (uintptr_t)indices[i + 1] == offset + n) {
			++i;
			n += width * count[i];
		}
		const uint8_t *src = (const uint8_t *)ebo->ptr + offset;
		// A sprite uses six U16 or six U32 indices. Constant sizes let
		// the compiler inline these copies without assuming word alignment.
		if (n == 12)
			memcpy(dst + at, src, 12);
		else if (n == 24)
			memcpy(dst + at, src, 24);
		else
			memcpy(dst + at, src, n);
		at += n;
	}
	submitBatch(mode, (uint16_t *)dst, total, ranges, width == 4 ? FLUX_TEMP32 : FLUX_TEMP);
	return 1;
}
#endif

// Included once by draw.c. Offsets refer to a single bound EBO, in bytes.
static void fluxDrawElementsRuns(const vbo *ebo, GLenum mode, const GLsizei *count,
                                 GLenum type, const GLvoid *const *indices, GLsizei draws) {
	const unsigned width = type == GL_UNSIGNED_SHORT ? 2u : 4u;
	const int primitive = mode == GL_TRIANGLES ? 3 : mode == GL_LINES ? 2 : 1;
	// Validate the full request before submitting anything. Never add an
	// unchecked byte offset to the buffer address, even on a 32-bit host.
	for (GLsizei i = 0; i < draws; ++i) {
		if (!count[i])
			continue;
		if (count[i] < 0) {
			SET_GL_ERROR(GL_INVALID_VALUE)
		}
		uintptr_t offset = (uintptr_t)indices[i];
		if (!ebo->ptr || ebo->mapped || ebo->size <= 0 ||
		    offset > (uintptr_t)ebo->size || offset % width ||
		    (unsigned)count[i] > ((uintptr_t)ebo->size - offset) / width) {
			SET_GL_ERROR(GL_INVALID_OPERATION)
		}
	}

#if !defined(DISABLE_CIRCULAR_POOL) && !defined(CIRCULAR_POOL_SPEEDHACK)
	if (element_copy_budget && fluxGatherElements(ebo, mode, count, indices, draws, width, primitive))
		return;
#endif
	GLsizei merged = 0, nonempty = 0;
	for (GLsizei i = 0; i < draws;) {
		GLsizei start = i++;
		GLsizei total = count[start];
		if (!total)
			continue;
		GLsizei ranges = 1;
		if (total % primitive == 0 && total <= MAX_IDX_NUMBER) {
			while (i < draws) {
				if (!count[i]) {
					++i;
					continue;
				}
				if (count[i] % primitive || count[i] > MAX_IDX_NUMBER - total ||
				    (uintptr_t)indices[i] != (uintptr_t)indices[start] + width * total)
					break;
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
	if (nonempty > 1 && merged != nonempty)
		batch_stats.fallbacks++;
}
