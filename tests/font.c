// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "../source/utils/font_utils.h"

int main(void) {
	for (int c = 32; c <= 126; ++c) {
		unsigned ink = 0;
		for (unsigned r = 0; r < FONT_HEIGHT; ++r) {
			uint8_t row = fluxFontRow(c, r);
			assert(!(row & 7));
			assert((r && r < FONT_HEIGHT-1) || !row);
			ink |= row;
			assert(fluxFontRow(INT_MIN, r) == fluxFontRow('?', r));
			assert(fluxFontRow(255, r) == fluxFontRow('?', r));
		}
		assert((ink != 0) == (c != ' '));
		for (int other = 32; other < c; ++other)
			assert(memcmp(flux_glyphs[c-32], flux_glyphs[other-32], 8));
	}
	assert(!fluxFontRow('X', UINT_MAX));
	puts("PASS: 95 distinct printable characters, margins and byte fallback");
}
