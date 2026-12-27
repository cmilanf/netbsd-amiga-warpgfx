/*
 * Copyright (c) 2026, Carlos Milán Figueredo
 * SPDX-License-Identifier: BSD-2-Clause
 * Developed with assistance from Kiro and Anthropic Claude Opus 5.5.
 *
 * Shared helpers for the WarpGFX diagnostic tools.
 *
 * The tools access the CS-Lab Warp GFX through /dev/mem.  The physical
 * addresses are taken from the kernel's Zorro attach messages
 * ("man/pro 5120/100" framebuffer, "man/pro 5120/101" control registers),
 * so they follow whatever AutoConfig assigned on the running machine.  The
 * WARPGFX_FB_PA and WARPGFX_REG_PA environment variables override them.
 *
 * Only the 4 KiB display block of the control aperture is ever mapped.
 * The Warp communication mailbox at offset 0x1000 and above, used by
 * AmigaOS cswarp.library, is deliberately out of reach.
 *
 * Warp firmware 3076 and later set the pixel clock by reprogramming the
 * video PLL through its dynamic reconfiguration port (DRP) instead of
 * selecting one of the older fixed clock slots.  The tools follow the
 * running WarpGFX kernel's choice (sysctl hw.warpgfx.clock) and otherwise
 * the DRP-present flag of the clock block; WARPGFX_CLOCK=drp or slot
 * overrides both.
 */

#ifndef WARPDIAG_H
#define WARPDIAG_H

#include <sys/types.h>
#include <sys/mman.h>
#include <sys/sysctl.h>

#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define WARPDIAG_MANID		5120
#define WARPDIAG_PRODID_FB	100
#define WARPDIAG_PRODID_REG	101

/* Display block of the control aperture; the mailbox starts at 0x1000. */
#define WARPDIAG_REG_WINDOW	0x1000UL
/* Usable framebuffer memory reported by csgfx.card. */
#define WARPDIAG_FB_USABLE	0x01800000UL

/* Register offsets (see sys/arch/amiga/dev/warpgfxreg.h). */
#define WARPDIAG_FB_OFFSET	0x000
#define WARPDIAG_FORMAT_PITCH	0x004
#define WARPDIAG_BLT_STATUS	0x024
#define WARPDIAG_OUTPUT_AUX	0x030
#define WARPDIAG_H_ACTIVE	0x100
#define WARPDIAG_V_ACTIVE	0x10c
#define WARPDIAG_HV_TOTAL	0x118
#define WARPDIAG_MODE		0x11c
#define WARPDIAG_SCALE		0x128
#define WARPDIAG_CLOCK_STATUS	0x200
#define WARPDIAG_CLOCK_CONTROL	0x204
#define WARPDIAG_INT_STATUS	0x208
#define WARPDIAG_INT_CONTROL	0x20c

#define WARPDIAG_DRP_ADDRESS	0x210
#define WARPDIAG_DRP_DATA	0x214

#define WARPDIAG_CLOCK_DRP_ERROR	0x00000001U	/* status */
#define WARPDIAG_CLOCK_READY	0x00000002U
#define WARPDIAG_CLOCK_DRP_PRESENT	0x00000004U	/* status */
#define WARPDIAG_CLOCK_PLL_RESET	0x00000008U	/* control */
#define WARPDIAG_VSYNC		0x00000002U	/* WARPDIAG_INT_STATUS */

/* Pixel clocks listed by csgfx.card 22.96 (firmware 2296), in Hz. */
static const unsigned long warpdiag_clock_hz[6] = {
	25175000UL, 40000000UL, 65000000UL,
	74250000UL, 108000000UL, 148500000UL,
};

/* Video PLL reference clock (firmware 3076 and later). */
#define WARPDIAG_PLL_REF_HZ	200000000UL
#define WARPDIAG_DRP_RECORDS	23

/*
 * Video PLL DRP records { register, bits to keep, bits to set }, as
 * computed by csgfx.card 30.76; the same tables as in
 * sys/arch/amiga/dev/warpgfxreg.h (see scripts/extract-csgfx-drp.py).
 */
struct warpdiag_drp {
	uint8_t addr;
	uint16_t keep;
	uint16_t value;
};


