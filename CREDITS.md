# Credits and code origins

FluxGL started with [vitaGL](https://github.com/Rinnegatamante/vitaGL), the work of [Rinnegatamante](https://github.com/Rinnegatamante) and everyone who contributed to it. Their driver, shader support and examples made this fork possible. The original commits are part of this repository's history.

## Where the code came from

| Project and contributors | What FluxGL uses | Source at the revision used |
| --- | --- | --- |
| **vitaGL** · Rinnegatamante and the contributors listed below | The OpenGL implementation over SceGxm, including the shader, memory, texture and draw paths. FluxGL changes are layered on this code. | [Base tree, 0346b5f](https://github.com/Rinnegatamante/vitaGL/tree/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c) |
| **SGXL** · [GrapheneCt](https://github.com/GrapheneCt) | The strip merging logic in [flux_batch.h](source/flux_batch.h) adapts the way SGXL bridges strips and preserves triangle winding. [The optional adapter](sgxl/flux_sgxl.c) works with a separate SGXL installation. | [appendMergedStrip, 3747ee9](https://github.com/GrapheneCt/sgxl/blob/3747ee97c33fb88236a5ec792c689e4d013fbb45/sgxl/src/backend/render_backend.cpp#L9963) |
| **VitaRender** · [Pathz0rum](https://github.com/Pathz0rum), xlenore and [vitarender](https://github.com/vitarender) | [Line and loop indices](source/flux_batch.h) adapt the approach in stageLineIndices. The draw counters in [draw.c](source/draw.c) were inspired by submitDraw. The upstream history lists Pathz0rum and xlenore. GitHub lists Pathz0rum and vitarender. | [stageLineIndices](https://github.com/vitarender/Vitarender-public/blob/7067f3beee7ab1ffb2cee87681537acd0a7125a9/src/vren_state.c#L1353) and [submitDraw](https://github.com/vitarender/Vitarender-public/blob/7067f3beee7ab1ffb2cee87681537acd0a7125a9/src/vren_state.c#L1101), 7067f3b |

VitaRender describes its code as LLM-generated in its [project notes](https://github.com/vitarender/Vitarender-public/blob/7067f3beee7ab1ffb2cee87681537acd0a7125a9/README.md). Names here identify recorded contributions. They do not imply endorsement of this fork.

## vitaGL contributors

These names appear in the Git history up to the base revision. Aliases and spelling variants are preserved. The co-author trailers also credit Nevak and Rinnegatamante.

Alessio Tosto, Andy Nguyen, Bythos, bythos14, cuevavirus, Edgar Lugo, Ellie J Turner, elliencode, Fancy2209, Fewnity, fgsfds, Francisco José García García, georgewaraw, Itai Levin, Matthieu Milan, MrProcastinator, NDRWhun, Nico, Nikolay Arhipov, Paul, Rarau, Rinnegatamante, scribam, ShroomKing, sinister-kid, TheOfficialFloW, Vladimir Atamanenko, Volodymyr Atamanenko, ywnico, ZenoArrows.

The [GitHub contributors list](https://github.com/Rinnegatamante/vitaGL/graphs/contributors) uses account names. These may overlap with the names above.

[Rinnegatamante](https://github.com/Rinnegatamante), [edgarlugo](https://github.com/edgarlugo), [TheOfficialFloW](https://github.com/TheOfficialFloW), [bythos14](https://github.com/bythos14), [ShroomKing](https://github.com/ShroomKing), [v-atamanenko](https://github.com/v-atamanenko), [usineur](https://github.com/usineur), [ZenoArrows](https://github.com/ZenoArrows), [scribam](https://github.com/scribam), [fgsfdsfgs](https://github.com/fgsfdsfgs), [elliencode](https://github.com/elliencode), [sinister-kid](https://github.com/sinister-kid), [devnoname120](https://github.com/devnoname120), [nikarh](https://github.com/nikarh), [Fancy2209](https://github.com/Fancy2209), [Fewnity](https://github.com/Fewnity), [frangarcj](https://github.com/frangarcj), [Electric1447](https://github.com/Electric1447), [MrProcastinator](https://github.com/MrProcastinator), [NDRWhun](https://github.com/NDRWhun), [Nevak](https://github.com/Nevak), [rrhyacinth](https://github.com/rrhyacinth), [georgewaraw](https://github.com/georgewaraw), [ywnico](https://github.com/ywnico).

## Other work carried over from vitaGL

The original source files contain the detailed notices and contributor lists. Links to the upstream examples point to the exact vitaGL revision they came from.

| Component | Credit |
| --- | --- |
| [ATITC](source/utils/atitc_utils.c), [ETC1](source/utils/etc1_utils.c), [ETC](source/utils/etc_utils.c) and [EAC](source/utils/eac_utils.c) texture routines | cocos2d-x.org and Chukong Technologies Inc., Google Inc., and Harm Hanemaaijer |
| [stb_dxt](source/utils/stb_dxt.h) and [stb_image](https://github.com/Rinnegatamante/vitaGL/blob/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c/samples/skybox_env_map/stb_image.h) | Fabian “ryg” Giesen, Sean Barrett, Arvids Kokins, Kevin Schmidt, ppiastucki and the contributors named in the headers |
| [Texture swizzling](source/utils/texture_swizzler.cpp) | Fabian Giesen’s [Morton code implementation](https://fgiesen.wordpress.com/2009/12/13/decoding-morton-codes/) |
| [xxHash](source/utils/xxhash_utils.h) | Yann Collet and the xxHash contributors, including the HighwayHash reference in the header |
| [Preprocessor](source/utils/preprocessor/preprocessor.cpp) and [shader parameter queries](source/utils/shacccg_paramquery.h) | [john-blackburn/preprocessor](https://github.com/john-blackburn/preprocessor) and [SonicMastr/Pigs-In-A-Blanket](https://github.com/SonicMastr/Pigs-In-A-Blanket) |
| [Power-of-two rounding](source/shared.h) | Sean Eron Anderson’s [Bit Twiddling Hacks](https://graphics.stanford.edu/~seander/bithacks.html#RoundUpPowerOf2) |
| [Gears](https://github.com/Rinnegatamante/vitaGL/blob/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c/samples/glesgear/main.c), camera, skybox, SSAO, lighting and [uniform buffer](https://github.com/Rinnegatamante/vitaGL/blob/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c/samples/uniform_buffers/main.c) examples | Brian Paul, Joey de Vries and [LearnOpenGL](https://learnopengl.com/), and the [Packt uniform block example](https://subscription.packtpub.com/book/game-development/9781782167020/1/ch01lvl1sec18/using-uniform-blocks-and-uniform-buffer-objects) |

Earlier revisions inherited the [Linux 6×10 font](https://github.com/torvalds/linux/blob/master/lib/fonts/font_6x10.c) from vitaGL. The 1.0.1 beta replaces it with [original FluxGL glyphs](source/utils/font_utils.h).

## Tools, references and notices

Thanks to the [VitaSDK](https://github.com/vitasdk) community. SGXL also credits [PVR_PSP2](https://github.com/GrapheneCt/PVR_PSP2), [shoui520/psp2](https://github.com/shoui520/psp2), vitaGL and [bythos14/SceShaccCgExt](https://github.com/bythos14/SceShaccCgExt) in its [own credits](https://github.com/GrapheneCt/sgxl/blob/3747ee97c33fb88236a5ec792c689e4d013fbb45/README.md#credits).

FluxGL changes are released under LGPL-3.0-or-later. See [COPYING.LESSER](COPYING.LESSER), [COPYING](COPYING) and the [VitaRender Unlicense](VITARENDER-UNLICENSE.txt). The upstream notices remain in their files. See [SGXL's COPYING](https://github.com/GrapheneCt/sgxl/blob/3747ee97c33fb88236a5ec792c689e4d013fbb45/COPYING) and [COPYING.LESSER](https://github.com/GrapheneCt/sgxl/blob/3747ee97c33fb88236a5ec792c689e4d013fbb45/COPYING.LESSER).
