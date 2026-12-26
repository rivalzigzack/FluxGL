// SPDX-License-Identifier: LGPL-3.0-or-later
#include <assert.h>
#include <stdio.h>
typedef int GLboolean;
enum { GL_FALSE, GL_TRUE, FFP_ATTRIB_COLOR, FFP_ATTRIB_DIFFUSE, FFP_ATTRIB_NORMAL };
#define FFP_ATTRIB_IS_LIGHT(i) ((i)>=FFP_ATTRIB_COLOR && (i)<=FFP_ATTRIB_NORMAL)
#define FFP_ATTRIB_LIGHT_INDEX(i) ((i)-FFP_ATTRIB_COLOR)
static int ffp_vertex_attrib_vbo[5];
static struct { int stride; } lights[3], *ffp_lighting_streams;
#define HAVE_UNPURE_TEXCOORDS
#define HAVE_HIGH_FFP_TEXUNITS
enum { FFP_ATTRIB_TEX0 = 1, FFP_ATTRIB_TEX1 = 7, FFP_ATTRIB_TEX2 = 8 };
static const int texcoords[] = {FFP_ATTRIB_TEX0, FFP_ATTRIB_TEX1, FFP_ATTRIB_TEX2};
#define FFP_ATTRIB_TEX(i) texcoords[i]
static int base_texture_id;
#include "../source/flux_ffp.inc"
int main(void) {
	assert(ffp_stream_attribute(FFP_ATTRIB_TEX0) == FFP_ATTRIB_TEX0);
	base_texture_id = 1;
	assert(ffp_stream_attribute(FFP_ATTRIB_TEX0) == FFP_ATTRIB_TEX1);
	assert(ffp_stream_attribute(FFP_ATTRIB_TEX1) == FFP_ATTRIB_TEX2);
	assert(ffp_stream_attribute(FFP_ATTRIB_NORMAL) == FFP_ATTRIB_NORMAL);
	base_texture_id = 2;
	assert(ffp_stream_attribute(FFP_ATTRIB_TEX0) == FFP_ATTRIB_TEX2);
	assert(ffp_stream_attribute(FFP_ATTRIB_TEX2) == FFP_ATTRIB_TEX2);
	assert(flux_needs_client_range(0) && flux_needs_client_range(FFP_ATTRIB_COLOR));
	ffp_vertex_attrib_vbo[0] = 1;
	ffp_lighting_streams = lights;
	assert(!flux_needs_client_range(0) && !flux_needs_client_range(FFP_ATTRIB_DIFFUSE));
	lights[1].stride = lights[2].stride = 12;
	assert(flux_needs_client_range(FFP_ATTRIB_DIFFUSE));
	ffp_vertex_attrib_vbo[FFP_ATTRIB_COLOR] = 1;
	assert(!flux_needs_client_range(FFP_ATTRIB_DIFFUSE) && flux_needs_client_range(FFP_ATTRIB_NORMAL));
	ffp_vertex_attrib_vbo[FFP_ATTRIB_NORMAL] = 1;
	assert(!flux_needs_client_range(FFP_ATTRIB_NORMAL));
	puts("PASS: texture coordinate mapping, fixed-function constants, VBO colors and client normals");
}