/* 25176471 Hz: D 17, M 53.500, O 5 */
static const struct warpdiag_drp warpdiag_drp_25175000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0083 },
	{ 0x0b, 0xfc00, 0x0080 }, { 0x0c, 0x1000, 0x030d },
	{ 0x0d, 0xfc00, 0x0080 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x3000 }, { 0x16, 0xc000, 0x2209 },
	{ 0x14, 0x1000, 0x069a }, { 0x15, 0x8000, 0x4800 },
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x1800 },
	{ 0x4f, 0x666f, 0x0100 }
};

/* 40000000 Hz: D 1, M 6.000, O 6 */
static const struct warpdiag_drp warpdiag_drp_40000000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x00c3 },
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x03cf },
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x0000 }, { 0x16, 0xc000, 0x1041 },
	{ 0x14, 0x1000, 0x00c3 }, { 0x15, 0x8000, 0x0000 },
	{ 0x18, 0xfc00, 0x03e8 }, { 0x19, 0x8000, 0x4401 },
	{ 0x1a, 0x8000, 0x47e9 }, { 0x4e, 0x66ff, 0x9800 },
	{ 0x4f, 0x666f, 0x8900 }
};

/* 65000000 Hz: D 1, M 4.875, O 3 */
static const struct warpdiag_drp warpdiag_drp_65000000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0042 },
	{ 0x0b, 0xfc00, 0x0080 }, { 0x0c, 0x1000, 0x01c8 },
	{ 0x0d, 0xfc00, 0x0080 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x1c00 }, { 0x16, 0xc000, 0x1041 },
	{ 0x14, 0x1000, 0x0041 }, { 0x15, 0x8000, 0x7c00 },
	{ 0x18, 0xfc00, 0x03e8 }, { 0x19, 0x8000, 0x2c01 },
	{ 0x1a, 0x8000, 0x2fe9 }, { 0x4e, 0x66ff, 0x1900 },
	{ 0x4f, 0x666f, 0x1900 }
};

/* 74250000 Hz: D 10, M 37.125, O 2 */
static const struct warpdiag_drp warpdiag_drp_74250000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 },
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 },
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x2400 }, { 0x16, 0xc000, 0x0145 },
	{ 0x14, 0x1000, 0x0491 }, { 0x15, 0x8000, 0x1800 },
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 },
	{ 0x4f, 0x666f, 0x1000 }
};

/* 85500000 Hz: D 5, M 21.375, O 2 */
static const struct warpdiag_drp warpdiag_drp_85500000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 },
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 },
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x2800 }, { 0x16, 0xc000, 0x2083 },
	{ 0x14, 0x1000, 0x028a }, { 0x15, 0x8000, 0x3800 },
	{ 0x18, 0xfc00, 0x01db }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x9000 },
	{ 0x4f, 0x666f, 0x0100 }
};

/* 108000000 Hz: D 5, M 27.000, O 2 */
static const struct warpdiag_drp warpdiag_drp_108000000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 },
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 },
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x0000 }, { 0x16, 0xc000, 0x2083 },
	{ 0x14, 0x1000, 0x034e }, { 0x15, 0x8000, 0x0080 },
	{ 0x18, 0xfc00, 0x015e }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 },
	{ 0x4f, 0x666f, 0x1000 }
};

/* 108125000 Hz: D 8, M 43.250, O 2 */
static const struct warpdiag_drp warpdiag_drp_108125000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 },
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 },
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x2800 }, { 0x16, 0xc000, 0x0104 },
	{ 0x14, 0x1000, 0x0555 }, { 0x15, 0x8000, 0x2800 },
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0800 },
	{ 0x4f, 0x666f, 0x8000 }
};

/* 119000000 Hz: D 5, M 29.750, O 2 */
static const struct warpdiag_drp warpdiag_drp_119000000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 },
	{ 0x0b, 0xfc00, 0x0000 }, { 0x0c, 0x1000, 0x0145 },
	{ 0x0d, 0xfc00, 0x0000 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x3800 }, { 0x16, 0xc000, 0x2083 },
	{ 0x14, 0x1000, 0x038e }, { 0x15, 0x8000, 0x6800 },
	{ 0x18, 0xfc00, 0x0145 }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 },
	{ 0x4f, 0x666f, 0x1000 }
};

