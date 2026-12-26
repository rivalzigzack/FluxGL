/*
 * This file is part of vitaGL
 * Copyright 2017, 2018, 2019, 2020 Rinnegatamante
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, version 3 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* 
 * draw.c:
 * Implementation for draw call functions
 */
#include "shared.h"
#include "vitaGL.h"

GLboolean prim_is_non_native = GL_FALSE; // Flag for when a primitive not supported natively by sceGxm is used

#ifndef INDICES_DRAW_SPEEDHACK
#define setup_elements_indices(type_t) \
	type_t *ptr; \
	if (gpu_buf != NULL && !prim_is_non_native) { \
		ptr = src; \
		gpu_buf->last_frame = vgl_framecount; \
	} else { \
		switch (mode) { \
		case GL_QUADS: \
			ptr = gpu_alloc_mapped_temp(count * 3 * sizeof(type_t)); \
			for (GLsizei i = 0; i < count / 4; i++) { \
				ptr[i * 6] = src[i * 4]; \
				ptr[i * 6 + 1] = src[i * 4 + 1]; \
				ptr[i * 6 + 2] = src[i * 4 + 3]; \
				ptr[i * 6 + 3] = src[i * 4 + 1]; \
				ptr[i * 6 + 4] = src[i * 4 + 2]; \
				ptr[i * 6 + 5] = src[i * 4 + 3]; \
			} \
			count = (count / 2) * 3; \
			break; \
		case GL_LINE_STRIP: \
			ptr = gpu_alloc_mapped_temp((count - 1) * 2 * sizeof(type_t)); \
			for (GLsizei i = 0; i < count - 1; i++) { \
				ptr[i * 2] = src[i]; \
				ptr[i * 2 + 1] = src[i + 1]; \
			} \
			count = (count - 1) * 2; \
			break; \
		case GL_LINE_LOOP: \
			ptr = gpu_alloc_mapped_temp(count * 2 * sizeof(type_t)); \
			for (GLsizei i = 0; i < count - 1; i++) { \
				ptr[i * 2] = src[i]; \
				ptr[i * 2 + 1] = src[i + 1]; \
			} \
			ptr[(count - 1) * 2] = src[count - 1]; \
			ptr[(count - 1) * 2 + 1] = src[0]; \
			count = count * 2; \
			break; \
		default: \
			ptr = gpu_alloc_mapped_temp(count * sizeof(type_t)); \
			vgl_fast_memcpy(ptr, src, count * sizeof(type_t)); \
			break; \
		} \
	}
#else
#define setup_elements_indices(type_t) \
	type_t *ptr; \
	if (gpu_buf != NULL && !prim_is_non_native) { \
		ptr = src; \
		gpu_buf->last_frame = vgl_framecount; \
	} else { \
		switch (mode) { \
		case GL_QUADS: \
			ptr = gpu_alloc_mapped_temp(count * 3 * sizeof(type_t)); \
			for (GLsizei i = 0; i < count / 4; i++) { \
				ptr[i * 6] = src[i * 4]; \
				ptr[i * 6 + 1] = src[i * 4 + 1]; \
				ptr[i * 6 + 2] = src[i * 4 + 3]; \
				ptr[i * 6 + 3] = src[i * 4 + 1]; \
				ptr[i * 6 + 4] = src[i * 4 + 2]; \
				ptr[i * 6 + 5] = src[i * 4 + 3]; \
			} \
			count = (count / 2) * 3; \
			break; \
		case GL_LINE_STRIP: \
			ptr = gpu_alloc_mapped_temp((count - 1) * 2 * sizeof(type_t)); \
			for (GLsizei i = 0; i < count - 1; i++) { \
				ptr[i * 2] = src[i]; \
				ptr[i * 2 + 1] = src[i + 1]; \
			} \
			count = (count - 1) * 2; \
			break; \
		case GL_LINE_LOOP: \
			ptr = gpu_alloc_mapped_temp(count * 2 * sizeof(type_t)); \
			for (GLsizei i = 0; i < count - 1; i++) { \
				ptr[i * 2] = src[i]; \
				ptr[i * 2 + 1] = src[i + 1]; \
			} \
			ptr[(count - 1) * 2] = src[count - 1]; \
			ptr[(count - 1) * 2 + 1] = src[0]; \
			count = count * 2; \
			break; \
		default: \
			ptr = src; \
			break; \
		} \
	}
