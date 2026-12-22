// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "../source/utils/font_utils.h"
#include <stdlib.h>
#include <stdio.h>

#define RESULT_CSV "ux0:data/fluxgl103.csv"
enum { MODE_COUNT = 18, PER_MODE = 2 * SAMPLES };
static uint32_t times[MODE_COUNT][PER_MODE];
static unsigned samples[MODE_COUNT], completed, gl_errors;
static char status_line[48], file_line[48], progress_line[48], timings[4][48];

static int timeOrder(const void *a, const void *b) {
	uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
	return (x > y) - (x < y);
}

static unsigned medianUs(int mode) {
	uint32_t *v = times[mode];
	qsort(v, PER_MODE, sizeof(*v), timeOrder);
	return (unsigned)(((uint64_t)v[SAMPLES-1] + v[SAMPLES] + 1) / 2);
}

static void formatResults(const char *error, int saved) {
	static const int pairs[][2] = {{7,8}, {11,12}, {14,15}, {16,17}};
	static const char *names[] = {"Stream cache", "EBO gather", "Uniform cache", "Quad batching"};
	snprintf(status_line, sizeof(status_line), "%s", error ? error :
	         !saved ? "CSV WRITE FAILED" : gl_errors ? "CHECK GL ERRORS" : "TEST COMPLETE");
	snprintf(progress_line, sizeof(progress_line), "%u/36 passes    GL errors %u", completed, gl_errors);
	snprintf(file_line, sizeof(file_line), "%s", saved ? RESULT_CSV : "CSV unavailable or incomplete");
	for (int i = 0; i < 4; ++i) {
		int a = pairs[i][0], b = pairs[i][1];
		if (samples[a] == PER_MODE && samples[b] == PER_MODE)
			snprintf(timings[i], sizeof(timings[i]), "%-15s %6u   %6u", names[i], medianUs(a), medianUs(b));
		else
			snprintf(timings[i], sizeof(timings[i]), "%-15s      -        -", names[i]);
	}
}

// 960 pixels is already aligned to the 64-pixel display stride.
static void lettering(uint32_t *fb, int y, const char *s, uint32_t color) {
	for (int x = 56; *s && x + 18 <= 960; ++s, x += 18)
		for (int r = 0; r < 30; ++r) {
			uint8_t bits = fluxFontRow(*s, r / 3);
			for (int c = 0; c < 15; ++c)
				if (bits & (0x80 >> (c / 3)))
					fb[(y + r) * 960 + x + c] = color;
		}
}

static void resultsFrame(void *frame) {
	uint32_t *fb = frame;
	const uint32_t mint = 0xffb3d91a, white = 0xfff8f6f0;
	for (int i = 0; i < 960 * 544; ++i)
		fb[i] = 0xff1f0d09;
	lettering(fb, 24, "FluxGL 1.0.3", mint);
	lettering(fb, 68, status_line, white);
	lettering(fb, 106, progress_line, white);
	lettering(fb, 164, "Median us          OFF       ON", mint);
	for (int i = 0; i < 4; ++i)
		lettering(fb, 204 + 38 * i, timings[i], white);
	lettering(fb, 390, file_line, white);
	lettering(fb, 472, "Press X to exit", mint);
}
