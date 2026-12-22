# FluxGL synthetic benchmark. SPDX-License-Identifier: LGPL-3.0-or-later
LIBS = -lstdc++ -lc -lSceCommonDialog_stub -lm -lSceGxm_stub -lSceDisplay_stub -lSceAppMgr_stub -lmathneon -lvitashark -lSceCtrl_stub -lSceShaccCgExt -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub
UI = $(wildcard ui/*)
fluxgl.vpk: Makefile $(UI) main.c ../libvitaGL.a ../source/vitaGL.h
	arm-vita-eabi-gcc -O2 -Wl,-q -I../source main.c ../libvitaGL.a $(LDFLAGS) $(LIBS) -o fluxgl.elf
	vita-elf-create fluxgl.elf fluxgl.velf
	vita-make-fself fluxgl.velf eboot.bin
	vita-mksfoex -s TITLE_ID=FLUX00007 "FluxGL 0.7 Bench" param.sfo
	vita-pack-vpk -s param.sfo -b eboot.bin -a ui/icon0.png=sce_sys/icon0.png $(foreach f,bg.png startup.png template.xml,-a ui/$(f)=sce_sys/livearea/contents/$(f)) $@
