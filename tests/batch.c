// SPDX-License-Identifier: LGPL-3.0-or-later
#define GL_QUADS 0x0007
#include <assert.h>
#include <stdio.h>
#define GL_POINTS 0
#define GL_LINES 1
#define GL_LINE_LOOP 2
#define GL_LINE_STRIP 3
#define GL_TRIANGLES 4
#define GL_TRIANGLE_STRIP 5
#define GL_TRIANGLE_FAN 6
#include "../source/flux_batch.h"

static uint16_t indices[16385];

typedef int32_t GLint, GLsizei;
typedef uint32_t GLenum;
enum { GL_INVALID_VALUE = 1, MAX_IDX_NUMBER = 49152 };
static int error, calls, offsets[4], lengths[4];
#define SET_GL_ERROR(e) error = e; return;
static void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
	assert(mode <= GL_QUADS && calls < 4);
	offsets[calls] = first;
	lengths[calls++] = count;
}
#include "../source/flux_ranges.inc"

static void testQuads(void) {
	int32_t starts[512], sizes[512];
	for (int i = 0; i < 512; ++i) {
		starts[i] = 2048 + i * 4;
		sizes[i] = 4;
	}
	assert(fluxContiguousCount(GL_QUADS, starts, sizes, 512, MAX_IDX_NUMBER) == 2048);

	int32_t f[] = {65532, 1, 50, 71}, c[] = {4, 8, 4, 4};
	const int order[] = {0, 1, 3, 1, 2, 3};
	assert(fluxOutputMode(GL_QUADS) == GL_TRIANGLES);
	assert(fluxIndexCount(GL_QUADS, f, c, 4) == 30);
	indices[30] = 1234;
	fluxWriteIndices(indices, GL_QUADS, f, c, 4);
	int k = 0;
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < c[i]; j += 4)
			for (int t = 0; t < 6; ++t)
				assert(indices[k++] == f[i] + j + order[t]);
	assert(k == 30 && indices[k] == 1234);
	c[1] = 7;
	assert(!fluxIndexCount(GL_QUADS, f, c, 4));
	c[2] = 0;
	fluxDrawSeparateRanges(GL_QUADS, f, c, 4);
	assert(!error && calls == 3 && offsets[1] == 1 && lengths[1] == 4 && offsets[2] == 71);
	f[0] = 0;
	f[1] = 4;
	c[1] = 32764;
	assert(fluxContiguousCount(GL_QUADS, f, c, 2, MAX_IDX_NUMBER) == 32768);
	c[1] += 4;
	assert(!fluxContiguousCount(GL_QUADS, f, c, 2, MAX_IDX_NUMBER));
	c[1] += 4;
	calls = 0;
	fluxDrawSeparateRanges(GL_QUADS, f, c, 2);
	assert(error == GL_INVALID_VALUE && !calls);
	error = 0;
	c[1] = 7;
	c[3] = 1;
	for (int mode = GL_LINE_LOOP; mode <= GL_LINE_STRIP; ++mode) {
		calls = 0;
		fluxDrawSeparateRanges(mode, f, c, 4);
		assert(!error && calls == 2 && lengths[0] == 4 && lengths[1] == 7);
	}
	puts("PASS: quad winding, 16-bit boundary, static capacity and separate loop lengths");
}

static void testRanges(void) {
	int32_t f[] = {65533, 12, 0}, c[] = {3, 4, 5};
	assert(fluxOutputMode(GL_TRIANGLE_FAN) == GL_TRIANGLES);
	assert(fluxOutputMode(GL_POINTS) == GL_POINTS);
	assert(fluxOutputMode(GL_LINES) == GL_LINES);
	for (int n = 3; n <= 256; ++n) {
		c[1] = n;
		unsigned total = fluxIndexCount(GL_TRIANGLE_FAN, f, c, 3);
		assert(total == 3u * (n + 2));
		indices[total] = 123;
		fluxWriteIndices(indices, GL_TRIANGLE_FAN, f, c, 3);
		unsigned k = 0;
		for (int i = 0; i < 3; ++i)
			for (int j = 2; j < c[i]; ++j) {
				assert(indices[k++] == f[i]);
				assert(indices[k++] == f[i]+j-1);
				assert(indices[k++] == f[i]+j);
			}
		assert(k == total && indices[k] == 123);
	}
	c[1] = 5462;
	assert(fluxIndexCount(GL_TRIANGLE_FAN, f, c, 2) == 16383);
	c[1]++;
	assert(!fluxIndexCount(GL_TRIANGLE_FAN, f, c, 2));
	c[1] = 2;
	assert(!fluxIndexCount(GL_TRIANGLE_FAN, f, c, 2));
	assert(!fluxIndexCount(GL_LINES, f, c, 2));
	c[0] = 2;
	assert(fluxIndexCount(GL_LINES, f, c, 2) == 4);
	fluxWriteIndices(indices, GL_LINES, f, c, 2);
	assert(indices[0] == 65533 && indices[1] == 65534 && indices[2] == 12 && indices[3] == 13);
	f[0] = 65535;
	c[0] = 1;
	assert(fluxIndexCount(GL_POINTS, f, c, 2) == 3);
	fluxWriteIndices(indices, GL_POINTS, f, c, 2);
	assert(indices[0] == 65535 && indices[1] == 12 && indices[2] == 13);
	assert(!fluxSpriteRange(GL_TRIANGLE_STRIP, NULL, NULL, 2));
}

