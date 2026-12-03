# Pi 500+ first boot test

This branch starts from the Pi 4 project's commit `54c3402`. The Pi 500+ target runs the portable AGA chipset on one Cortex-A76 core. It requests a firmware framebuffer through the BCM2712 mailbox, allocates 2 MiB of Amiga chip RAM, reads the Lisa ID, and draws one PAL frame by changing COLOR00 between scan lines. It deliberately parks the CPU after displaying the result. Kickstart, the Emu68 JIT, storage, keyboard and audio are future milestones.

## Try the image

1. Start with a **spare microSD card that already cold-boots Raspberry Pi OS on this 500+**. On its FAT boot partition, keep the firmware device trees and overlays, including `bcm2712-rpi-500.dtb`. Copy its original `config.txt` somewhere safe.
2. Extract the two files from [the boot-test ZIP](https://github.com/TheAmigaShow/EMU68AGA-Bare-Metal-pi500/raw/refs/heads/pi500plus-bringup/pi500plus/pi500plus-boot-test.zip) into the root of that partition. The ZIP contains the diagnostic image under its own filename and a matching config.txt. Use a card prepared for this test and leave the internal SSD alone.
3. With the 500+ powered off, connect an HDMI monitor to HDMI0, insert the card, and power on. If the regular OS starts, check the EEPROM boot order and whether the machine selected the card.
4. Look for **three stationary horizontal bands, red at the top, green in the middle, blue at the bottom**. A solid grey frame means the kernel reached the display stage. Magenta means the chipset allocation, Lisa ID or frame check failed. A blank display leaves the failed stage unknown. Record the HDMI port, monitor, visible colours and EEPROM version when reporting a test.
5. Power off and remove the test card to return to the usual boot media. To reuse the card with Raspberry Pi OS, restore its original config.txt.

## Build and verify

From the repository root with GNU make, AArch64 GCC, matching target C headers, and binutils installed:

```sh
make -C pi500plus CROSS=aarch64-linux-gnu-
```

The target produces `build/pi500plus-kernel/kernel_2712.img` and its ELF. The default prefix is `aarch64-none-elf-`. The build links directly with the cross-linker and includes no target OS or C runtime. Copy the image to the FAT partition as `emu68aga-pi500-test.img` to match the supplied config. The little-endian diagnostic exercises the portable chipset. Integration with the big-endian Emu68 environment is still pending.

With Python, Unicorn 2 and GNU nm available, run:

```sh
python pi500plus/tests/check_image.py build/pi500plus-kernel
```

This test executes the raw AArch64 instructions from the configured load address, supplies synthetic mailbox replies, and checks the halted kernel's framebuffer in both pixel orders with padded rows. Physical firmware, HDMI and the exact board require a cold boot test.

[Pi 4 source](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/tree/54c340298d9f32d04eeb5230a7a9ae8c2a6ff023) · [Raspberry Pi firmware property interface](https://github.com/raspberrypi/firmware/wiki/Mailbox-property-interface)