#endif

#define setup_8bit_elements_indices() \
	uint16_t *ptr; \
	switch (mode) { \
	case GL_QUADS: \
		ptr = gpu_alloc_mapped_temp(count * 3 * sizeof(uint16_t)); \
		for (GLsizei i = 0; i < count / 4; i++) { \
			ptr[i * 6] = src[i * 4]; \
			ptr[i * 6 + 1] = src[i * 4 + 1]; \
			ptr[i * 6 + 2] = src[i * 4 + 3]; \
			ptr[i * 6 + 3] = src[i * 4 + 1]; \
			ptr[i * 6 + 4] = src[i * 4 + 2]; \
			ptr[i * 6 + 5] = src[i * 4 + 3]; \
		} \
		count = (count / 2) * 3; \
		break; \
	case GL_LINE_STRIP: \
		ptr = gpu_alloc_mapped_temp((count - 1) * 2 * sizeof(uint16_t)); \
		for (GLsizei i = 0; i < count - 1; i++) { \
			ptr[i * 2] = src[i]; \
			ptr[i * 2 + 1] = src[i + 1]; \
		} \
		count = (count - 1) * 2; \
		break; \
	case GL_LINE_LOOP: \
		ptr = gpu_alloc_mapped_temp(count * 2 * sizeof(uint16_t)); \
		for (GLsizei i = 0; i < count - 1; i++) { \
			ptr[i * 2] = src[i]; \
			ptr[i * 2 + 1] = src[i + 1]; \
		} \
		ptr[(count - 1) * 2] = src[count - 1]; \
		ptr[(count - 1) * 2 + 1] = src[0]; \
		count = count * 2; \
		break; \
	default: \
		ptr = src; \
		break; \
	}

#include "flux_widen.inc"

// FluxGL 0.2. The caller guarantees constant state and VBO contents until End.
#include "flux_batch.h"
#include "flux_reuse.inc"
static GLboolean batch_enabled;
static GLboolean recording;
static GLenum run_mode;
static GLint run_first[FLUX_SPRITES];
static GLsizei run_count[FLUX_SPRITES];
static GLsizei pending;

static GLboolean can_batch_arrays(void);

static void flush_array_batch(void) {
	if (!pending) {
		return;
	}
	GLsizei draws = pending;
	pending = 0;
	recording = GL_FALSE;
	if (draws == 1) {
		glDrawArrays(run_mode, run_first[0], run_count[0]);
	} else {
		glMultiDrawArrays(run_mode, run_first, run_count, draws);
	}
	recording = GL_TRUE;
}

void vglBeginArrayBatch(void) {
	THREAD_SAFE()
	if (recording) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
		return;
	}
	recording = batch_enabled && can_batch_arrays();
}

void vglEndArrayBatch(void) {
	THREAD_SAFE()
	flush_array_batch();
	recording = GL_FALSE;
}

void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
	THREAD_SAFE()

#ifdef HAVE_DLISTS
	// Enqueueing function to a display list if one is being compiled
	if (_vgl_enqueue_list_func(glDrawArrays, DLIST_FUNC_U32_I32_I32, mode, first, count)) {
		return;
	}
#endif
#ifndef SKIP_ERROR_HANDLING
	if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count < 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	}
