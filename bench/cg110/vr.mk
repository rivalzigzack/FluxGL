VR_OBJECTS = vren_fbo.o vren_gxm.o vren_input.o vren_jpeg.o vren_log.o vren_mem.o vren_overlay.o vren_shader.o vren_splash.o vren_state.o vren_texture.o
libVitaRender.a: $(VR_OBJECTS)
	arm-vita-eabi-gcc-ar rcs $@ $^
%.o: ../../../vitarender/src/%.c
	arm-vita-eabi-gcc -O3 -DNDEBUG -std=gnu11 -fsigned-char -mcpu=cortex-a9 -mtune=cortex-a9 -mfpu=neon -I../../../vitarender/include -I../../../vitarender/src -c $< -o $@
