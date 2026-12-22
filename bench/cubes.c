// SPDX-License-Identifier: LGPL-3.0-or-later
#include <vitasdk.h>
#include <vitaGL.h>
#include <stddef.h>
#include "geometry.h"
enum { WARMUP = 60, SAMPLES = 240 };
#define FLUX_3D
#include "results.h"
#include "finish.h"

#ifdef UPSTREAM
// Optional VitaShaRK entry point missing from older SDKs, unused by this app.
__attribute__((weak)) void shark_set_shader_association_path(const char *path) { (void)path; }
#else
static VglPreparedBatch *prepared[2];
#endif
static GLuint buffers[3];

static void setupCubes(void) {
	buildRow();
	glGenBuffers(3, buffers);
	glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
	glBufferData(GL_ARRAY_BUFFER, sizeof(mesh), mesh, GL_STATIC_DRAW);
	glVertexPointer(3, GL_FLOAT, sizeof(CubeVertex), NULL);
	glNormalPointer(GL_FLOAT, sizeof(CubeVertex), (void *)offsetof(CubeVertex, normal));
	glTexCoordPointer(2, GL_FLOAT, sizeof(CubeVertex), (void *)offsetof(CubeVertex, uv));
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(narrow), narrow, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[2]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(wide), wide, GL_STATIC_DRAW);

	uint32_t checker[16 * 16];
	for (int i = 0; i < 256; ++i)
		checker[i] = ((i / 4) ^ (i / 64)) & 1 ? 0xffc7ea20u : 0xffe6f8ffu;
	GLuint tex;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, checker);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_DEPTH_TEST);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glFrustumf(-0.88f, 0.88f, -0.5f, 0.5f, 1.f, 24.f);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	const float direction[] = {0.4f, 0.6f, 1.f, 0.f};
	const float ambient[] = {0.28f, 0.28f, 0.28f, 1.f};
	glLightfv(GL_LIGHT0, GL_POSITION, direction);
	glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
}

static int checkCubes(int dense, uint32_t *hash) {
	static uint32_t image[960 * 544], reference[2];
	static int seen[2];
	glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, image);
	uint32_t h = 2166136261u;
	unsigned visible = 0;
	for (unsigned i = 0; i < 960 * 544; ++i) {
		visible += image[i] != image[0];
		h = (h ^ image[i]) * 16777619u;
	}
	if (!seen[dense]) {
		reference[dense] = h;
		seen[dense] = 1;
	}
	*hash = h;
	return visible > 10000 && reference[dense] == h;
}

int main(void) {
	vglInitExtended(0, 960, 544, 4 << 20, SCE_GXM_MULTISAMPLE_NONE);
	vglWaitVblankStart(GL_FALSE);
	glViewport(0, 0, 960, 544);
	glClearColor(0.035f, 0.05f, 0.12f, 1.f);
	sceIoMkdir("ux0:data", 0777);
	FILE *log = fopen(RESULT_CSV, "w");
	if (!log)
		return finishTest(NULL, "CANNOT OPEN CSV", 1);
	setupCubes();
	GLenum err = glGetError();
	if (err) {
		fprintf(log, "Setup GL error %u\n", (unsigned)err);
		return finishTest(log, "3D SETUP FAILED", 2);
	}
	fprintf(log, "driver,pass,mode,frame,submit_us,finish_us,reference_hash,gl_error\n");
	// Both builds complete exactly the same six modes before any snapshot work.
	const int order[] = {0,1,2,3,4,5,5,4,3,2,1,0
#ifndef UPSTREAM
		,6,7,7,6
#endif
	};
	_Static_assert(sizeof(order) / sizeof(*order) == MODE_COUNT * 2, "pass count");
	for (int pass = 0; pass < MODE_COUNT * 2; ++pass) {
		int mode = order[pass];
		int dense = mode >= 4;
		GLenum type = mode & 1 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_BYTE;
		const void *indices = mode & 1 ? (const void *)wide : (const void *)narrow;
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mode < 2 ? 0 : buffers[1 + (mode & 1)]);
		if (mode >= 2)
			indices = NULL;
#ifndef UPSTREAM
		if (mode >= 6) {
			VglPreparedBatch **slot = &prepared[mode & 1];
			GLsizei count = INDICES;
			if (!*slot)
				*slot = vglPrepareElementBatch(GL_TRIANGLES, &count, type, &indices, 1, 1024);
			if (!*slot) {
				fprintf(log, "Snapshot failed pass=%d\n", pass);
				return finishTest(log, "SNAPSHOT FAILED", 4);
			}
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		}
#endif
		uint32_t hash = 0, submits[SAMPLES], finishes[SAMPLES];
		for (int frame = -WARMUP; frame < SAMPLES; ++frame) {
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			uint32_t start = sceKernelGetProcessTimeLow();
			for (int row = 0; row < (dense ? 4 * ROWS : ROWS); ++row) {
				glLoadIdentity();
				if (dense) {
					// Four tiles of the original scene at twice the distance.
					glTranslatef(row & 1 ? 5.f : -5.f, (row / 2 - 5.5f) * 1.15f, -16.f);
				} else {
					glTranslatef(0, (row - 2.5f) * 1.15f, -8.f);
				}
				glRotatef(1.5f * frame + 22.f * row, 1.f, 0, 0);
#ifndef UPSTREAM
				if (mode >= 6)
					vglDrawPreparedBatch(prepared[mode & 1]);
				else
#endif
					glDrawElements(GL_TRIANGLES, INDICES, type, indices);
			}
			uint32_t submit = sceKernelGetProcessTimeLow();
			glFinish();
			uint32_t finish = sceKernelGetProcessTimeLow();
			if (frame == -10 && !checkCubes(dense, &hash)) {
				fprintf(log, "Frame mismatch pass=%d hash=%08x\n", pass, (unsigned)hash);
				return finishTest(log, "3D FRAME MISMATCH", 5);
			}
			err = glGetError();
			if (err) {
				++gl_errors;
				fprintf(log, "GL error %u pass=%d frame=%d\n", (unsigned)err, pass, frame);
				return finishTest(log, "3D GL ERROR", 6);
			}
			vglSwapBuffers(GL_FALSE);
			if (frame >= 0) {
				times[mode][samples[mode]++] = finish - start;
				submits[frame] = submit - start;
				finishes[frame] = finish - start;
			}
		}
		for (int frame = 0; frame < SAMPLES; ++frame)
			fprintf(log, DRIVER ",%d,%d,%d,%u,%u,%08x,0\n", pass, mode, frame,
			        (unsigned)submits[frame], (unsigned)finishes[frame], (unsigned)hash);
		++completed;
		if (fflush(log) || ferror(log))
			return finishTest(log, "CSV WRITE FAILED", 7);
	}
#ifndef UPSTREAM
	if (!vglDestroyPreparedBatch(&prepared[0]) || !vglDestroyPreparedBatch(&prepared[1])) {
		fprintf(log, "Snapshot release failed\n");
		return finishTest(log, "BATCH RELEASE FAILED", 4);
	}
#endif
	return finishTest(log, NULL, 0);
}
