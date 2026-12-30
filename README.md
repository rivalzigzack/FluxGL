<p align="center">
  <img src="./FluxGL_logo.svg" alt="FluxGL logo" width="300">
</p>

[Credits and code origins](CREDITS.md) | [Technical guide in Russian](FLUXGL.md)

FluxGL is an experimental fork of [vitaGL](https://github.com/Rinnegatamante/vitaGL) for the PlayStation Vita. The goal is to spend less CPU time sending drawing commands to the GPU while keeping the same picture on screen.

Imagine a game drawing 512 tiles from one texture atlas. The tiles share a shader, a texture and a vertex buffer. If the renderer sends each tile separately, it can end up setting the same state hundreds of times. FluxGL can skip repeated updates, combine compatible draws and reuse an index buffer when the tile order stays the same.

Whether that saves time depends on the game. If the order changes every frame, copying indices might cost more than it saves. That's why the optimizations are optional and why the project includes a comparison against upstream vitaGL.

## FluxGL 1.2.0 BETA 2

Beta 2 fixes 32-bit index conversion for quads, line strips and line loops. Instanced line loops now use indices relative to the first vertex. Empty instance ranges skip submission, and invalid counts or allocation failures are handled before drawing.

Please check fixed-function lighting, texture changes and frame pacing in your port. Include the build flags, clock settings and a capture if you see a regression.

The client-array path uses NEON to find the largest unsigned 16-bit or 32-bit index. Buffer-backed draws that already know the range still skip the scan. Use `FLUX_SCALAR_INDICES=1` to disable the explicit intrinsics for comparison.

Vertex Layout Cache 2.0 holds eight layouts and remembers the most recent slot for each draw path. It checks the program, VAO, both versions and the index variant. With binding caching enabled, vertex and fragment textures have separate descriptor caches.

Fixed-function lighting now prepares directions and point positions when the application sets a light. The four Cg templates use a new GXP cache directory, `v12002`. Compare lighting on hardware before adopting the build. Rounding can affect reference pixels.

### Interleaved vertex streams

With the default vertex layout cache, packed attributes in one VBO share a GXM stream when their stride and index source match. Client arrays, constants, mixed buffers and different instance rates keep separate bindings. Use `make -B LEGACY_SHARK=1 FLUX_SEPARATE_STREAMS=1` to opt out. Rebuild with `make -B LEGACY_SHARK=1` to restore sharing.

On a PS Vita, the shared-stream build and a follow-up separate-stream build produced identical control images in all four Quick scenes. Basic 2D measured 92.55 and 92.53 FPS respectively. An earlier separate-stream run reached 105.62 FPS. These short runs do not establish a general speedup or a cause for the variation.

### Frame profiler

Link either the regular library or `libvitaGL-profile.a`. To compile the instrumented version yourself, run `make -B -j4 LEGACY_SHARK=1 FLUX_PROFILER=1`. Rebuild with `-B` when switching flags. No overlay or automatic log is enabled.

```c
// On the render thread, just after vglSwapBuffers
VglFrameProfile frame;
if (vglGetFrameProfile(&frame)) {
    printf("%u us, %u draw calls, %u layout hits\n",
           (unsigned)frame.interval_us, (unsigned)frame.draw_calls,
           (unsigned)frame.layout_hits);
}
```

The first snapshot is available after two swaps. Each snapshot covers one swap interval including application work and waits. The counters cover instrumented GXM draws and indices, layout hits and misses, skipped bindings and fixed-function shader compilation attempts. The regular library returns GL_FALSE and omits the instrumentation. Use the regular library for timing comparisons.

### Index reuse

RC3 caches up to four index layouts. After four consecutive replacements it uses the frame pool for the next 32 misses. A hit restores normal admission. In a 1,000-frame host test with four rotating layouts the cache allocated four buffers and served 996 hits. With a unique layout every frame it allocated 116 persistent buffers. These are allocation counts, not Vita timings.

Line loops of alternating lengths can share converted indices. The renderer also resolves samplers on the active texture unit and retires overflow allocations with their original frame.

RC2 fixes texture coordinate selection when the first active unit is above zero in builds with `UNPURE_TEXCOORDS=1`. The fixed-function renderer now preserves the ninth attribute bit used by the third set of texture coordinates. This release updates the Cg templates and shader cache version.

If your renderer alternates between two tile layouts, FluxGL can now keep both index buffers. In a host test with 1,000 alternating fan batches, this reduced persistent allocations from 3,000 to two. The test counts allocations. Vita frame times are still unmeasured.

Use `vglSetIndexCache(GL_FALSE)` to turn off generated index reuse. Read `VglIndexCacheStats` with `vglGetIndexCacheStats(&stats, GL_TRUE)` to sample and reset the counters. Equal-length line loops share one conversion within a multi-draw call. The fixed-function shaders also reuse lighting calculations. The first run populates a new GXP cache.

## [FluxGL 1.1.0](https://github.com/rivalzigzack/FluxGL/releases/tag/v1.1.0)

[PS Vita benchmark results, test code and raw CSV files](bench/cg110/README.md)

In a single Cg benchmark run on PS Vita, FluxGL and vitaGL produced matching reference frames. Median times through glFinish differed by less than 0.5% in all eight modes. VitaRender produced different reference images, so the report lists its timings separately. This test used ordinary draw calls with the default profile.

The fixed-function renderer now skips the maximum-index scan when all active streams come from buffers or constant material values. Client arrays still need that scan to size their uploads. The separate fixed-function tests below still need on-device measurements.

For meshes with a stable index order, `vglPrepareElementBatch` accepts a single range and 8-bit indices. It expands U8 to U16 once. The snapshot owns its indices. Rebuild it after edits. Replay uses the current vertices, transforms and lighting. The 32 KiB index limit and byte budget apply to the expanded data.

## Test 1.2.0 BETA 2 on a Vita

Use [vitaGL at 0346b5f](https://github.com/Rinnegatamante/vitaGL/tree/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c) for B. From the FluxGL folder run these commands.

```sh
make -B -j4 LEGACY_SHARK=1
make -C ../vitagl -B -j4 HAVE_VERTEX_LAYOUT_CACHE=1 HAVE_SHADER_CACHE=1 NO_SPLASHSCREEN=1
make -C bench fluxgl.vpk pair3d
```

Install both 3D apps. Run A and B at the same clock settings and press X after each result screen. Copy the files from `ux0:data/` to your computer.

| App | Library | CSV | Measured frames |
| --- | --- | --- | ---: |
| cubes.vpk | A, FluxGL | fluxgl120-3d.csv | 3,840 |
| cubes-stock.vpk | B, vitaGL | vitagl120-3d.csv | 2,880 |
| fluxgl.vpk | Optional 24-mode tile test | fluxgl120.csv | 11,520 |

```sh
python bench/report3d.py fluxgl120-3d.csv vitagl120-3d.csv
python bench/report.py fluxgl120.csv
```

Compare modes 23 and 5 for index reuse, 21 and 20 for line loops, and 18 and 22 for element draws. The tile test compares outlines against uncached individual draws during warmup.

Both 3D apps draw 48 and 192 cubes using the same fixed-function scene. The script compares the six shared modes only when the warmup image hashes match for each scene. Positive savings mean FluxGL took less time. The two extra modes at the end of A measure prepared snapshots. Their preparation time is excluded. The 3D test writes CSV rows between passes.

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

## Reading the renderer

Start at [glMultiDrawArrays](source/draw.c). A cache hit skips index generation. Otherwise `try_batch_arrays` checks the sprite table, contiguous spans, then generated indices. If the draws cannot merge, [flux_ranges.inc](source/flux_ranges.inc) prepares the tables for individual submissions.

- [flux_batch.h](source/flux_batch.h) counts and emits indices. Keep these functions in sync when changing a topology. The SGXL adapter uses the same helpers.
- [flux_reuse.inc](source/flux_reuse.inc) owns reusable buffers and defers their release until the GPU has finished reading them.
- [flux_prepared.inc](source/flux_prepared.inc) implements snapshots that the application creates and destroys.
- [flux_ffp.inc](source/flux_ffp.inc) resolves vertex attributes. [flux_gxp.inc](source/flux_gxp.inc) loads and checks cached shaders.

## Credits and license

FluxGL builds on the work of [Rinnegatamante](https://github.com/Rinnegatamante) and the vitaGL contributors. Thanks to GrapheneCt for [SGXL](https://github.com/GrapheneCt/sgxl) and to Pathz0rum, xlenore and vitarender for [VitaRender](https://github.com/vitarender/Vitarender-public). See [CREDITS.md](CREDITS.md) for individual contributors, borrowed code and the exact revisions used.

FluxGL changes are licensed under [LGPL-3.0-or-later](COPYING.LESSER). See [COPYING](COPYING), the [VitaRender notice](VITARENDER-UNLICENSE.txt) and the [Russian technical guide](FLUXGL.md) for source credits, build options and API examples.

Special thanks to the [Ports Collection community](https://phc.lokilab.ru/) for supporting FluxGL by using it in their projects!
