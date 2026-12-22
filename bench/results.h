// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "../source/utils/font_utils.h"
#include <stdlib.h>
#include <stdio.h>

#ifdef FLUX_3D
#ifdef UPSTREAM
#define DRIVER "vitaGL"
#define RESULT_CSV "ux0:data/vitagl110-3d.csv"
#define RESULT_TITLE "B  /  vitaGL 0346b5f"
enum { MODE_COUNT = 6, PER_MODE = 2 * SAMPLES };
#else
#define DRIVER "FluxGL"
#define RESULT_CSV "ux0:data/fluxgl110-3d.csv"
#define RESULT_TITLE "A  /  FluxGL 1.1.0 RC1"
enum { MODE_COUNT = 8, PER_MODE = 2 * SAMPLES };
#endif
#define RESULT_COLUMNS "Median us           U8      U16"
#else
#define RESULT_CSV "ux0:data/fluxgl110.csv"
#define RESULT_TITLE "FluxGL 1.1.0 RC1"
#define RESULT_COLUMNS "Median us          OFF       ON"
enum { MODE_COUNT = 18, PER_MODE = 2 * SAMPLES };
#endif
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
#ifdef FLUX_3D
	static const int pairs[][2] = {{0,1},{2,3},{4,5}
#ifndef UPSTREAM
		,{6,7}
#endif
	};
	static const char *names[] = {"48 Client", "48 EBO", "192 EBO", "192 Prepared"};
#else
	static const int pairs[][2] = {{7,8}, {11,12}, {14,15}, {16,17}};
	static const char *names[] = {"Stream cache", "EBO gather", "Uniform cache", "Quad batching"};
#endif
	snprintf(status_line, sizeof(status_line), "%s", error ? error :
	         !saved ? "CSV WRITE FAILED" : gl_errors ? "CHECK GL ERRORS" : "TEST COMPLETE");
	snprintf(progress_line, sizeof(progress_line), "%u/%u passes    GL errors %u", completed, (unsigned)MODE_COUNT * 2, gl_errors);
	snprintf(file_line, sizeof(file_line), "%s", saved ? RESULT_CSV : "CSV unavailable or incomplete");
	for (unsigned i = 0; i < sizeof(pairs) / sizeof(*pairs); ++i) {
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
	lettering(fb, 24, RESULT_TITLE, mint);
	lettering(fb, 68, status_line, white);
	lettering(fb, 106, progress_line, white);
	lettering(fb, 164, RESULT_COLUMNS, mint);
	for (int i = 0; i < 4; ++i)
		lettering(fb, 204 + 38 * i, timings[i], white);
	lettering(fb, 390, file_line, white);
	lettering(fb, 472, "Press X to exit", mint);
}
