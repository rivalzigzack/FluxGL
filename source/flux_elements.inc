// SPDX-License-Identifier: LGPL-3.0-or-later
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
