/*	$NetBSD$	*/

/*-
 * Copyright (c) 2026 Carlos Milán Figueredo
 * with assistance from OpenAI gpt-5.6-sol, Kiro, and Anthropic Claude Opus 5.5
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _AMIGA_DEV_WARPGFXREG_H_
#define _AMIGA_DEV_WARPGFXREG_H_

/*
 * WarpGFX driver software version.
 *
 * This is the version of this driver, independent of the NetBSD base it is
 * built against and of any (unread) Warp board firmware.  It is available
 * through the read-only hw.warpgfx.version sysctl.
 */
#define WARPGFX_VERSION		"1.2"

/*
 * CS-Lab Warp GFX interface.
 *
 * These definitions were derived from the public Zorro configuration
 * interface and from observing the register accesses made by csgfx.card
 * 17.68 (Warp firmware 1768), 22.96 (Warp firmware 2296), and 30.76 (Warp
 * firmware 3076).  Names for registers whose exact hardware name is not
 * known are intentionally descriptive rather than authoritative.
 *
 * Firmware 2296 changes observed in csgfx.card 22.96:
 *  - pixel clock 0 is now 25.175 MHz (it was 31.5 MHz), so 640x480 uses
 *    standard 60 Hz timing instead of the former 75 Hz timing;
 *  - the mode register carries per-mode sync polarity in bits 0 and 1;
 *  - after a pixel-clock change the mode register commit bit is pulsed.
 * Timing, pitch, clock, and commit values for 800x600, 1280x720,
 * 1280x1024, and 1920x1080 are identical in both versions; 1024x768 gains
 * negative sync polarity.
 *
 * Firmware 3076 changes observed in csgfx.card 30.76:
 *  - the eight fixed pixel-clock slots selected through
 *    WARPGFX_REG_CLOCK_CONTROL are gone.  The driver programs the FPGA's
 *    video PLL, a Xilinx 7-series MMCM with a 200 MHz reference, through
 *    its dynamic reconfiguration port (DRP): it holds the PLL in reset,
 *    rewrites 23 PLL registers, releases the reset, and waits for lock;
 *  - csgfx.card refuses to run unless WARPGFX_REG_FIRMWARE_ID reads at
 *    least WARPGFX_FIRMWARE_ID_DRP and WARPGFX_CLOCK_DRP_PRESENT is set;
 *  - a NOP (68040/68060 pipeline synchronisation) precedes the blitter
 *    status poll and every DRP data read;
 *  - new 1680x1050 and 1360x768 modes (plus doubled 640x360 and 960x540,
 *    not used here).
 * The mode timing, pitch, sync, commit, blitter, and interrupt register
 * values of the modes above are identical to csgfx.card 22.96.
 */

/* Zorro IDs. */
#define WARPGFX_MANID			0x1400
#define WARPGFX_PRODID_FB		100
#define WARPGFX_PRODID_REG		101
#define WARPGFX_PRODID_FLASH		102

/* Address-space sizes advertised by AutoConfig. */
#define WARPGFX_FB_APERTURE_SIZE	0x02000000U	/* 32 MiB */
#define WARPGFX_FB_USABLE_SIZE		0x01800000U	/* 24 MiB */
#define WARPGFX_REG_SIZE		0x00010000U	/* 64 KiB */

/* Supported 16-bit console modes (values used by WARPGFX_MODE). */
#define WARPGFX_MODE_480P		480
#define WARPGFX_MODE_600P		600
#define WARPGFX_MODE_720P		720
#define WARPGFX_MODE_768P		768
#define WARPGFX_MODE_1024P		1024
#define WARPGFX_MODE_1080P		1080
#define WARPGFX_MODE_1050P		1050	/* 1680x1050, firmware 3076 */
#define WARPGFX_MODE_1360X768		1360	/* 1360x768, firmware 3076 */
#define WARPGFX_DEPTH			16

/* Main display-control registers. */
#define WARPGFX_REG_FB_OFFSET		0x0000
#define WARPGFX_REG_FORMAT_PITCH	0x0004

