// SPDX-License-Identifier: LGPL-3.0-or-later
// Mirror the stream sources in _glDrawElements_FixedFunctionIMPL.
// Only a client array needs a maximum index to size its temporary copy.
static inline GLboolean fluxNeedsClientRange(int attr) {
	if (ffp_vertex_attrib_vbo[attr])
		return GL_FALSE;
	if (ffp_lighting_streams && FFP_ATTRIB_IS_LIGHT(attr)) {
		if (!ffp_lighting_streams[FFP_ATTRIB_LIGHT_INDEX(attr)].stride)
			return GL_FALSE;
		if (attr != FFP_ATTRIB_NORMAL && ffp_vertex_attrib_vbo[FFP_ATTRIB_COLOR])
			return GL_FALSE;
	}
	return GL_TRUE;
}
