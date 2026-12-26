// SPDX-License-Identifier: LGPL-3.0-or-later
// The render path inlines these bindings. flux_bind.c exports the same calls.
#pragma once
#include <string.h>

// Binding cache state, defined in flux_bind.c.
extern GLboolean flux_binding_cache;
extern const SceGxmVertexProgram *flux_last_vertex_prog;
extern const SceGxmFragmentProgram *flux_last_fragment_prog;
extern SceGxmTexture flux_tex_descriptors[SCE_GXM_MAX_TEXTURE_UNITS];
extern uint32_t flux_tex_valid_units;
extern SceGxmTexture flux_vertex_descriptors[SCE_GXM_MAX_TEXTURE_UNITS];
extern uint32_t flux_vertex_valid_units;

static inline void flux_vertex_texture(unsigned unit, const SceGxmTexture *tex) {
	if (!flux_binding_cache || unit >= SCE_GXM_MAX_TEXTURE_UNITS) {
		sceGxmSetVertexTexture(gxm_context, unit, tex);
		return;
	}
	uint32_t bit = 1u << unit;
	if (tex && (flux_vertex_valid_units & bit) &&
	    !memcmp(tex, &flux_vertex_descriptors[unit], sizeof(*tex))) {
		FLUX_COUNT(skipped_textures);
		flux_stats.skipped_textures++;
		return;
	}
	flux_vertex_valid_units &= ~bit;
	if (sceGxmSetVertexTexture(gxm_context, unit, tex) == 0 && tex) {
		flux_vertex_descriptors[unit] = *tex;
		flux_vertex_valid_units |= bit;
	}
}

static inline void flux_bind_vertex_program(const SceGxmVertexProgram *program) {
	if (!flux_binding_cache && !flux_stream_cache) {
		sceGxmSetVertexProgram(gxm_context, program);
		return;
	}
	if (flux_binding_cache && program && program == flux_last_vertex_prog) {
		FLUX_COUNT(skipped_programs);
		flux_stats.skipped_programs++;
		return;
	}
	if (flux_stream_cache && flux_last_vertex_prog != program) {
		memset(flux_last_stream, 0, sizeof(flux_last_stream));
	}
	sceGxmSetVertexProgram(gxm_context, program);
	flux_last_vertex_prog = program;
}

static inline void flux_bind_fragment_program(const SceGxmFragmentProgram *program) {
	if (!flux_binding_cache) {
		sceGxmSetFragmentProgram(gxm_context, program);
		return;
	}
	if (program && program == flux_last_fragment_prog) {
		FLUX_COUNT(skipped_programs);
		flux_stats.skipped_programs++;
		return;
	}
	sceGxmSetFragmentProgram(gxm_context, program);
	flux_last_fragment_prog = program;
}

static inline void flux_bind_fragment_texture(unsigned unit, const SceGxmTexture *tex) {
	if (!flux_binding_cache || unit >= SCE_GXM_MAX_TEXTURE_UNITS) {
		sceGxmSetFragmentTexture(gxm_context, unit, tex);
		return;
	}
	// A sampler edit can change the descriptor in place.
	uint32_t bit = 1u << unit;
	if (tex && (flux_tex_valid_units & bit) && memcmp(tex, &flux_tex_descriptors[unit], sizeof(*tex)) == 0) {
		FLUX_COUNT(skipped_textures);
		flux_stats.skipped_textures++;
		return;
	}
	flux_tex_valid_units &= ~bit;
	if (sceGxmSetFragmentTexture(gxm_context, unit, tex) == 0 && tex) {
		flux_tex_descriptors[unit] = *tex;
		flux_tex_valid_units |= bit;
	}
}

#ifndef FLUX_BIND_EXTERNAL
static inline void fluxVertex(const SceGxmVertexProgram *program) {
	flux_bind_vertex_program(program);
}

static inline void fluxFragment(const SceGxmFragmentProgram *program) {
	flux_bind_fragment_program(program);
}

static inline void fluxTexture(unsigned unit, const SceGxmTexture *tex) {
	flux_bind_fragment_texture(unit, tex);
}

#endif
