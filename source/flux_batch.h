// SPDX-License-Identifier: LGPL-3.0-or-later
// FluxGL, 2026-12-22. Adapted from SGXL appendMergedStrip and
// VitaRender stageLineIndices. See FLUXGL.md for revisions and terms.
#pragma once
#include "flux_indices.h"

// Adjacent complete primitives can share the original sequential index buffer.
static inline int32_t flux_contiguous_count(uint32_t mode, const int32_t *first,
                                            const int32_t *count, int32_t draws, int32_t limit) {
	if (draws < 2 || !first || !count || first[0] < 0) {
		return 0;
	}
	int32_t width;
	switch (mode) {
	case GL_POINTS:
		width = 1;
		break;
	case GL_LINES:
		width = 2;
		break;
	case GL_TRIANGLES:
		width = 3;
		break;
	case GL_QUADS:
		width = 4;
		limit = (limit / 6) * 4; // Static quad table holds six indices per four vertices.
		break;
	default:
		return 0;
	}
	int32_t total = 0;
	for (int32_t i = 0; i < draws; i++) {
		if (first[i] != first[0] + total || count[i] <= 0 || flux_trailing_vertices(count[i], width) ||
		    count[i] > limit - total || first[i] > INT32_MAX - count[i]) {
			return 0;
		}
		total += count[i];
	}
	return total;
}

// Four-vertex strips use triangles 012 and 213. Reuse any aligned subrange.
#define FLUX_SPRITES 2048
static inline int flux_sprite_range(uint32_t mode, const int32_t *first, const int32_t *count, int32_t draws) {
	if (mode != GL_TRIANGLE_STRIP || draws < 2 || draws > FLUX_SPRITES || !first || !count ||
	    first[0] < 0 || first[0] % 4 || first[0] > 4 * (FLUX_SPRITES - draws)) {
		return 0;
	}
	for (int32_t i = 0; i < draws; i++) {
		if (count[i] != 4 || first[i] != first[0] + 4 * i) {
			return 0;
		}
	}
	return 1;
}

static inline void flux_build_sprite_span(uint16_t *dst, unsigned first, unsigned draws) {
	for (unsigned i = 0; i < draws; i++) {
		uint16_t base = first + 4 * i;
		*dst++ = base;
		*dst++ = base + 1;
		*dst++ = base + 2;
		*dst++ = base + 2;
		*dst++ = base + 1;
		*dst++ = base + 3;
	}
}

static inline void flux_build_sprites(uint16_t *dst) {
	flux_build_sprite_span(dst, 0, FLUX_SPRITES);
}

static inline uint32_t flux_output_mode(uint32_t mode) {
	if (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP) {
		return GL_LINES;
	}
	return (mode == GL_TRIANGLE_FAN || mode == GL_QUADS) ? GL_TRIANGLES : mode;
}

// Accept one immutable glMultiDrawArrays batch. Zero means use the original path.
// Limit the temporary allocation to 32 KiB and never truncate absolute indices.
static inline uint32_t flux_index_count(uint32_t mode, const int32_t *first,
                                        const int32_t *count, int32_t draws) {
	if (draws < 2 || draws > 8192 || !first || !count) {
		return 0;
	}
	uint32_t total = 0;
	for (int32_t i = 0; i < draws; i++) {
		if (first[i] < 0 || count[i] < (mode == GL_POINTS ? 1 : 2) || count[i] > 65536 ||
		    first[i] > 65536 - count[i]) {
			return 0;
		}
		uint32_t n = count[i];
		switch (mode) {
		case GL_POINTS:
			total += n;
			break;
		case GL_LINES:
			if (n % 2) {
				return 0;
			}
			total += n;
			break;
		case GL_QUADS:
			if (n % 4) {
				return 0;
			}
			total += (n / 4) * 6;
			break;
		case GL_TRIANGLE_FAN:
			if (n < 3) {
				return 0;
			}
			total += 3 * (n - 2);
			break;
		case GL_TRIANGLES:
			if (n % 3 != 0) {
				return 0;
			}
			total += n;
			break;
		case GL_TRIANGLE_STRIP:
			if (n < 3) {
				return 0;
			}
			if (i) {
				total += 2 + (total & 1u);
			}
			total += n;
			break;
		case GL_LINE_STRIP:
		case GL_LINE_LOOP:
			total += 2 * (mode == GL_LINE_LOOP ? n : n - 1);
			break;
		default:
			return 0;
		}
		if (total > 16384) {
			return 0;
		}
	}
	return total;
}

// Call only after flux_index_count succeeds. Write directly to GPU-visible memory.
static inline void flux_write_indices(uint16_t *dst, uint32_t mode, const int32_t *first,
                                      const int32_t *count, int32_t draws) {
	uint32_t written = 0;
	for (int32_t i = 0; i < draws; i++) {
		uint32_t start = first[i];
		uint32_t n = count[i];
		if (mode == GL_QUADS) {
			// Match vitaGL's default_quads_idx_ptr, including the diagonal.
			for (uint32_t j = start; j < start + n; j += 4) {
				dst[written++] = (uint16_t)j;
				dst[written++] = (uint16_t)(j + 1);
				dst[written++] = (uint16_t)(j + 3);
				dst[written++] = (uint16_t)(j + 1);
				dst[written++] = (uint16_t)(j + 2);
				dst[written++] = (uint16_t)(j + 3);
			}
			continue;
		}
		if (mode == GL_TRIANGLE_FAN) {
			// Each fan has its own pivot. Never bridge two ranges.
			for (uint32_t j = 1; j + 1 < n; j++) {
				dst[written++] = (uint16_t)start;
				dst[written++] = (uint16_t)(start + j);
				dst[written++] = (uint16_t)(start + j + 1);
			}
			continue;
		}
		if (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP) {
			uint32_t segments = mode == GL_LINE_LOOP ? n : n - 1;
			for (uint32_t j = 0; j < segments; j++) {
				dst[written++] = (uint16_t)(start + j);
				dst[written++] = (uint16_t)(j + 1 == n ? start : start + j + 1);
			}
			continue;
		}
		if (i && mode == GL_TRIANGLE_STRIP) {
			// Duplicate endpoints so bridge triangles have zero area.
			// An odd preceding length needs one extra copy to preserve winding.
			uint32_t copies = (written & 1u) ? 2u : 1u;
			dst[written++] = (uint16_t)(first[i - 1] + count[i - 1] - 1);
			for (uint32_t j = 0; j < copies; j++) {
				dst[written++] = (uint16_t)start;
			}
		}
		for (uint32_t j = 0; j < n; j++) {
			dst[written++] = (uint16_t)(start + j);
		}
	}
}