/* 2D engine descriptor and status registers. */
#define WARPGFX_REG_BLT_SRC_ADDRESS	0x0008
#define WARPGFX_REG_BLT_DST_ADDRESS	0x000c
#define WARPGFX_REG_BLT_SRC_XY		0x0010
#define WARPGFX_REG_BLT_DST_XY		0x0014
#define WARPGFX_REG_BLT_SIZE		0x0018
#define WARPGFX_REG_BLT_COLOR		0x001c
#define WARPGFX_REG_BLT_COMMAND		0x0020
#define WARPGFX_REG_BLT_STATUS		0x0024
#define WARPGFX_REG_BLT_SRC_STRIDE	0x0028
#define WARPGFX_REG_BLT_DST_STRIDE	0x002c
#define WARPGFX_BLT_STATUS_BUSY_MASK	0x00000019U
#define WARPGFX_BLT_COMMAND_COPY_16	0x00000005U
#define WARPGFX_BLT_COMMAND_FILL_16	0x00000006U

#define WARPGFX_REG_OUTPUT_AUX		0x0030

/* Display timing bank. */
#define WARPGFX_REG_H_ACTIVE		0x0100
#define WARPGFX_REG_H_TIMING_1		0x0104
#define WARPGFX_REG_H_TIMING_2		0x0108
#define WARPGFX_REG_V_ACTIVE		0x010c
#define WARPGFX_REG_V_TIMING_1		0x0110
#define WARPGFX_REG_V_TIMING_2		0x0114
#define WARPGFX_REG_HV_TOTAL		0x0118
#define WARPGFX_REG_MODE_COMMIT		0x011c
#define WARPGFX_REG_SCALE_CONTROL	0x0128

/* WARPGFX_REG_SCALE_CONTROL bits (SetSprite and SetGC in csgfx.card). */
#define WARPGFX_SCALE_SPRITE_ENABLE	0x00000001U
#define WARPGFX_SCALE_SPRITE_DOUBLE	0x00000002U
#define WARPGFX_SCALE_FACTOR_MASK	0x0000003cU

/* Pixel-clock selector, lock status, and interrupt control. */
#define WARPGFX_REG_CLOCK_STATUS	0x0200
#define WARPGFX_REG_CLOCK_CONTROL	0x0204
#define WARPGFX_REG_INTERRUPT_STATUS	0x0208
#define WARPGFX_REG_INTERRUPT_CONTROL	0x020c
#define WARPGFX_CLOCK_SELECT_MASK	0x00000007U	/* firmware < 3076 */
#define WARPGFX_CLOCK_READY		0x00000002U

/*
 * Video PLL dynamic reconfiguration port (firmware 3076 and later).
 *
 * Writing a 7-bit PLL register address to WARPGFX_REG_DRP_ADDRESS selects
 * it; a read of WARPGFX_REG_DRP_DATA returns its 16-bit contents and a
 * write stores them.  WARPGFX_CLOCK_DRP_ERROR reports a DRP access that
 * timed out.  WARPGFX_CLOCK_PLL_RESET in WARPGFX_REG_CLOCK_CONTROL holds
 * the PLL in reset while it is reprogrammed, and WARPGFX_CLOCK_READY
 * reports lock again once it is released.
 */
#define WARPGFX_REG_DRP_ADDRESS		0x0210
#define WARPGFX_REG_DRP_DATA		0x0214
#define WARPGFX_REG_VIDEO_SWITCH	0x0218	/* SetSwitch(FALSE) only */
#define WARPGFX_DRP_ADDRESS_MASK	0x0000007fU
#define WARPGFX_DRP_DATA_MASK		0x0000ffffU
#define WARPGFX_CLOCK_DRP_ERROR		0x00000001U	/* status */
#define WARPGFX_CLOCK_DRP_PRESENT	0x00000004U	/* status */
#define WARPGFX_CLOCK_PLL_RESET		0x00000008U	/* control */
#define WARPGFX_DRP_RECORDS		23
#define WARPGFX_DRP_LOCK_POLLS		100000	/* as csgfx.card 30.76 */

