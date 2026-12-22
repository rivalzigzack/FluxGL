// SPDX-License-Identifier: LGPL-3.0-or-later
#include <vitasdk.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stddef.h>
#include "geometry.h"
#include "font_utils.h"

#if defined(VR)
#include <vitarender.h>
#include <vren_gl.h>
#define LABEL "C  /  VitaRender 7067f3b"
#define DRIVER "VitaRender"
#elif defined(SG)
#include <sgxl/gl1.h>
extern GLboolean vglInitExtended(int,int,int,int,SceGxmMultisampleMode);
extern void vglWaitVblankStart(GLboolean);
extern void vglSwapBuffers(GLboolean);
#define LABEL "D  /  SGXL 0.1.0"
#define DRIVER "SGXL"
#else
#include <vitaGL.h>
#ifdef STOCK
__attribute__((weak)) void shark_set_shader_association_path(const char *p) { (void)p; }
#define LABEL "B  /  vitaGL 0346b5f"
#define DRIVER "vitaGL"
#else
#define LABEL "A  /  FluxGL 1.1.0 RC1"
#define DRIVER "FluxGL"
#endif
#endif
#define CSV "ux0:data/" DRIVER "-cg110.csv"
enum { SAMPLES = 240, WARMUP = 60 };
static GLuint buffers[3];
static GLint pose;
static uint32_t times[8][SAMPLES*2], samples[8];
static int passes;
static char detail[96];
static uint32_t *display;

static void lettering(uint32_t *fb, int y, const char *s, uint32_t color) {
	for (int x = 56; *s && x + 18 <= 960; ++s, x += 18)
		for (int r = 0; r < 30; ++r) {
			uint8_t bits = fluxFontRow(*s, r / 3);
			for (int c = 0; c < 15; ++c)
				if (bits & (0x80 >> (c / 3)))
					fb[(y + r) * 960 + x + c] = color;
		}
}


static int timeOrder(const void *a, const void *b) {
	uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
	return (x > y) - (x < y);
}
static unsigned median(int mode) {
	uint32_t *t = times[mode];
	qsort(t, 480, sizeof(*t), timeOrder);
	return (unsigned)(((uint64_t)t[239] + t[240] + 1)/2);
}
static int finish(FILE *log, const char *error) {
	if (log) {
		if (error) fprintf(log,"Error at pass %d: %s %s\n",passes,error,detail);
		int bad = ferror(log);
		if (fclose(log) || bad) error = "CSV write failed";
	}
	if (!display) return 1;
	uint32_t mint = 0xffb3d91a, white = 0xfff8f6f0;
	for (int i=0;i<960*544;i++) display[i]=0xff1f0d09;
	lettering(display,24,LABEL,mint);
	char line[64];
	snprintf(line,sizeof(line),"%d/16   %s",passes,error ? error : "TEST COMPLETE");
	lettering(display,72,line,white);
	if (error) {
		lettering(display,136,detail,white);
	} else {
		lettering(display,140,"Median us             U8     U16",mint);
		const char *labels[]={"48 Client","48 EBO","192 Client","192 EBO"};
		for(int i=0;i<4;i++) {
			snprintf(line,sizeof(line),"%-17s %6u  %6u",labels[i],median(2*i),median(2*i+1));
			lettering(display,188+i*40,line,white);
		}
	}
	lettering(display,390,CSV,white);
	lettering(display,465,"Press X to exit",mint);
	SceDisplayFrameBuf fb = {.size=sizeof(fb),.base=display,.pitch=960,
		.pixelformat=SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,.width=960,.height=544};
	SceCtrlData pad={0};
	int released=0;
	for(;;) {
		sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME);
		sceKernelDelayThread(30000);
		if(sceCtrlPeekBufferPositive(0,&pad,1)>0) {
			if(!(pad.buttons&SCE_CTRL_CROSS)) released=1;
			else if(released) break;
		}
	}
	return error ? 1 : 0;
}