int main(void) {
	testQuads();
	testRanges();
	uint16_t sprites[6 * FLUX_SPRITES];
	fluxBuildSprites(sprites);
	for (int i = 0; i < FLUX_SPRITES; ++i) {
		const int order[] = {0, 1, 2, 2, 1, 3};
		for (int j = 0; j < 6; ++j)
			assert(sprites[6*i+j] == 4*i + order[j]);
	}
	int32_t positions[] = {4, 8, 12};
	int32_t sizes[] = {4, 4, 4};
	assert(fluxSpriteRange(GL_TRIANGLE_STRIP, positions, sizes, 3));
	assert(!fluxSpriteRange(GL_TRIANGLES, positions, sizes, 3));
	positions[2]++;
	assert(!fluxSpriteRange(GL_TRIANGLE_STRIP, positions, sizes, 3));
	positions[0] = 4 * (FLUX_SPRITES - 1);
	assert(!fluxSpriteRange(GL_TRIANGLE_STRIP, positions, sizes, 3));
	int32_t starts[] = {7, 13, 19};
	int32_t lengths[] = {6, 6, 3};
	assert(fluxContiguousCount(GL_TRIANGLES, starts, lengths, 3, 15) == 15);
	assert(!fluxContiguousCount(GL_TRIANGLES, starts, lengths, 3, 14));
	assert(!fluxContiguousCount(GL_LINES, starts, lengths, 3, 15));
	assert(fluxContiguousCount(GL_LINES, starts, lengths, 2, 15) == 12);
	assert(!fluxContiguousCount(GL_TRIANGLE_STRIP, starts, lengths, 2, 15));
	starts[2]++;
	assert(!fluxContiguousCount(GL_POINTS, starts, lengths, 3, 15));
	starts[0] = INT32_MAX;
	assert(!fluxContiguousCount(GL_POINTS, starts, lengths, 3, 15));
	int32_t first[] = {7, 42, 0, 65532};
	int32_t count[] = {3, 5, 6, 4};
	for (int a = 3; a <= 30; ++a) {
		for (int b = 3; b <= 30; ++b) {
			count[0] = a;
			count[1] = b;
			uint32_t n = fluxIndexCount(GL_TRIANGLE_STRIP, first, count, 4);
			assert(n > 0);
			indices[n] = 1234;
			fluxWriteIndices(indices, GL_TRIANGLE_STRIP, first, count, 4);
			assert(indices[n] == 1234);
			int strip = 0, offset = 0;
			for (uint32_t j = 0; j + 2 < n; ++j) {
				uint16_t x = indices[j], y = indices[j+1], z = indices[j+2];
				if (x == y || y == z || x == z)
					continue;
				assert(strip < 4 && (j & 1) == (offset & 1));
				assert(x == first[strip]+offset && y == x+1 && z == y+1);
				if (++offset == count[strip]-2) {
					++strip;
					offset = 0;
				}
			}
			assert(strip == 4);
		}
	}
	for (int mode = GL_LINE_LOOP; mode <= GL_TRIANGLES; ++mode) {
		uint32_t n = fluxIndexCount(mode, first, count, 3);
		fluxWriteIndices(indices, mode, first, count, 3);
		uint32_t k = 0;
		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < count[i] - (mode == GL_LINE_STRIP); ++j) {
				assert(indices[k++] == first[i]+j);
				if (mode != GL_TRIANGLES)
					assert(indices[k++] == first[i]+(j+1)%count[i]);
			}
		}
		assert(k == n);
	}
	assert(!fluxIndexCount(GL_TRIANGLES, first, count, 4));
	count[3] = 5;
	assert(!fluxIndexCount(GL_TRIANGLE_STRIP, first, count, 4));
	count[0] = 8192;
	assert(!fluxIndexCount(GL_LINE_LOOP, first, count, 2));
	count[0] = 8162;
	assert(fluxIndexCount(GL_LINE_LOOP, first, count, 2) == 16384);
	first[0] = -1;
	assert(!fluxIndexCount(GL_LINE_STRIP, first, count, 2));
	assert(!fluxIndexCount(GL_TRIANGLES, NULL, NULL, 0));
	puts("PASS: 784 strip combinations, 254 fan cases, points, lines, winding and limits");
}
