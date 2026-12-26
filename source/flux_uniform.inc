// SPDX-License-Identifier: LGPL-3.0-or-later
// Compare against the live program buffers, never against a location or source pointer.
#include <string.h>

static GLboolean flux_uniform_cache;
static uint32_t flux_skipped_uniforms;

void vglSetUniformCache(GLboolean enabled) {
	THREAD_SAFE()
	flux_uniform_cache = enabled;
}

uint32_t vglGetSkippedUniforms(GLboolean reset) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread) {
		return 0;
	}
#endif
	uint32_t skipped = flux_skipped_uniforms;
	if (reset) {
		flux_skipped_uniforms = 0;
	}
	return skipped;
}

static inline void flux_write_uniform_stage(void *dst, const void *src, SceGxmParameterType input,
                                            SceGxmParameterType output, int offset, unsigned components,
                                            GLsizei rows, GLboolean *dirty) {
	if (!dst) {
		return;
	}
	// Direct copies require the same 32-bit type and a complete row.
	if (!offset && input == output &&
	    (input == SCE_GXM_PARAMETER_TYPE_F32 || input == SCE_GXM_PARAMETER_TYPE_S32) &&
	    components >= 1 && components <= 4) {
		// GXM pads F32 scalar and vec3 arrays. Only compare small, packed arrays.
		// Check the common single-row case before testing the array budget.
		if (rows == 1 ||
		    (flux_uniform_cache && rows > 1 && (unsigned)rows <= 16u / components &&
		     (input == SCE_GXM_PARAMETER_TYPE_S32 || components == 2 || components == 4))) {
			unsigned bytes = rows * components * sizeof(uint32_t);
			if (flux_uniform_cache && !memcmp(dst, src, bytes)) {
				flux_skipped_uniforms++;
				return; // A previous write may still require an upload.
			}
			__builtin_memcpy(dst, src, bytes);
			*dirty = GL_TRUE;
			return;
		}
	}

	vglSetUniformData(dst, output, offset, rows, components, src, input);
	*dirty = GL_TRUE;
}

static inline void flux_fill_uniform(uniform *u, int offset, const void *data, SceGxmParameterType input,
                                     unsigned components, GLsizei rows) {
	const SceGxmParameterType output = sceGxmProgramParameterGetType(u->ptr);
	flux_write_uniform_stage(u->vptr, data, input, output, offset, components, rows, &dirty_shader_vert_unifs);
	flux_write_uniform_stage(u->fptr, data, input, output, offset, components, rows, &dirty_shader_frag_unifs);
}

#define vgl_fill_uniform_data(p, type, size, count) flux_fill_uniform(u, offs, p, type, size, count);
