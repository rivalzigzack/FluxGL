# FluxGL

[Credits and code origins](CREDITS.md) · [Technical guide in Russian](FLUXGL.md)

FluxGL is an experimental fork of [vitaGL](https://github.com/Rinnegatamante/vitaGL) for the PlayStation Vita. The goal is to spend less CPU time sending drawing commands to the GPU while keeping the same picture on screen.

Imagine a game drawing 512 tiles from one texture atlas. The tiles share a shader, a texture and a vertex buffer. If the renderer sends each tile separately, it can end up setting the same state hundreds of times. FluxGL can skip repeated updates, combine compatible draws and reuse an index buffer when the tile order stays the same.

Whether that saves time depends on the game. If the order changes every frame, copying indices might cost more than it saves. That's why the optimizations are optional and why the project includes a comparison against upstream vitaGL.

## 1.0.3 beta on main

The benchmark now stays open after all 36 passes. It shows median times in microseconds with each optimization off and on. Lower values are better. Press X to exit. If a check fails, the screen shows the reason and the number of completed passes.

This build inlines the vertex stream cache check and groups adjacent index ranges when copying scattered EBO data. The impact on Vita hardware still needs measurement. Keep your 1.0.2 CSV for comparison.

### Quad batching from 1.0.2

Version 1.0.2 fixes incorrect index counts for quads, line strips and line loops in glMultiDrawArrays. With batching enabled, consecutive quads can share one draw using vitaGL's existing index table.

Run `make -C bench` and install `bench/fluxgl.vpk` on your Vita. Copy `ux0:data/fluxgl103.csv` to your computer and run `python bench/report.py fluxgl103.csv`. Modes 16 and 17 draw the same 512 quads with batching off and on.

Previous release **[1.0.1 beta](https://github.com/rivalzigzack/FluxGL/releases/tag/v1.0.1-beta)**

The library builds with VitaSDK and the host tests pass. The beta includes hard-float static libraries and their source. Performance and rendering on a physical Vita are still unverified.

## Try it in a port

Build with [VitaSDK](https://vitasdk.org/) and the usual [vitaGL dependencies](https://github.com/Rinnegatamante/vitaGL/blob/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c/README.md). The benchmarks also need `libshacccg.suprx` on the console.

```sh
make -B -j4
```

For older VitaShaRK builds, add `LEGACY_SHARK=1`. FluxGL starts without a splash screen or version label by default. If your port uses a custom splash callback or `vglGetCaveBuffer`, build with `NO_SPLASHSCREEN=0` to restore that functionality. Relink your game after changing the library.

Use the header in `source/` and link the local `libvitaGL.a`. The [benchmark Makefile](bench/Makefile) shows the link order. After initialization, choose a profile on the render thread.

```c
vglApplyProfile(VGL_PROFILE_CACHED);
```

| Profile | When to try it |
| --- | --- |
| `COMPAT` | Start here to measure the fork with its optional optimizations off. |
| `CACHED` | Your renderer keeps setting the same shaders, textures, vertex streams or uniforms. |
| `BATCHED` | You can group draws that share state, or you already use multi-draw calls. |
| `GATHER` | Your indices are scattered across one buffer. This allows up to 8 KiB of copying per multi-draw call. |

Use the `VGL_PROFILE_` prefix for each name. The default is `COMPAT`. Ordinary draw calls stay separate unless you explicitly group them. Keep transparent objects in their original order.

For more examples of the underlying API, see the [original vitaGL samples](https://github.com/Rinnegatamante/vitaGL/tree/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c/samples).

## How to tell if it helps

The [paired benchmark](bench/pair.c) draws the same scene with FluxGL and [upstream vitaGL at 0346b5f](https://github.com/Rinnegatamante/vitaGL/tree/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c). With both libraries built in sibling folders named `FluxGL` and `vitagl`, run `make -C bench pair` from the FluxGL folder.

Run `pair-flux.vpk` and `pair-stock.vpk` on the same Vita at the same clock speeds. Copy both CSV files from `ux0:/data/` to your computer and run

```sh
python bench/compare.py fluxgl-pair10.csv vitagl-pair10.csv
```

The script checks that the sampled frames match, then compares median and 95th-percentile timings. If you share a result, please include both CSV files, your clock speeds and any visual glitches. A slowdown is useful to know about too.

## Credits and license

FluxGL builds on the work of [Rinnegatamante](https://github.com/Rinnegatamante) and the vitaGL contributors. Thanks to GrapheneCt for [SGXL](https://github.com/GrapheneCt/sgxl) and to Pathz0rum, xlenore and vitarender for [VitaRender](https://github.com/vitarender/Vitarender-public). See [CREDITS.md](CREDITS.md) for individual contributors, borrowed code and the exact revisions used.

FluxGL changes are licensed under [LGPL-3.0-or-later](COPYING.LESSER). See [COPYING](COPYING), the [VitaRender notice](VITARENDER-UNLICENSE.txt) and the [Russian technical guide](FLUXGL.md) for source credits, build options and API examples.
