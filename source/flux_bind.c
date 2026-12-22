// SPDX-License-Identifier: LGPL-3.0-or-later
// FluxGL 0.2, 2026-12-22
#include "shared.h"
#include <string.h>

VglFluxStats flux_stats;
static GLboolean cache_enabled;
static const SceGxmVertexProgram *last_vertex;
static const SceGxmFragmentProgram *last_fragment;
static SceGxmTexture descriptors[SCE_GXM_MAX_TEXTURE_UNITS];
static uint32_t valid_units;

void vglInvalidateBindings(void) {
	last_vertex = NULL;
	last_fragment = NULL;
	valid_units = 0;
}

void vglSetBindingCache(GLboolean enabled) {
	THREAD_SAFE()
	vglInvalidateBindings();
	cache_enabled = enabled;
}

void vglGetFluxStats(VglFluxStats *out, GLboolean reset) {
	THREAD_SAFE()
	if (out)
		*out = flux_stats;
	if (reset)
		flux_stats = (VglFluxStats){0};
}

void fluxVertex(const SceGxmVertexProgram *program) {
	if (cache_enabled && program && program == last_vertex) {
		flux_stats.skipped_programs++;
		return;
	}
	sceGxmSetVertexProgram(gxm_context, program);
	last_vertex = program;
}

void fluxFragment(const SceGxmFragmentProgram *program) {
	if (cache_enabled && program && program == last_fragment) {
		flux_stats.skipped_programs++;
		return;
	}
	sceGxmSetFragmentProgram(gxm_context, program);
	last_fragment = program;
}

void fluxTexture(unsigned unit, const SceGxmTexture *tex) {
	if (!cache_enabled || unit >= SCE_GXM_MAX_TEXTURE_UNITS) {
		sceGxmSetFragmentTexture(gxm_context, unit, tex);
		return;
	}
	// A sampler edit can change the descriptor in place.
	uint32_t bit = 1u << unit;
	if (tex && (valid_units & bit) && memcmp(tex, &descriptors[unit], sizeof(*tex)) == 0) {
		flux_stats.skipped_textures++;
		return;
	}
	valid_units &= ~bit;
	if (sceGxmSetFragmentTexture(gxm_context, unit, tex) == 0 && tex) {
		descriptors[unit] = *tex;
		valid_units |= bit;
	}
}
