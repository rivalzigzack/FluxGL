// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#define _SHARED_H_
#define GL_FALSE 0
#define GL_TRUE 1
typedef int GLboolean;
typedef enum { VGL_PROFILE_COMPAT, VGL_PROFILE_CACHED, VGL_PROFILE_BATCHED, VGL_PROFILE_GATHER } VglFluxProfile;
static int batching, binding, stream, uniforms, budget, updates;
static void vglSetBatching(int b) { batching = b; ++updates; }
static void vglSetBindingCache(int b) { binding = b; ++updates; }
static void vglSetStreamCache(int b) { stream = b; ++updates; }
static void vglSetUniformCache(int b) { uniforms = b; ++updates; }
static void vglSetElementCopyBudget(uint32_t n) { budget = n; ++updates; }
#include "../source/flux_profile.c"

int main(void) {
	for (int i = 3; i >= 0; --i) {
		updates = 0;
		int ok = vglApplyProfile((VglFluxProfile)i);
#ifdef CIRCULAR_POOL_SPEEDHACK
		if (i >= 2) { assert(!ok && !updates); continue; }
#elif defined(DISABLE_CIRCULAR_POOL)
		if (i == 3) { assert(!ok && !updates); continue; }
#endif
		assert(ok && updates == 5 && batching == (i >= 2));
		assert(binding == !!i && stream == !!i && uniforms == !!i);
		assert(budget == (i == 3 ? 8192 : 0));
	}
	updates = 0;
	assert(!vglApplyProfile((VglFluxProfile)-1) && !vglApplyProfile((VglFluxProfile)4) && !updates);
	puts("PASS: profile transitions and rejection without state changes");
}
