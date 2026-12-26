// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <string.h>
enum { SAMPLES = 240 };
#include "../bench/results.h"

int main(void) {
	static uint32_t pixels[960 * 544 + 2];
	pixels[0] = pixels[960 * 544 + 1] = 123;
	formatResults("SETUP FAILED", 0);
	assert(strstr(timings[0], "-") && strstr(file_line, "unavailable"));
	assert(!strcmp(status_line, "SETUP FAILED"));
	resultsFrame(pixels + 1);
	for (int m = 0; m < MODE_COUNT; ++m) {
		samples[m] = PER_MODE;
		for (int j = 0; j < PER_MODE; ++j)
			times[m][j] = PER_MODE - j + m;
	}
	completed = MODE_COUNT * 2;
	formatResults(NULL, 1);
	assert(!strcmp(status_line, "TEST COMPLETE") && !strcmp(file_line, RESULT_CSV));
	assert(strstr(timings[0], "248") && strstr(timings[3], "258"));
	assert(strstr(progress_line, "48/48"));
	resultsFrame(pixels + 1);
	assert(pixels[0] == 123 && pixels[960 * 544 + 1] == 123);
	formatResults(NULL, 0);
	assert(strstr(status_line, "WRITE FAILED"));
	gl_errors = 1;
	formatResults(NULL, 1);
	assert(strstr(status_line, "GL ERRORS"));
	puts("PASS: screen bounds, rounded medians, progress, GL and CSV failures");
}