#endif
	if (!count) {
		return;
	}
	if (recording) {
		if (first < 0 || count < 0 || first > INT32_MAX - count) {
			SET_GL_ERROR(GL_INVALID_VALUE)
			return;
		}
		if (pending && (mode != run_mode || pending == FLUX_SPRITES)) {
			flush_array_batch();
		}
		if (mode == GL_QUADS || mode == GL_TRIANGLE_FAN || mode == GL_TRIANGLE_STRIP || mode == GL_TRIANGLES || mode == GL_POINTS ||
		    mode == GL_LINES || mode == GL_LINE_LOOP || mode == GL_LINE_STRIP) {
			run_mode = mode;
			run_first[pending] = first;
			run_count[pending++] = count;
			return;
		}
	}
	if (first < 0 || count < 0 || first > INT32_MAX - count ||
	    count > flux_vertex_limit(mode)) {
		SET_GL_ERROR(GL_INVALID_VALUE)
		return;
	}
	if (count < 2 && (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP)) {
		return;
	}
	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();
	GLboolean is_draw_legal = GL_TRUE;

	if (cur_program != 0) {
		is_draw_legal = _glDrawArrays_CustomShadersIMPL(first, count, GL_FALSE);
	} else {
		if (!(ffp_vertex_attrib_state & (1 << 0))) {
			return;
		}
		_glDrawArrays_FixedFunctionIMPL(first, count);
	}

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		uint16_t *ptr;
		switch (mode) {
		case GL_QUADS:
			ptr = default_quads_idx_ptr;
			count = (count / 2) * 3;
			break;
		case GL_LINE_STRIP:
			ptr = default_line_strips_idx_ptr;
			count = (count - 1) * 2;
			break;
		case GL_LINE_LOOP: {
			// The converted table depends only on count; reuse a pinned copy
			// instead of rebuilding it on every draw.
			uint16_t *cached = flux_get_loop_indices(count);
			if (cached) {
				ptr = cached;
			} else {
				ptr = gpu_alloc_mapped_temp(count * 2 * sizeof(uint16_t));
				if (!ptr) {
					restore_polygon_mode(gxm_p);
					SET_GL_ERROR(GL_OUT_OF_MEMORY)
				}
				flux_write_loop_indices(ptr, count);
			}
			count *= 2;
			break;
		}
		default:
			ptr = default_idx_ptr;
			break;
		}

#ifndef SKIP_ERROR_HANDLING
		if (count > MAX_IDX_NUMBER) {
			vgl_log("%s:%d Attempting to draw a model with glDrawArrays which is too big! Consider increasing MAX_IDX_NUMBER value... (Max requested index: %d)\n", __FILE__, __LINE__, count - 1);
		}
#endif
		flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, ptr, count);
	}
	restore_polygon_mode(gxm_p);
}

// FluxGL 2026-12-22, LGPL-3.0-or-later
static VglBatchStats batch_stats;

void vglSetBatching(GLboolean enabled) {
	THREAD_SAFE()
	vglEndArrayBatch();
	batch_enabled = enabled;
}

void vglGetBatchStats(VglBatchStats *out, GLboolean reset) {
	THREAD_SAFE()
	if (out) {
		*out = batch_stats;
	}
	if (reset) {
		batch_stats = (VglBatchStats){0};
	}
}

static GLboolean can_batch_arrays(void) {
#ifdef CIRCULAR_POOL_SPEEDHACK
	// A wrapping single pool can overwrite indices that the GPU still reads.
	return GL_FALSE;
#else
	if (!cur_program || !cur_vao->vertex_attrib_state || no_polygons_mode ||
	    polygon_mode_front != SCE_GXM_POLYGON_MODE_TRIANGLE_FILL ||
	    polygon_mode_back != SCE_GXM_POLYGON_MODE_TRIANGLE_FILL) {
		return GL_FALSE;
	}
	for (unsigned i = 0; i < VERTEX_ATTRIBS_NUM; ++i) {
		if ((cur_vao->vertex_attrib_state & (1u << i)) && !cur_vao->vertex_attrib_vbo[i]) {
			return GL_FALSE;
		}
	}
	return GL_TRUE;
#endif
}

