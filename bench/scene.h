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
static uint32_t frame_hash;
static uint8_t rgba[544][960][4];
static uint32_t readFrameHash(void) {
	glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	uint32_t hash = 2166136261u;
	const uint8_t *p = (const uint8_t *)rgba;
	for (unsigned i = 0; i < sizeof(rgba); i++)
		hash = (hash ^ p[i]) * 16777619u;
	return hash;
}

static int checkFrame(int pass, FILE *log) {
	static uint32_t reference;
	uint32_t hash = readFrameHash();
	int bad = 0;
	for (int y = 0; y < 544; y += 34) {
		for (int x = 0; x < 960; x += 30) {
			const uint8_t *tile = rgba[y+17][x+15];
			const uint8_t *gap = rgba[y][x];
			if (tile[0] > 45 || tile[1] < 190 || tile[2] < 150 || gap[1] > 45)
				bad++;
		}
	}
	frame_hash = hash;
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
#ifdef PAIR_BENCH
	GLuint atlas = 0;
	glGenTextures(1, &atlas);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, atlas);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, tile);
#else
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
#endif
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
