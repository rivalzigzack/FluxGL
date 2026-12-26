// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <stdint.h>

// Valid primitive widths are 1, 2, 3 and 4. Constant divisors avoid
// calling the ARM software division helpers for every draw.
static inline int32_t flux_trailing_vertices(uint32_t count, unsigned width) {
	return width == 3 ? count % 3u : count & (width - 1u);
}
