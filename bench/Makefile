# FluxGL synthetic benchmark. SPDX-License-Identifier: LGPL-3.0-or-later
LIBS = -lstdc++ -lc -lSceCommonDialog_stub -lm -lSceGxm_stub -lSceDisplay_stub -lSceAppMgr_stub -lmathneon -lvitashark -lSceCtrl_stub -lSceShaccCgExt -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub
UI = $(wildcard ui/*)
fluxgl.vpk: Makefile $(UI) main.c scene.h ../libvitaGL.a ../source/vitaGL.h
	arm-vita-eabi-gcc -O2 -Wl,-q -I../source main.c ../libvitaGL.a $(LDFLAGS) $(LIBS) -o fluxgl.elf
	vita-elf-create fluxgl.elf fluxgl.velf
	vita-make-fself fluxgl.velf eboot.bin
	vita-mksfoex -s TITLE_ID=FLUX00010 "FluxGL 1.0.1 Bench" param.sfo
	vita-pack-vpk -s param.sfo -b eboot.bin -a ui/icon0.png=sce_sys/icon0.png $(foreach f,bg.png startup.png template.xml,-a ui/$(f)=sce_sys/livearea/contents/$(f)) $@

STOCK ?= ../../vitagl
.PHONY: pair
pair: pair-flux.vpk pair-stock.vpk
pair-flux.vpk: DRIVER = ../
pair-flux.vpk: TID = FLXA00010
pair-flux.vpk: TITLE = FluxGL A
pair-flux.vpk: ../libvitaGL.a ../source/vitaGL.h
pair-stock.vpk: DRIVER = $(STOCK)/
pair-stock.vpk: TID = VGLB00010
pair-stock.vpk: TITLE = vitaGL B
pair-stock.vpk: FLAGS = -DUPSTREAM
pair-stock.vpk: $(STOCK)/libvitaGL.a $(STOCK)/source/vitaGL.h
pair-flux.vpk pair-stock.vpk: pair.c scene.h Makefile $(UI)
	arm-vita-eabi-gcc -O2 -Wl,-q $(FLAGS) -I$(DRIVER)source pair.c $(DRIVER)libvitaGL.a $(LDFLAGS) $(LIBS) -o $(@:.vpk=.elf)
	vita-elf-create $(@:.vpk=.elf) $(@:.vpk=.velf)
	vita-make-fself $(@:.vpk=.velf) $(@:.vpk=.bin)
	vita-mksfoex -s TITLE_ID=$(TID) "$(TITLE)" $(@:.vpk=.sfo)
	vita-pack-vpk -s $(@:.vpk=.sfo) -b $(@:.vpk=.bin) -a ui/$(@:.vpk=.png)=sce_sys/icon0.png -a ui/$(@:.vpk=-bg.png)=sce_sys/livearea/contents/bg.png -a ui/startup.png=sce_sys/livearea/contents/startup.png -a ui/template.xml=sce_sys/livearea/contents/template.xml $@
