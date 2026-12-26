// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <stdint.h>
#if defined(__ARM_NEON) && !defined(FLUX_SCALAR_INDICES)
#include <arm_neon.h>
#endif

// Only client arrays need this scan. Never read beyond the final index.
static inline uint32_t flux_max_index(const void *indices, int32_t count, int wide) {
	uint32_t highest = 0;
	if (wide) {
		const uint32_t *src = indices;
#if defined(__ARM_NEON) && !defined(FLUX_SCALAR_INDICES)
		if (count >= 8) {
			uint32x4_t a = vdupq_n_u32(0), b = a;
			do {
				a = vmaxq_u32(a, vld1q_u32(src));
				b = vmaxq_u32(b, vld1q_u32(src + 4));
				src += 8;
				count -= 8;
			} while (count >= 8);
			a = vmaxq_u32(a, b);
			uint32x2_t pair = vmax_u32(vget_low_u32(a), vget_high_u32(a));
			highest = vget_lane_u32(vpmax_u32(pair, pair), 0);
		}
#endif
		for (int32_t i = 0; i < count; i++) {
			if (src[i] > highest) {
				highest = src[i];
			}
		}
	} else {
		const uint16_t *src = indices;
#if defined(__ARM_NEON) && !defined(FLUX_SCALAR_INDICES)
		if (count >= 16) {
			uint16x8_t a = vdupq_n_u16(0), b = a;
			do {
				a = vmaxq_u16(a, vld1q_u16(src));
				b = vmaxq_u16(b, vld1q_u16(src + 8));
				src += 16;
				count -= 16;
			} while (count >= 16);
			a = vmaxq_u16(a, b);
			uint16x4_t pair = vmax_u16(vget_low_u16(a), vget_high_u16(a));
			pair = vpmax_u16(pair, pair);
			highest = vget_lane_u16(vpmax_u16(pair, pair), 0);
		}
#endif
		for (int32_t i = 0; i < count; i++) {
			if (src[i] > highest) {
				highest = src[i];
			}
		}
	}
	return highest;
}