/* 148500000 Hz: D 10, M 37.125, O 1 */
static const struct warpdiag_drp warpdiag_drp_148500000[WARPDIAG_DRP_RECORDS] = {
	{ 0x28, 0x0000, 0xffff }, { 0x09, 0x8000, 0x0000 },
	{ 0x08, 0x1000, 0x0cb2 }, { 0x0a, 0x1000, 0x0041 },
	{ 0x0b, 0xfc00, 0x0040 }, { 0x0c, 0x1000, 0x0083 },
	{ 0x0d, 0xfc00, 0x0080 }, { 0x0e, 0x1000, 0x0cb2 },
	{ 0x0f, 0xfc00, 0x0000 }, { 0x10, 0x1000, 0x0cb2 },
	{ 0x11, 0xfc00, 0x0000 }, { 0x06, 0x1000, 0x0cb2 },
	{ 0x07, 0xc000, 0x0000 }, { 0x12, 0x1000, 0x0cb2 },
	{ 0x13, 0xc000, 0x2400 }, { 0x16, 0xc000, 0x0145 },
	{ 0x14, 0x1000, 0x0491 }, { 0x15, 0x8000, 0x1800 },
	{ 0x18, 0xfc00, 0x00fa }, { 0x19, 0x8000, 0x7c01 },
	{ 0x1a, 0x8000, 0x7fe9 }, { 0x4e, 0x66ff, 0x0900 },
	{ 0x4f, 0x666f, 0x1000 }
};

struct warpdiag {
	int fd;
	int writable;
	unsigned long reg_pa;
	volatile uint32_t *reg;
};

#define WARPDIAG_RD(d, off)	((d)->reg[(off) / 4])
#define WARPDIAG_WR(d, off, v)	((d)->reg[(off) / 4] = (uint32_t)(v))

/*
 * Return the physical address printed for Zorro product PRODID in a kernel
 * message stream, or 0.  The last match wins, so the current boot's line is
 * used if a log holds several boots.
 */
static inline unsigned long
warpdiag_scan(FILE *fp, int prodid)
{
	char line[512], key[32], *k, *p, *end;
	unsigned long found = 0, value;
	size_t keylen;

	snprintf(key, sizeof(key), "man/pro %d/%d", WARPDIAG_MANID, prodid);
	keylen = strlen(key);
	while (fgets(line, sizeof(line), fp) != NULL) {
		if ((k = strstr(line, key)) == NULL)
			continue;
		/* Reject longer product numbers such as 5120/1010. */
		if (k[keylen] != ':' && k[keylen] != ' ' &&
		    k[keylen] != '\n' && k[keylen] != '\0')
			continue;
		*k = '\0';
		if ((p = strstr(line, "pa 0x")) == NULL)
			continue;
		errno = 0;
		value = strtoul(p + 3, &end, 16);
		if (errno == 0 && end != p + 3 && value != 0)
			found = value;
	}
	return found;
}

static inline unsigned long
warpdiag_find_pa(int prodid)
{
	const char *var, *env;
	unsigned long pa = 0;
	char *end;
	FILE *fp;

	var = prodid == WARPDIAG_PRODID_FB ? "WARPGFX_FB_PA" : "WARPGFX_REG_PA";
	if ((env = getenv(var)) != NULL && *env != '\0') {
		errno = 0;
		pa = strtoul(env, &end, 0);
		if (errno != 0 || *end != '\0' || pa == 0 || (pa & 0xfff) != 0)
			errx(2, "%s must be a page-aligned physical address", var);
		return pa;
	}

	if ((fp = fopen("/var/run/dmesg.boot", "r")) != NULL) {
		pa = warpdiag_scan(fp, prodid);
		fclose(fp);
	}
	if (pa == 0 && (fp = popen("/sbin/dmesg", "r")) != NULL) {
		pa = warpdiag_scan(fp, prodid);
		pclose(fp);
	}
	if (pa == 0)
		errx(1, "Zorro product %d/%d not found in the kernel messages; "
		    "set %s", WARPDIAG_MANID, prodid, var);
	return pa;
}

