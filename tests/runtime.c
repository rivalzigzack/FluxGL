// SPDX-License-Identifier: LGPL-3.0-or-later
// Host doubles exercise the production cache and upload queue without VitaSDK.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define _SHARED_H_
#define THREAD_SAFE()
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_UNSIGNED_BYTE 0x1401
#define GL_RGBA 0x1908
#define TEX_VALID 2
#define GXM_TEX_MAX_SIZE 4096
#define SCE_GXM_MAX_TEXTURE_UNITS 16
#define SCE_GXM_MAX_VERTEX_STREAMS 16
typedef unsigned GLuint;
typedef int GLboolean;
typedef struct { uint32_t ticket, bytes; GLuint texture_id; } VglUploadResult;
typedef struct { uint32_t ticket; int width, height; const void *pixels; } VglUpload;
typedef struct { uint32_t sprite_batches, sprite_quads, skipped_textures, skipped_programs; } VglFluxStats;
typedef int SceGxmVertexProgram, SceGxmFragmentProgram;
typedef struct { uint32_t words[4]; } SceGxmTexture;
static int textures, programs, fail, unpack_row_len = 8;
static struct { int status; const void *data; } texture_slots[2];
#define sceGxmSetVertexProgram(ctx, p) (++programs)
#define sceGxmSetFragmentProgram(ctx, p) (++programs)
#define sceGxmSetVertexTexture(ctx, u, t) fakeBind()
#define sceGxmSetFragmentTexture(ctx, u, t) fakeBind()
static int fakeBind(void) { ++textures; return fail; }
#define glGenTextures(n, p) (*(p) = 1)
#define glDeleteTextures(n, p) (*(p) = 0)
#define glTextureImage2D(id,l,f,w,h,b,fmt,t,p) fakeUpload(p)
static void fakeUpload(const void *p) {
	assert(unpack_row_len == 0);
	texture_slots[1].status = fail ? 0 : TEX_VALID;
	texture_slots[1].data = p;
}
static unsigned stream_calls, last_slot;
static const void *bound;
static int fakeStream(unsigned slot, const void *address) {
	stream_calls++;
	last_slot = slot;
	bound = address;
	return fail;
}
#define sceGxmSetVertexStream(ctx, slot, p) fakeStream(slot, p)
#include "../source/flux_profiler.h"
#include "../source/flux_stream.h"
#define FLUX_BIND_EXTERNAL 1
extern VglFluxStats flux_stats;
#include "../source/flux_bind.h"
#include "../source/flux_bind.c"
#include "../source/flux_upload.c"

static void testStreams(void) {
	int data[2] = {0, 0};
	fluxStream(0, data);
	fluxStream(0, data);
	assert(stream_calls == 2 && !vglGetSkippedStreams(0));
	vglSetStreamCache(1);
	for (int i = 0; i < 512; i++)
		fluxStream(0, data);
	assert(stream_calls == 3 && vglGetSkippedStreams(1) == 511);
	assert(!vglGetSkippedStreams(0));
	fluxStream(1, data);
	assert(last_slot == 1 && stream_calls == 4);
	fluxStream(0, data+1);
	assert(bound == data+1 && stream_calls == 5);
	fail = 1;
	fluxStream(0, data);
	fail = 0;
	fluxStream(0, data+1);
	assert(stream_calls == 7);
	fluxStream(0, NULL);
	fluxStream(0, NULL);
	fluxStream(16, data);
	fluxStream(16, data);
	assert(stream_calls == 11);
	vglInvalidateBindings();
	fluxStream(1, data);
	assert(stream_calls == 12);
	fluxVertex(data);
	fluxStream(1, data);
	fluxVertex(data);
	fluxStream(1, data);
	assert(stream_calls == 13 && vglGetSkippedStreams(1) == 1);
	fluxVertex(data+1);
	fluxStream(1, data);
	assert(stream_calls == 14);
	vglSetStreamCache(0);
	fluxStream(1, data);
	vglSetStreamCache(1);
	fluxStream(1, data);
	assert(stream_calls == 16);
	vglSetStreamCache(0);
	vglInvalidateBindings();
	programs = 0;
	puts("PASS: stream slots, 511 skips, pointer changes, failure retry, program and scene reset");
}

int main(void) {
	testStreams();
	SceGxmTexture tex = {{1,2,3,4}};
	int shader = 4;
	vglSetBindingCache(1);
	for (int i = 0; i < 2; ++i) {
		fluxTexture(0, &tex);
		fluxVertex(&shader);
		fluxFragment(&shader);
	}
	assert(textures == 1 && programs == 2);
	tex.words[3]++;
	fluxTexture(0, &tex);
	fluxTexture(1, &tex);
	assert(textures == 3);
	vglInvalidateBindings();
	fluxVertex(&shader);
	fail = 1;
	fluxTexture(0, &tex);
	fail = 0;
	fluxTexture(0, &tex);
	assert(textures == 5 && programs == 3);
	VglFluxStats stats;
	vglGetFluxStats(&stats, 1);
	assert(stats.skipped_textures == 1 && stats.skipped_programs == 2);
	vglSetBindingCache(0);
	fluxTexture(0, &tex);
	assert(textures == 6);
	vglSetBindingCache(GL_TRUE);
	SceGxmTexture vertex_tex = {{0}};
	flux_vertex_texture(1, &vertex_tex);
	flux_vertex_texture(1, &vertex_tex);
	fluxTexture(1, &vertex_tex);
	assert(textures == 8);
	vertex_tex.words[2]++;
	fail = 1;
	flux_vertex_texture(1, &vertex_tex);
	fail = 0;
	flux_vertex_texture(1, &vertex_tex);
	vglInvalidateBindings();
	flux_vertex_texture(1, &vertex_tex);
	assert(textures == 11);

	VglUpload job = {0, 2, 2, &tex};
	uint32_t ticket, id;
	for (unsigned round = 0; round < 4; ++round) {
		for (unsigned i = 0; i < QUEUE_SIZE; ++i) {
			job.ticket = i;
			assert(vglQueueRGBA8(&job));
		}
		assert(!vglQueueRGBA8(&job));
		assert(!vglConsumeRGBA8(15, &ticket, &id));
		for (unsigned i = 0; i < QUEUE_SIZE; ++i) {
			fail = i == 2;
			assert(vglConsumeRGBA8(16, &ticket, &id));
			assert(ticket == i && id == (unsigned)!fail && unpack_row_len == 8);
		}
		assert(!vglConsumeRGBA8(16, &ticket, &id));
	}
	VglUploadResult out[4];
	head = tail = UINT32_MAX - 1;
	assert(!vglNextRGBA8Bytes());
	for (int i = 1; i <= 4; ++i) {
		job.ticket = job.width = i;
		assert(vglQueueRGBA8(&job));
	}
	assert(!vglDrainRGBA8(100, NULL, 4) && !vglDrainRGBA8(100, out, 0));
	assert(vglNextRGBA8Bytes() == 8);
	assert(vglDrainRGBA8(47, out, 4) == 2);
	assert(out[0].ticket == 1 && out[1].ticket == 2 && out[1].bytes == 16);
	assert(vglNextRGBA8Bytes() == 24);
	fail = 1;
	assert(vglDrainRGBA8(56, out, 1) == 1 && !out[0].texture_id && out[0].ticket == 3);
	fail = 0;
	assert(vglDrainRGBA8(32, out, 4) == 1 && out[0].texture_id && out[0].ticket == 4);
	assert(!vglNextRGBA8Bytes());
	puts("PASS: multi-upload, rollover, descriptor edits, invalidation, retry, FIFO, budget, failed uploads");
}
