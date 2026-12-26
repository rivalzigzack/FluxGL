// SPDX-License-Identifier: LGPL-3.0-or-later
#include "scene.h"

#include "results.h"

#include "finish.h"

int main(void) {
	vglInitExtended(0, 960, 544, 4 << 20, SCE_GXM_MULTISAMPLE_NONE);
	vglWaitVblankStart(GL_FALSE);
	glViewport(0, 0, 960, 544);
	glClearColor(0.035f, 0.05f, 0.12f, 1.f);
	sceIoMkdir("ux0:data", 0777);
	FILE *log = fopen(RESULT_CSV, "w");
	if (!log)
		return finishTest(NULL, "CANNOT OPEN CSV", 1);
	if (!setup(log)) {
		fprintf(log, "Setup failed\n");
		return finishTest(log, "SETUP FAILED", 2);
	}
	VglPreparedBatch *prepared = vglPrepareArrayBatch(GL_TRIANGLE_FAN, fan_first, count, STRIPS, 8192);
	VglPreparedBatch *snapshot = vglPrepareElementBatch(GL_TRIANGLES, element_counts,
		GL_UNSIGNED_SHORT, sparse_offsets, STRIPS, 8192);
	if (!prepared || vglPreparedBatchBytes(snapshot) != 6160) {
		vglDestroyPreparedBatch(&snapshot);
		vglDestroyPreparedBatch(&prepared);
		fprintf(log, "Cannot prepare benchmark indices\n");
		return finishTest(log, "INDEX PREPARATION FAILED", 3);
	}
	fprintf(log, "pass,mode,frame,submit_us,finish_us,merged_ranges,batches,fallbacks,sprites,skipped_programs,skipped_textures,index_bytes,skipped_streams,skipped_uniforms,gl_error,batch_hits,loop_hits\n");
	// Mode 23 repeats mode 5 with generated-index reuse disabled.
	for (int pass = 0; pass < MODE_COUNT * 2; ++pass) {
		int mode = pass < MODE_COUNT ? pass : 2 * MODE_COUNT - 1 - pass;
		int outlines = mode >= 19 && mode <= 21;
		uint32_t outline_reference = 0;
		vglSetIndexCache(mode != 23);
		vglSetBatching((mode >= 2 && mode <= 6 && mode != 4) || (mode >= 10 && mode != 16));
		vglSetElementCopyBudget(mode == 12 ? 8192 : 0);
		vglSetBindingCache(mode >= 1);
		vglSetStreamCache(mode == 8);
		vglSetUniformCache(mode == 15);
		// Dedicated fix-isolation modes override the generic profile matrix.
		if (mode == 18 || mode == 21) {
			// Plain draw path with every FluxGL optimization disabled.
			vglSetBatching(GL_FALSE);
			vglSetBindingCache(GL_FALSE);
			vglSetStreamCache(GL_FALSE);
			vglSetUniformCache(GL_FALSE);
		} else if (mode == 19 || mode == 20) {
			// Shared multi-draw setup with batching disabled.
			vglSetBatching(GL_FALSE);
		} else if (mode == 22) {
			// Every cache enabled to expose within-frame binding reuse.
			vglSetBatching(GL_FALSE);
			vglSetBindingCache(GL_TRUE);
			vglSetStreamCache(GL_TRUE);
			vglSetUniformCache(GL_TRUE);
		}
		for (int frame = -WARMUP; frame < SAMPLES; ++frame) {
			vglGetIndexCacheStats(NULL, GL_TRUE);
			vglGetSkippedStreams(GL_TRUE);
			vglGetSkippedUniforms(GL_TRUE);
			vglGetBatchStats(NULL, GL_TRUE);
			vglGetFluxStats(NULL, GL_TRUE);
			glClear(GL_COLOR_BUFFER_BIT);
			// Exercise a real value change, then restore white before the reference check.
			float green = frame == -12 ? 0.5f : 1.f;
			uint32_t start = sceKernelGetProcessTimeLow();
			if (outlines && frame == -11) {
				vglSetIndexCache(GL_FALSE);
				for (int i = 0; i < STRIPS; ++i)
					glDrawArrays(mode == 19 ? GL_LINE_STRIP : GL_LINE_LOOP, fan_first[i], count[i]);
				vglSetIndexCache(GL_TRUE);
			} else if (mode == 23) {
				glMultiDrawArrays(GL_TRIANGLE_FAN, fan_first, count, STRIPS);
			} else if (mode == 18 || mode == 22) {
				for (int i = 0; i < STRIPS; ++i)
					glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, element_offsets[i]);
			} else if (mode == 19) {
				glMultiDrawArrays(GL_LINE_STRIP, fan_first, count, STRIPS);
			} else if (mode == 20) {
				glMultiDrawArrays(GL_LINE_LOOP, fan_first, count, STRIPS);
			} else if (mode == 21) {
				for (int i = 0; i < STRIPS; ++i)
					glDrawArrays(GL_LINE_LOOP, fan_first[i], count[i]);
			} else if (mode >= 16) {
				glMultiDrawArrays(GL_QUADS, fan_first, count, STRIPS);
			} else if (mode >= 14) {
				for (int i = 0; i < STRIPS; ++i) {
					glUniform4f(tint_location, 1.f, green, 1.f, 1.f);
					glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, element_offsets[i]);
				}
			} else if (mode == 13) {
				vglDrawPreparedBatch(snapshot);
			} else if (mode >= 11) {
				glMultiDrawElements(GL_TRIANGLES, element_counts, GL_UNSIGNED_SHORT, sparse_offsets, STRIPS);
			} else if (mode >= 9) {
				glMultiDrawElements(GL_TRIANGLES, element_counts, GL_UNSIGNED_SHORT, element_offsets, STRIPS);
			} else if (mode >= 7) {
				for (int i = 0; i < STRIPS; ++i)
					glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT,
					               (const void *)(uintptr_t)(i * sizeof(elements[0])));
			} else if (mode == 6) {
				vglDrawPreparedBatch(prepared);
			} else if (mode == 5) {
				glMultiDrawArrays(GL_TRIANGLE_FAN, fan_first, count, STRIPS);
			} else if (mode == 4) {
				for (int i = 0; i < STRIPS; ++i)
					glDrawArrays(GL_TRIANGLE_FAN, fan_first[i], count[i]);
			} else if (mode == 3) {
				glMultiDrawArrays(GL_TRIANGLE_STRIP, first, count, STRIPS);
			} else {
				if (mode == 2)
					vglBeginArrayBatch();
				for (int i = 0; i < STRIPS; ++i)
					glDrawArrays(GL_TRIANGLE_STRIP, first[i], count[i]);
				if (mode == 2)
					vglEndArrayBatch();
			}
			uint32_t submit = sceKernelGetProcessTimeLow();
			glFinish();
			uint32_t finish = sceKernelGetProcessTimeLow();
			uint32_t skipped = vglGetSkippedStreams(GL_FALSE);
			uint32_t uniforms = vglGetSkippedUniforms(GL_FALSE);
			if ((mode == 14 || mode == 15) && frame == -12) {
				uint8_t pixel[4] = {0};
				glReadPixels(15, 17, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
				GLenum err = glGetError();
				if (err || pixel[1] < 100 || pixel[1] > 118) {
					fprintf(log, "Frame mismatch pass=%d tint_green=%u error=%u\n",
					        pass, (unsigned)pixel[1], (unsigned)err);
					vglDestroyPreparedBatch(&snapshot);
					vglDestroyPreparedBatch(&prepared);
					return finishTest(log, "TINT MISMATCH", 6);
				}
			}
			if (outlines && frame == -11)
				outline_reference = readFrameHash();
			if (frame == -10 && (outlines ? readFrameHash() != outline_reference : !checkFrame(pass, log))) {
				if (outlines)
					fprintf(log, "Frame mismatch pass=%d outlines\n", pass);
				vglDestroyPreparedBatch(&snapshot);
				vglDestroyPreparedBatch(&prepared);
				return finishTest(log, "FRAME MISMATCH", 5);
			}
			VglBatchStats stats;
			VglFluxStats flux;
			vglGetFluxStats(&flux, GL_FALSE);
			vglGetBatchStats(&stats, GL_FALSE);
			GLenum error = glGetError();
			vglSwapBuffers(GL_FALSE);
			if (frame >= 0) {
				VglIndexCacheStats cache;
				vglGetIndexCacheStats(&cache, GL_FALSE);
				times[mode][samples[mode]++] = finish - start;
				gl_errors += error != GL_NO_ERROR;
				fprintf(log, "%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n", pass, mode, frame,
					(unsigned)(submit-start), (unsigned)(finish-start), (unsigned)stats.source_draws,
					(unsigned)stats.batches, (unsigned)stats.fallbacks, (unsigned)flux.sprite_quads,
					(unsigned)flux.skipped_programs, (unsigned)flux.skipped_textures,
					(unsigned)stats.index_bytes, (unsigned)skipped, (unsigned)uniforms, (unsigned)error,
					(unsigned)cache.batch_hits, (unsigned)cache.loop_hits);
			}
		}
		completed++;
		if (fflush(log) || ferror(log)) {
			vglDestroyPreparedBatch(&snapshot);
			vglDestroyPreparedBatch(&prepared);
			return finishTest(log, "CSV WRITE FAILED", 7);
		}
	}
	GLboolean released = vglDestroyPreparedBatch(&snapshot);
	if (!vglDestroyPreparedBatch(&prepared) || !released)
		return finishTest(log, "BATCH RELEASE FAILED", 4);
	return finishTest(log, NULL, 0);
}
