<p align="center">
  <img src="./FluxGL_logo.svg" alt="FluxGL logo" width="300">
</p>

[Credits and code origins](CREDITS.md) | [Technical guide in Russian](FLUXGL.md)

FluxGL is an experimental fork of [vitaGL](https://github.com/Rinnegatamante/vitaGL) for the PlayStation Vita. The goal is to spend less CPU time sending drawing commands to the GPU while keeping the same picture on screen.

Imagine a game drawing 512 tiles from one texture atlas. The tiles share a shader, a texture and a vertex buffer. If the renderer sends each tile separately, it can end up setting the same state hundreds of times. FluxGL can skip repeated updates, combine compatible draws and reuse an index buffer when the tile order stays the same.

Whether that saves time depends on the game. If the order changes every frame, copying indices might cost more than it saves. That's why the optimizations are optional and why the project includes a comparison against upstream vitaGL.

## [FluxGL 1.1.0](https://github.com/rivalzigzack/FluxGL/releases/tag/v1.1.0)

[PS Vita benchmark results, test code and raw CSV files](bench/cg110/README.md)

In a single Cg benchmark run on PS Vita, FluxGL and vitaGL produced matching reference frames. Median times through glFinish differed by less than 0.5% in all eight modes. VitaRender produced different reference images, so the report lists its timings separately. This test used ordinary draw calls with the default profile.

The fixed-function renderer now skips the maximum-index scan when all active streams come from buffers or constant material values. Client arrays still need that scan to size their uploads. The separate fixed-function tests below still need on-device measurements.

For meshes with a stable index order, `vglPrepareElementBatch` accepts a single range and 8-bit indices. It expands U8 to U16 once. The snapshot owns its indices. Rebuild it after edits. Replay uses the current vertices, transforms and lighting. The 32 KiB index limit and byte budget apply to the expanded data.

### Compare the two renderers on a Vita

Use [vitaGL at 0346b5f](https://github.com/Rinnegatamante/vitaGL/tree/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c) for B. From the FluxGL folder run these commands.

```sh
make -B -j4 LEGACY_SHARK=1
make -C ../vitagl -B -j4 HAVE_VERTEX_LAYOUT_CACHE=1 HAVE_SHADER_CACHE=1 NO_SPLASHSCREEN=1
make -C bench fluxgl.vpk pair3d
```

Install both 3D apps. Run A and B at the same clock settings and press X after each result screen. Copy the files from `ux0:data/` to your computer.

| App | Library | CSV | Measured frames |
| --- | --- | --- | ---: |
| cubes.vpk | A, FluxGL | fluxgl110-3d.csv | 3,840 |
| cubes-stock.vpk | B, vitaGL | vitagl110-3d.csv | 2,880 |
| fluxgl.vpk | Optional 18-mode tile test | fluxgl110.csv | 8,640 |

```sh
python bench/report3d.py fluxgl110-3d.csv vitagl110-3d.csv
python bench/report.py fluxgl110.csv
```

Both apps draw 48 and 192 cubes using the same fixed-function scene. The script compares the six shared modes only when the warmup image hashes match for each scene. Positive savings mean FluxGL took less time. The two extra modes at the end of A measure prepared snapshots. Their preparation time is excluded. The 3D test writes CSV rows between passes.

## [Previous release, 1.0.4 beta](https://github.com/rivalzigzack/FluxGL/releases/tag/v1.0.4-beta)

The release ZIP includes the hard-float static libraries and their source. Both benchmark apps completed on a physical PS Vita. The logs contain 8,640 tile samples and 1,920 cube samples with no reported GL errors. The sampled warmup images matched within each test.

In one comparison with 1.0.3, the median time through glFinish for individual tile draws fell from 4.027 ms to 3.909 ms. The 95th percentile increased in modes 8, 9 and 12. These measurements cover synthetic scenes on one console. Game performance and speed relative to upstream vitaGL remain open questions.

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

Special thanks to the [Ports Collection community](https://phc.lokilab.ru/) for supporting FluxGL by using it in their projects!