/*
 * Firmware identification word.  csgfx.card 30.76 treats a value below
 * WARPGFX_FIRMWARE_ID_DRP as firmware too old for the DRP clock interface.
 */
#define WARPGFX_REG_FIRMWARE_ID		0x5000
#define WARPGFX_FIRMWARE_ID_DRP		0x01234569U

/*
 * Values csgfx.card writes to WARPGFX_REG_INTERRUPT_CONTROL from
 * SetInterrupt(): 3 enables the vertical-blank interrupt (INT2), 2 disables
 * it.  Its INT2 handler rewrites the register after seeing bit 0 of
 * WARPGFX_REG_INTERRUPT_STATUS, apparently to acknowledge the interrupt.
 */
#define WARPGFX_INTERRUPT_VBLANK_OFF	0x00000002U
#define WARPGFX_INTERRUPT_VBLANK_ON	0x00000003U

/*
 * Pixel-clock slot indices of firmware 2296 and older, from the
 * csgfx.card 22.96 clock table:
 * 0 = 25.175, 1 = 40, 2 = 65, 3 = 74.25, 4 = 108, 5 = 148.5 MHz.
 * The control value written is the index with bit 4 set.
 */
#define WARPGFX_480P_CLOCK_SELECT	0x00000000U
#define WARPGFX_480P_CLOCK_CONTROL	0x00000010U
#define WARPGFX_600P_CLOCK_SELECT	0x00000001U
#define WARPGFX_600P_CLOCK_CONTROL	0x00000011U
#define WARPGFX_720P_CLOCK_SELECT	0x00000003U
#define WARPGFX_720P_CLOCK_CONTROL	0x00000013U
#define WARPGFX_768P_CLOCK_SELECT	0x00000002U
#define WARPGFX_768P_CLOCK_CONTROL	0x00000012U
#define WARPGFX_1024P_CLOCK_SELECT	0x00000004U
#define WARPGFX_1024P_CLOCK_CONTROL	0x00000014U
#define WARPGFX_1080P_CLOCK_SELECT	0x00000005U
#define WARPGFX_1080P_CLOCK_CONTROL	0x00000015U

/* Other register banks. */
#define WARPGFX_REG_PALETTE_BASE	0x0800
#define WARPGFX_REG_COMMAND		0x0c00
#define WARPGFX_REG_COMMAND_RESET	0x0c04

/*
 * 640x480p60 (25.175 MHz, 800x525 total), 16-bit big-endian R5G6B5.
 * Firmware 2296 runs pixel clock 0 at 25.175 MHz; csgfx.card 17.68 used
 * 640x480 at about 75 Hz on a 31.5 MHz clock 0.
 */
#define WARPGFX_480P_FORMAT_PITCH	0x14078050U
#define WARPGFX_480P_H_ACTIVE		0x00000280U
#define WARPGFX_480P_H_TIMING_1		0x00280320U
#define WARPGFX_480P_H_TIMING_2		0x002902f0U
#define WARPGFX_480P_V_ACTIVE		0x000001e0U
#define WARPGFX_480P_V_TIMING_1		0x001e020dU
#define WARPGFX_480P_V_TIMING_2		0x001ea1ecU
#define WARPGFX_480P_HV_TOTAL		0x0020d320U
#define WARPGFX_480P_SYNC \
	(WARPGFX_MODE_SYNC_NEG_H | WARPGFX_MODE_SYNC_NEG_V)

/* 800x600, 16-bit big-endian R5G6B5 mode values. */
#define WARPGFX_600P_FORMAT_PITCH	0x19096064U
#define WARPGFX_600P_H_ACTIVE		0x00000320U
#define WARPGFX_600P_H_TIMING_1		0x00320420U
#define WARPGFX_600P_H_TIMING_2		0x003483c8U
#define WARPGFX_600P_V_ACTIVE		0x00000258U
#define WARPGFX_600P_V_TIMING_1		0x00258274U
#define WARPGFX_600P_V_TIMING_2		0x0025925dU
#define WARPGFX_600P_HV_TOTAL		0x00274420U
#define WARPGFX_600P_SYNC		0x00000000U