static const char vs[] =
	"void main(float3 a_pos : POSITION, float3 a_n : NORMAL, float2 a_uv : TEXCOORD0,"
	" uniform float4 pose, uniform float4 camera, out float4 v_pos : POSITION, out float3 tc : TEXCOORD0) {"
	" float y = pose.x*a_pos.y - pose.y*a_pos.z + pose.w;"
	" float w = camera.x - (pose.y*a_pos.y + pose.x*a_pos.z);"
	" v_pos = float4((a_pos.x + pose.z)*1.13636, y*2.0, w*0.8-1.0, w);"
	" float3 n = float3(a_n.x, pose.x*a_n.y-pose.y*a_n.z,pose.y*a_n.y+pose.x*a_n.z);"
	" tc = float3(a_uv,0.3+0.7*max(0.0,dot(n,float3(0.32,0.48,0.8)))); }";
static const char fs[] =
	"float4 main(float3 tc : TEXCOORD0, uniform sampler2D atlas) : COLOR {"
	" return float4(tex2D(atlas,tc.xy).rgb*tc.z,1.0); }";
static GLint camera;
static GLuint compile(GLenum type,const char *code) {
	GLuint id=glCreateShader(type);
	if (!id) return 0;
	GLint len=(GLint)strlen(code),ok=0;
	glShaderSource(id,1,&code,&len);
	glCompileShader(id);
	glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
	if (!ok) {
		glGetShaderInfoLog(id,sizeof(detail)-1,NULL,detail);
		return 0;
	}
	return id;
}
static const char *setup(void) {
	GLuint v=compile(GL_CG_VERTEX_SHADER_EXT,vs);
	if(!v) return "Vertex shader failed";
	GLuint f=compile(GL_CG_FRAGMENT_SHADER_EXT,fs);
	if(!f) return "Fragment shader failed";
	GLuint p=glCreateProgram();
	glAttachShader(p,v);
	glAttachShader(p,f);
	glBindAttribLocation(p,0,"a_pos");
	glBindAttribLocation(p,1,"a_n");
	glBindAttribLocation(p,2,"a_uv");
	glLinkProgram(p);
	GLint ok=0;
	glGetProgramiv(p,GL_LINK_STATUS,&ok);
	if(!ok) return "Link failed";
	glUseProgram(p);
	pose=glGetUniformLocation(p,"pose");
	camera=glGetUniformLocation(p,"camera");
	GLint atlas=glGetUniformLocation(p,"atlas");
	if(pose==-1 || camera==-1 || atlas==-1) return "Uniform missing";
	glUniform1i(atlas,0);
	buildRow();
	glGenBuffers(3, buffers);
	glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
	glBufferData(GL_ARRAY_BUFFER, sizeof(mesh), mesh, GL_STATIC_DRAW);
	glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(CubeVertex),NULL);
	glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(CubeVertex),(void *)offsetof(CubeVertex,normal));
	glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(CubeVertex),(void *)offsetof(CubeVertex,uv));
	for(int a=0;a<3;a++) glEnableVertexAttribArray(a);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(narrow),narrow,GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[2]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(wide),wide,GL_STATIC_DRAW);
	uint32_t checker[16 * 16];
	for (int i = 0; i < 256; ++i)
		checker[i] = ((i / 4) ^ (i / 64)) & 1 ? 0xffc7ea20u : 0xffe6f8ffu;
	GLuint tex;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, checker);
	glEnable(GL_DEPTH_TEST);
	glViewport(0,0,960,544);
	glClearColor(0.035f,0.05f,0.12f,1.f);
	return NULL;
}
static int checkCubes(int dense, uint32_t *hash) {
	static uint32_t image[960 * 544], reference[2];
	static int seen[2];
	glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, image);
	uint32_t h = 2166136261u;
	unsigned visible = 0;
	for (unsigned i = 0; i < 960 * 544; ++i) {
		visible += image[i] != image[0];
		h = (h ^ image[i]) * 16777619u;
	}
	if (!seen[dense]) {
		reference[dense] = h;
		seen[dense] = 1;
	}
	*hash = h;
	return visible > 10000 && reference[dense] == h;
}


