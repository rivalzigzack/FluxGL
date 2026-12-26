// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

// A sampler can change in place. Compose the live settings in a register
// and update only the first descriptor word if the actual bits changed.
static inline void flux_apply_sampler(texture *tex, const sampler *smp) {
	if (!smp && !tex->overridden) {
		return;
	}

	SceGxmTexture descriptor;
	uint32_t original, updated;
	__builtin_memcpy(&original, &tex->gxm_tex, sizeof(original));
	__builtin_memcpy(&descriptor, &original, sizeof(original));
	if (smp) {
		vglSetTexMinFilter(&descriptor, smp->min_filter);
		vglSetTexMagFilter(&descriptor, smp->mag_filter);
		vglSetTexMipFilter(&descriptor, smp->mip_filter);
		vglSetTexUMode(&descriptor, smp->u_mode);
		vglSetTexVMode(&descriptor, smp->v_mode);
		vglSetTexMipmapCount(&descriptor, smp->use_mips ? tex->mip_count : 0);
		vglSetTexLodBias(&descriptor, smp->lod_bias);
	} else {
		vglSetTexMinFilter(&descriptor, tex->min_filter);
		vglSetTexMagFilter(&descriptor, tex->mag_filter);
		vglSetTexMipFilter(&descriptor, tex->mip_filter);
		vglSetTexUMode(&descriptor, tex->u_mode);
		vglSetTexVMode(&descriptor, tex->v_mode);
		vglSetTexMipmapCount(&descriptor, tex->use_mips ? tex->mip_count : 0);
		vglSetTexLodBias(&descriptor, tex->lod_bias);
	}
	__builtin_memcpy(&updated, &descriptor, sizeof(updated));
	if (updated != original) {
		__builtin_memcpy(&tex->gxm_tex, &updated, sizeof(updated));
	}
	tex->overridden = smp != NULL;
}
