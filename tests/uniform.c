// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define THREAD_SAFE()
#define GL_TRUE 1
typedef uint8_t GLboolean;
typedef int32_t GLsizei;
typedef enum { SCE_GXM_PARAMETER_TYPE_F32, SCE_GXM_PARAMETER_TYPE_S32, HALF } SceGxmParameterType;
typedef struct { SceGxmParameterType ptr; void *vptr, *fptr; } uniform;
#define sceGxmProgramParameterGetType(x) (x)
static GLboolean dirty_shader_vert_unifs, dirty_shader_frag_unifs;
static int fallback;
static void vglSetUniformData(void *dst, SceGxmParameterType out, int offset,
                              unsigned count, unsigned components, const void *src, SceGxmParameterType input) {
	assert(dst && src && components && count);
	(void)out; (void)offset; (void)input;
	fallback++;
}
#include "../source/flux_uniform.inc"

int main(void) {
	uint32_t vert[20] = {0}, frag[20] = {0}, src[20] = {0};
	uniform storage = {SCE_GXM_PARAMETER_TYPE_F32, vert, frag}, *u = &storage;
	int offs = 0;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 1)
	assert(dirty_shader_vert_unifs && dirty_shader_frag_unifs && !vglGetSkippedUniforms(0));
	vglSetUniformCache(1);
	dirty_shader_vert_unifs = 0;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 1)
	assert(!dirty_shader_vert_unifs && dirty_shader_frag_unifs && vglGetSkippedUniforms(1) == 2);
	dirty_shader_frag_unifs = 0;
	vert[2] = 123;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 1)
	assert(dirty_shader_vert_unifs && !dirty_shader_frag_unifs && !vert[2]);
	assert(vglGetSkippedUniforms(1) == 1);
	u->vptr = NULL;
	for (int i = 0; i < 512; i++) {
		vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 1)
	}
	assert(!dirty_shader_frag_unifs && vglGetSkippedUniforms(1) == 512);
	uint32_t bits[] = {0x80000000u, 0x7fc00001u, 0x7fc00002u, 0};
	for (int i = 0; i < 4; i++) {
		dirty_shader_frag_unifs = 0;
		src[0] = bits[i];
		vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 1, 1)
		assert(dirty_shader_frag_unifs && frag[0] == src[0]);
	}
	assert(!vglGetSkippedUniforms(0));
	src[15] = 42;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 4)
	assert(frag[15] == 42);
	dirty_shader_frag_unifs = 0;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 4)
	assert(!dirty_shader_frag_unifs && vglGetSkippedUniforms(1) == 1);
	u->ptr = SCE_GXM_PARAMETER_TYPE_S32;
	src[2] = 9;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_S32, 3, 1)
	assert(frag[2] == 9);
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_S32, 3, 1)
	assert(vglGetSkippedUniforms(1) == 1);
	u->ptr = SCE_GXM_PARAMETER_TYPE_F32;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 1, 2)
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 3, 3)
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 5)
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_S32, 1, 1)
	offs = 1;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 1)
	offs = 0;
	u->ptr = HALF;
	vgl_fill_uniform_data(src, SCE_GXM_PARAMETER_TYPE_F32, 4, 1)
	assert(fallback == 6 && !vglGetSkippedUniforms(0));
	puts("PASS: 512 uniform skips, pending changes, split stages, signed zero, NaN bits, mat4 and fallbacks");
}