int main(void) {
	sceIoMkdir("ux0:data",0777);
	FILE *log=fopen(CSV,"w");
	SceUID mem=sceKernelAllocMemBlock("Cg Results",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,0x200000,NULL);
	if(mem<0 || sceKernelGetMemBlockBase(mem,(void **)&display)<0) return finish(log,"No display buffer");
	if(!log) return finish(NULL,"Cannot open CSV");
#ifdef SG
	int status=0;
	int mod=sceKernelLoadStartModule("app0:libsgxl.suprx",0,NULL,0,NULL,&status);
	if(mod<0 || status<0) {
		snprintf(detail,sizeof(detail),"%08x / %08x",(unsigned)mod,(unsigned)status);
		return finish(log,"SGXL module failed");
	}
#endif
#ifdef VR
	VrenConfig cfg;
	vrenDefaultConfig(&cfg);
	cfg.width=960; cfg.height=544; cfg.msaa=VREN_MSAA_NONE;
	cfg.wait_vblank=false; cfg.enable_overlay=false; cfg.show_splash=false;
	cfg.log_path="ux0:data/VR-cg110.log";
	if(!vrenInit(&cfg)) return finish(log,"VitaRender init failed");
#else
	vglInitExtended(0,960,544,4 << 20,SCE_GXM_MULTISAMPLE_NONE);
	vglWaitVblankStart(GL_FALSE);
#endif
	const char *error=setup();
	if(error) return finish(log,error);
	GLenum err=glGetError();
	if(err) {
		snprintf(detail,sizeof(detail),"GL %04x",(unsigned)err);
		return finish(log,"Setup failed");
	}
	fprintf(log,"driver,pass,mode,frame,submit_us,finish_us,reference_hash,gl_error\n");
	for(int pass=0;pass<16;pass++) {
		int mode=pass<8 ? pass : 15-pass;
		int dense=mode>=4, ebo=mode&2, u16=mode&1;
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo?buffers[1+u16]:0);
		const void *idx=ebo ? NULL : u16 ? (const void *)wide : (const void *)narrow;
		GLenum type=u16 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_BYTE;
		glUniform4f(camera,dense?16.f:8.f,0,0,0);
		uint32_t hash=0, submits[SAMPLES], finishes[SAMPLES];
		for(int frame=-WARMUP;frame<SAMPLES;frame++) {
			float transform[24][4];
			int rows=dense?4*ROWS:ROWS;
			for(int r=0;r<rows;r++) {
				float angle=(1.5f*frame+22.f*r)*0.01745329252f;
				transform[r][0]=cosf(angle);
				transform[r][1]=sinf(angle);
				transform[r][2]=dense?((r&1)?5.f:-5.f):0.f;
				transform[r][3]=(dense ? r/2-5.5f : r-2.5f)*1.15f;
			}
			glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
			uint32_t start=sceKernelGetProcessTimeLow();
			for(int r=0;r<rows;r++) {
				glUniform4fv(pose,1,transform[r]);
				glDrawElements(GL_TRIANGLES,INDICES,type,idx);
			}
			uint32_t sent=sceKernelGetProcessTimeLow();
			glFinish();
			uint32_t end=sceKernelGetProcessTimeLow();
			if(frame==-10 && !checkCubes(dense,&hash)) {
				snprintf(detail,sizeof(detail),"mode %d hash %08x",mode,(unsigned)hash);
				return finish(log,"Frame mismatch");
			}
			err=glGetError();
			if(err) {
				snprintf(detail,sizeof(detail),"mode %d frame %d GL %04x",mode,frame,(unsigned)err);
				return finish(log,"Draw failed");
			}
#ifdef VR
			vrenSwapBuffers(false);
#else
			vglSwapBuffers(GL_FALSE);
#endif
			if(frame>=0) {
				submits[frame]=sent-start;
				times[mode][samples[mode]++]=finishes[frame]=end-start;
			}
		}
		for(int frame=0;frame<SAMPLES;frame++)
			fprintf(log,DRIVER ",%d,%d,%d,%u,%u,%08x,0\n",pass,mode,frame,
				(unsigned)submits[frame],(unsigned)finishes[frame],(unsigned)hash);
		++passes;
		if(fflush(log)||ferror(log)) return finish(log,"Write failed");
	}
	return finish(log,NULL);
}
