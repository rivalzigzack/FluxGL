// SPDX-License-Identifier: LGPL-3.0-or-later
#define FLUX_BIND_EXTERNAL 1
#include "shared.h"
#include <string.h>

VglFluxStats flux_stats;
GLboolean flux_binding_cache;
const SceGxmVertexProgram *flux_last_vertex_prog;
const SceGxmFragmentProgram *flux_last_fragment_prog;
SceGxmTexture flux_tex_descriptors[SCE_GXM_MAX_TEXTURE_UNITS];
uint32_t flux_tex_valid_units;
SceGxmTexture flux_vertex_descriptors[SCE_GXM_MAX_TEXTURE_UNITS];
uint32_t flux_vertex_valid_units;

GLboolean flux_stream_cache;
const void *flux_last_stream[SCE_GXM_MAX_VERTEX_STREAMS];
uint32_t flux_skipped_streams;

// External symbols kept for ABI compatibility. Call sites use the static
// inline wrappers from flux_bind.h, which share these bodies.
void fluxVertex(const SceGxmVertexProgram *program) {
	flux_bind_vertex_program(program);
}

void fluxFragment(const SceGxmFragmentProgram *program) {
	flux_bind_fragment_program(program);
}

void fluxTexture(unsigned unit, const SceGxmTexture *tex) {
	flux_bind_fragment_texture(unit, tex);
}

void vglSetStreamCache(GLboolean enabled) {
	THREAD_SAFE()
	memset(flux_last_stream, 0, sizeof(flux_last_stream));
	flux_stream_cache = enabled;
}

uint32_t vglGetSkippedStreams(GLboolean reset) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread) {
		return 0;
	}
#endif
	uint32_t n = flux_skipped_streams;
	if (reset) {
		flux_skipped_streams = 0;
	}
	return n;
}

void vglInvalidateBindings(void) {
	flux_last_vertex_prog = NULL;
	flux_last_fragment_prog = NULL;
	flux_tex_valid_units = 0;
	flux_vertex_valid_units = 0;
	// The stream cache contents are only read while the cache is enabled;
	// vglSetStreamCache always clears them on (re)enable.
	if (flux_stream_cache) {
		memset(flux_last_stream, 0, sizeof(flux_last_stream));
	}
}

void vglSetBindingCache(GLboolean enabled) {
	THREAD_SAFE()
	vglInvalidateBindings();
	flux_binding_cache = enabled;
}

void vglGetFluxStats(VglFluxStats *out, GLboolean reset) {
	THREAD_SAFE()
	if (out) {
		*out = flux_stats;
	}
	if (reset) {
		flux_stats = (VglFluxStats){0};
	}
}
