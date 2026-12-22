// SPDX-License-Identifier: LGPL-3.0-or-later
#include <vitasdk.h>
#include <vitaGL.h>
#include <stdio.h>

enum { STRIPS = 512, WARMUP = 60, SAMPLES = 240 };
static GLint tint_location;
static GLint first[STRIPS];
static GLsizei count[STRIPS];
static float vertices[2 * STRIPS][8];
static GLint fan_first[STRIPS];
static uint16_t elements[STRIPS][6];
static GLsizei element_counts[STRIPS];
static const GLvoid *element_offsets[STRIPS], *sparse_offsets[STRIPS];

// One untimed warmup frame per pass. Compare all pixels against pass zero.
static int checkFrame(int pass, FILE *log) {
	static uint8_t rgba[544][960][4];
	static uint32_t reference;
	glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	uint32_t hash = 2166136261u;
	const uint8_t *p = (const uint8_t *)rgba;
	for (unsigned i = 0; i < sizeof(rgba); i++)
		hash = (hash ^ p[i]) * 16777619u;
	int bad = 0;
	for (int y = 0; y < 544; y += 34) {
		for (int x = 0; x < 960; x += 30) {
			const uint8_t *tile = rgba[y+17][x+15];
			const uint8_t *gap = rgba[y][x];
			if (tile[0] > 45 || tile[1] < 190 || tile[2] < 150 || gap[1] > 45)
				bad++;
		}
	}
	if (!pass)
		reference = hash;
	GLenum err = glGetError();
	if (bad || hash != reference || err) {
		fprintf(log, "Frame mismatch pass=%d bad_tiles=%d hash=%08x expected=%08x error=%u\n",
		        pass, bad, (unsigned)hash, (unsigned)reference, (unsigned)err);
		return 0;
	}
	return 1;
}

static GLuint compile(GLenum type, const char *source, FILE *log) {
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);
	GLint ok = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char error[1024] = {0};
		glGetShaderInfoLog(shader, sizeof(error), NULL, error);
		fprintf(log, "Shader error: %s\n", error);
		return 0;
	}
	return shader;
}

static int setup(FILE *log) {
	GLuint vs = compile(GL_CG_VERTEX_SHADER_EXT,
		"float4 main(float2 pos) : POSITION { return float4(pos, 0.0, 1.0); }", log);
	GLuint fs = compile(GL_CG_FRAGMENT_SHADER_EXT,
		"float4 main(uniform sampler2D atlas, uniform float4 tint) : COLOR { return tint * tex2D(atlas, float2(0.5, 0.5)); }", log);
	if (!vs || !fs)
		return 0;
	GLuint program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glBindAttribLocation(program, 0, "pos");
	glLinkProgram(program);
	GLint linked = 0;
	glGetProgramiv(program, GL_LINK_STATUS, &linked);
	if (!linked) {
		fprintf(log, "Program link failed\n");
		return 0;
	}
	glUseProgram(program);
	tint_location = glGetUniformLocation(program, "tint");
	if (tint_location == -1 || !tint_location) {
		fprintf(log, "Missing tint uniform\n");
		return 0;
	}
	glUniform4f(tint_location, 1.f, 1.f, 1.f, 1.f);
	static uint8_t tile[8 * 8][4];
	for (int i = 0; i < 64; ++i) {
		tile[i][0] = 26;
		tile[i][1] = 217;
		tile[i][2] = 179;
		tile[i][3] = 255;
	}
	VglUpload upload = {1, 8, 8, tile};
	VglUploadResult result[2];
	if (!vglQueueRGBA8(&upload) || vglNextRGBA8Bytes() != sizeof(tile) ||
	    vglDrainRGBA8(sizeof(tile), result, 2) != 1 ||
	    result[0].ticket != 1 || !result[0].texture_id) {
		fprintf(log, "Texture upload failed\n");
		return 0;
	}
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, result[0].texture_id);
	glUniform1i(glGetUniformLocation(program, "atlas"), 0);
	for (int i = 0; i < STRIPS; ++i) {
		float x = (i % 32 + 0.1f) / 16.f - 1.f;
		float y = (i / 32 + 0.1f) / 8.f - 1.f;
		for (int j = 0; j < 4; ++j) {
			vertices[i][2*j] = x + (j & 1) * 0.05f;
			vertices[i][2*j+1] = y + (j >> 1) * 0.10f;
		}
		// Reorder strip corners to walk the boundary of the same rectangle.
		for (int j = 0; j < 8; ++j)
			vertices[STRIPS+i][j] = vertices[i][j < 4 ? j : (j ^ 2)];
		fan_first[i] = (STRIPS+i) * 4;
		first[i] = i * 4;
		count[i] = 4;
		element_counts[i] = 6;
		sparse_offsets[i] = (const void *)(uintptr_t)((STRIPS - 1 - i) * sizeof(elements[0]));
		element_offsets[i] = (const void *)(uintptr_t)(i * sizeof(elements[0]));
		const int order[] = {0, 1, 2, 2, 1, 3};
		for (int j = 0; j < 6; ++j)
			elements[i][j] = first[i] + order[j];
	}
	GLuint vbo;
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
	glEnableVertexAttribArray(0);
	GLuint ebo;
	glGenBuffers(1, &ebo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(elements), elements, GL_STATIC_DRAW);
	return glGetError() == GL_NO_ERROR;
}