/* 1280x720, 16-bit big-endian R5G6B5 mode values. */
#define WARPGFX_720P_FORMAT_PITCH	0x280b40a0U
#define WARPGFX_720P_H_ACTIVE		0x00000500U
#define WARPGFX_720P_H_TIMING_1		0x00500672U
#define WARPGFX_720P_H_TIMING_2		0x0056e596U
#define WARPGFX_720P_V_ACTIVE		0x000002d0U
#define WARPGFX_720P_V_TIMING_1		0x002d02eeU
#define WARPGFX_720P_V_TIMING_2		0x002d52daU
#define WARPGFX_720P_HV_TOTAL		0x002ee672U
#define WARPGFX_720P_SYNC		0x00000000U

/* 1024x768, 16-bit big-endian R5G6B5 mode values. */
#define WARPGFX_768P_FORMAT_PITCH	0x200c0080U
#define WARPGFX_768P_H_ACTIVE		0x00000400U
#define WARPGFX_768P_H_TIMING_1		0x00400540U
#define WARPGFX_768P_H_TIMING_2		0x004184a0U
#define WARPGFX_768P_V_ACTIVE		0x00000300U
#define WARPGFX_768P_V_TIMING_1		0x00300326U
#define WARPGFX_768P_V_TIMING_2		0x00303309U
#define WARPGFX_768P_HV_TOTAL		0x00326540U
#define WARPGFX_768P_SYNC \
	(WARPGFX_MODE_SYNC_NEG_H | WARPGFX_MODE_SYNC_NEG_V)

/* 1280x1024, 16-bit big-endian R5G6B5 mode values. */
#define WARPGFX_1024P_FORMAT_PITCH	0x281000a0U
#define WARPGFX_1024P_H_ACTIVE		0x00000500U
#define WARPGFX_1024P_H_TIMING_1	0x00500698U
#define WARPGFX_1024P_H_TIMING_2	0x005305a0U
#define WARPGFX_1024P_V_ACTIVE		0x00000400U
#define WARPGFX_1024P_V_TIMING_1	0x0040042aU
#define WARPGFX_1024P_V_TIMING_2	0x00401404U
#define WARPGFX_1024P_HV_TOTAL		0x0042a698U
#define WARPGFX_1024P_SYNC		0x00000000U

/* 1920x1080p60, 16-bit big-endian R5G6B5 mode values. */
#define WARPGFX_1080P_FORMAT_PITCH	0x3c10e0f0U
#define WARPGFX_1080P_H_ACTIVE		0x00000780U
#define WARPGFX_1080P_H_TIMING_1	0x00780898U
#define WARPGFX_1080P_H_TIMING_2	0x007d8804U
#define WARPGFX_1080P_V_ACTIVE		0x00000438U
#define WARPGFX_1080P_V_TIMING_1	0x00438465U
#define WARPGFX_1080P_V_TIMING_2	0x0043c441U
#define WARPGFX_1080P_HV_TOTAL		0x00465898U
#define WARPGFX_1080P_SYNC		0x00000000U

/*
 * 1680x1050p60 (CVT reduced blanking, 119 MHz, 1840x1080 total, +h -v),
 * 16-bit big-endian R5G6B5.  Firmware 3076 and later only: there is no
 * 119 MHz slot in the older fixed clock table.
 */
#define WARPGFX_1050P_FORMAT_PITCH	0x349068d2U
#define WARPGFX_1050P_H_ACTIVE		0x00000690U
#define WARPGFX_1050P_H_TIMING_1	0x00690730U
#define WARPGFX_1050P_H_TIMING_2	0x006c06e0U
#define WARPGFX_1050P_V_ACTIVE		0x0000041aU
#define WARPGFX_1050P_V_TIMING_1	0x0041a438U
#define WARPGFX_1050P_V_TIMING_2	0x0041d423U
#define WARPGFX_1050P_HV_TOTAL		0x00438730U
#define WARPGFX_1050P_SYNC		WARPGFX_MODE_SYNC_NEG_V

