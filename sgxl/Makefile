# SPDX-License-Identifier: LGPL-3.0-or-later
SGXL_INCLUDE ?= ../../sgxl/sgxl/include
libflux_sgxl.a: flux_sgxl.c flux_sgxl.h ../source/flux_batch.h ../source/flux_indices.h
	arm-vita-eabi-gcc -std=c11 -O3 -Wall -Wextra -Werror -I"$(SGXL_INCLUDE)" -c flux_sgxl.c -o flux_sgxl.o
	arm-vita-eabi-gcc-ar rcs $@ flux_sgxl.o