static GLboolean flux_can_replay(void) {
	if (cur_program) {
		return can_batch_arrays();
	}
	return (ffp_vertex_attrib_state & (1u << FFP_ATTRIB_POSITION)) && !no_polygons_mode &&
	       polygon_mode_front == SCE_GXM_POLYGON_MODE_TRIANGLE_FILL &&
	       polygon_mode_back == SCE_GXM_POLYGON_MODE_TRIANGLE_FILL;
}

// Source determines the GXM index width and the bytes charged to this draw.
enum FluxIndexSource {
	FLUX_TEMP,
	FLUX_TEMP32,
	FLUX_SPRITE_TABLE,
	FLUX_PREPARED,
	FLUX_PREPARED32
};

static void submit_batch(GLenum mode, uint16_t *indices, GLsizei size, GLsizei draws, enum FluxIndexSource source) {
	GLenum output = flux_output_mode(mode);
	SceGxmPrimitiveType primitive;
	gl_primitive_to_gxm(output, primitive, size);
	scene_reset();
	GLboolean wide = source == FLUX_TEMP32 || source == FLUX_PREPARED32;
	SceGxmIndexSource kind = wide ? SCE_GXM_INDEX_SOURCE_INDEX_32BIT : SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
	GLboolean legal = GL_TRUE;
	if (cur_program) {
		legal = _glDrawElements_CustomShadersIMPL(indices, size, 0, 0, kind);
	} else {
		_glDrawElements_FixedFunctionIMPL(indices, size, 0, 0, kind);
	}
	if (legal) {
		flux_draw(gxm_context, primitive, wide ? SCE_GXM_INDEX_FORMAT_U32 : SCE_GXM_INDEX_FORMAT_U16, indices, size);
		batch_stats.batches++;
		batch_stats.source_draws += draws;
		batch_stats.submitted_draws++;
		if (source == FLUX_SPRITE_TABLE) {
			flux_stats.sprite_batches++;
			flux_stats.sprite_quads += draws;
		} else if (source == FLUX_TEMP || source == FLUX_TEMP32) {
			batch_stats.index_bytes += size * (wide ? 4u : 2u);
		}
	}
	restore_polygon_mode(primitive);
}

#include "flux_prepared.inc"

#include "flux_ranges.inc"

// All ranges are valid and all active attributes are backed by VBOs.
// Prefer the static sprite table and contiguous spans before building indices.
static inline __attribute__((always_inline)) GLboolean try_batch_arrays(GLenum mode, const GLint *first, const GLsizei *count, GLsizei drawcount) {
	if (flux_sprite_range(mode, first, count, drawcount)) {
		if (!sprite_indices) {
			sprite_indices = vgl_malloc(FLUX_SPRITES * 6 * sizeof(uint16_t), VGL_MEM_RAM);
			if (sprite_indices) {
				flux_build_sprites(sprite_indices);
			}
		}
		if (sprite_indices) {
			submit_batch(GL_TRIANGLES, sprite_indices + first[0] / 4 * 6, drawcount * 6, drawcount, FLUX_SPRITE_TABLE);
			return GL_TRUE;
		}
	}
	GLsizei span = flux_contiguous_count(mode, first, count, drawcount, MAX_IDX_NUMBER);
	if (span) {
		glDrawArrays(mode, first[0], span);
		batch_stats.batches++;
		batch_stats.source_draws += drawcount;
		batch_stats.submitted_draws++;
		return GL_TRUE;
	}

	uint32_t size = flux_index_count(mode, first, count, drawcount);
	if (size) {
		// Cache insertion also generates the index data.
		uint16_t *indices = flux_cache_index_batch(mode, first, count, drawcount, size);
		if (indices) {
			submit_batch(mode, indices, size, drawcount, FLUX_TEMP);
			return GL_TRUE;
		}
		// Disabled or full cache. Generate indices in the frame pool.
		indices = (uint16_t *)gpu_alloc_mapped_temp((size * sizeof(uint16_t) + 3u) & ~3u);
		if (indices) {
			flux_write_indices(indices, mode, first, count, drawcount);
			submit_batch(mode, indices, size, drawcount, FLUX_TEMP);
			return GL_TRUE;
		}
	}
	return GL_FALSE;
}