int main(void) {
	FILE *log = fopen("ux0:data/fluxgl09.csv", "w");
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
	VglPreparedBatch *prepared = vglPrepareArrayBatch(GL_TRIANGLE_FAN, fan_first, count, STRIPS, 8192);
	VglPreparedBatch *snapshot = vglPrepareElementBatch(GL_TRIANGLES, element_counts,
		GL_UNSIGNED_SHORT, sparse_offsets, STRIPS, 8192);
	if (!prepared || vglPreparedBatchBytes(snapshot) != 6160) {
		vglDestroyPreparedBatch(&snapshot);
		vglDestroyPreparedBatch(&prepared);
		fprintf(log, "Cannot prepare benchmark indices\n");
		fclose(log);
		return 3;
	}
	fprintf(log, "pass,mode,frame,submit_us,finish_us,merged_ranges,batches,fallbacks,sprites,skipped_programs,skipped_textures,index_bytes,skipped_streams,skipped_uniforms,gl_error\n");
	// Mirrored passes: individual draws, cache only, automatic run, explicit multi-draw.
	const int modes[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
	for (int pass = 0; pass < (int)(sizeof(modes) / sizeof(modes[0])); ++pass) {
		int mode = modes[pass];
		vglSetBatching((mode >= 2 && mode <= 6 && mode != 4) || mode >= 10);
		vglSetElementCopyBudget(mode == 12 ? 8192 : 0);
		vglSetBindingCache(mode >= 1);
		vglSetStreamCache(mode == 8);
		vglSetUniformCache(mode == 15);
		for (int frame = -WARMUP; frame < SAMPLES; ++frame) {
			vglGetSkippedStreams(GL_TRUE);
			vglGetSkippedUniforms(GL_TRUE);
			vglGetBatchStats(NULL, GL_TRUE);
			vglGetFluxStats(NULL, GL_TRUE);
			glClear(GL_COLOR_BUFFER_BIT);
			// Exercise a real value change, then restore white before the reference check.
			float green = frame == -12 ? 0.5f : 1.f;
			uint32_t start = sceKernelGetProcessTimeLow();
			if (mode >= 14) {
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
			if (mode >= 14 && frame == -12) {
				uint8_t pixel[4] = {0};
				glReadPixels(15, 17, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
				GLenum err = glGetError();
				if (err || pixel[1] < 100 || pixel[1] > 118) {
					fprintf(log, "Frame mismatch pass=%d tint_green=%u error=%u\n",
					        pass, (unsigned)pixel[1], (unsigned)err);
					vglDestroyPreparedBatch(&snapshot);
					vglDestroyPreparedBatch(&prepared);
					fclose(log);
					return 6;
				}
			}
			if (frame == -10 && !checkFrame(pass, log)) {
				vglDestroyPreparedBatch(&snapshot);
				vglDestroyPreparedBatch(&prepared);
				fclose(log);
				return 5;
			}
			VglBatchStats stats;
			VglFluxStats flux;
			vglGetFluxStats(&flux, GL_FALSE);
			vglGetBatchStats(&stats, GL_FALSE);
			GLenum error = glGetError();
			vglSwapBuffers(GL_FALSE);
			if (frame >= 0)
				fprintf(log, "%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n", pass, mode, frame,
					(unsigned)(submit-start), (unsigned)(finish-start), (unsigned)stats.source_draws,
					(unsigned)stats.batches, (unsigned)stats.fallbacks, (unsigned)flux.sprite_quads,
					(unsigned)flux.skipped_programs, (unsigned)flux.skipped_textures,
					(unsigned)stats.index_bytes, (unsigned)skipped, (unsigned)uniforms, (unsigned)error);
		}
		fflush(log);
	}
	fclose(log);
	GLboolean released = vglDestroyPreparedBatch(&snapshot);
	return vglDestroyPreparedBatch(&prepared) && released ? 0 : 4;
}