static inline void
warpdiag_open(struct warpdiag *d, int writable)
{
	void *va;

	d->writable = writable;
	d->reg_pa = warpdiag_find_pa(WARPDIAG_PRODID_REG);
	d->fd = open("/dev/mem", writable ? O_RDWR : O_RDONLY);
	if (d->fd == -1) {
		if (writable && (errno == EPERM || errno == EACCES))
			errx(1, "/dev/mem: %s; register writes need root and "
			    "kern.securelevel <= 0 (see diag/README.md)",
			    strerror(errno));
		err(1, "/dev/mem");
	}
	va = mmap(NULL, WARPDIAG_REG_WINDOW,
	    PROT_READ | (writable ? PROT_WRITE : 0), MAP_SHARED, d->fd,
	    (off_t)d->reg_pa);
	if (va == MAP_FAILED)
		err(1, "mmap control registers at 0x%lx", d->reg_pa);
	d->reg = va;
}

/* Map the first LEN bytes of the framebuffer; LEN is limited to 24 MiB. */
static inline volatile uint32_t *
warpdiag_map_fb(struct warpdiag *d, size_t len)
{
	unsigned long pa;
	void *va;

	if (len == 0 || len > WARPDIAG_FB_USABLE)
		errx(2, "framebuffer mapping must be 1..%lu bytes",
		    WARPDIAG_FB_USABLE);
	pa = warpdiag_find_pa(WARPDIAG_PRODID_FB);
	va = mmap(NULL, len, PROT_READ | (d->writable ? PROT_WRITE : 0),
	    MAP_SHARED, d->fd, (off_t)pa);
	if (va == MAP_FAILED)
		err(1, "mmap framebuffer at 0x%lx", pa);
	return va;
}

static inline void
warpdiag_close(struct warpdiag *d)
{
	munmap((void *)(uintptr_t)d->reg, WARPDIAG_REG_WINDOW);
	close(d->fd);
}

/* Parse an unsigned number (decimal, 0x hex, or 0 octal) or exit. */
static inline unsigned long
warpdiag_number(const char *s)
{
	unsigned long v;
	char *end;

	errno = 0;
	v = strtoul(s, &end, 0);
	if (*s == '\0' || *end != '\0' || errno != 0)
		errx(2, "invalid number: %s", s);
	return v;
}

/*
 * Nonzero when the pixel clock is set through the video PLL DRP.  The
 * firmware identification word that csgfx.card also checks lies outside
 * the mapped display block, so the running kernel's choice is used first.
 */
static inline int
warpdiag_has_drp(struct warpdiag *d)
{
	char method[16];
	size_t len = sizeof(method);
	const char *env;
	uint32_t status;

	if ((env = getenv("WARPGFX_CLOCK")) != NULL && *env != '\0') {
		if (strcmp(env, "drp") == 0)
			return 1;
		if (strcmp(env, "slot") == 0)
			return 0;
		errx(2, "WARPGFX_CLOCK must be drp or slot");
	}
	if (sysctlbyname("hw.warpgfx.clock", method, &len, NULL, 0) == 0) {
		if (strcmp(method, "drp") == 0)
			return 1;
		if (strcmp(method, "slot") == 0)
			return 0;
	}
	status = WARPDIAG_RD(d, WARPDIAG_CLOCK_STATUS);
	return status != 0xffffffffU &&
	    (status & WARPDIAG_CLOCK_DRP_PRESENT) != 0;
}

/* Read one video PLL register; -1 if the DRP access timed out. */
static inline int
warpdiag_drp_read(struct warpdiag *d, unsigned addr, uint16_t *valuep)
{
	uint32_t value;

	WARPDIAG_WR(d, WARPDIAG_DRP_ADDRESS, addr & 0x7f);
	__asm volatile("nop" ::: "memory");
	value = WARPDIAG_RD(d, WARPDIAG_DRP_DATA);
	if (WARPDIAG_RD(d, WARPDIAG_CLOCK_STATUS) & WARPDIAG_CLOCK_DRP_ERROR)
		return -1;
	*valuep = (uint16_t)value;
	return 0;
}

