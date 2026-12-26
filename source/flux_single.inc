// SPDX-License-Identifier: LGPL-3.0-or-later
// Called only after the program/VAO layout and index variant have matched.
// Resolve the live buffer every time: glBufferData can replace its storage.
static inline GLboolean flux_single_stream(program *p, uint32_t first, void **out) {
	if (p->attr_num != 1) {
		return GL_FALSE;
	}
	unsigned attr = p->attr_map[0];
	if (!(cur_vao->vertex_attrib_state & (1u << attr))) {
		*out = cur_vao->vertex_attrib_value[attr];
		return GL_TRUE;
	}
	vbo *buffer = (vbo *)cur_vao->vertex_attrib_vbo[attr];
	if (!buffer || !buffer->ptr) {
		return GL_FALSE;
	}
	*out = (uint8_t *)buffer->ptr + cur_vao->vertex_attrib_offsets[attr]
	     + first * cur_vao->vertex_stream_config[attr].stride;
	buffer->last_frame = vgl_framecount;
	return GL_TRUE;
}
