// SPDX-License-Identifier: LGPL-3.0-or-later
#include <vitasdk.h>
#include <vitaGL.h>
#include <stdio.h>

enum { STRIPS = 512, WARMUP = 60, SAMPLES = 240 };
static GLint first[STRIPS];
static GLsizei count[STRIPS];
static float vertices[2 * STRIPS][8];
static GLint fan_first[STRIPS];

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
		"float4 main(uniform sampler2D atlas) : COLOR { return tex2D(atlas, float2(0.5, 0.5)); }", log);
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
	}
	GLuint vbo;
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
	glEnableVertexAttribArray(0);
	return glGetError() == GL_NO_ERROR;
}

int main(void) {
	FILE *log = fopen("ux0:data/fluxgl04.csv", "w");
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
	if (!prepared) {
		fprintf(log, "Cannot prepare fan indices\\n");
		fclose(log);
		return 3;
	}
	fprintf(log, "pass,mode,frame,submit_us,finish_us,merged_ranges,batches,fallbacks,sprites,skipped_programs,skipped_textures,index_bytes,gl_error\n");
	// Mirrored passes: individual draws, cache only, automatic run, explicit multi-draw.
	const int modes[] = {0, 1, 2, 3, 4, 5, 6, 6, 5, 4, 3, 2, 1, 0};
	for (int pass = 0; pass < 14; ++pass) {
		int mode = modes[pass];
		vglSetBatching(mode >= 2 && mode != 4);
		vglSetBindingCache(mode >= 1);
		for (int frame = -WARMUP; frame < SAMPLES; ++frame) {
			vglGetBatchStats(NULL, GL_TRUE);
			vglGetFluxStats(NULL, GL_TRUE);
			glClear(GL_COLOR_BUFFER_BIT);
			uint32_t start = sceKernelGetProcessTimeLow();
			if (mode == 6) {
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
			VglBatchStats stats;
			VglFluxStats flux;
			vglGetFluxStats(&flux, GL_FALSE);
			vglGetBatchStats(&stats, GL_FALSE);
			GLenum error = glGetError();
			vglSwapBuffers(GL_FALSE);
			if (frame >= 0)
				fprintf(log, "%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n", pass, mode, frame,
					(unsigned)(submit-start), (unsigned)(finish-start), (unsigned)stats.source_draws,
					(unsigned)stats.batches, (unsigned)stats.fallbacks, (unsigned)flux.sprite_quads,
					(unsigned)flux.skipped_programs, (unsigned)flux.skipped_textures,
					(unsigned)stats.index_bytes, (unsigned)error);
		}
		fflush(log);
	}
	fclose(log);
	return vglDestroyPreparedBatch(&prepared) ? 0 : 4;
}
