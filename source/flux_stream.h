// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
extern GLboolean flux_stream_cache;
extern const void *flux_last_stream[SCE_GXM_MAX_VERTEX_STREAMS];
extern uint32_t flux_skipped_streams;

static inline void fluxStream(unsigned slot, const void *address) {
	if (!flux_stream_cache || slot >= SCE_GXM_MAX_VERTEX_STREAMS) {
		sceGxmSetVertexStream(gxm_context, slot, address);
		return;
	}
	if (address && flux_last_stream[slot] == address) {
		FLUX_COUNT(skipped_streams);
		flux_skipped_streams++;
		return;
	}
	int rc = sceGxmSetVertexStream(gxm_context, slot, address);
	flux_last_stream[slot] = rc == 0 ? address : NULL;
}
