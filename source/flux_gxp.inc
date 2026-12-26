// SPDX-License-Identifier: LGPL-3.0-or-later
// Treat incomplete on-disk programs as misses before patcher registration.
static SceGxmProgram *flux_load_gxp(const char *path, SceGxmProgramType stage) {
	SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0777);
	if (fd < 0) {
		return NULL;
	}
	SceOff length = sceIoLseek(fd, 0, SCE_SEEK_END);
	SceGxmProgram *program = NULL;
	if (length >= 128 && length <= 1024 * 1024 && sceIoLseek(fd, 0, SCE_SEEK_SET) == 0) {
		uint32_t size = (uint32_t)length;
		program = vglMalloc(size);
		if (program && (sceIoRead(fd, program, size) != (int)size ||
		                sceGxmProgramGetSize(program) != size ||
		                sceGxmProgramCheck(program) != 0 ||
		                sceGxmProgramGetType(program) != stage)) {
			vglFree(program);
			program = NULL;
		}
	}
	sceIoClose(fd);
	return program;
}

static void flux_save_gxp(const char *path, const SceGxmProgram *program, uint32_t size) {
	SceUID fd = sceIoOpen(path, SCE_O_WRONLY | SCE_O_TRUNC | SCE_O_CREAT, 0777);
	if (fd >= 0) {
		int written = sceIoWrite(fd, program, size);
		sceIoClose(fd);
		if (written != (int)size) {
			sceIoRemove(path);
		}
	}
}