/*
 * 1360x768p60 (VESA DMT, 85.5 MHz, 1792x795 total), 16-bit big-endian
 * R5G6B5.  Firmware 3076 and later only.
 */
#define WARPGFX_1360X768_FORMAT_PITCH	0x2a8c00aaU
#define WARPGFX_1360X768_H_ACTIVE	0x00000550U
#define WARPGFX_1360X768_H_TIMING_1	0x00550700U
#define WARPGFX_1360X768_H_TIMING_2	0x00590600U
#define WARPGFX_1360X768_V_ACTIVE	0x00000300U
#define WARPGFX_1360X768_V_TIMING_1	0x0030031bU
#define WARPGFX_1360X768_V_TIMING_2	0x00303309U
#define WARPGFX_1360X768_HV_TOTAL	0x0031b700U
#define WARPGFX_1360X768_SYNC		0x00000000U

/*
 * Video PLL DRP records, { PLL register, bits to keep, bits to set }, in
 * the order csgfx.card 30.76 writes them: each register is read, ANDed
 * with the keep mask, ORed with the value, and written back.  These are
 * the records csgfx.card 30.76 computes for each pixel clock, extracted
 * with scripts/extract-csgfx-drp.py; the comment above each gives the
 * frequency it programs and the MMCM input divider D, fractional feedback
 * multiplier M, and output divider O: the pixel clock (CLKOUT2) is
 * 200 MHz * M / (D * 5 * O) and CLKOUT1 runs at five times that rate.
 */
/* 25175000 Hz requested, 25176471 Hz programmed: D 17, M 53.500, O 5 */
#define WARPGFX_DRP_25175000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0083 }, \
	{ 0x0b, 0xfc00, 0x0080 }, { 0x0c, 0x1000, 0x030d }, \
	{ 0x0d, 0xfc00, 0x0080 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x3000 }, { 0x16, 0xc000, 0x2209 }, \
	{ 0x14, 0x1000, 0x069a }, { 0x15, 0x8000, 0x4800 }, \
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 }, \
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x1800 }, \
	{ 0x4f, 0x666f, 0x0100 }

/* 40000000 Hz requested, 40000000 Hz programmed: D 1, M 6.000, O 6 */
#define WARPGFX_DRP_40000000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x00c3 }, \
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x03cf }, \
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x0000 }, { 0x16, 0xc000, 0x1041 }, \
	{ 0x14, 0x1000, 0x00c3 }, { 0x15, 0x8000, 0x0000 }, \
	{ 0x18, 0xfc00, 0x03e8 }, { 0x19, 0x8000, 0x4401 }, \
	{ 0x1a, 0x8000, 0x47e9 }, { 0x4e, 0x66ff, 0x9800 }, \
	{ 0x4f, 0x666f, 0x8900 }

/* 65000000 Hz requested, 65000000 Hz programmed: D 1, M 4.875, O 3 */
#define WARPGFX_DRP_65000000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0042 }, \
	{ 0x0b, 0xfc00, 0x0080 }, { 0x0c, 0x1000, 0x01c8 }, \
	{ 0x0d, 0xfc00, 0x0080 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x1c00 }, { 0x16, 0xc000, 0x1041 }, \
	{ 0x14, 0x1000, 0x0041 }, { 0x15, 0x8000, 0x7c00 }, \
	{ 0x18, 0xfc00, 0x03e8 }, { 0x19, 0x8000, 0x2c01 }, \
	{ 0x1a, 0x8000, 0x2fe9 }, { 0x4e, 0x66ff, 0x1900 }, \
	{ 0x4f, 0x666f, 0x1900 }

