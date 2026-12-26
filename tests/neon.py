# SPDX-License-Identifier: LGPL-3.0-or-later
"""Optional Cortex-A9 test. Requires VitaSDK on PATH and Python unicorn."""
from pathlib import Path
from random import Random
from subprocess import run
from tempfile import TemporaryDirectory
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_FPEXC,
                               UC_ARM_REG_C1_C0_2, UC_CPU_ARM_CORTEX_A9)

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory(dir=root.parent) as temp:
    tmp = Path(temp)
    (tmp / "scan.c").write_text(
        '#include "flux_max_index.h"\n'
        'uint32_t scan(void *p, int n, int wide) { return flux_max_index(p, n, wide); }\n')
    run(["arm-vita-eabi-gcc", "-O3", "-mcpu=cortex-a9", "-mfpu=neon", "-mthumb",
         "-I", str(root / "source"), "-c", "scan.c", "-o", "scan.o"], cwd=tmp, check=True)
    run(["arm-vita-eabi-objcopy", "-O", "binary", "-j", ".text", "scan.o", "scan.bin"],
        cwd=tmp, check=True)
    code = (tmp / "scan.bin").read_bytes()

cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
cpu.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A9)
cpu.reg_write(UC_ARM_REG_C1_C0_2, 0xf << 20)
cpu.reg_write(UC_ARM_REG_FPEXC, 1 << 30)
cpu.mem_map(0x10000, 0x4000)
cpu.mem_write(0x10000, code)
rng = Random(120)
for width in (2, 4):
    for n in range(514):
        data = [rng.getrandbits(width * 8) for _ in range(n)]
        # Place the last index against an unmapped page to catch overreads.
        address = 0x14000 - n * width
        if n:
            cpu.mem_write(address, b"".join(v.to_bytes(width, "little") for v in data))
        cpu.reg_write(UC_ARM_REG_SP, 0x12000)
        cpu.reg_write(UC_ARM_REG_LR, 0x11001)
        cpu.reg_write(UC_ARM_REG_R0, address)
        cpu.reg_write(UC_ARM_REG_R1, n)
        cpu.reg_write(UC_ARM_REG_R2, int(width == 4))
        cpu.emu_start(0x10001, 0x11000, count=50000)
        assert cpu.reg_read(UC_ARM_REG_R0) == max(data, default=0), (width, n)
print("PASS: 1028 Cortex-A9 scans, unsigned maxima and protected tails")
