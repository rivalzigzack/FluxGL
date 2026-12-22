# FluxGL synthetic benchmark. SPDX-License-Identifier: LGPL-3.0-or-later
LIBS = -lstdc++ -lc -lSceCommonDialog_stub -lm -lSceGxm_stub -lSceDisplay_stub -lSceAppMgr_stub -lmathneon -lvitashark -lSceCtrl_stub -lSceShaccCgExt -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub
fluxgl.vpk: Makefile main.c scene.h finish.h results.h ../source/utils/font_utils.h ../libvitaGL.a ../source/vitaGL.h
	arm-vita-eabi-gcc -O2 -Wl,-q -I../source main.c ../libvitaGL.a $(LDFLAGS) $(LIBS) -o fluxgl.elf
	vita-elf-create fluxgl.elf fluxgl.velf
	vita-make-fself fluxgl.velf eboot.bin
	vita-mksfoex -s TITLE_ID=FLUX00104 "FluxGL 1.0.4 Bench" param.sfo
	vita-pack-vpk -s param.sfo -b eboot.bin $@

cubes.vpk: Makefile cubes.c geometry.h finish.h results.h ../source/utils/font_utils.h ../libvitaGL.a ../source/vitaGL.h
	arm-vita-eabi-gcc -O2 -Wl,-q -I../source cubes.c ../libvitaGL.a $(LDFLAGS) $(LIBS) -o cubes.elf
	vita-elf-create cubes.elf cubes.velf
	vita-make-fself cubes.velf cubes.bin
	vita-mksfoex -s TITLE_ID=FLTD00104 "FluxGL 1.0.4 3D" cubes.sfo
	vita-pack-vpk -s cubes.sfo -b cubes.bin $@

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
pair-flux.vpk pair-stock.vpk: pair.c scene.h Makefile
	arm-vita-eabi-gcc -O2 -Wl,-q $(FLAGS) -I$(DRIVER)source pair.c $(DRIVER)libvitaGL.a $(LDFLAGS) $(LIBS) -o $(@:.vpk=.elf)
	vita-elf-create $(@:.vpk=.elf) $(@:.vpk=.velf)
	vita-make-fself $(@:.vpk=.velf) $(@:.vpk=.bin)
	vita-mksfoex -s TITLE_ID=$(TID) "$(TITLE)" $(@:.vpk=.sfo)
	vita-pack-vpk -s $(@:.vpk=.sfo) -b $(@:.vpk=.bin) $@