void glMultiDrawArrays(GLenum mode, const GLint *first, const GLsizei *count, GLsizei drawcount) {
	THREAD_SAFE()
	if (drawcount < 0 || (drawcount && (!first || !count))) {
		SET_GL_ERROR(GL_INVALID_VALUE)
	}
	if (!drawcount) {
		return;
	}
	// A byte-identical key was already range-checked when it was built.
	// Recheck dynamic GL state before taking the shortcut.
	GLboolean eligible = batch_enabled && drawcount > 1 && can_batch_arrays();
	if (eligible) {
		FluxIndexEntry *hit = flux_find_index_batch(mode, first, count, drawcount);
		if (hit) {
			submit_batch(mode, hit->indices, hit->size, drawcount, FLUX_PREPARED);
			return;
		}
	}
	// Collect stream bounds while validating the input ranges.
	GLint lowest = INT32_MAX;
	GLsizei highest = 0, highest_count = 0;
	GLboolean empty = GL_FALSE;
	for (GLsizei i = 0; i < drawcount; ++i) {
		if (!count[i]) {
			empty = GL_TRUE;
			continue;
		}
		if (count[i] < 0 || first[i] < 0 || first[i] > INT32_MAX - count[i]) {
			SET_GL_ERROR(GL_INVALID_VALUE)
		}
		if (first[i] < lowest) {
			lowest = first[i];
		}
		GLsizei last = first[i] + count[i];
		if (last > highest) {
			highest = last;
		}
		if (count[i] > highest_count) {
			highest_count = count[i];
		}
	}
	if (batch_enabled && drawcount > 1) {
		if (eligible && try_batch_arrays(mode, first, count, drawcount)) {
			return;
		}
		batch_stats.fallbacks++;
	}
	// One shared setup for the whole request. Emulated topologies reuse the
	// static conversion tables through per-range index descriptors; empty or
	// invalid ranges keep the validating per-range conversion path.
	uint16_t *idx_ptr = NULL;
	const GLsizei *idx_counts;
	const uint16_t *const *idx_ptrs;
	if (!flux_setup_multi_draw_indices(mode, count, drawcount, empty, &idx_ptr, &idx_counts, &idx_ptrs)) {
		flux_draw_separate_ranges(mode, first, count, drawcount);
		return;
	}
	scene_reset();

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, highest_count);

	if (cur_program != 0) {
		_glMultiDrawArrays_CustomShadersIMPL(gxm_p, idx_ptr, first, count, lowest, highest, drawcount, idx_counts, idx_ptrs);
	} else {
		if (!(ffp_vertex_attrib_state & (1 << 0))) {
			return;
		}
		_glMultiDrawArrays_FixedFunctionIMPL(gxm_p, idx_ptr, first, count, lowest, highest, drawcount, idx_counts, idx_ptrs);
	}

	restore_polygon_mode(gxm_p);
}

void glDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei primcount) {
	THREAD_SAFE()

#ifndef SKIP_ERROR_HANDLING
	if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count <= 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	} else if (cur_program == 0) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	}
#endif
	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();
	GLboolean is_draw_legal = _glDrawArrays_CustomShadersIMPL(first, count, GL_TRUE);

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		uint16_t *ptr;
		switch (mode) {
		case GL_QUADS:
			ptr = default_quads_idx_ptr;
			count = (count / 2) * 3;
			break;
		case GL_LINE_STRIP:
			ptr = default_line_strips_idx_ptr;
			count = (count - 1) * 2;
			break;
		case GL_LINE_LOOP:
			ptr = gpu_alloc_mapped_temp(count * 2 * sizeof(uint16_t));
			vgl_fast_memcpy(ptr, default_line_strips_idx_ptr + first * 2, (count - 1) * 2 * sizeof(uint16_t));
			ptr[(count - 1) * 2] = count - 1;
			ptr[(count - 1) * 2 + 1] = 0;
			count *= 2;
			break;
		default:
			ptr = default_idx_ptr;
			break;
		}

