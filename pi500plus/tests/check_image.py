"""Execute the raw image with synthetic firmware replies (requires unicorn 2)."""
import struct
import subprocess
import sys
from pathlib import Path

from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_MEM_WRITE
from unicorn.arm64_const import UC_ARM64_REG_PC

build = Path(sys.argv[1])
symbols = subprocess.check_output(["nm", "-n", build / "kernel.elf"], text=True)
park = next(int(line.split()[0], 16) for line in symbols.splitlines() if line.endswith(" t park"))
mailbox = 0x107C013880
fb = 0x1000000
pitch = 3264  # exercise padding after each 800-pixel row


def check(order):
    cpu = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    cpu.mem_map(0, 8 << 20)
    cpu.mem_map(mailbox & ~0xfff, 4096)
    cpu.mem_map(fb, 1 << 20)
    cpu.mem_write(0x80000, (build / "kernel_2712.img").read_bytes())

    def put(addr, value):
        cpu.mem_write(addr, struct.pack("<I", value))

    def firmware(cpu, access, addr, size, message, context):
        assert message & 15 == 8
        addr = message & 0x3ffffff0
        put(addr + 4, 0x80000000)
        tag = addr + 8
        while True:
            ident, = struct.unpack("<I", cpu.mem_read(tag, 4))
            if not ident:
                break
            capacity, = struct.unpack("<I", cpu.mem_read(tag + 4, 4))
            put(tag + 8, capacity | 0x80000000)
            if ident == 0x40001:
                put(tag + 12, fb | 0xc0000000)
                put(tag + 16, pitch * 286)
            elif ident == 0x40008:
                put(tag + 12, pitch)
            elif ident == 0x48006:
                put(tag + 12, order)
            tag += 12 + capacity
        put(mailbox, message)

    cpu.hook_add(UC_HOOK_MEM_WRITE, firmware, begin=mailbox + 0x20, end=mailbox + 0x20)
    cpu.emu_start(0x80000, park, count=100_000_000)
    assert cpu.reg_read(UC_ARM64_REG_PC) == park
    colors = [0xffff0000, 0xff00ff00, 0xff0000ff]
    if order == 1:
        colors.reverse()
    for y, color in zip((47, 143, 238), colors):
        assert cpu.mem_read(fb + y * pitch + 400 * 4, 4) == struct.pack("<I", color)
        assert cpu.mem_read(fb + y * pitch + 3200, 64) == bytes(64)


for pixel_order in (0, 1):
    check(pixel_order)
print("Raw AArch64 kernel reached the halt loop with all three AGA bands in both pixel orders.")
