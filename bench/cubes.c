// SPDX-License-Identifier: LGPL-3.0-or-later
#include <vitasdk.h>
#include <vitaGL.h>
#include <stddef.h>
#include "geometry.h"
enum { WARMUP = 60, SAMPLES = 240 };
#define FLUX_3D
#include "results.h"
#include "finish.h"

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

static int checkCubes(int pass, uint32_t *hash) {
	static uint32_t image[960 * 544], reference;
	glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, image);
	uint32_t h = 2166136261u;
	unsigned visible = 0;
	for (unsigned i = 0; i < 960 * 544; ++i) {
		visible += image[i] != image[0];
		h = (h ^ image[i]) * 16777619u;
	}
	if (!pass)
		reference = h;
	*hash = h;
	return visible > 10000 && reference == h;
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
	fprintf(log, "pass,mode,frame,submit_us,finish_us,reference_hash,gl_error\n");
	const int order[] = {0,1,2,3,3,2,1,0};
	for (int pass = 0; pass < 8; ++pass) {
		int mode = order[pass];
		GLenum type = mode & 1 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_BYTE;
		const void *indices = mode & 1 ? (const void *)wide : (const void *)narrow;
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mode < 2 ? 0 : buffers[mode - 1]);
		if (mode >= 2)
			indices = NULL;
		uint32_t hash = 0;
		for (int frame = -WARMUP; frame < SAMPLES; ++frame) {
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			uint32_t start = sceKernelGetProcessTimeLow();
			for (int row = 0; row < ROWS; ++row) {
				glLoadIdentity();
				glTranslatef(0, (row - 2.5f) * 1.15f, -8.f);
				glRotatef(1.5f * frame + 22.f * row, 1.f, 0, 0);
				glDrawElements(GL_TRIANGLES, INDICES, type, indices);
			}
			uint32_t submit = sceKernelGetProcessTimeLow();
			glFinish();
			uint32_t finish = sceKernelGetProcessTimeLow();
			if (frame == -10 && !checkCubes(pass, &hash)) {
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
				fprintf(log, "%d,%d,%d,%u,%u,%08x,0\n", pass, mode, frame,
				        (unsigned)(submit-start), (unsigned)(finish-start), (unsigned)hash);
			}
		}
		++completed;
		if (fflush(log) || ferror(log))
			return finishTest(log, "CSV WRITE FAILED", 7);
	}
	return finishTest(log, NULL, 0);
}
