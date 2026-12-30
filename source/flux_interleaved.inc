// SPDX-License-Identifier: LGPL-3.0-or-later
// Only on a layout miss. A packed VBO already stores absolute attribute
// offsets. One GXM stream suffices when every fetch advances identically.
static inline GLboolean flux_share_stream(const program *p, const SceGxmVertexStream *streams) {
#ifndef FLUX_SHARED_STREAMS
	(void)p;
	(void)streams;
	return GL_FALSE;
#else
	if (p->attr_num < 2 || !streams[0].stride)
		return GL_FALSE;
	vbo *buffer = (vbo *)cur_vao->vertex_attrib_vbo[p->attr_map[0]];
	if (!buffer)
		return GL_FALSE;
	for (unsigned i = 0; i < p->attr_num; ++i) {
		unsigned a = p->attr_map[i];
		if (!(cur_vao->vertex_attrib_state & (1u << a)) ||
		    (vbo *)cur_vao->vertex_attrib_vbo[a] != buffer ||
		    streams[i].stride != streams[0].stride ||
		    streams[i].indexSource != streams[0].indexSource)
			return GL_FALSE;
	}
	return GL_TRUE;
#endif
}

// Never modify the VAO. Other programs can use the same attributes with
// a different order or an instance divisor.
static void flux_patch_shared_stream(program *p, const SceGxmVertexAttribute *attributes,
                                     const SceGxmVertexStream *streams) {
	SceGxmVertexAttribute copy[VERTEX_ATTRIBS_NUM];
	for (unsigned i = 0; i < p->attr_num; ++i) {
		copy[i] = attributes[i];
		copy[i].streamIndex = 0;
	}
	patch_vertex_program(p->vshader->id, copy, p->attr_num, streams, 1, &p->vprog);
}
