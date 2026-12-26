// SPDX-License-Identifier: LGPL-3.0-or-later
// Number of input vertices that fit in each precomputed index table.
static GLsizei flux_vertex_limit(GLenum mode) {
	if (mode == GL_QUADS) {
		return (MAX_IDX_NUMBER / 6) * 4;
	}
	if (mode == GL_LINE_LOOP || mode == GL_LINE_STRIP) {
		return MAX_IDX_NUMBER / 2 + 1;
	}
	return MAX_IDX_NUMBER;
}

static uint16_t *sprite_indices;
static GLboolean index_cache_enabled = GL_TRUE;
static VglIndexCacheStats index_stats;

typedef struct {
	uint16_t *indices;
	uint32_t frame;
	GLsizei key_length; // Number of draws in a batch or vertices in a loop
	GLenum mode;
	GLint *first;
	GLsizei *count;
	uint32_t size; // Number of generated U16 indices for a batch
} FluxIndexEntry;

enum {
	FLUX_LOOP_SLOTS = 4,
	FLUX_BATCH_SLOTS = 4,
	FLUX_STREAM_BYPASS = 32,
	FLUX_MAX_LOOP_VERTICES = 16384 // Four bytes per vertex, up to 64 KiB per slot
};

static FluxIndexEntry loop_cache[FLUX_LOOP_SLOTS];
static FluxIndexEntry batch_cache[FLUX_BATCH_SLOTS];
static unsigned consecutive_replacements, bypass_remaining;

void vglSetIndexCache(GLboolean enabled) {
	THREAD_SAFE()
	index_cache_enabled = enabled;
	consecutive_replacements = bypass_remaining = 0;
}

void vglGetIndexCacheStats(VglIndexCacheStats *out, GLboolean reset) {
	THREAD_SAFE()
	if (out) {
		*out = index_stats;
	}
	if (reset) {
		memset(&index_stats, 0, sizeof(index_stats));
	}
}

// Prefer unused slots. Never evict a buffer used during the current frame.
static FluxIndexEntry *flux_find_cache_slot(FluxIndexEntry *entries, unsigned slots) {
	FluxIndexEntry *oldest = NULL;
	uint32_t age = 0;
	for (unsigned i = 0; i < slots; i++) {
		if (!entries[i].indices) {
			return entries + i;
		}
		uint32_t elapsed = vgl_framecount - entries[i].frame;
		if (elapsed > age) {
			oldest = entries + i;
			age = elapsed;
		}
	}
	return frame_elem_purge_idx < FRAME_PURGE_LIST_SIZE ? oldest : NULL;
}

static uint16_t *flux_reserve_indices(FluxIndexEntry *slot, size_t bytes) {
	uint16_t *buf = slot ? vgl_malloc(bytes, VGL_MEM_RAM) : NULL;
	if (!buf) {
		index_stats.fallbacks++;
		return NULL;
	}
	if (slot->indices) {
		mark_as_dirty(slot->indices);
	}
	index_stats.allocations++;
	slot->indices = buf;
	slot->frame = vgl_framecount;
	return buf;
}

static void flux_write_loop_indices(uint16_t *buf, GLsizei vertices) {
	// Copy the open strip and append the edge back to vertex zero.
	const GLsizei strip_indices = (vertices - 1) * 2;
	vgl_fast_memcpy(buf, default_line_strips_idx_ptr, strip_indices * sizeof(uint16_t));
	buf[strip_indices] = (uint16_t)(vertices - 1);
	buf[strip_indices + 1] = 0;
}

static uint16_t *flux_get_loop_indices(GLsizei count) {
	if (!index_cache_enabled || count < 2 || count > FLUX_MAX_LOOP_VERTICES || count > MAX_IDX_NUMBER / 2 + 1) {
		return NULL;
	}
	for (unsigned i = 0; i < FLUX_LOOP_SLOTS; i++) {
		if (loop_cache[i].key_length == count) {
			loop_cache[i].frame = vgl_framecount;
			index_stats.loop_hits++;
			return loop_cache[i].indices;
		}
	}
	FluxIndexEntry *slot = flux_find_cache_slot(loop_cache, FLUX_LOOP_SLOTS);
	uint16_t *buf = flux_reserve_indices(slot, (size_t)count * 4);
	if (buf) {
		flux_write_loop_indices(buf, count);
		slot->key_length = count;
	}
	return buf;
}

static FluxIndexEntry *flux_find_index_batch(GLenum mode, const GLint *first, const GLsizei *count, GLsizei draws) {
	if (!index_cache_enabled) {
		return NULL;
	}
	for (unsigned i = 0; i < FLUX_BATCH_SLOTS; i++) {
		FluxIndexEntry *entry = batch_cache + i;
		if (entry->indices && entry->mode == mode && entry->key_length == draws &&
		    entry->first[0] == first[0] && entry->first[draws - 1] == first[draws - 1] &&
		    entry->count[draws - 1] == count[draws - 1] &&
		    !memcmp(entry->first, first, (size_t)draws * sizeof(GLint)) &&
		    !memcmp(entry->count, count, (size_t)draws * sizeof(GLsizei))) {
			entry->frame = vgl_framecount;
			index_stats.batch_hits++;
			consecutive_replacements = bypass_remaining = 0;
			return entry;
		}
	}
	return NULL;
}

// size and draws have already passed flux_index_count's limits.
static uint16_t *flux_cache_index_batch(GLenum mode, const GLint *first, const GLsizei *count, GLsizei draws, uint32_t size) {
	if (!index_cache_enabled) {
		return NULL;
	}
	// Streaming geometry should use the frame pool. Keep looking up hot
	// layouts during the cooldown so stable draws recover immediately.
	if (bypass_remaining) {
		bypass_remaining--;
		index_stats.fallbacks++;
		return NULL;
	}
	// One allocation holds U16 indices followed by two word-aligned key arrays.
	size_t offset = (size * sizeof(uint16_t) + 3u) & ~3u;
	FluxIndexEntry *slot = flux_find_cache_slot(batch_cache, FLUX_BATCH_SLOTS);
	if (slot && slot->indices && ++consecutive_replacements == FLUX_BATCH_SLOTS) {
		consecutive_replacements = 0;
		bypass_remaining = FLUX_STREAM_BYPASS;
	}
	uint16_t *indices = flux_reserve_indices(slot, offset + draws * (sizeof(GLint) + sizeof(GLsizei)));
	if (!indices) {
		return NULL;
	}
	flux_write_indices(indices, mode, first, count, draws);
	slot->first = (GLint *)((uint8_t *)indices + offset);
	slot->count = (GLsizei *)(slot->first + draws);
	memcpy(slot->first, first, draws * sizeof(GLint));
	memcpy(slot->count, count, draws * sizeof(GLsizei));
	slot->mode = mode;
	slot->key_length = draws;
	slot->size = size;
	return indices;
}

// vglTerminate releases the pool, so all pointers must expire on init.
void fluxResetIndexCaches(void) {
	memset(loop_cache, 0, sizeof(loop_cache));
	memset(batch_cache, 0, sizeof(batch_cache));
	sprite_indices = NULL;
	index_cache_enabled = GL_TRUE;
	consecutive_replacements = bypass_remaining = 0;
	memset(&index_stats, 0, sizeof(index_stats));
}