#ifndef SKIP_ERROR_HANDLING
		if (count > MAX_IDX_NUMBER) {
			vgl_log("%s:%d Attempting to draw a model with glDrawArraysInstanced which is too big! Consider increasing MAX_IDX_NUMBER value... (Max requested index: %d)\n", __FILE__, __LINE__, count - 1);
		}
#endif
		flux_draw_instanced(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, ptr, count * primcount, count);
	}
	restore_polygon_mode(gxm_p);
}

void glDrawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid *gl_indices) {
	THREAD_SAFE()

#ifdef HAVE_DLISTS
	// Enqueueing function to a display list if one is being compiled
	if (_vgl_enqueue_list_func(glDrawElements, DLIST_FUNC_U32_I32_U32_U32, mode, count, type, gl_indices)) {
		return;
	}
#endif
#ifndef SKIP_ERROR_HANDLING
	if (type != GL_UNSIGNED_SHORT && type != GL_UNSIGNED_INT && type != GL_UNSIGNED_BYTE) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_ENUM, type)
	} else if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count < 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	}
#endif
	if (!count)
		return;

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();
	GLboolean is_draw_legal = GL_TRUE;

	vbo *gpu_buf = (vbo *)cur_vao->index_array_unit;
	uint16_t *src = gpu_buf ? (uint16_t *)((uint8_t *)gpu_buf->ptr + (uint32_t)gl_indices) : (uint16_t *)gl_indices;
	
	// sceGxm doesn't support 8bit indices natively, so we internally convert to 16bit
	if (type == GL_UNSIGNED_BYTE) {
		uint16_t *idx16 = gpu_alloc_mapped_temp(count * sizeof(uint16_t));
		if (!idx16) {
			restore_polygon_mode(gxm_p);
			SET_GL_ERROR(GL_OUT_OF_MEMORY)
		}
		flux_expand_u8_indices(idx16, (const uint8_t *)src, count);
		src = idx16;
	}
	
	if (cur_program != 0) {
		is_draw_legal = _glDrawElements_CustomShadersIMPL(src, count, 0, 0, type != GL_UNSIGNED_INT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	} else {
		if (!(ffp_vertex_attrib_state & (1 << 0))) {
			return;
		}
		_glDrawElements_FixedFunctionIMPL(src, count, 0, 0, type != GL_UNSIGNED_INT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	}

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		if (type == GL_UNSIGNED_SHORT) {
			setup_elements_indices(uint16_t);
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, ptr, count);
		} else if (type == GL_UNSIGNED_INT) {
			setup_elements_indices(uint32_t);
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U32, ptr, count);
		} else {
			setup_8bit_elements_indices();
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, ptr, count);
		}
	}
	restore_polygon_mode(gxm_p);
}

#include "flux_elements.inc"

void glMultiDrawElements(GLenum mode, const GLsizei *count, GLenum type, const GLvoid *const *indices, GLsizei drawcount) {
	THREAD_SAFE()

#ifndef SKIP_ERROR_HANDLING
	if (drawcount < 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, drawcount)
	}
#endif
	if (batch_enabled && drawcount > 1) {
		if (!count || !indices) {
			SET_GL_ERROR(GL_INVALID_VALUE)
		}
		vbo *ebo = (vbo *)cur_vao->index_array_unit;
		if (ebo && can_batch_arrays() && phase != MODEL_CREATION &&
		    (type == GL_UNSIGNED_SHORT || type == GL_UNSIGNED_INT) &&
		    (mode == GL_TRIANGLES || mode == GL_LINES || mode == GL_POINTS)) {
			flux_draw_elements_runs(ebo, mode, count, type, indices, drawcount);
			return;
		}
		batch_stats.fallbacks++;
	}
	for (GLsizei i = 0; i < drawcount; i++) {
		// Empty draws are legal in GL but glDrawElements would flag them as an error
		if (count[i] != 0) {
			glDrawElements(mode, count[i], type, indices[i]);
		}
	}
}

