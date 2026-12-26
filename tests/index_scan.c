// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../source/flux_max_index.h"
#include "../source/flux_light.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
	uint16_t narrow[513];
	uint32_t wide[513];
	for (int i = 0; i < 513; i++) {
		narrow[i] = (uint16_t)(i * 499);
		wide[i] = i * 2718534421u;
	}
	uint32_t a = 0, b = 0;
	for (int i = 0; i < 513; i++) {
		if (narrow[i] > a) a = narrow[i];
		if (wide[i] > b) b = wide[i];
		assert(flux_max_index(narrow, i + 1, 0) == a);
		assert(flux_max_index(wide, i + 1, 1) == b);
	}
	float point[] = {6, 8, 0, -2}, dir[] = {3, 0, 4, 0}, zero[4] = {0};
	flux_prepare_light(point);
	flux_prepare_light(dir);
	flux_prepare_light(zero);
	assert(point[0] == -3 && point[1] == -4 && point[3] == 1);
	assert(fabsf(dir[0] - 0.6f) < 1e-6f && fabsf(dir[2] - 0.8f) < 1e-6f && !dir[3]);
	assert(!zero[0] && !zero[1] && !zero[2]);
	puts("PASS: index scans and fixed-function light vectors");
}
