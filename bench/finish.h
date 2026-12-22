// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
static int finishTest(FILE *log, const char *error, int code) {
	int saved = 0;
	if (log) {
		int failed = ferror(log);
		saved = fclose(log) == 0 && !failed;
	}
	formatResults(error, saved);
	sceGxmDisplayQueueFinish();
	vglSetDisplayCallback(resultsFrame);
	glClear(GL_COLOR_BUFFER_BIT);
	vglSwapBuffers(GL_FALSE);
	sceGxmDisplayQueueFinish();
	SceCtrlData pad = {0};
	int released = 0;
	for (;;) {
		if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0) {
			if (!(pad.buttons & SCE_CTRL_CROSS))
				released = 1;
			else if (released)
				break;
		}
		sceKernelDelayThread(20000);
	}
	return code ? code : saved && !gl_errors ? 0 : 7;
}
