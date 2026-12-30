// SPDX-License-Identifier: LGPL-3.0-or-later
enum {
	VERTEX_LAYOUT_MULTI_DRAW,
	VERTEX_LAYOUT_ARRAYS,
	VERTEX_LAYOUT_ELEMENTS
};

typedef struct {
	program *prog;
	vao *vao;
	uint32_t prog_version;
	uint32_t vao_version;
	uint8_t type;
	uint8_t variant;
	GLboolean is_packed;
	GLboolean is_full_vbo;
#ifdef FLUX_SHARED_STREAMS
	GLboolean shared_stream;
#endif
	SceGxmVertexStream stream[VERTEX_ATTRIBS_NUM];
	SceGxmVertexProgram *vprog;
} vertex_layout_cache_entry;

#define VERTEX_LAYOUT_CACHE_ENTRIES 8
static uint32_t vertex_program_layout_current_ver = 0;
static vertex_layout_cache_entry vertex_layout_cache[VERTEX_LAYOUT_CACHE_ENTRIES] = {};
static uint8_t vertex_layout_cache_id = 0;

// Keep the most recent slot for each draw path. VAO and program versions
// must match even when an object is recreated at the same address.
static uint8_t vertex_layout_last[3];

static inline vertex_layout_cache_entry *vertex_layout_lookup(program *p, uint8_t type, uint8_t variant) {
	uint8_t start = vertex_layout_last[type];
	for (unsigned i = 0; i < VERTEX_LAYOUT_CACHE_ENTRIES; i++) {
		unsigned slot = (start + i) & (VERTEX_LAYOUT_CACHE_ENTRIES - 1);
		vertex_layout_cache_entry *entry = &vertex_layout_cache[slot];
		if (entry->prog == p && entry->vao == cur_vao && entry->type == type &&
		    entry->variant == variant && entry->prog_version == p->vertex_layout_version &&
		    entry->vao_version == cur_vao->vertex_layout_version) {
			if (i) {
				vertex_layout_last[type] = slot;
			}
			return entry;
		}
	}
	return NULL;
}

static inline __attribute__((always_inline)) void vertex_layout_cache_insert(program *p, uint8_t type, uint8_t variant,
	GLboolean is_packed, GLboolean is_full_vbo, GLboolean shared_stream, const SceGxmVertexStream *streams) {
	vertex_layout_cache_entry *entry = &vertex_layout_cache[vertex_layout_cache_id];
	vertex_layout_last[type] = vertex_layout_cache_id;
	vertex_layout_cache_id = (vertex_layout_cache_id + 1) & (VERTEX_LAYOUT_CACHE_ENTRIES - 1);
	entry->prog = p;
	entry->vao = cur_vao;
	entry->prog_version = p->vertex_layout_version;
	entry->vao_version = cur_vao->vertex_layout_version;
	entry->type = type;
	entry->variant = variant;
	entry->is_packed = is_packed;
	entry->is_full_vbo = is_full_vbo;
#ifdef FLUX_SHARED_STREAMS
	entry->shared_stream = shared_stream;
#else
	(void)shared_stream;
#endif
	// Only multi-draw needs a cached copy of the stream strides.
	if (type == VERTEX_LAYOUT_MULTI_DRAW) {
		vgl_fast_memcpy(entry->stream, streams, p->attr_num * sizeof(SceGxmVertexStream));
	}
	entry->vprog = p->vprog;
}
