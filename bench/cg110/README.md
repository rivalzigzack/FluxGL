# FluxGL 1.1.0 on PS Vita

[Summary CSV](results/Cg110-summary.csv) | [FluxGL log](results/FluxGL-cg110.csv) | [vitaGL log](results/vitaGL-cg110.csv) | [VitaRender log](results/VitaRender-cg110.csv) | [VPK checksums](results/SHA256SUMS.txt)

One console ran three builds of the same Cg scene. Each build recorded 3,840 frames and zero GL errors. The test draws 48 or 192 lit, textured cubes with ordinary glDrawElements calls. It uses the default FluxGL profile. The benchmark does not exercise prepared batches or the fixed-function path.

FluxGL and vitaGL matched on the sampled images. Median time through glFinish differed by less than 0.5% in every mode. vitaGL submitted commands in less time in all eight modes. The largest p95 difference occurred with 48 cubes and U8 indices in an EBO. FluxGL took 3,908 microseconds and vitaGL took 4,513. A single run cannot establish a general advantage. Clock settings were not recorded.

### Matched scenes

Times are in microseconds. The first number is the median and the second is p95, both measured from the first draw setup through glFinish. Positive savings mean a lower median for FluxGL.

| Cubes | Indices | FluxGL median / p95 | vitaGL median / p95 | Time saved |
| ---: | --- | ---: | ---: | ---: |
| 48 | client U8 | 2510.0 / 3949 | 2514.5 / 3885 | +0.18% |
| 48 | client U16 | 2513.0 / 3920 | 2514.0 / 3951 | +0.04% |
| 48 | EBO U8 | 2560.5 / 3908 | 2556.5 / 4513 | -0.16% |
| 48 | EBO U16 | 2518.0 / 3964 | 2513.0 / 3919 | -0.20% |
| 192 | client U8 | 2848.0 / 4080 | 2846.0 / 4085 | -0.07% |
| 192 | client U16 | 2843.0 / 4089 | 2839.5 / 4105 | -0.12% |
| 192 | EBO U8 | 3047.5 / 4230 | 3037.0 / 4221 | -0.35% |
| 192 | EBO U16 | 2829.0 / 4135 | 2816.0 / 4135 | -0.46% |

### Other drivers

VitaRender produced different reference hashes for both scenes. Its measurements are included in the CSV without a relative score. A different hash alone does not identify a rendering bug. SGXL 0.1.0 stopped at module load with error 0x8002D003 before collecting samples. The release excludes its VPK.

### Reproduce the report

Run the following commands in this directory with Python 3. The script checks the driver, frame order, timings, GL errors and the hash of one warmup frame per pass. It compares all 480 measured frames per mode across two passes in opposite order. It excludes presentation, readback and CSV output from the timed interval.

```sh
python test_compare.py
cd results
python ../compare_cg.py
```

To collect new logs, install A, B and C from the Cg test pack and run them separately at the same clock settings. Each app needs libshacccg.suprx. Press X at the results screen. Copy the three *-cg110.csv files from ux0:data/ into a fresh folder and run compare_cg.py there. Each app overwrites its own log on the next launch.

### Build details

The tested A executable displays RC1 because it was built from [b3bd582](https://github.com/rivalzigzack/FluxGL/commit/b3bd5825a3c27a676cae8079bc1c969257ed4fce). The renderer source is identical in 1.1.0. The distributed VPKs omit debug information. Both loadable segments and the relocation data were verified byte for byte against the measured builds. All three builds use the same [Cg code](main.c), geometry and frame schedule. The [fixed-function test](../cubes.c) uses a separate workload and CSV format.

Use VitaSDK hard-float with FluxGL, [vitagl](https://github.com/Rinnegatamante/vitaGL/tree/0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c) and [vitarender](https://github.com/vitarender/Vitarender-public/tree/7067f3beee7ab1ffb2cee87681537acd0a7125a9) as sibling directories. From the FluxGL root run

```sh
make -B -j4 LEGACY_SHARK=1
make -C ../vitagl -B -j4 HAVE_VERTEX_LAYOUT_CACHE=1 HAVE_SHADER_CACHE=1 NO_SPLASHSCREEN=1
make -C bench/cg110 -j3
```

The test builds use the original vitaGL sources at 0346b5f and VitaRender at 7067f3b. The stock archive used the literal Git revision 0346b5f in its Makefile. A weak stub handles the older VitaShaRK association function that the stock test never calls. See [credits](../../CREDITS.md).
