// SPDX-License-Identifier: LGPL-3.0-or-later
#include <stdint.h>
#include <stdio.h>
#include <assert.h>

typedef struct { uint32_t word[4]; } SceGxmTexture;
typedef struct {
	SceGxmTexture gxm_tex;
	int overridden, min_filter, mag_filter, mip_filter, u_mode, v_mode, use_mips, mip_count, lod_bias;
} texture;
typedef texture sampler;
#define FIELD(name, shift) static void name(SceGxmTexture *t, unsigned v) { \
	t->word[0] = (t->word[0] & ~(15u << shift)) | ((v & 15u) << shift); \
}
FIELD(vglSetTexMinFilter, 0)
FIELD(vglSetTexMagFilter, 4)
FIELD(vglSetTexMipFilter, 8)
FIELD(vglSetTexUMode, 12)
FIELD(vglSetTexVMode, 16)
FIELD(vglSetTexMipmapCount, 20)
FIELD(vglSetTexLodBias, 24)
#include "../source/flux_sampler.h"

int main(void) {
	texture t = {.gxm_tex = {{0xf0000000, 1, 2, 3}}, .mip_count = 6};
	sampler s = {.min_filter=1, .mag_filter=2, .mip_filter=3, .u_mode=4, .v_mode=5, .use_mips=1, .lod_bias=7};
	flux_apply_sampler(&t, &s);
	assert(t.overridden && t.gxm_tex.word[0] == 0xf7654321);
	s.mag_filter = 8;
	s.use_mips = 0;
	flux_apply_sampler(&t, &s);
	assert(t.gxm_tex.word[0] == 0xf7054381);
	flux_apply_sampler(&t, NULL);
	assert(!t.overridden && t.gxm_tex.word[0] == 0xf0000000);
	assert(t.gxm_tex.word[1] == 1 && t.gxm_tex.word[2] == 2 && t.gxm_tex.word[3] == 3);
	puts("PASS: sampler updates, in-place changes and texture state restoration");
}
