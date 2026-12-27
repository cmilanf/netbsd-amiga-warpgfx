# WarpGFX: NetBSD/amiga kernel driver and accelerated Xorg/wsfb

[NetBSD/amiga](https://wiki.netbsd.org/ports/amiga/) [wsdisplay](https://man.netbsd.org/wsdisplay.4) driver for the [CS-Lab Warp 1260](https://amigawarp.eu/product/warp-1260-board-for-amiga-1200/) RTG hardware, with **hardware-accelerated** console and [Xorg EXA](https://man.netbsd.org/exa.4) support.

> **DISCLAIMER**  
> This software is provided **AS IS**, without warranty of any kind, express or implied. There is no guarantee that it will work as described or that it is fit for any particular purpose. You use it entirely at your own risk. Because this project modifies kernel and Xorg components and drives real hardware, you are responsible for reviewing the source code, verifying its correct behavior in your own environment, and keeping backups and known-good fallbacks before installing or running any of it. The author accepts no liability for any damage, data loss, or other consequences arising from its use.
>
> **This project was developed with the assistance of Kiro, OpenAI GPT-5.6-Sol, and Anthropic Claude Opus 5.5.**

Prebuilt kernels are available from the [GitHub releases](#releases). Building from source runs on a NetBSD host: NetBSD's cross-build system supports building the `amiga` target from a different host architecture, so an `amd64` NetBSD machine can compile the amiga kernel and Xorg components; an Amiga host is not required for compilation. Installing the resulting kernel and Xorg module happens on the Amiga.

Features:

- targets CS-Lab Warp firmware 3076 (the register protocol of its `csgfx.card` 30.76, which sets the pixel clock by reprogramming the board's video PLL) and still supports firmware 2296 (`csgfx.card` 22.96, fixed clock slots); see the [version map](#warp-firmware-compatibility) and [Known issues](#known-issues);
- eight 16-bit `R5G6B5` video modes: 640x480, 800x600, 1024x768, 1280x720, 1280x1024, 1920x1080, and, with firmware 3076, 1680x1050 and 1360x768 (1920x1080 has been unreliable with firmware 2296 when testing on an Amiga 1200, so releases ship 640x480 and 1280x720 kernels);
- hardware rectangle fill/copy acceleration for the wscons console;
- EXA Solid/Copy acceleration for Xorg through the standard wsfb driver;
- red XOR text cursor, multiple virtual screens, and named 80x24, 80x25, 80x27, and 80x30 geometries;
- optional reproducible wscons font bundle with exact-fit ISO and classic VGA raw-CP437 fonts for 640x480, 1280x720, and 1920x1080;
- [diagnostic tools](diag/) that read, measure, and exercise the Warp display hardware from user space, included in every release archive;
- the unconfigured Warp 1260 QSPI Flash device (product 5120/102) is identified but not accessed.

## Index

- [Screenshots and video](#screenshots-and-video)
- [Performance testing](#performance-testing)
- [Warp firmware compatibility](#warp-firmware-compatibility)
- [Known issues](#known-issues)
- [Releases](#releases)
- [Install](#install)
  - [Install the kernel](#install-the-kernel)
  - [Install the optional wscons fonts](#install-the-optional-wscons-fonts)
  - [Install the Xorg wsfb module](#install-the-xorg-wsfb-module)
  - [Configure and verify Xorg](#configure-and-verify-xorg)
- [Diagnostic tools](#diagnostic-tools)
- [Building](#building)
  - [Target releases](#target-releases)
  - [Creating releases](#creating-releases)
  - [Build a subset](#build-a-subset)
  - [Package and publish releases](#package-and-publish-releases)
- [Advanced Building](#advanced-building)
  - [Repository layout and sources](#repository-layout-and-sources)
  - [Single end-to-end build](#single-end-to-end-build)
  - [Regenerate the canonical patches](#regenerate-the-canonical-patches)
  - [Rebase onto newer NetBSD bases](#rebase-onto-newer-netbsd-bases)
  - [Apply patches to clean trees](#apply-patches-to-clean-trees)
  - [Kernel configuration options](#kernel-configuration-options)
  - [Build the Xorg wsfb module](#build-the-xorg-wsfb-module)

## Screenshots and video

<table>
  <tr>
    <td width="50%" align="center">
      <a href="https://youtu.be/iFda9PB3n1w">
        <img src="screenshots/netbsd-amiga-warpgfx-x11-spinning-cube.png" width="100%" alt="X11 spinning-cube demo running on NetBSD/amiga with WarpGFX">
      </a>
      <br>
      <sub><strong>X11 spinning-cube demo</strong> — select the image to watch the video on YouTube. <a href="screenshots/netbsd-amiga-warpgfx-x11-spinning-cube.png">View full size</a>.</sub>
    </td>
    <td width="50%" align="center">
      <a href="screenshots/netbsd-amiga-warpgfx-test.png">
        <img src="screenshots/netbsd-amiga-warpgfx-test.png" width="100%" alt="WarpGFX display test running on NetBSD/amiga">
      </a>
      <br>
      <sub><strong>WarpGFX display test</strong> running on NetBSD/amiga. Select the image to view full size.</sub>
    </td>
  </tr>
  <tr>
    <td colspan="2" align="center">
      <a href="screenshots/netbsd-amiga-warpgfx-dmesg.png">
        <img src="screenshots/netbsd-amiga-warpgfx-dmesg.png" alt="NetBSD kernel messages showing the WarpGFX devices">
      </a>
      <br>
      <sub><strong>Kernel detection</strong> of the WarpGFX devices. Select the image to view full size.</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <a href="screenshots/warpgfx-font-terminus.png">
        <img src="screenshots/warpgfx-font-terminus.png" width="100%" alt="WarpGFX console using the Terminus-derived WarpConsole font">
      </a>
      <br>
      <sub><strong>WarpConsole font</strong> derived from Terminus Font. Select the image to view full size.</sub>
    </td>
    <td width="50%" align="center">
      <a href="screenshots/warpgfx-font-ibm.png">
        <img src="screenshots/warpgfx-font-ibm.png" width="100%" alt="WarpGFX console using the IBM VGA-style WarpConsole font">
      </a>
      <br>
      <sub><strong>WarpConsole VGA font</strong> with classic IBM CP437 glyphs. Select the image to view full size.</sub>
    </td>
  </tr>
  <tr>
    <td colspan="2" align="center">
      <a href="screenshots/warpgfx-font-ibm-ansi.png">
        <img src="screenshots/warpgfx-font-ibm-ansi.png" alt="IBM ANSI artwork displayed with the WarpConsole VGA CP437 font">
      </a>
      <br>
      <sub><strong>IBM ANSI artwork</strong> rendered with the WarpConsole VGA CP437 font. Select the image to view full size.</sub>
    </td>
  </tr>
</table>

## Performance testing

[x11perf](https://man.netbsd.org/x11perf.1) has been used to benchmark the driver improvements with the `rect100` and `copywinwin100` tests:

```shell
/usr/X11R7/bin/x11perf -sync -reps 100 -rect100
/usr/X11R7/bin/x11perf -sync -reps 100 -copywinwin100
```

Results are available in the `testing/x11perf` folder. The following table is a summary of the test:

| Test | Video mode | Chipset | EXA | Average result | Improvement |
| ---- | ---------- | ------- | --- | -------------- | ----------- |
| rect100 | 640x480 8 bit | AGA | No | 377.4 ops/sec | 1x (baseline) |
| copywinwin100 | 640x480 8 bit | AGA | No | 119.2 ops/sec | 1x (baseline) |
| rect100 | 1920x1080 16 bit | WarpGFX | No | 1010.0 ops/sec | 2.68x |
| copywinwin100 | 1920x1080 16 bit | WarpGFX | No | 113.0 ops/sec | 0.95x |
| rect100 | 1920x1080 16 bit | WarpGFX | Solid Copy | 4910.0 ops/sec | 13.01x |
| copywinwin100 | 1920x1080 16 bit | WarpGFX | Solid Copy | 275.0 ops/sec | 2.31x |

  - **Test**. The `x11perf` test.
  - **Video mode**. Display resolution and color depth used in the test.
  - **Chipset**. Whatever Amiga Custom Chips (AGA in this case) or Warp RTG was used.
  - **EXA**. If X11 EXA hardware acceleration was used and for which operations.
  - **Average results**. Average operations per second.
  - **Improvement**. Improvement compared to AGA as baseline.

## Warp firmware compatibility

Version map. Every result comes from testing on one Amiga 1200 (see [Known issues](#known-issues)); reports from other machines are welcome.

| WarpGFX | Release archives | Follows | Warp firmware 1768 | Warp firmware 2296 | Warp firmware 3076 |
| --- | --- | --- | --- | --- | --- |
| 1.0 | `*-warpgfx-1.0-*`: 68030/68040/68060, 1280x720 and 1920x1080 | `csgfx.card` 17.68 | Works at 1920x1080 | No picture at 1920x1080, the only mode tried; other modes not tested | Not supported: no pixel clock |
| 1.1 | `*-warpgfx-1.1-*`: 68040/68060, 640x480 and 1280x720 | `csgfx.card` 22.96 | Not tested | 1280x720 works, console and X with EXA. 640x480, 800x600, 1024x768, and 1280x1024 displayed during the diagnostic mode tests; the 640x480 release kernel has not been booted yet. 1920x1080 unreliable, see [Known issues](#known-issues) | Not supported: no pixel clock |
| 1.2 | `*-warpgfx-1.2-*`: 68040/68060, 640x480 and 1280x720 | `csgfx.card` 30.76 | Not tested | Same code path as 1.1 | 1280x720 works on NetBSD 11.1, console and X with EXA Solid and Copy; other modes not tested yet; see below |

Query the version of the running driver with `sysctl hw.warpgfx.version`, and the pixel clock interface it chose with `sysctl hw.warpgfx.clock` (`drp` on firmware 3076 and later, `slot` on older firmware).

### Firmware 3076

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

## Known issues

**1920x1080 with Warp firmware 2296.** These results come from testing on a single setup: an Amiga 1200 with a Warp 1260 (68060) on firmware 2296 and one monitor. The tests were run through an OSSC Pro scaler and repeated with the Warp connected directly to the monitor. One machine is not enough to say where the problem lies, so more testing is welcome.

- The WarpGFX 1.0 1920x1080 kernel, which had worked on firmware 1768, showed no picture after the update to 2296. The monitor stayed black, and the OSSC Pro reported "out of range" or no sync.
- WarpGFX 1.1 programs the register values that `csgfx.card` 22.96 uses. The [diagnostic tools](#diagnostic-tools) showed correct 1080p60 timing (59.97 Hz measured) and a locked 148.5 MHz pixel clock. Even so, the monitor kept the picture for about a second at most.
- Every mode on the 74.25 MHz clock or below held, including 1920x1080 at 30 Hz. Both modes on the 148.5 MHz clock, 1920x1080 at 60 Hz and at 50 Hz, dropped, whichever order the registers were written in.
- AmigaOS with `csgfx.card` 22.96 on the same machine did not display 1920x1080 either, with the Warp output set to DVI or HDMI; 1280x720 and 640x480 worked.
- On a later boot, the same WarpGFX 1.1 1920x1080 kernel did show a picture, with some flickering.

So far the problem has appeared only with the 148.5 MHz pixel clock, and it has not behaved the same on every boot. That is not enough data to tell which part of the chain is involved: the Warp board, its firmware, the cable, or the monitor. If you use firmware 2296 at 1920x1080, under NetBSD or AmigaOS, please [open an issue](https://github.com/cmilanf/netbsd-amiga-warpgfx/issues) describing what you see. Include your monitor, cable, and output setting (DVI or HDMI), and, under NetBSD, the output of `warpregs`, `warpvsync`, and `warptest-1080.sh`.

Meanwhile:

- the releases ship 1280x720 and 640x480 kernels;
- if 1920x1080 works on your setup, build a WarpGFX 1.1 1920x1080 kernel with `./scripts/build-releases.sh --modes 1080` (see [Build a subset](#build-a-subset));
- on firmware 1768, the WarpGFX 1.0 1920x1080 kernels work when testing on an Amiga 1200; WarpGFX 1.1 has not been tested on firmware 1768.

On firmware 3076 the 148.5 MHz clock comes from the reprogrammed video PLL instead of a fixed slot. Whether that changes the 1920x1080 result has not been tested yet; `warptest-1080.sh` from WarpGFX 1.2 runs the same comparison on firmware 3076.

**WarpGFX 1.2 on firmware 3076** was tested on an Amiga 1200 with a Warp 1260 (68060), NetBSD 11.1, and the 68060 1280x720 kernel: the kernel programs the video PLL (`hw.warpgfx.clock = drp`, firmware id `0x0123456a`), the console comes up at 1280x720p60, and Xorg uses wsdisplay EXA Solid and Copy acceleration. The pixel clock sequence was also checked by running the `csgfx.card` 30.76 routines in a 68040 emulator against a simulated PLL: for every mode, WarpGFX writes exactly the same register sequence. The other modes have not been tried on hardware with firmware 3076 yet; please report results, with the `dmesg | grep warpgfx` lines and the output of `warpregs`.

## Releases

Prebuilt kernel/module bundles are published on the [GitHub releases page](https://github.com/cmilanf/netbsd-amiga-warpgfx/releases). There is one release per WarpGFX version and target NetBSD version, tagged and titled `warpgfx-<warpgfx-version>-netbsd-<version>`:

| Release tag | WarpGFX | NetBSD base | Marked |
| ----------- | ------- | ----------- | ------ |
| `warpgfx-1.2-netbsd-11.1` | 1.2 (Warp firmware 3076 and 2296) | NetBSD 11.1 (netbsd-11 branch, 11.1_STABLE) | Latest (full release) |
| `warpgfx-1.2-netbsd-current` | 1.2 (Warp firmware 3076 and 2296) | NetBSD-current (11.99.x) | Prerelease |
| `warpgfx-1.1-netbsd-11.0` | 1.1 (Warp firmware 2296) | NetBSD 11.0 (netbsd-11 branch, 11.0_STABLE) | Full release |
| `warpgfx-1.1-netbsd-current` | 1.1 (Warp firmware 2296) | NetBSD-current (11.99.x) | Prerelease |
| `warpgfx-11.0` | 1.0 (Warp firmware 1768) | NetBSD 11.0 (netbsd-11 branch, 11.0_STABLE) | Full release |
| `warpgfx-current` | 1.0 (Warp firmware 1768) | NetBSD-current (11.99.x) | Prerelease |

The WarpGFX 1.0 releases predate this naming and keep their original tags. See the [version map](#warp-firmware-compatibility) to choose between 1.0 and 1.1.

Each release contains, for every CPU and 16-bit resolution, both a `.tar.gz` and a `.lha` archive:

```text
netbsd-amiga-<version>-warpgfx-<warpgfx-version>-<cpu>-<resolution>.{tar.gz,lha}
```

- `<version>` is the NetBSD version: `11.1` or `current` (`11.0` for WarpGFX 1.1 and earlier).
- `<warpgfx-version>` is the WarpGFX driver version, e.g. `1.2`.
- `<cpu>` is `68040` or `68060`, the CPUs fitted to Warp accelerators.
- `<resolution>` is the console/X resolution: `640x480` or `1280x720` (1920x1080 has been unreliable with firmware 2296 when testing on an Amiga 1200; see [Known issues](#known-issues)).

Each archive holds a single top-level directory containing the kernel (`netbsd-warpgfx`), the accelerated Xorg driver (`wsfb_drv.so.0`), the [diagnostic tools](#diagnostic-tools) in `diag/`, and `BUILD-INFO.txt`, which records the `src`/`xsrc` commits, CPU, WarpGFX options, and SHA-256 hashes for the kernel, the driver, and every diagnostic binary. A `SHA256SUMS-<version>.txt` in the release lists the checksum of every archive. Kernels are built reproducibly (`MKREPRO`), so a given archive's contents are deterministic.

The WarpGFX driver version is not printed at boot; query it on the running system with:

```sh
sysctl hw.warpgfx.version
```

Pick a release matching your Warp firmware and NetBSD version, using the `-current` release if you track `-current`. Match the archive to your CPU and preferred resolution. Every binary archive ships the matching `netbsd-warpgfx` kernel, the release's accelerated Xorg `wsfb_drv.so.0` module, and `BUILD-INFO.txt`; WarpGFX 1.1 and later archives also ship the `diag/` tools.

If you need the driver to apply for a NetBSD version not covered in releases, proceed to the [build a subset](#build-a-subset) section.

## Install

Installation is performed on the Amiga. Always keep a known-good fallback before replacing a working kernel or module.

### Install the kernel

1. Download the archive matching your CPU and resolution from the [release](#releases), and verify it against the release's `SHA256SUMS-<version>.txt`:

   ```sh
   sha256 -q netbsd-amiga-11.1-warpgfx-1.2-68060-1280x720.tar.gz
   ```

2. Extract it. Both formats yield the same layout:

   ```sh
   tar xzf netbsd-amiga-11.1-warpgfx-1.2-68060-1280x720.tar.gz
   # or, on AmigaOS/with lha: lha x netbsd-amiga-11.1-warpgfx-1.2-68060-1280x720.lha
   ```

   This produces:

   ```text
   netbsd-amiga-11.1-warpgfx-1.2-68060-1280x720/
   ├── netbsd-warpgfx
   ├── wsfb_drv.so.0
   ├── BUILD-INFO.txt
   └── diag/
       ├── README.md
       ├── warpregs, warpvsync, warpclkmon, warpreg, warpmode, warpredraw
       └── warptest-common.sh, warptest-modes.sh, warptest-1080.sh
   ```

3. Keep your current working kernel as a fallback, then place the new `netbsd-warpgfx` where your Amiga bootblock or AmigaOS `loadbsd` setup loads it. Test it without removing the known-good kernel.

4. After booting, confirm the driver attached and check its version:

   ```sh
   dmesg | grep -i warp
   sysctl hw.warpgfx.version hw.warpgfx.clock
   ```

### Install the Xorg wsfb module

The accelerated Xorg support is the standard `wsfb` driver rebuilt with the WarpGFX EXA backend; there is no Warp-specific Xorg module. Use `wsfb_drv.so.0` from the same selected and extracted archive as the kernel so it matches that NetBSD release.

Stop X, change to the extracted archive directory, back up the installed module, and install the archive's module as root:

```sh
cd netbsd-amiga-11.1-warpgfx-1.2-68060-1280x720
cp /usr/X11R7/lib/modules/drivers/wsfb_drv.so.0 \
   /usr/X11R7/lib/modules/drivers/wsfb_drv.so.0.backup
install -m 0555 ./wsfb_drv.so.0 \
   /usr/X11R7/lib/modules/drivers/wsfb_drv.so.0
```

Retain the previous module as a fallback. If you built from source instead of using a release archive, install the module from that build's output directory in the same way.

### Configure and verify Xorg

Once installed, configure Xorg editing the file `/etc/X11/xorg.conf`:

```text
Section "Device"
    Identifier "WarpGFX"
    Driver "wsfb"
    Option "Device" "/dev/ttyE0"
    Option "ShadowFB" "false"
    Option "Accel" "true"
    Option "HWCursor" "false"
EndSection
```

After starting X, verify the active paths:

```sh
grep -E 'wsdisplay EXA|ShadowFB' /var/log/Xorg.0.log
dmesg | grep -E 'warpqspi|console/wsfb acceleration'
```

The expected Xorg message is:

```text
Using wsdisplay EXA fill/copy acceleration
```

If acceleration causes a regression, `Option "Accel" "false"` selects the already working direct wsfb path without rebuilding.

### Install the optional wscons fonts

The optional [`extras/wscons-fonts`](extras/wscons-fonts/) bundle provides, for each of the 640x480, 1280x720, and 1920x1080 kernels, an ISO font that fills the screen exactly at 80 columns plus a classic VGA raw-CP437 font for an 80x25 ANSI/BBS console. It uses the named screen types exported by the WarpGFX kernel driver:

| Kernel mode | ISO screen and font | Raw CP437 screen and font |
| ----------- | ------------------- | ------------------------- |
| 640x480 | `80x30`, NetBSD's own Terminus 8x16 (`ter-116n.wsf`) | `80x25`, 8x16 |
| 1280x720 | `80x24`, WarpConsole 16x30 | `80x25`, 16x28 |
| 1920x1080 | `80x27`, WarpConsole 24x40 | `80x25`, 24x40 |

Install the bundle on the Amiga:

```sh
cd extras/wscons-fonts
./install.sh --dry-run
# Then run as root:
./install.sh
```

The installer places fonts under `/usr/local/share/wscons/fonts` and a complete offline reproducibility bundle under `/usr/local/share/doc/warpgfx-wscons-fonts`.

Manually merge the desired directives from the example matching your kernel's mode: [`wscons-640x480.conf.example`](extras/wscons-fonts/wscons-640x480.conf.example), [`wscons-1280x720.conf.example`](extras/wscons-fonts/wscons-1280x720.conf.example), or [`wscons-1920x1080.conf.example`](extras/wscons-fonts/wscons-1920x1080.conf.example). Each keeps ttyE0 unchanged as the recovery console, configures E1-E3 as exact-fit ISO screens, and configures E4 as a classic VGA raw-CP437 `80x25` screen. The `80x24` and `80x30` screen types need WarpGFX 1.1 or newer. When you change kernel modes, switch to the matching example as well. WarpGFX 1.0 panics with an MMU fault in `vcons_eraserows` when a font is too large for its screen, for example the 1920x1080 example on a 1280x720 kernel. WarpGFX 1.1 shrinks that screen to the largest geometry that fits (53x18 in that case).

## Diagnostic tools

The [`diag/`](diag/) directory contains small NetBSD/amiga programs that show what the Warp display hardware is actually doing, independently of what the monitor shows. Prebuilt binaries are in every release archive under `diag/`; [`diag/README.md`](diag/README.md) covers each tool, building them natively or by cross-compiling, and safety.

- Read-only, usable on any kernel: `warpregs` dumps and decodes the display registers (mode, timing, pixel clock, sync polarity; on firmware 3076 it decodes the frequency programmed into the video PLL), `warpvsync` measures the real refresh rate, and `warpclkmon` watches the pixel clock for loss of lock.
- Writing, for testing: `warpreg` reads or writes one register, `warpmode` programs a complete mode and fills the screen with a colour, `warpredraw` restores the text console, and `warptest-modes.sh` and `warptest-1080.sh` cycle through modes so you can note which ones a monitor accepts.

All of them need root. The writing tools also need `kern.securelevel` 0 or lower, which on NetBSD 11 means booting a test kernel built with the `insecure` WarpGFX build token (see [Single end-to-end build](#single-end-to-end-build)); keep a normal kernel as the default. The tools only ever map the 4 KiB display block of the Warp control registers, never the mailbox AmigaOS uses to talk to the Warp.

## Building

The recommended way to produce kernels is using the `scripts/build-releases.sh` script, which builds every target NetBSD release for every CPU and video mode from verified per-release patches, then optionally packages and publishes them exactly like the [releases](#releases) above. The script drives the lower-level [single build](#single-end-to-end-build). `build-releases.sh` must run on a **NetBSD host**; patch generation is portable, and completed artifacts can be packaged on any host with the required archive tools.

The scripts and their generated inputs flow as follows:

```text
src/ and xsrc/ overlays
        +
scripts/canonical-patch-config.sh
        |
        |  create-canonical-patches.sh
        |  (portable; run after changing an overlay)
        v
patches/canonical/*
        +
scripts/create-release-patches.conf
        |
        |  create-release-patches.sh
        |  (portable; rebases and verifies each release)
        v
patches/<label>/*
        |
        |  build-releases.sh                         [NetBSD host]
        |    `-- calls build-netbsd-amiga.sh for each release x CPU x mode
        v
output/<label>/<cpu>-<mode>/
        |  netbsd-warpgfx
        |  wsfb_drv.so.0
        |  BUILD-INFO.txt
        |
        |  create-dist-packages.sh
        v
output/dist/*  -- optional --publish -->  GitHub Releases
```

For a normal build from an unchanged clone, begin with `create-release-patches.sh`: the checked-in canonical patches already exist. Maintainers who change files under `src/` or `xsrc/` must first run `create-canonical-patches.sh` and then regenerate the release patches.

NetBSD sources include a powerful toolchain supporting cross-building. You can use an `amd64` NetBSD install to compile the kernel for `amiga`. Since compiling the kernel and Xorg wsfb driver is a compute intensive task, I recommend using modern hardware and spare the Amiga from the task. Follow these steps from a NetBSD machine:

1. Clone this repository and enter it:

   ```sh
   git clone https://github.com/cmilanf/netbsd-amiga-warpgfx.git
   cd netbsd-amiga-warpgfx
   ```

2. Generate the verified patches for all configured NetBSD releases. This command works on NetBSD, Linux, and macOS:

   ```sh
   ./scripts/create-release-patches.sh
   ```

   The patches are written to `patches/<release>/`.

3. On a **NetBSD host**, check the build plan and build all release, CPU, and video-mode combinations:

   ```sh
   ./scripts/build-releases.sh --dry-run
   ./scripts/build-releases.sh
   ```

4. Get the resulting kernel and Xorg module from:

   ```text
   output/<release>/<cpu>-<mode>/netbsd-warpgfx
   output/<release>/<cpu>-<mode>/wsfb_drv.so.0
   ```

5. Optionally package the binaries into installable `.tar.gz` and `.lha` archives:

   ```sh
   ./scripts/create-dist-packages.sh
   ```

   The archives are written to `output/dist/`. This command does not upload anything unless `--publish` is explicitly added.

### Target releases

The canonical patches target a single upstream base. To ship the driver against several NetBSD releases at once, `scripts/create-release-patches.conf` lists each target as `LABEL|SRC_COMMIT|XSRC_COMMIT`:

```text
netbsd-11.1|<src commit>|<xsrc commit>
netbsd-current|<src commit>|<xsrc commit>
```

`scripts/create-release-patches.sh` three-way rebases the canonical patches onto each release's `src` and `xsrc` commits and writes a verified per-release patch set under `patches/<label>/` (`netbsd-src-warpgfx.patch`, `netbsd-xsrc-warpgfx-wsfb-exa.patch`, a repinned `canonical-patch-config.sh`, `SHA256.txt`, and `RELEASE-INFO.txt`):

```sh
./scripts/create-release-patches.sh            # all active releases
./scripts/create-release-patches.sh --only netbsd-current
```

It is non-destructive: it never rewrites the canonical patches under `patches/canonical/` or overlays, verifies forward and reverse application plus an exact tree match for every release, and reports a rebase conflict for a release rather than emitting an unverified patch. This step needs only Git and a SHA-256 tool, so it also runs on Linux and macOS.

Because the release commits come from the NetBSD GitHub mirrors, which expose branches rather than release tags, the commit for each label pins an exact point on that branch; the version string in `sys/sys/param.h` at each commit is recorded in `create-release-patches.conf` for provenance. A release whose surrounding upstream context has diverged too far to rebase cleanly is left out of the manifest rather than carried as a hand-maintained exception.

### Creating releases

`scripts/build-releases.sh` builds every active release against each CPU and video mode. For each release it runs a full build (with neither `--no-xorg` nor `--only-kernel`) until one combination successfully produces both the kernel and accelerated `wsfb_drv.so.0`. Later combinations reuse the release's module and build kernels with `--only-kernel`; if a full build fails, the next combination attempts another full build. Every successful output directory contains `netbsd-warpgfx`, `wsfb_drv.so.0`, the cross-compiled `diag/` tools, and `BUILD-INFO.txt` with the SHA-256 hashes of all of them. `RELEASE-SUMMARY.txt` lists the kernel and driver SHA-256 for each successful combination.

```sh
./scripts/build-releases.sh --dry-run              # print the planned builds
./scripts/build-releases.sh -j 8 \
  --work-dir "$HOME/warpgfx-release-build" \
  --output  "$HOME/warpgfx-release-repo/output"
```

Defaults are every active release (`netbsd-11.1` and `netbsd-current`) x `68040 68060` x `480 720` (eight kernel/module combinations for two releases). Pass `--cpus 68030` to build a 68030 kernel; `build-netbsd-amiga.sh` still supports it. A failed combination is recorded and the release build continues; the script exits non-zero if any combination failed.

When the patches have changed since a previous run (for example after editing the driver and regenerating them), pass `--reset-sources`. On the first combination of each release it discards cached source edits and reapplies the current patch, preserving the cached cross-tools and objects:

```sh
./scripts/build-releases.sh -j 8 --reset-sources
```

### Build a subset

Restrict any axis to build only what you need:

```sh
./scripts/build-releases.sh --releases netbsd-current --cpus 68060 --modes 1080
```

`--releases`, `--cpus`, and `--modes` each take a space-separated list.

### Package and publish releases

`scripts/create-dist-packages.sh` packages the release kernel/module combinations into per-combination archives and (optionally) publishes them as GitHub releases. It requires nonempty `<input>/<label>/<cpu>-<mode>/netbsd-warpgfx` and `wsfb_drv.so.0` files (default input `output/`) and writes, for every combination, both a `.tar.gz` and a `.lha`:

```text
netbsd-amiga-<version>-warpgfx-<warpgfx-version>-<cpu>-<resolution>.{tar.gz,lha}
```

`<version>` is the release label without its `netbsd-` prefix (`11.1`, `current`), `<warpgfx-version>` is the driver version (from `WARPGFX_VERSION` in the driver header, or `--driver-version`), and `<resolution>` is the pixel geometry mapped from the `WARPGFX_MODE` token (`720`→`1280x720`, `1080`→`1920x1080`, and so on). Each archive holds a single top-level directory with the kernel (named `netbsd-warpgfx` by default; change with `--kernel-name`), `wsfb_drv.so.0` installed with mode `0555`, the `diag/` tools, and `BUILD-INFO.txt` containing the artifact hashes. A combination without `diag/` tools is rejected. A `SHA256SUMS-<version>.txt` accompanies each version's archives. Building archives requires `tar`, `gzip`, and an `lha` implementation; publishing additionally requires an authenticated `gh`.

Building archives is always local and safe. Uploading happens only with `--publish`; without it the script builds every archive and prints the exact `gh` commands it would run:

```sh
./scripts/create-dist-packages.sh                     # build archives + dry-run
./scripts/create-dist-packages.sh --publish           # create/update GitHub releases
./scripts/create-dist-packages.sh --releases netbsd-current --formats "tar.gz"
```

Each WarpGFX version and NetBSD version pair becomes one GitHub release, tagged and titled `warpgfx-<warpgfx-version>-netbsd-<version>` (for example `warpgfx-1.2-netbsd-11.1`; `--tag-prefix` selects `<prefix><version>` instead), containing that version's archives plus its `SHA256SUMS`. RC and `current` versions are marked prerelease automatically (override with `--stable`/`--prerelease`). The WarpGFX driver version in the tag, title, and notes comes from `WARPGFX_VERSION` in the driver header (override with `--driver-version`), and the notes remind readers it is queryable with `sysctl hw.warpgfx.version`. Re-running `--publish` updates that release's notes and clobbers changed assets, so moving the `current` pin and rebuilding refreshes its release in place. A new driver version creates new releases and leaves the older ones, and their checksums, untouched.

## Advanced Building

This section covers the lower-level tools used by the release build: the single end-to-end build script, the patch-generation and rebase tooling, the source-of-truth configuration, manual kernel configuration, and building the Xorg module by hand.

`build-netbsd-amiga.sh` and `build-releases.sh` are supported only on NetBSD and reject other hosts. The maintenance scripts `create-canonical-patches.sh`, `update-canonical-patches.sh`, and `create-release-patches.sh` use POSIX `/bin/sh` and are supported on NetBSD, Linux, and macOS. They require Git 2.25 or newer for sparse-checkout and partial-clone support, plus one available SHA-256 command: `sha256`, `shasum`, or `sha256sum`.

### Repository layout and sources

- `src/` and `xsrc/`: the modified files at their complete upstream-relative paths — every modified file, not copies of all untouched files in the very large upstream repositories.
- `patches/canonical/netbsd-src-warpgfx.patch` and `patches/canonical/netbsd-xsrc-warpgfx-wsfb-exa.patch`: complete canonical patches for clean source trees at the pins in `scripts/canonical-patch-config.sh`.
- `scripts/canonical-patch-config.sh`: the single machine-readable source of truth for upstream URLs, pinned base commits, and the managed path lists. Always update pins and paths here, never hard-code them elsewhere. Its managed path lists are whitespace-delimited, so managed paths must not contain whitespace or shell wildcard characters. It is sourced configuration, not a standalone command.
- `patches/canonical/SHA256.txt`: SHA-256 checksums for the two canonical patch files (regenerated by the scripts).
- `scripts/create-release-patches.conf` and `patches/<label>/`: the multi-release manifest and generated per-release patch sets (see [Target releases](#target-releases)).
- `extras/wscons-fonts/`: optional reproducible exact-fit ISO and VGA raw-CP437 80x25 console fonts for 640x480, 1280x720, and 1920x1080, a non-destructive installer, per-mode example configurations, validation, and separately scoped font licenses.
- `diag/`: the diagnostic tools, their build files, and their documentation. They are not part of the NetBSD overlay or the patches.
- `scripts/extract-csgfx-drp.py`: maintainer tool that runs the pixel clock routines of a local copy of `csgfx.card` in a 68040 emulator (Python `unicorn` module) and prints the video PLL records used in `warpgfxreg.h` and `diag/warpdiag.h`. Use it to check the tables against a newer `csgfx.card`; the AmigaOS driver itself is not part of this repository.
- `ATTRIBUTIONS.md`: authorship, provenance, and licensing record.

The clean base commits are the unmodified upstream revisions against which the patches are generated. Their immutable commit IDs are in `scripts/canonical-patch-config.sh`. To clone the official mirrors and check out those exact bases:

```sh
. ./scripts/canonical-patch-config.sh
git clone "$SRC_URL" "$HOME/netbsd-amiga-warpgfx-build/src"
git -C "$HOME/netbsd-amiga-warpgfx-build/src" checkout "$SRC_BASE"
git clone "$XSRC_URL" "$HOME/netbsd-amiga-warpgfx-build/xsrc"
git -C "$HOME/netbsd-amiga-warpgfx-build/xsrc" checkout "$XSRC_BASE"
```

Do not apply a complete patch to a tree that already contains an earlier WarpGFX patch.

### Single end-to-end build

`scripts/build-netbsd-amiga.sh` is the individual builder that the release builder drives. On a NetBSD host it checks the build environment and Git package, verifies the patches against their checksums, fetches the pinned `src` and `xsrc` commits, builds amiga tools, the kernel, and Xorg, cross-compiles the [diagnostic tools](#diagnostic-tools), and copies the kernel, the accelerated `wsfb` module, and `diag/` into `output/`:

```sh
./scripts/build-netbsd-amiga.sh
```

Select a CPU-specific kernel configuration and WarpGFX options when needed:

```sh
./scripts/build-netbsd-amiga.sh --cpu 68060 \
  --warpgfx console,accel,mode=720,no-debug --jobs 2
```

`--cpu` accepts `68030`, `68040`, or `68060`. It generates a small kernel configuration that includes `WSCONS` and disables the other CPU options (and their FPU/SP options — see [Kernel configuration options](#kernel-configuration-options)); NetBSD then selects the appropriate compiler flags automatically. Omitting `--cpu` preserves NetBSD's default amiga CPU support. WarpGFX option tokens default to `console,accel,mode=720,no-debug`; supported `mode=` values are `480`, `600`, `720`, `768`, `1024`, `1080`, and, for Warp firmware 3076 and later, `1050` (1680x1050) and `1360` (1360x768). `debug` adds the driver's attach-time register dumps. `insecure` adds `options INSECURE`, which runs the kernel at securelevel -1 so root can write the Warp registers with the diagnostic tools; build such a kernel only for testing, and never make it the default boot kernel of a networked system. Run the script with `--help` for the full list of tokens, workspace, and output controls.

The diagnostic tools are compiled with the workspace's NetBSD/amiga cross-compiler against its destination tree, so they need a workspace in which one full build has run; `--only-kernel` builds reuse it. A `--no-xorg` build does not populate that tree and skips them with a note. `--no-diag` skips them explicitly. Their SHA-256 hashes are recorded in `BUILD-INFO.txt`.

Kernel builds are reproducible by default: the script passes `MKREPRO=yes`, preventing the kernel version string from embedding the build username, hostname, timestamp, and object directory. Pass `--non-reproducible` to restore NetBSD's traditional version string with those host details. The generated version object is refreshed on every run so switching modes cannot reuse stale metadata from the persistent build cache.

Use `--only-kernel` when an Xorg rebuild is unnecessary:

```sh
./scripts/build-netbsd-amiga.sh --only-kernel --cpu 68060 \
  --warpgfx console,accel,mode=720,no-debug
```

Kernel-only mode requires an existing `tools-amiga` cache from a previous full build. It reuses those cross-tools without running the tools target, executes only the kernel build target, and writes the kernel plus `BUILD-INFO.txt` to `output/`. It does not build the Xorg distribution or `wsfb` driver. An existing `output/wsfb_drv.so.0` is left unchanged and is not listed in the new build metadata. `--no-xorg` builds the cross-tools and kernel but skips the Xorg distribution, which is useful when bootstrapping a fresh workspace without needing an Xorg module. On a fresh workspace, run one full build, or a `--no-xorg` build, before using `--only-kernel`.

The default workspace, `~/netbsd-amiga-warpgfx-build`, is persistent. The first run downloads the pinned `src` and `xsrc` commits and builds all artifacts; later runs validate those commits and the exact WarpGFX patch state, then use NetBSD's update mode to rebuild only what changed. Existing workspaces created by earlier versions of this script are accepted when their source trees match the pinned commits and patches. If the repository patches changed, `--reset-sources` validates the cached checkouts, runs `git reset --hard` and `git clean -fd` only inside the workspace's `src` and `xsrc` trees, and reapplies the current patches while preserving `obj-amiga` and `tools-amiga`. This intentionally discards any edits in those cached source trees. A workspace lock prevents concurrent builds from sharing objects. If the configured revisions changed, the source trees contain edits that must be preserved, or a stale lock remains after an interrupted host, use a new `--work-dir`; remove `.build-lock` manually only after confirming no build is running.

NetBSD-generated object and tool files embed absolute source, object, and tool paths. Do not rename a populated build workspace if its caches must remain reusable; `--reset-sources` does not rewrite those cached paths. If a workspace has already moved, retain the original path as a symlink to the new physical directory and continue passing the original path to `--work-dir` for the lifetime of that cache. Otherwise remove `obj-amiga` and `tools-amiga` and rebuild them at the new path.

The build script also accepts release-override flags used by the release builder: `--config FILE` selects a `canonical-patch-config.sh` (pinned bases) to source, `--src-patch FILE`/`--xsrc-patch FILE` select the patches to apply, and `--checksums FILE` selects the `SHA256.txt` to verify them against. Defaults reproduce the standard behavior against the canonical patches under `patches/canonical/`. The script builds without installing anything and prints kernel, Xorg module, rollback, configuration, and verification guidance when it completes.

### Regenerate the canonical patches

Edit managed files directly under `src/` and `xsrc/`, preserving their paths, then run:

```sh
./scripts/create-canonical-patches.sh
```

The script sparsely fetches the pinned clean commits, overlays the vendored files, checks whitespace, verifies normal and reverse patch application, and updates both canonical patches and `patches/canonical/SHA256.txt`. After changing the driver, regenerate the per-release patch sets too (see [Target releases](#target-releases)).

### Rebase onto newer NetBSD bases

First commit or revert changes to the managed overlays, patches, configuration, and checksum file. Preview a rebase onto the current HEAD of each official mirror without changing this repository:

```sh
./scripts/update-canonical-patches.sh --latest --dry-run
```

If it succeeds, perform the update:

```sh
./scripts/update-canonical-patches.sh --latest
```

For a reproducible selected pair instead of moving HEADs:

```sh
./scripts/update-canonical-patches.sh --src SRC_COMMIT --xsrc XSRC_COMMIT
```

The updater verifies that the existing patches reproduce all vendored files, resolves targets to full commit IDs, requires fast-forward history by default, and cherry-picks each patch as a synthetic commit onto its new base. It rejects changes outside the managed path lists, unsupported deletions or file-type changes, whitespace errors, and any result that fails forward/reverse application or exact tree comparison. Both repositories must pass before a rollback-protected transaction replaces overlays, patches, pins, and checksums.

On a merge conflict the script changes no repository files and retains its temporary Git trees for inspection. `--keep-temp` also retains successful work; `--allow-non-fast-forward` permits a history rewrite only when explicitly requested. A clean textual rebase does not prove source or ABI compatibility: build the amiga kernel and Xorg wsfb module before publishing. Also note that `src` and `xsrc` mirror HEADs are resolved independently and may not represent an atomically published pair; explicit reviewed commits are preferable for a release.

### Apply patches to clean trees

```sh
cd "$HOME/netbsd-amiga-warpgfx-build/src"
git apply --check /path/to/netbsd-amiga-warpgfx/patches/canonical/netbsd-src-warpgfx.patch
git apply /path/to/netbsd-amiga-warpgfx/patches/canonical/netbsd-src-warpgfx.patch

cd "$HOME/netbsd-amiga-warpgfx-build/xsrc"
git apply --check /path/to/netbsd-amiga-warpgfx/patches/canonical/netbsd-xsrc-warpgfx-wsfb-exa.patch
git apply /path/to/netbsd-amiga-warpgfx/patches/canonical/netbsd-xsrc-warpgfx-wsfb-exa.patch
```

For non-Git source trees, use `patch -p1 < patch-file` instead. Use the canonical patches for a tree at the pinned base, or a release's patch set under `patches/<label>/` for that release's `src`/`xsrc` commits.

### Kernel configuration options

The base kernel configuration is `$HOME/netbsd-amiga-warpgfx-build/src/sys/arch/amiga/conf/WSCONS`, which includes `GENERIC`. To build a CPU-specific kernel, create a derived configuration alongside it; selecting a single CPU makes the NetBSD build system supply the correct compiler flags. For example, a M68060-only configuration `WSCONS060`:

```text
include "arch/amiga/conf/WSCONS"

# Generate code exclusively for the Motorola 68060.
no options M68020
no options M68030
no options M68040

# 68040-only and generic FPU support are unnecessary.
no options FPSP
no options FPU_EMULATE
```

Follow the same procedure for M68030 or M68040. Notice that M68020 lacks an MMU, so it would require a M68851 to work with NetBSD, a configuration that no Amiga computer featured.

When you disable `M68060`, also disable the 68060 software support package with `no options M060SP`. `M060SP` (enabled in `GENERIC`, "required for 060") compiles `netbsd060sp.S`, which references the `buserr60` handler that only exists when `M68060` is defined; leaving `M060SP` on in a 68030- or 68040-only kernel fails at link with `undefined reference to buserr60`. `scripts/build-netbsd-amiga.sh` already emits `no options M060SP` for its `--cpu 68030` and `--cpu 68040` configurations and keeps it for `--cpu 68060`.

The FPU support options are also CPU-specific, and the build script sets them accordingly. `FPSP` (the 68040 floating-point support package) emulates the transcendental instructions the 68040 FPU traps rather than implementing in hardware; it is kept only for `--cpu 68040` and disabled for 68030 and 68060. `FPU_EMULATE` (full software FPU) is kept only for `--cpu 68030`, whose CPU has no on-chip FPU and may run without a 68881/68882; it is disabled for 68040 and 68060, which have integrated FPUs. The 68060 uses neither and relies on `M060SP` for its unimplemented instructions.

The relevant WarpGFX options in `WSCONS` are:

```text
warpgfx* at zbus?
options  WARPGFX_CONSOLE
options  WARPGFX_ACCEL
options  WARPGFX_MODE=720
#options WARPGFX_DEBUG
```

Supported 16-bit mode values are `480`, `600`, `720`, `768`, `1024`, `1080`, `1050` (1680x1050), and `1360` (1360x768); on Warp firmware 2296 `1080` does not display (see [Known issues](#known-issues)), and `1050` and `1360` need firmware 3076 or later. A `1050` or `1360` kernel on older firmware attaches without a display and says so in `dmesg`. Whatever the mode, the driver exports the named wscons screen types `80x24`, `80x25`, `80x27`, and `80x30` in addition to the default full-screen geometry; fixed-geometry screens are centred. Omitting `WARPGFX_DEBUG` suppresses register dumps; normal device and acceleration status lines remain. The driver software version (`WARPGFX_VERSION` in `sys/arch/amiga/dev/warpgfxreg.h`) is not printed at boot; it is exposed as the read-only sysctl `hw.warpgfx.version`.

Build a derived configuration directly with `build.sh`:

```sh
cd "$HOME/netbsd-amiga-warpgfx-build/src"
./build.sh -m amiga \
  -O "$HOME/netbsd-amiga-warpgfx-build/obj-amiga" \
  -T "$HOME/netbsd-amiga-warpgfx-build/tools-amiga" \
  -V MKREPRO=yes \
  -j2 kernel=WSCONS060
```

`MKREPRO=yes` omits host-specific provenance from the kernel version string. Leave out `-V MKREPRO=yes` only when the traditional build username, hostname, timestamp, and object path are intentionally wanted. Keep the currently working kernel available as a fallback before installing the new one.

### Build the Xorg wsfb module

Full build:

```sh
cd "$HOME/netbsd-amiga-warpgfx-build/src"
./build.sh -m amiga \
  -O "$HOME/netbsd-amiga-warpgfx-build/obj-amiga" \
  -T "$HOME/netbsd-amiga-warpgfx-build/tools-amiga" \
  -D "$HOME/netbsd-amiga-warpgfx-build/obj-amiga/destdir.amiga" \
  -X "$HOME/netbsd-amiga-warpgfx-build/xsrc" \
  -x -u -j2 distribution
```

Targeted rebuild, when the destination tree already has the required Xorg headers and libraries:

```sh
cd "$HOME/netbsd-amiga-warpgfx-build/src/external/mit/xorg/server/drivers/xf86-video-wsfb"
env DESTDIR="$HOME/netbsd-amiga-warpgfx-build/obj-amiga/destdir.amiga" \
    X11SRCDIR="$HOME/netbsd-amiga-warpgfx-build/xsrc" \
    MKX11=yes \
    "$HOME/netbsd-amiga-warpgfx-build/tools-amiga/bin/nbmake-amiga" cleandir dependall install
```

The resulting module is normally:

```text
$HOME/netbsd-amiga-warpgfx-build/obj-amiga/destdir.amiga/usr/X11R7/lib/modules/drivers/wsfb_drv.so.0
```

Install and configure it as described in [Install the Xorg wsfb module](#install-the-xorg-wsfb-module) and [Configure and verify Xorg](#configure-and-verify-xorg). Stop X before replacing the installed module and retain the previous module as a fallback.