/* 74250000 Hz requested, 74250000 Hz programmed: D 10, M 37.125, O 2 */
#define WARPGFX_DRP_74250000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 }, \
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 }, \
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x2400 }, { 0x16, 0xc000, 0x0145 }, \
	{ 0x14, 0x1000, 0x0491 }, { 0x15, 0x8000, 0x1800 }, \
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 }, \
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 }, \
	{ 0x4f, 0x666f, 0x1000 }

/* 85500000 Hz requested, 85500000 Hz programmed: D 5, M 21.375, O 2 */
#define WARPGFX_DRP_85500000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 }, \
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 }, \
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x2800 }, { 0x16, 0xc000, 0x2083 }, \
	{ 0x14, 0x1000, 0x028a }, { 0x15, 0x8000, 0x3800 }, \
	{ 0x18, 0xfc00, 0x01db }, { 0x19, 0x8000, 0x7c01 }, \
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x9000 }, \
	{ 0x4f, 0x666f, 0x0100 }

/* 108000000 Hz requested, 108000000 Hz programmed: D 5, M 27.000, O 2 */
#define WARPGFX_DRP_108000000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 }, \
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 }, \
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x0000 }, { 0x16, 0xc000, 0x2083 }, \
	{ 0x14, 0x1000, 0x034e }, { 0x15, 0x8000, 0x0080 }, \
	{ 0x18, 0xfc00, 0x015e }, { 0x19, 0x8000, 0x7c01 }, \
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 }, \
	{ 0x4f, 0x666f, 0x1000 }

/* 119000000 Hz requested, 119000000 Hz programmed: D 5, M 29.750, O 2 */
#define WARPGFX_DRP_119000000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 }, \
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 }, \
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x3800 }, { 0x16, 0xc000, 0x2083 }, \
	{ 0x14, 0x1000, 0x038e }, { 0x15, 0x8000, 0x6800 }, \
	{ 0x18, 0xfc00, 0x0145 }, { 0x19, 0x8000, 0x7c01 }, \
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 }, \
	{ 0x4f, 0x666f, 0x1000 }

/* 148500000 Hz requested, 148500000 Hz programmed: D 10, M 37.125, O 1 */
#define WARPGFX_DRP_148500000 \
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 }, \
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 }, \
	{ 0x0b, 0xfc00, 0x0040 }, { 0x0c, 0x1000, 0x0083 }, \
	{ 0x0d, 0xfc00, 0x0080 }, { 0x0e, 0x1000, 0x0cb2 }, \
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 }, \
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 }, \
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 }, \
	{ 0x13, 0xc000, 0x2400 }, { 0x16, 0xc000, 0x0145 }, \
	{ 0x14, 0x1000, 0x0491 }, { 0x15, 0x8000, 0x1800 }, \
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 }, \
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 }, \
	{ 0x4f, 0x666f, 0x1000 }

/*
 * WARPGFX_REG_MODE_COMMIT bits.
 *
 * Bit 7 selects the Warp framebuffer instead of the external/native input.
 * Bit 3 selects 16-bit pixels (bit 4 would select 32-bit).  Writing the
 * value with bit 2 set and then clear commits the programmed mode; firmware
 * 2296 csgfx.card also issues that pulse after every pixel-clock change.
 * Bits 0 and 1 are new in csgfx.card 22.96: it sets both for 640x480 and
 * 1024x768, only bit 1 for 640x400, and neither for 800x600, 1280x720,
 * 1280x1024, or 1920x1080, matching negative vertical and horizontal sync
 * polarity of the standard VESA/CEA timings.
 */
#define WARPGFX_MODE_FB_SELECT		0x00000080U
#define WARPGFX_MODE_FORMAT_16		0x00000008U
#define WARPGFX_MODE_COMMIT_PULSE	0x00000004U
#define WARPGFX_MODE_SYNC_NEG_H		0x00000002U
#define WARPGFX_MODE_SYNC_NEG_V		0x00000001U
#define WARPGFX_MODE_SYNC_MASK \
	(WARPGFX_MODE_SYNC_NEG_H | WARPGFX_MODE_SYNC_NEG_V)

#endif /* _AMIGA_DEV_WARPGFXREG_H_ */
