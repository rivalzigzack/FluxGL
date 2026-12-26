// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define _SHARED_H_
#define FLUX_PROFILER
enum { GL_FALSE, GL_TRUE };
typedef int GLboolean, SceGxmContext, SceGxmPrimitiveType, SceGxmIndexFormat;
typedef struct {
	uint32_t interval_us, draw_calls, indices, layout_hits, layout_misses;
	uint32_t skipped_programs, skipped_textures, skipped_streams, shader_compiles;
} VglFrameProfile;
static unsigned calls;
#define sceGxmDraw(c,p,f,i,n) ((void)(c),(void)(p),(void)(f),(void)(i),(void)(n),calls++)
#define sceGxmDrawInstanced(c,p,f,i,n,w) ((void)(w),sceGxmDraw(c,p,f,i,n))
#include "../source/flux_profiler.h"
#include "../source/flux_profiler.c"

int main(void) {
	VglFrameProfile snapshot;
	flux_reset_profiler();
	flux_finish_frame(UINT32_MAX - 9);
	assert(!vglGetFrameProfile(&snapshot));
	flux_draw(NULL, 0, 0, NULL, 6);
	flux_draw_instanced(NULL, 0, 0, NULL, 24, 6);
	FLUX_COUNT(layout_hits);
	flux_finish_frame(10);
	assert(vglGetFrameProfile(&snapshot) && snapshot.interval_us == 20);
	assert(calls == 2 && snapshot.draw_calls == 2 && snapshot.indices == 30);
	assert(snapshot.layout_hits == 1 && !vglGetFrameProfile(NULL));
	flux_finish_frame(25);
	assert(vglGetFrameProfile(&snapshot) && !snapshot.draw_calls && !snapshot.layout_hits);
	flux_reset_profiler();
	assert(!vglGetFrameProfile(&snapshot));
	puts("PASS: frame snapshot, instancing, clock rollover and reinitialization");
}
