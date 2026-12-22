# SPDX-License-Identifier: LGPL-3.0-or-later
.PHONY: all
all: A.vpk B.vpk C.vpk
COMMON = -lc -lm -lSceDisplay_stub -lSceCtrl_stub -lSceIofilemgr_stub -lSceKernelModulemgr_stub
VGL = -lstdc++ -lc -lSceCommonDialog_stub -lm -lSceGxm_stub -lSceDisplay_stub -lSceAppMgr_stub -lmathneon -lvitashark -lSceCtrl_stub -lSceShaccCgExt -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub
A.vpk: TITLE = A FluxGL Cg
A.vpk: TID = FCGA00110
A.vpk: FLAGS = -I../../source
A.vpk: LIBS = ../../libvitaGL.a $(VGL)
A.vpk: ../../libvitaGL.a
STOCK ?= ../../../vitagl
B.vpk: TITLE = B vitaGL Cg
B.vpk: TID = VCGB00110
B.vpk: FLAGS = -DSTOCK -I$(STOCK)/source
B.vpk: LIBS = $(STOCK)/libvitaGL.a $(VGL)
B.vpk: $(STOCK)/libvitaGL.a
C.vpk: TITLE = C VitaRender Cg
C.vpk: TID = VCGC00110
C.vpk: FLAGS = -DVR -I../../../vitarender/include
C.vpk: LIBS = libVitaRender.a -lSceGxm_stub -lSceDisplay_stub -lSceShaccCg_stub -lSceCommonDialog_stub -lSceIofilemgr_stub -lSceSysmodule_stub -lSceCtrl_stub -lSceTouch_stub -lSceAudio_stub -lSceRtc_stub -lScePower_stub -lSceAppMgr_stub -lm
C.vpk: libVitaRender.a
SGDIR = ../../../sgxl-release/VitaGL_compat
D.vpk: TITLE = D SGXL Cg
D.vpk: TID = SCGD00110
D.vpk: FLAGS = -DSG -I../../../sgxl/sgxl/include
D.vpk: LIBS = $(SGDIR)/libsgxl_vitasdk_stub.a
D.vpk: EXTRA = -a $(SGDIR)/libsgxl.suprx=libsgxl.suprx
D.vpk: $(SGDIR)/libsgxl_vitasdk_stub.a $(SGDIR)/libsgxl.suprx
A.vpk B.vpk C.vpk D.vpk: main.c Makefile ../geometry.h ../../source/utils/font_utils.h
	arm-vita-eabi-gcc -O2 -I.. -I../../source/utils -Wall -Wl,-q $(FLAGS) main.c $(LDFLAGS) $(LIBS) $(COMMON) -o $(@:.vpk=.elf)
	arm-vita-eabi-strip --strip-debug $(@:.vpk=.elf)
	vita-elf-create $(@:.vpk=.elf) $(@:.vpk=.velf)
	vita-make-fself $(@:.vpk=.velf) $(@:.vpk=.bin)
	vita-mksfoex -s TITLE_ID=$(TID) "$(TITLE)" $(@:.vpk=.sfo)
	vita-pack-vpk -s $(@:.vpk=.sfo) -b $(@:.vpk=.bin) $(EXTRA) $@
include vr.mk