void glDrawElementsBaseVertex(GLenum mode, GLsizei count, GLenum type, const GLvoid *gl_indices, GLint baseVertex) {
	THREAD_SAFE()

#ifndef SKIP_ERROR_HANDLING
	if (type != GL_UNSIGNED_SHORT && type != GL_UNSIGNED_INT) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_ENUM, type)
	} else if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count <= 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	}
#endif

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();
	GLboolean is_draw_legal = GL_TRUE;

	vbo *gpu_buf = (vbo *)cur_vao->index_array_unit;
	uint16_t *src = gpu_buf ? (uint16_t *)((uint8_t *)gpu_buf->ptr + (uint32_t)gl_indices) : (uint16_t *)gl_indices;
	if (cur_program != 0) {
		is_draw_legal = _glDrawElements_CustomShadersIMPL(src, count, 0, baseVertex, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	} else {
		if (!(ffp_vertex_attrib_state & (1 << 0))) {
			return;
		}
		_glDrawElements_FixedFunctionIMPL(src, count, 0, baseVertex, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	}

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		if (type == GL_UNSIGNED_INT) {
			setup_elements_indices(uint32_t);
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U32 + baseVertex, ptr, count);
		}
		else
		{
			setup_elements_indices(uint16_t);
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16 + baseVertex, ptr, count);
		}
	}
	restore_polygon_mode(gxm_p);
}

void glDrawRangeElements(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *gl_indices) {
	THREAD_SAFE()

#ifndef SKIP_ERROR_HANDLING
	if (type != GL_UNSIGNED_SHORT && type != GL_UNSIGNED_INT) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_ENUM, type)
	} else if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count <= 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	} else if (end < start) {
		SET_GL_ERROR(GL_INVALID_VALUE)
	}
#endif

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();
	GLboolean is_draw_legal = GL_TRUE;

	vbo *gpu_buf = (vbo *)cur_vao->index_array_unit;
	uint16_t *src = gpu_buf ? (uint16_t *)((uint8_t *)gpu_buf->ptr + (uint32_t)gl_indices) : (uint16_t *)gl_indices;
	if (cur_program != 0) {
		is_draw_legal = _glDrawElements_CustomShadersIMPL(src, count, end + 1, 0, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	} else {
		if (!(ffp_vertex_attrib_state & (1 << 0))) {
			return;
		}
		_glDrawElements_FixedFunctionIMPL(src, count, end + 1, 0, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	}

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		if (type == GL_UNSIGNED_INT) {
			setup_elements_indices(uint32_t);
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U32, ptr, count);
		}
		else
		{
			setup_elements_indices(uint16_t);
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, ptr, count);
		}
	}
	restore_polygon_mode(gxm_p);
}

void glDrawRangeElementsBaseVertex(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, void *gl_indices, GLint baseVertex) {
	THREAD_SAFE()

#ifndef SKIP_ERROR_HANDLING
	if (type != GL_UNSIGNED_SHORT && type != GL_UNSIGNED_INT) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_ENUM, type)
	} else if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count <= 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	}
#endif

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();
	GLboolean is_draw_legal = GL_TRUE;

	vbo *gpu_buf = (vbo *)cur_vao->index_array_unit;
	uint16_t *src = gpu_buf ? (uint16_t *)((uint8_t *)gpu_buf->ptr + (uint32_t)gl_indices) : (uint16_t *)gl_indices;
	if (cur_program != 0) {
		is_draw_legal = _glDrawElements_CustomShadersIMPL(src, count, end + baseVertex + 1, baseVertex, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	} else {
		if (!(ffp_vertex_attrib_state & (1 << 0))) {
			return;
		}
		_glDrawElements_FixedFunctionIMPL(src, count, end + baseVertex + 1, baseVertex, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INDEX_16BIT : SCE_GXM_INDEX_SOURCE_INDEX_32BIT);
	}

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		if (type == GL_UNSIGNED_INT) {
			setup_elements_indices(uint32_t)
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U32 + baseVertex, ptr, count);
		}
		else
		{
			setup_elements_indices(uint16_t)
			flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16 + baseVertex, ptr, count);
		}
	}
	restore_polygon_mode(gxm_p);
}

void glDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void *gl_indices, GLsizei primcount) {
	THREAD_SAFE()

#ifndef SKIP_ERROR_HANDLING
	if (type != GL_UNSIGNED_SHORT && type != GL_UNSIGNED_INT) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_ENUM, type)
	} else if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count <= 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	} else if (cur_program == 0) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	}
#endif

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();

	vbo *gpu_buf = (vbo *)cur_vao->index_array_unit;
	uint16_t *src = gpu_buf ? (uint16_t *)((uint8_t *)gpu_buf->ptr + (uint32_t)gl_indices) : (uint16_t *)gl_indices;
	GLboolean is_draw_legal = _glDrawElements_CustomShadersIMPL(src, count, 0, 0, type == GL_UNSIGNED_SHORT ? SCE_GXM_INDEX_SOURCE_INSTANCE_16BIT : SCE_GXM_INDEX_SOURCE_INSTANCE_32BIT);

#ifndef SKIP_ERROR_HANDLING
	if (is_draw_legal)
#endif
	{
		if (type == GL_UNSIGNED_INT) {
			setup_elements_indices(uint32_t);
			flux_draw_instanced(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U32, ptr, count * primcount, count);
		}
		else
		{
			setup_elements_indices(uint16_t);
			flux_draw_instanced(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, ptr, count * primcount, count);
		}
	}
	restore_polygon_mode(gxm_p);
}

void vglDrawObjects(GLenum mode, GLsizei count) {
	THREAD_SAFE()

#ifdef ENABLE_LEGACY_PIPELINE
#ifndef SKIP_ERROR_HANDLING
	if (phase == MODEL_CREATION) {
		SET_GL_ERROR(GL_INVALID_OPERATION)
	} else if (count <= 0) {
		SET_GL_ERROR_WITH_VALUE(GL_INVALID_VALUE, count)
	}
#endif

	SceGxmPrimitiveType gxm_p;
	gl_primitive_to_gxm(mode, gxm_p, count);
	scene_reset();

	texture_unit *tex_unit = &texture_units[0];
	if (cur_program != 0) {
		_vglDrawObjects_CustomShadersIMPL();
		flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, index_object, count);
	} else if (ffp_vertex_attrib_state & (1 << FFP_ATTRIB_POSITION)) {
		reload_ffp_shaders(NULL, NULL, SCE_GXM_INDEX_SOURCE_INDEX_16BIT);
		if (ffp_vertex_attrib_state & (1 << FFP_ATTRIB_TEX0)) {
			if (texture_slots[tex_unit->tex_id[0]].status != TEX_VALID) {
				return;
			}
#ifndef TEXTURES_SPEEDHACK
			texture_slots[tex_unit->tex_id[0]].last_frame = vgl_framecount;
#endif
			fluxTexture(0, &texture_slots[tex_unit->tex_id[0]].gxm_tex);
			fluxStream(1, texture_object);
			if (ffp_vertex_num_params > 2) {
				fluxStream(2, color_object);
			}
		} else if (ffp_vertex_num_params > 1) {
			fluxStream(1, color_object);
		}
		fluxStream(0, vertex_object);
		flux_draw(gxm_context, gxm_p, SCE_GXM_INDEX_FORMAT_U16, index_object, count);
	}

	restore_polygon_mode(gxm_p);
#else
	vgl_log("%s:%d %s: This function requires ENABLE_LEGACY_PIPELINE=1 flag.\n", __FILE__, __LINE__, __func__);
#endif
}

void vglIndexPointerDefault() {
	THREAD_SAFE()

	index_object = default_idx_ptr;
}
