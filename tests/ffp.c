// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
typedef int GLboolean;
enum { GL_FALSE, GL_TRUE, FFP_ATTRIB_COLOR, FFP_ATTRIB_DIFFUSE, FFP_ATTRIB_NORMAL };
#define FFP_ATTRIB_IS_LIGHT(i) ((i)>=FFP_ATTRIB_COLOR && (i)<=FFP_ATTRIB_NORMAL)
#define FFP_ATTRIB_LIGHT_INDEX(i) ((i)-FFP_ATTRIB_COLOR)
static int ffp_vertex_attrib_vbo[5];
static struct { int stride; } lights[3], *ffp_lighting_streams;
#include "../source/flux_ffp.inc"
int main(void) {
	assert(fluxNeedsClientRange(0) && fluxNeedsClientRange(FFP_ATTRIB_COLOR));
	ffp_vertex_attrib_vbo[0] = 1;
	ffp_lighting_streams = lights;
	assert(!fluxNeedsClientRange(0) && !fluxNeedsClientRange(FFP_ATTRIB_DIFFUSE));
	lights[1].stride = lights[2].stride = 12;
	assert(fluxNeedsClientRange(FFP_ATTRIB_DIFFUSE));
	ffp_vertex_attrib_vbo[FFP_ATTRIB_COLOR] = 1;
	assert(!fluxNeedsClientRange(FFP_ATTRIB_DIFFUSE) && fluxNeedsClientRange(FFP_ATTRIB_NORMAL));
	ffp_vertex_attrib_vbo[FFP_ATTRIB_NORMAL] = 1;
	assert(!fluxNeedsClientRange(FFP_ATTRIB_NORMAL));
	puts("PASS: fixed-function constants, VBO colors and client normals");
}
