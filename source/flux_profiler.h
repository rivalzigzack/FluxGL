// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#ifdef FLUX_PROFILER
extern VglFrameProfile flux_frame;
void flux_finish_frame(uint32_t now);
void flux_reset_profiler(void);
#define FLUX_COUNT(field) (++flux_frame.field)

static inline void flux_draw(SceGxmContext *ctx, SceGxmPrimitiveType prim, SceGxmIndexFormat format,
                             const void *indices, uint32_t count) {
	flux_frame.draw_calls++;
	flux_frame.indices += count;
	sceGxmDraw(ctx, prim, format, indices, count);
}

static inline void flux_draw_instanced(SceGxmContext *ctx, SceGxmPrimitiveType prim, SceGxmIndexFormat format,
                                       const void *indices, uint32_t count, uint32_t wrap) {
	flux_frame.draw_calls++;
	flux_frame.indices += count;
	sceGxmDrawInstanced(ctx, prim, format, indices, count, wrap);
}
#else
#define FLUX_COUNT(field) ((void)0)
#define flux_draw sceGxmDraw
#define flux_draw_instanced sceGxmDrawInstanced
#endif
