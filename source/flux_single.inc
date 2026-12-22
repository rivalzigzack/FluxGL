// SPDX-License-Identifier: LGPL-3.0-or-later
// Called only after the program/VAO layout and index variant have matched.
// Resolve the live buffer every time: glBufferData can replace its storage.
static inline GLboolean fluxSingleStream(program *p, uint32_t first, void **out) {
	if (p->attr_num != 1)
		return GL_FALSE;
	unsigned a = p->attr_map[0];
	if (!(cur_vao->vertex_attrib_state & (1u << a))) {
		*out = cur_vao->vertex_attrib_value[a];
		return GL_TRUE;
	}
	vbo *buf = (vbo *)cur_vao->vertex_attrib_vbo[a];
	if (!buf || !buf->ptr)
		return GL_FALSE;
	*out = (uint8_t *)buf->ptr + cur_vao->vertex_attrib_offsets[a]
	     + first * cur_vao->vertex_stream_config[a].stride;
	buf->last_frame = vgl_framecount;
	return GL_TRUE;
}
