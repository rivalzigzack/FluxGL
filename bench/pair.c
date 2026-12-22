// SPDX-License-Identifier: LGPL-3.0-or-later
#define PAIR_BENCH
#include "scene.h"

#ifdef UPSTREAM
#define DRIVER "vitaGL"
#define OUTPUT "ux0:data/vitagl-pair10.csv"
// Older VitaShaRK lacks this optional function. The benchmark never calls it.
__attribute__((weak)) void shark_set_shader_association_path(const char *path) { (void)path; }
#else
#define DRIVER "FluxGL"
#define OUTPUT "ux0:data/fluxgl-pair10.csv"
#endif

static void render(int mode) {
	if (mode < 2) {
		for (int i = 0; i < STRIPS; ++i) {
			glUniform4f(tint_location, 1.f, 1.f, 1.f, 1.f);
			glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, element_offsets[i]);
		}
	} else {
		glMultiDrawElements(GL_TRIANGLES, element_counts, GL_UNSIGNED_SHORT,
		                    mode == 2 ? element_offsets : sparse_offsets, STRIPS);
	}
}

int main(void) {
	FILE *log = fopen(OUTPUT, "w");
	if (!log)
		return 1;
	vglInitExtended(0, 960, 544, 4 << 20, SCE_GXM_MULTISAMPLE_NONE);
	vglWaitVblankStart(GL_FALSE);
	glViewport(0, 0, 960, 544);
	glClearColor(0.035f, 0.05f, 0.12f, 1.f);
	if (!setup(log)) {
		fprintf(log, "Setup failed\n");
		fclose(log);
		return 2;
	}
	fprintf(log, "driver,pass,mode,frame,submit_us,finish_us,rgba_hash,gl_error\n");
	const int modes[] = {0, 1, 2, 3, 3, 2, 1, 0};
	for (int p = 0; p < 8; ++p) {
		int mode = modes[p];
#ifndef UPSTREAM
		if (!vglApplyProfile((VglFluxProfile)mode)) {
			fprintf(log, "Profile unavailable: %d\n", mode);
			fclose(log);
			return 3;
		}
#endif
		for (int f = -WARMUP; f < SAMPLES; ++f) {
			glClear(GL_COLOR_BUFFER_BIT);
			uint32_t start = sceKernelGetProcessTimeLow();
			render(mode);
			uint32_t submitted = sceKernelGetProcessTimeLow();
			glFinish();
			uint32_t finished = sceKernelGetProcessTimeLow();
			if (f == -10 && !checkFrame(p, log)) {
				fclose(log);
				return 4;
			}
			GLenum err = glGetError();
			if (err) {
				fprintf(log, "GL error %u pass %d frame %d\n", (unsigned)err, p, f);
				fclose(log);
				return 5;
			}
			vglSwapBuffers(GL_FALSE);
			if (f >= 0)
				fprintf(log, DRIVER ",%d,%d,%d,%u,%u,%08x,0\n", p, mode, f,
				        (unsigned)(submitted-start), (unsigned)(finished-start), (unsigned)frame_hash);
		}
		fflush(log);
	}
	fclose(log);
	return 0;
}
