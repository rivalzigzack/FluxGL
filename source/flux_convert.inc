// SPDX-License-Identifier: LGPL-3.0-or-later
// Instantiated for U16 and U32. The source and destination must have the
// same width. Widened U8 data already resides in mapped temporary storage.
// Keep the expansion loops out of the five native EBO fast paths.
static __attribute__((noinline)) const FLUX_INDEX *FLUX_CONVERT(GLenum mode, const void *data, GLsizei *count, GLboolean mapped) {
	const FLUX_INDEX *src = data;
	const GLsizei n = *count;
	const uint32_t output = flux_output_count(mode, n);
	if (!output || output > UINT32_MAX / sizeof(*src))
		return NULL;

	if (mode != GL_QUADS && mode != GL_LINE_LOOP && mode != GL_LINE_STRIP) {
#ifdef INDICES_DRAW_SPEEDHACK
		mapped = GL_TRUE;
#endif
		if (mapped)
			return src;
	}

	FLUX_INDEX *dst = gpu_alloc_mapped_temp(output * sizeof(*dst));
	if (!dst)
		return NULL;
	*count = (GLsizei)output;
	if (mode == GL_QUADS) {
		for (GLsizei i = 0, j = 0; i < n / 4; ++i, j += 6, src += 4) {
			dst[j] = src[0];
			dst[j + 1] = src[1];
			dst[j + 2] = src[3];
			dst[j + 3] = src[1];
			dst[j + 4] = src[2];
			dst[j + 5] = src[3];
		}
	} else if (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP) {
		for (GLsizei i = 0; i < n - 1; ++i) {
			dst[2 * i] = src[i];
			dst[2 * i + 1] = src[i + 1];
		}
		if (mode == GL_LINE_LOOP) {
			dst[output - 2] = src[n - 1];
			dst[output - 1] = src[0];
		}
	} else {
		vgl_fast_memcpy(dst, src, output * sizeof(*dst));
	}
	return dst;
}
