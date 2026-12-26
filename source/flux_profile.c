// SPDX-License-Identifier: LGPL-3.0-or-later
#include "shared.h"

GLboolean vglApplyProfile(VglFluxProfile profile) {
#ifdef DEBUG_THREAD_SAFENESS
	if (!vgl_is_main_thread) {
		return GL_FALSE;
	}
#endif
	if ((unsigned)profile > VGL_PROFILE_GATHER) {
		return GL_FALSE;
	}
#if defined(CIRCULAR_POOL_SPEEDHACK)
	if (profile >= VGL_PROFILE_BATCHED) {
		return GL_FALSE;
	}
#elif defined(DISABLE_CIRCULAR_POOL)
	if (profile == VGL_PROFILE_GATHER) {
		return GL_FALSE;
	}
#endif
	// Flush recorded draws with their original settings before changing caches.
	vglSetBatching(profile >= VGL_PROFILE_BATCHED);
	vglSetElementCopyBudget(profile == VGL_PROFILE_GATHER ? 8192u : 0u);
	vglSetBindingCache(profile != VGL_PROFILE_COMPAT);
	vglSetStreamCache(profile != VGL_PROFILE_COMPAT);
	vglSetUniformCache(profile != VGL_PROFILE_COMPAT);
	return GL_TRUE;
}