/*
 * Divider of one MMCM output or feedback counter, in eighths, from its two
 * DRP registers (Xilinx XAPP888 layout).  FRAC_OK allows the fractional
 * form used by the feedback counter.  0 if the encoding is not understood.
 */
static inline unsigned
warpdiag_mmcm_div8(uint16_t reg1, uint16_t reg2, int frac_ok)
{
	unsigned high = (reg1 >> 6) & 0x3f, low = reg1 & 0x3f;
	unsigned sum = high + low, frac, wf_rise, odd, oaf, c;

	if (reg2 & 0x0040)		/* NO_COUNT: divide by 1 */
		return 8;
	if (!frac_ok || (reg2 & 0x0800) == 0)	/* FRAC_EN */
		return 8 * sum;
	frac = (reg2 >> 12) & 7;
	wf_rise = (reg2 >> 10) & 1;
	for (odd = 0; odd < 2; odd++) {
		oaf = 8 * odd + frac;
		c = (oaf <= 9) + (oaf <= 8);
		if (((sum + c) & 1) != 0 || ((oaf >= 1 && oaf <= 8) != wf_rise))
			continue;
		return 8 * (sum + c + odd) + frac;
	}
	return 0;
}

/*
 * Pixel clock programmed into the video PLL, in Hz, or 0 if the PLL
 * registers cannot be read or decoded.  D is register 0x16, M the
 * feedback counter (0x14/0x15), and the pixel clock output CLKOUT2
 * (0x0c/0x0d).
 */
static inline unsigned long
warpdiag_drp_hz(struct warpdiag *d)
{
	uint16_t r[5];
	static const unsigned addr[5] = { 0x16, 0x14, 0x15, 0x0c, 0x0d };
	unsigned div, m8, o8, i;

	for (i = 0; i < 5; i++)
		if (warpdiag_drp_read(d, addr[i], &r[i]) != 0)
			return 0;
	div = (r[0] & 0x1000) ? 1 : ((r[0] >> 6) & 0x3f) + (r[0] & 0x3f);
	m8 = warpdiag_mmcm_div8(r[1], r[2], 1);
	o8 = warpdiag_mmcm_div8(r[3], r[4], 0);
	if (div == 0 || m8 == 0 || o8 == 0)
		return 0;
	return (unsigned long)((double)WARPDIAG_PLL_REF_HZ * m8 /
	    ((double)div * o8) + 0.5);
}

/*
 * Program the video PLL with the csgfx.card 30.76 SetClock() sequence and
 * wait for lock.  Returns 0, or -1 after printing a warning.
 */
static inline int
warpdiag_drp_program(struct warpdiag *d, const struct warpdiag_drp *rec)
{
	uint16_t value;
	unsigned i;
	int error = 0;

	WARPDIAG_WR(d, WARPDIAG_CLOCK_CONTROL,
	    WARPDIAG_RD(d, WARPDIAG_CLOCK_CONTROL) | WARPDIAG_CLOCK_PLL_RESET);
	for (i = 0; i < WARPDIAG_DRP_RECORDS; i++) {
		if (warpdiag_drp_read(d, rec[i].addr, &value) != 0) {
			error = -1;
			break;
		}
		WARPDIAG_WR(d, WARPDIAG_DRP_DATA,
		    (value & rec[i].keep) | rec[i].value);
		__asm volatile("nop" ::: "memory");
		if (WARPDIAG_RD(d, WARPDIAG_CLOCK_STATUS) &
		    WARPDIAG_CLOCK_DRP_ERROR) {
			error = -1;
			break;
		}
	}
	WARPDIAG_WR(d, WARPDIAG_CLOCK_CONTROL,
	    WARPDIAG_RD(d, WARPDIAG_CLOCK_CONTROL) & ~WARPDIAG_CLOCK_PLL_RESET);
	if (error != 0) {
		warnx("video PLL register 0x%02x: DRP access timed out",
		    rec[i].addr);
		return -1;
	}
	for (i = 0; i < 100000; i++) {
		if (WARPDIAG_RD(d, WARPDIAG_CLOCK_STATUS) & WARPDIAG_CLOCK_READY)
			return 0;
		usleep(1);
	}
	warnx("video PLL did not lock");
	return -1;
}

#endif /* WARPDIAG_H */
