// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
extern GLboolean flux_stream_cache;
void fluxCachedStream(unsigned slot, const void *address);
static inline void fluxStream(unsigned slot, const void *address) {
	if (flux_stream_cache)
		fluxCachedStream(slot, address);
	else
		sceGxmSetVertexStream(gxm_context, slot, address);
}
