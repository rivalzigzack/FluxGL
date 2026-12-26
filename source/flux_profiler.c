// SPDX-License-Identifier: LGPL-3.0-or-later
#include "shared.h"

#ifdef FLUX_PROFILER
VglFrameProfile flux_frame;
static VglFrameProfile completed_frame;
static uint32_t previous_tick;
static GLboolean primed, ready;

void flux_reset_profiler(void) {
	flux_frame = (VglFrameProfile){0};
	primed = ready = GL_FALSE;
}

void flux_finish_frame(uint32_t now) {
	if (primed) {
		flux_frame.interval_us = now - previous_tick;
		completed_frame = flux_frame;
		ready = GL_TRUE;
	}
	previous_tick = now;
	primed = GL_TRUE;
	flux_frame = (VglFrameProfile){0};
}
#endif

GLboolean vglGetFrameProfile(VglFrameProfile *out) {
#ifdef FLUX_PROFILER
	if (out && ready) {
		*out = completed_frame;
		return GL_TRUE;
	}
#else
	(void)out;
#endif
	return GL_FALSE;
}
