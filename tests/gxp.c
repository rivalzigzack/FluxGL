// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef int SceUID, SceGxmProgramType;
typedef int64_t SceOff;
typedef struct { uint32_t size; int stage, status; } SceGxmProgram;
static SceGxmProgram header = {256, 1, 0};
static int file_length = 256, short_io, closed, removed, fail;
#define sceIoOpen(path, flags, mode) ((void)(path), fail ? -1 : 1)
#define SCE_SEEK_END 1
#define SCE_SEEK_SET 0
#define sceIoLseek(f, offset, whence) ((whence) ? file_length : 0)
#define sceIoRead(f, p, n) (*(p) = header, (int)(n) - short_io)
#define sceIoWrite(f, p, n) ((void)(p), (int)(n) - short_io)
#define sceIoClose(f) (++closed)
#define sceIoRemove(path) (++removed)
#define vglMalloc malloc
#define vglFree free
#define sceGxmProgramGetSize(p) ((p)->size)
#define sceGxmProgramGetType(p) ((p)->stage)
#define sceGxmProgramCheck(p) ((p)->status)
#include "../source/flux_gxp.inc"

int main(void) {
	SceGxmProgram *p = flux_load_gxp("valid", 1);
	assert(p && closed == 1);
	free(p);
	assert(!flux_load_gxp("stage", 0));
	header.status = -1;
	assert(!flux_load_gxp("invalid", 1));
	header.status = 0;
	short_io = 1;
	assert(!flux_load_gxp("short", 1));
	flux_save_gxp("short", &header, 256);
	assert(removed == 1);
	short_io = 0;
	file_length = -1;
	assert(!flux_load_gxp("seek", 1));
	file_length = 129;
	assert(!flux_load_gxp("size", 1));
	file_length = 2000000;
	assert(!flux_load_gxp("large", 1));
	fail = 1;
	flux_save_gxp("closed", &header, 256);
	assert(!flux_load_gxp("missing", 1) && closed == 8);
	puts("PASS: GXP size, stage, seek, short I/O, invalid program and open failures");
}
