# Warp firmware notes

Low-level notes on how each Warp firmware generation changes the register protocol WarpGFX follows. For the WarpGFX version to use with each firmware, see the [version map](README.md#warp-firmware-compatibility) in the README.

## Firmware 3076

WarpGFX 1.2 follows `csgfx.card` 30.76, the AmigaOS driver shipped with Warp firmware 3076 (its release notes: "The pixel clock is now set by the RTG driver itself instead of 8 fixed slots"). Compared with `csgfx.card` 22.96:

- the fixed pixel clock slots are gone. The driver reprograms the FPGA's video PLL, a Xilinx 7-series MMCM with a 200 MHz reference, through its dynamic reconfiguration port (DRP): it holds the PLL in reset, read-modify-writes 23 PLL registers, releases the reset, and waits for lock. WarpGFX writes the same 23 records, in the same order, that `csgfx.card` 30.76 computes for each mode's standard pixel clock (25.175, 40, 65, 74.25, 85.5, 108, 119, and 148.5 MHz);
- `csgfx.card` 30.76 runs only when the firmware identification word at offset `0x5000` of the control registers is at least `0x01234569` and the clock block reports the DRP interface. WarpGFX makes the same check; when it fails it keeps the `csgfx.card` 22.96 slot interface, so one kernel runs on both firmware generations;
- a `nop`, which makes the 68040/68060 finish pending writes, now precedes the blitter status poll and every PLL register read; WarpGFX does the same;
- two new modes, 1680x1050 (CVT reduced blanking, 119 MHz) and 1360x768 (85.5 MHz). WarpGFX offers them as `WARPGFX_MODE=1050` and `WARPGFX_MODE=1360`; they need firmware 3076, because the older clock slots have no 119 or 85.5 MHz clock.

The mode timing, pitch, sync, commit, blitter, sprite, and interrupt register values of the other modes are unchanged from `csgfx.card` 22.96. At attach the kernel prints the method it used, for example:

```text
warpgfx0: 74.250 MHz pixel clock through the video PLL DRP (firmware id 0x0123456a)
```

`csgfx.card` 30.76 no longer contains the unused screen-to-screen copy path that WarpGFX's accelerated scrolling and EXA Copy were modelled on (blitter command 5). It was not used by 22.96 either, and the firmware 3076 notes do not mention the blitter, so WarpGFX 1.2 keeps using it; console scrolling and moving windows in X work when testing on an Amiga 1200 with firmware 3076. If scrolling or moving windows corrupts the screen on yours, set `Option "Accel" "false"` in Xorg and report it; the console falls back to software only if the blitter stops answering.

The other firmware 3076 changes (audio, networking, storage, USB, JPEG, video player, genlock, WarpedVision options) do not touch the RTG display registers NetBSD uses. Two of them are worth knowing: the WarpedVision 1920x1080 option (`WarpTool SD1080p=on`) changes only what `csgfx.card` shows when it hands the display back to the native Amiga video, which NetBSD never does, and the Warp7060 three-way video switch is not handled by WarpGFX.

WarpGFX 1.1 follows the register protocol of `csgfx.card` 22.96, the AmigaOS driver shipped with Warp 1260 firmware 2296. Compared with `csgfx.card` 17.68 (firmware 1768), which WarpGFX 1.0 followed, the observed changes are:

- pixel clock 0 runs at 25.175 MHz instead of 31.5 MHz, so the 640x480 mode now uses standard 60 Hz timing (800x525 total) instead of about 75 Hz;
- bits 0 and 1 of the mode register select negative vertical and horizontal sync; firmware 2296 sets both for 640x480 and 1024x768 and neither for 800x600, 1280x720, 1280x1024, and 1920x1080;
- the commit bit of the mode register is pulsed after a pixel-clock change.

The timing, pitch, clock, and commit values for 800x600, 1280x720, 1280x1024, and 1920x1080 are the same in both drivers. WarpGFX 1.1 additionally disables the Warp vertical-blank interrupt and the unused hardware sprite during attach, as `csgfx.card` does through `SetInterrupt(FALSE)` and `SetSprite(FALSE)`, and waits for the previous pixel clock's ready flag to clear before waiting for the new clock to lock.
