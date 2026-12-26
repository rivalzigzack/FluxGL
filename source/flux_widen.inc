// SPDX-License-Identifier: LGPL-3.0-or-later
static inline __attribute__((always_inline)) void flux_expand_u8_indices(uint16_t *restrict dst, const uint8_t *restrict src, int32_t count) {
	for (int32_t i = 0; i < count; i++) {
		dst[i] = src[i];
	}
}
