// SPDX-License-Identifier: LGPL-3.0-or-later
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

enum { FRAME_PURGE_SLOTS = 2 };
static int frame_purge_idx;
static unsigned retired[2];
static void vgl_free(void *ptr) {
	int *id = ptr;
	retired[*id]++;
	free(id);
}
#include "../source/flux_purge.inc"

int main(void) {
	for (int i = 0; i < 257; i++) {
		frame_purge_idx = i & 1;
		int *id = malloc(sizeof(*id));
		*id = frame_purge_idx;
		flux_defer_overflow(id);
	}
	assert(!retired[0] && !retired[1]);
	flux_collect_overflow(1);
	assert(!retired[0] && retired[1] == 128);
	flux_collect_overflow(0);
	flux_collect_overflow(1);
	assert(retired[0] == 129 && retired[1] == 128);
	puts("PASS: 257 overflow entries, independent frame retirement");
}
