// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
#define GL_POINTS 0
#define GL_LINES 1
#define GL_LINE_LOOP 2
#define GL_LINE_STRIP 3
#define GL_TRIANGLES 4
#define GL_TRIANGLE_STRIP 5
#include "../source/flux_batch.h"

static uint16_t indices[16385];

int main(void) {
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
	puts("PASS: 784 strip combinations, winding, edges, triangles and limits");
}
