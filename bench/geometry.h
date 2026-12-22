// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <stdint.h>

enum { COLUMNS = 8, ROWS = 6, VERTS = COLUMNS * 24, INDICES = COLUMNS * 36 };
typedef struct { float pos[3], normal[3], uv[2]; } CubeVertex;
static CubeVertex mesh[VERTS];
static uint8_t narrow[INDICES];
static uint16_t wide[INDICES];

// Each face has its own UVs and hard normal. Both widths address the same row.
static void buildRow(void) {
	static const int order[] = {0, 1, 2, 0, 2, 3};
	for (int col = 0; col < COLUMNS; ++col) {
		for (int face = 0; face < 6; ++face) {
			int axis = face / 2, sign = (face & 1) ? -1 : 1;
			int first = col * 24 + face * 4;
			for (int k = 0; k < 4; ++k) {
				CubeVertex *v = mesh + first + k;
				float u = (k == 1 || k == 2), t = k >= 2;
				v->normal[axis] = sign;
				v->pos[axis] = sign * 0.39f;
				v->pos[(axis+1)%3] = sign * (2*u-1) * 0.39f;
				v->pos[(axis+2)%3] = (2*t-1) * 0.39f;
				v->pos[0] += (col - 3.5f) * 1.25f;
				v->uv[0] = u;
				v->uv[1] = t;
			}
			for (int k = 0; k < 6; ++k) {
				int i = col * 36 + face * 6 + k;
				narrow[i] = wide[i] = first + order[k];
			}
		}
	}
}
