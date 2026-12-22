// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <string.h>
#include "../bench/geometry.h"
#define FLUX_3D
enum { SAMPLES = 240 };
#include "../bench/results.h"
int main(void) {
	buildRow();
	for (int i = 0; i < INDICES; ++i)
		assert(narrow[i] == wide[i] && wide[i] < VERTS);
	for (int i = 0; i < INDICES; i += 3) {
		CubeVertex *a = &mesh[wide[i]], *b = &mesh[wide[i+1]], *c = &mesh[wide[i+2]];
		float area = 0;
		for (int k = 0; k < 3; ++k) {
			int u = (k+1)%3, v = (k+2)%3;
			area += a->normal[k] * ((b->pos[u]-a->pos[u])*(c->pos[v]-a->pos[v])
			                     - (b->pos[v]-a->pos[v])*(c->pos[u]-a->pos[u]));
		}
		assert(area > 0.608f && area < 0.609f);
	}
	for (int m = 0; m < MODE_COUNT; ++m) {
		samples[m] = PER_MODE;
		for (int i = 0; i < PER_MODE; ++i)
			times[m][i] = 100 + 5*m;
	}
	completed = MODE_COUNT * 2;
	formatResults(NULL, 1);
	assert(strstr(timings[1],"115") && strstr(timings[2],"125"));
#ifdef UPSTREAM
	assert(strstr(progress_line,"12/12") && !timings[3][0]);
#else
	assert(strstr(progress_line,"16/16") && strstr(timings[3],"135"));
#endif
	assert(strstr(file_line, "110-3d.csv"));
	static uint32_t fb[960*544];
	resultsFrame(fb);
	puts("PASS: winding, outward normals, identical U8/U16 indices and 3D summary");
}
