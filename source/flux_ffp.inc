// SPDX-License-Identifier: LGPL-3.0-or-later
// The shader packs texture inputs starting at TEX0. Resolve the matching
// client attribute once, then use its buffer, byte offset and stride together.
static inline int ffp_stream_attribute(int attr) {
#ifdef HAVE_UNPURE_TEXCOORDS
	if (base_texture_id) {
		if (attr == FFP_ATTRIB_TEX0) {
			return FFP_ATTRIB_TEX(base_texture_id);
		}
#ifdef HAVE_HIGH_FFP_TEXUNITS
		if (attr == FFP_ATTRIB_TEX1 && base_texture_id == 1) {
			return FFP_ATTRIB_TEX2;
		}
#endif
	}
#endif
	return attr;
}

// Mirror the stream sources in _glDrawElements_FixedFunctionIMPL.
// Only a client array needs a maximum index to size its temporary copy.
static inline GLboolean flux_needs_client_range(int attr) {
	if (ffp_vertex_attrib_vbo[attr]) {
		return GL_FALSE;
	}
	if (ffp_lighting_streams && FFP_ATTRIB_IS_LIGHT(attr)) {
		if (!ffp_lighting_streams[FFP_ATTRIB_LIGHT_INDEX(attr)].stride) {
			return GL_FALSE;
		}
		if (attr != FFP_ATTRIB_NORMAL && ffp_vertex_attrib_vbo[FFP_ATTRIB_COLOR]) {
			return GL_FALSE;
		}
	}
	return GL_TRUE;
}
