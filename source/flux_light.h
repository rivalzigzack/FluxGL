// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <math.h>

// glLight transforms positions at specification time. Resolve the homogeneous
// divide or unit direction here, once per edit rather than once per fragment.
static inline void flux_prepare_light(float *v) {
	if (v[3] != 0.0f) {
		if (v[3] == 1.0f) {
			return;
		}
		float scale = 1.0f / v[3];
		v[0] *= scale;
		v[1] *= scale;
		v[2] *= scale;
		v[3] = 1.0f;
	} else {
		float length2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
		if (length2 > 0.0f) {
			float scale = 1.0f / sqrtf(length2);
			v[0] *= scale;
			v[1] *= scale;
			v[2] *= scale;
		}
	}
}
