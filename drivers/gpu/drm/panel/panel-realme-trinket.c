// SPDX-License-Identifier: GPL-2.0-only
/*
 * Panels of the realme 5 series (SM6125).
 *
 * One device tree covers phones with panels of several makers. The bootloader
 * detects the panel and names it in msm_drm.dsi_display0= on the kernel command
 * line. For a name that is not listed here, nothing is sent to the panel and
 * the display controller is left alone, so that the image of the bootloader
 * stays on the screen for simpledrm.
 *
 * The timings and commands come from the vendor device tree.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/string.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

#include <video/mipi_display.h>

struct trinket_panel_variant {
	const char *name;
	struct drm_display_mode mode;
	unsigned long mode_flags;
	/* Delays after reset is released, asserted and released again */
	u8 reset_ms[3];
	const u8 *on;
	size_t on_size;
	const u8 *off;
	size_t off_size;
	u16 max_brightness;
	/* The register of some panels has more bits than the vendor driver uses */
	u8 brightness_shift;
	/* Firmware of the touch controller, for the panels with a driver */
	const char *touch_firmware;
};

struct trinket_panel {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	const struct trinket_panel_variant *variant;
	struct gpio_desc *reset_gpio;
	/* Serializes brightness commands with putting the panel to sleep */
	struct mutex lock;
	bool awake;
};

/* Command lists are a sequence of: type, delay in ms, length, data */
#define COMMAND(type, delay, ...) type, delay, sizeof((const u8[]){ __VA_ARGS__ }), __VA_ARGS__
#define DCS(delay, ...) COMMAND(MIPI_DSI_DCS_LONG_WRITE, delay, __VA_ARGS__)
#define GENERIC(delay, ...) COMMAND(MIPI_DSI_GENERIC_LONG_WRITE, delay, __VA_ARGS__)

#define INIT_COMMANDS(_on, _off) \
	.on = _on, .on_size = sizeof(_on), .off = _off, .off_size = sizeof(_off)

static const u8 oppo19631_ili9881_auo_on[] = {
	GENERIC(0, 0xff, 0x98, 0x81, 0x06),
	GENERIC(0, 0x06, 0xc4),
	GENERIC(0, 0xc7, 0x05),
	GENERIC(0, 0x86, 0x30),
	GENERIC(0, 0xff, 0x98, 0x81, 0x03),
	GENERIC(0, 0x83, 0x30),
	GENERIC(0, 0x84, 0x00),
	GENERIC(0, 0x86, 0x3f),
	GENERIC(0, 0x87, 0x3f),
	GENERIC(0, 0x89, 0x40),
	GENERIC(0, 0x94, 0x13),
	GENERIC(0, 0x95, 0x13),
	GENERIC(0, 0x96, 0x13),
	GENERIC(0, 0x97, 0x14),
	GENERIC(0, 0x98, 0x14),
	GENERIC(0, 0x99, 0x14),
	GENERIC(0, 0x9a, 0x14),
	GENERIC(0, 0x9b, 0x15),
	GENERIC(0, 0x9c, 0x15),
	GENERIC(0, 0x9d, 0x15),
	GENERIC(0, 0x9e, 0x0f),
	GENERIC(0, 0x9f, 0x0f),
	GENERIC(0, 0xa0, 0x10),
	GENERIC(0, 0xa1, 0x10),
	GENERIC(0, 0xa2, 0x11),
	GENERIC(0, 0xa3, 0x12),
	GENERIC(0, 0xa4, 0x13),
	GENERIC(0, 0xa5, 0x14),
	GENERIC(0, 0xa6, 0x94),
	GENERIC(0, 0xa7, 0x96),
	GENERIC(0, 0x8e, 0x03),
	GENERIC(0, 0x8f, 0x03),
	GENERIC(0, 0xff, 0x98, 0x81, 0x00),
	GENERIC(0, 0x35, 0x00),
	GENERIC(0, 0x68, 0x05, 0x00),
	GENERIC(0, 0x53, 0x24),
	GENERIC(0, 0x55, 0x02),
	GENERIC(80, 0x11, 0x00),
	GENERIC(0, 0xff, 0x98, 0x81, 0x05),
	GENERIC(0, 0x85, 0xbf),
	GENERIC(0, 0xff, 0x98, 0x81, 0x06),
	GENERIC(0, 0x0f, 0x40),
	GENERIC(0, 0xff, 0x98, 0x81, 0x00),
	GENERIC(20, 0x29, 0x00),
	GENERIC(0, 0xff, 0x98, 0x81, 0x0f),
};

static const u8 oppo19631_ili9881_auo_off[] = {
	GENERIC(0, 0xff, 0x98, 0x81, 0x00),
	DCS(20, 0x28),
	DCS(120, 0x10),
};

static const u8 ili9881h_truly_on[] = {
	DCS(0, 0xff, 0x98, 0x81, 0x06),
	DCS(0, 0x06, 0xc4),
	DCS(0, 0xff, 0x98, 0x81, 0x03),
	DCS(0, 0x83, 0x30),
	DCS(0, 0x84, 0x00),
	DCS(0, 0xff, 0x98, 0x81, 0x00),
	DCS(0, 0x51, 0x0f, 0xff),
	DCS(0, 0x53, 0x24),
	DCS(120, 0x11),
	DCS(20, 0x29),
};

static const u8 sleep_50_150[] = {
	DCS(50, 0x28),
	DCS(150, 0x10),
};

static const u8 hx83102d_auo_on[] = {
	DCS(0, 0xb9, 0x83, 0x10, 0x2d),
	DCS(0, 0xb1, 0x20, 0x44, 0x27, 0x27, 0x31, 0x42, 0x50, 0x30, 0x18, 0x18, 0x18),
	DCS(0,
	    0xb2, 0x00, 0x00, 0x05, 0xf0, 0x00, 0x0f, 0xb4, 0x3d, 0x00, 0x00, 0x00,
	    0x00, 0x14, 0x20),
	DCS(0,
	    0xb4, 0x5f, 0x5a, 0x5f, 0x5f, 0x5f, 0x5a, 0x5f, 0x5a, 0x01, 0xff, 0x01,
	    0x20, 0x00, 0xff),
	DCS(0, 0xcc, 0x02),
	DCS(5,
	    0xd3, 0x11, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x8f, 0x88, 0x88, 0x88,
	    0x00, 0x00, 0x00, 0x00, 0x32, 0x10, 0x00, 0x00, 0x00, 0x32, 0x15, 0xfe,
	    0x05, 0xfe, 0x32, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x5f, 0x5a, 0x01, 0x17, 0x5f,
	    0x5a),
	DCS(5,
	    0xd5, 0x18, 0x18, 0x18, 0x18, 0x25, 0x24, 0x25, 0x24, 0x18, 0x18, 0x18,
	    0x18, 0x2d, 0x2e, 0x2d, 0x2e, 0x09, 0x08, 0x18, 0x18, 0x01, 0x00, 0x0b,
	    0x0a, 0x03, 0x02, 0x0d, 0x0c, 0x05, 0x04, 0x0f, 0x0e, 0x07, 0x06, 0x21,
	    0x20, 0x21, 0x20, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18),
	DCS(5,
	    0xd6, 0x18, 0x18, 0x18, 0x18, 0x20, 0x21, 0x20, 0x21, 0x2e, 0x2d, 0x2e,
	    0x2d, 0x18, 0x18, 0x18, 0x18, 0x06, 0x07, 0x18, 0x18, 0x0e, 0x0f, 0x04,
	    0x05, 0x0c, 0x0d, 0x02, 0x03, 0x0a, 0x0b, 0x00, 0x01, 0x08, 0x09, 0x24,
	    0x25, 0x24, 0x25, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18),
	DCS(0, 0xe7, 0xff, 0x18, 0x00, 0x00),
	DCS(0, 0xbd, 0x01),
	DCS(0, 0xe7, 0x01, 0x02, 0x00),
	DCS(0, 0xbd, 0x00),
	DCS(0, 0xb6, 0x66, 0x66, 0xe0),
	DCS(5,
	    0xe0, 0x00, 0x0d, 0x1b, 0x25, 0x2f, 0x59, 0x75, 0x7d, 0x85, 0x81, 0x9a,
	    0x9e, 0xa1, 0xaf, 0xac, 0xb4, 0xbd, 0xd1, 0xd2, 0x69, 0x71, 0x7b, 0x7f,
	    0x00, 0x0d, 0x1b, 0x25, 0x2f, 0x59, 0x75, 0x7d, 0x85, 0x81, 0x9a, 0x9e,
	    0xa1, 0xaf, 0xac, 0xb4, 0xbd, 0xd1, 0xd2, 0x69, 0x71, 0x7b, 0x7f),
	DCS(0,
	    0xba, 0x71, 0x23, 0xa8, 0x9b, 0xb2, 0x80, 0x80, 0x01, 0x10, 0x00, 0x00,
	    0x00, 0x08, 0x3d, 0x82, 0x77, 0x04, 0x01, 0x00),
	DCS(0, 0xbd, 0x01),
	DCS(0, 0xcb, 0x01),
	DCS(0, 0xbd, 0x00),
	DCS(0, 0xcb, 0x00, 0x53, 0x00, 0x02, 0x78),
	DCS(0, 0xbf, 0xfc, 0x00, 0x24, 0x9e, 0xf6, 0x00, 0x5d),
	DCS(0, 0xbd, 0x02),
	DCS(0, 0xb4, 0x42, 0x00, 0x33, 0x00, 0x33, 0x88, 0xb3, 0x00),
	DCS(0, 0xb1, 0x7f, 0x03, 0xf5),
	DCS(0, 0xbd, 0x00),
	DCS(0, 0x35),
	DCS(120, 0x11),
	DCS(20, 0x29),
	DCS(5, 0x51, 0x0f, 0xff),
	DCS(5, 0xc9, 0x04, 0x08, 0x76),
	DCS(5, 0x55, 0x01),
	DCS(0, 0x53, 0x24),
};

static const u8 ili9881h_truly_auo_on[] = {
	DCS(0, 0xff, 0x98, 0x81, 0x06),
	DCS(0, 0x06, 0xc4),
	DCS(0, 0xc7, 0x05),
	DCS(0, 0x86, 0x30),
	DCS(0, 0xff, 0x98, 0x81, 0x03),
	DCS(0, 0x83, 0x30),
	DCS(0, 0x84, 0x00),
	DCS(0, 0x90, 0x14),
	DCS(0, 0x91, 0xf5),
	DCS(0, 0x92, 0x15),
	DCS(0, 0x93, 0xf6),
	DCS(0, 0xad, 0xf2),
	DCS(0, 0x94, 0x0f),
	DCS(0, 0x95, 0x0f),
	DCS(0, 0x96, 0x0f),
	DCS(0, 0x97, 0x0f),
	DCS(0, 0x98, 0x10),
	DCS(0, 0x99, 0x11),
	DCS(0, 0x9a, 0x11),
	DCS(0, 0x9b, 0x12),
	DCS(0, 0x9c, 0x13),
	DCS(0, 0x9d, 0x14),
	DCS(0, 0xae, 0xcd),
	DCS(0, 0x9e, 0x04),
	DCS(0, 0x9f, 0x06),
	DCS(0, 0xa0, 0x08),
	DCS(0, 0xa1, 0x0a),
	DCS(0, 0xa2, 0x0c),
	DCS(0, 0xa3, 0x0e),
	DCS(0, 0xa4, 0x0f),
	DCS(0, 0xa5, 0x10),
	DCS(0, 0xa6, 0x91),
	DCS(0, 0xa7, 0x92),
	DCS(0, 0x8d, 0x00),
	DCS(0, 0x8f, 0x80),
	DCS(0, 0xff, 0x98, 0x81, 0x00),
	DCS(0, 0x53, 0x24),
	DCS(60, 0x11),
	DCS(0, 0xff, 0x98, 0x81, 0x02),
	DCS(0, 0x01, 0x75),
	DCS(0, 0xff, 0x98, 0x81, 0x00),
	DCS(20, 0x29),
	DCS(0, 0xff, 0x98, 0x81, 0x06),
	DCS(0, 0xd6, 0x87),
	DCS(0, 0xff, 0x98, 0x81, 0x00),
	DCS(0, 0x35, 0x00),
};

static const u8 sleep_20_120[] = {
	DCS(20, 0x28),
	DCS(120, 0x10),
};

static const u8 ili9881h_innolux_inx_on[] = {
	DCS(0, 0xff, 0x98, 0x81, 0x06),
	DCS(0, 0x06, 0xc4),
	DCS(0, 0xc7, 0x05),
	DCS(0, 0xff, 0x98, 0x81, 0x03),
	DCS(0, 0x83, 0x30),
	DCS(0, 0x84, 0x00),
	DCS(0, 0x90, 0x14),
	DCS(0, 0x91, 0xf5),
	DCS(0, 0x92, 0x15),
	DCS(0, 0x93, 0xf6),
	DCS(0, 0xad, 0xf2),
	DCS(0, 0x94, 0x0f),
	DCS(0, 0x95, 0x0f),
	DCS(0, 0x96, 0x0f),
	DCS(0, 0x97, 0x0f),
	DCS(0, 0x98, 0x10),
	DCS(0, 0x99, 0x11),
	DCS(0, 0x9a, 0x11),
	DCS(0, 0x9b, 0x12),
	DCS(0, 0x9c, 0x13),
	DCS(0, 0x9d, 0x14),
	DCS(0, 0xae, 0xcd),
	DCS(0, 0x9e, 0x04),
	DCS(0, 0x9f, 0x06),
	DCS(0, 0xa0, 0x08),
	DCS(0, 0xa1, 0x0a),
	DCS(0, 0xa2, 0x0c),
	DCS(0, 0xa3, 0x0e),
	DCS(0, 0xa4, 0x0f),
	DCS(0, 0xa5, 0x10),
	DCS(0, 0xa6, 0x91),
	DCS(0, 0xa7, 0x92),
	DCS(0, 0xff, 0x98, 0x81, 0x00),
	DCS(0, 0x53, 0x24),
	DCS(80, 0x11),
	DCS(20, 0x29),
	DCS(0, 0xff, 0x98, 0x81, 0x06),
	DCS(0, 0xd6, 0x87),
	DCS(0, 0xff, 0x98, 0x81, 0x00),
	DCS(0, 0x35, 0x00),
};

static const u8 nt36525b_hlt_boe_on[] = {
	DCS(1, 0xff, 0x23),
	DCS(0, 0xfb, 0x01),
	DCS(0, 0x00, 0x68),
	DCS(0, 0x07, 0x00),
	DCS(0, 0x08, 0x01),
	DCS(0, 0x10, 0x3a),
	DCS(0, 0x11, 0x00),
	DCS(0, 0x12, 0xab),
	DCS(0, 0x15, 0xeb),
	DCS(0, 0x16, 0x0b),
	DCS(0, 0x29, 0x20),
	DCS(0, 0x2a, 0x20),
	DCS(0, 0x2b, 0x20),
	DCS(0, 0x30, 0xff),
	DCS(0, 0x31, 0xfd),
	DCS(0, 0x32, 0xfa),
	DCS(0, 0x33, 0xf7),
	DCS(0, 0x34, 0xf4),
	DCS(0, 0x35, 0xf0),
	DCS(0, 0x36, 0xed),
	DCS(0, 0x37, 0xec),
	DCS(0, 0x38, 0xeb),
	DCS(0, 0x39, 0xea),
	DCS(0, 0x3a, 0xe9),
	DCS(0, 0x3b, 0xe8),
	DCS(0, 0x3d, 0xe7),
	DCS(0, 0x3f, 0xe6),
	DCS(0, 0x40, 0xe5),
	DCS(0, 0x41, 0xe4),
	DCS(0, 0x45, 0xff),
	DCS(0, 0x46, 0xfa),
	DCS(0, 0x47, 0xf2),
	DCS(0, 0x48, 0xe8),
	DCS(0, 0x49, 0xe4),
	DCS(0, 0x4a, 0xdc),
	DCS(0, 0x4b, 0xd7),
	DCS(0, 0x4c, 0xd5),
	DCS(0, 0x4d, 0xd3),
	DCS(0, 0x4e, 0xd2),
	DCS(0, 0x4f, 0xd0),
	DCS(0, 0x50, 0xce),
	DCS(0, 0x51, 0xcd),
	DCS(0, 0x52, 0xcb),
	DCS(0, 0x53, 0xc6),
	DCS(0, 0x54, 0xc3),
	DCS(0, 0x04, 0x05),
	DCS(0, 0x05, 0x32),
	DCS(0, 0x06, 0x02),
	DCS(1, 0xff, 0x10),
	DCS(0, 0xfb, 0x01),
	DCS(0, 0x68, 0x04, 0x01),
	DCS(0, 0x53, 0x24),
	DCS(0, 0x35, 0x00),
	DCS(0, 0x29),
	DCS(100, 0x11),
};

static const struct trinket_panel_variant trinket_panel_variants[] = {
	{
		.name = "dsi_oppo19631_ili9881_auo_vid_display",
		.mode = {
			.clock = 808 * 1858 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 40,
			.hsync_end = 720 + 40 + 8,
			.htotal = 720 + 40 + 8 + 40,
			.vdisplay = 1600,
			.vsync_start = 1600 + 240,
			.vsync_end = 1600 + 240 + 2,
			.vtotal = 1600 + 240 + 2 + 16,
			.width_mm = 68,
			.height_mm = 151,
		},
		.mode_flags = MIPI_DSI_MODE_VIDEO_BURST,
		.reset_ms = { 10, 10, 10 },
		INIT_COMMANDS(oppo19631_ili9881_auo_on, oppo19631_ili9881_auo_off),
		.brightness_shift = 1,
		.max_brightness = 2047,
	},
	{
		.name = "dsi_ili9881h_truly_video_display",
		.mode = {
			.clock = 846 * 1776 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 52,
			.hsync_end = 720 + 52 + 20,
			.htotal = 720 + 52 + 20 + 54,
			.vdisplay = 1520,
			.vsync_start = 1520 + 236,
			.vsync_end = 1520 + 236 + 4,
			.vtotal = 1520 + 236 + 4 + 16,
		},
		.reset_ms = { 15, 15, 120 },
		INIT_COMMANDS(ili9881h_truly_on, sleep_50_150),
		.brightness_shift = 1,
		.max_brightness = 2047,
	},
	{
		.name = "dsi_hx83102d_auo_video_display",
		.mode = {
			.clock = 820 * 1714 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 40,
			.hsync_end = 720 + 40 + 20,
			.htotal = 720 + 40 + 20 + 40,
			.vdisplay = 1520,
			.vsync_start = 1520 + 180,
			.vsync_end = 1520 + 180 + 2,
			.vtotal = 1520 + 180 + 2 + 12,
		},
		.reset_ms = { 5, 5, 50 },
		INIT_COMMANDS(hx83102d_auo_on, sleep_50_150),
		.max_brightness = 4095,
	},
	{
		.name = "dsi_ili9881h_truly_auo_video_display",
		.mode = {
			.clock = 736 * 1856 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 6,
			.hsync_end = 720 + 6 + 4,
			.htotal = 720 + 6 + 4 + 6,
			.vdisplay = 1600,
			.vsync_start = 1600 + 236,
			.vsync_end = 1600 + 236 + 4,
			.vtotal = 1600 + 236 + 4 + 16,
			.width_mm = 68,
			.height_mm = 151,
		},
		.reset_ms = { 1, 2, 5 },
		INIT_COMMANDS(ili9881h_truly_auo_on, sleep_20_120),
		.brightness_shift = 1,
		.max_brightness = 2047,
	},
	{
		.name = "dsi_ili9881h_innolux_inx_video_display",
		.mode = {
			.clock = 808 * 1858 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 40,
			.hsync_end = 720 + 40 + 8,
			.htotal = 720 + 40 + 8 + 40,
			.vdisplay = 1600,
			.vsync_start = 1600 + 240,
			.vsync_end = 1600 + 240 + 2,
			.vtotal = 1600 + 240 + 2 + 16,
			.width_mm = 68,
			.height_mm = 151,
		},
		.reset_ms = { 1, 2, 15 },
		INIT_COMMANDS(ili9881h_innolux_inx_on, sleep_20_120),
		.brightness_shift = 1,
		.max_brightness = 2047,
	},
	{
		.name = "dsi_nt36525b_hlt_boe_video_display",
		.mode = {
			.clock = 804 * 1866 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 36,
			.hsync_end = 720 + 36 + 4,
			.htotal = 720 + 36 + 4 + 44,
			.vdisplay = 1600,
			.vsync_start = 1600 + 10,
			.vsync_end = 1600 + 10 + 2,
			.vtotal = 1600 + 10 + 2 + 254,
			.width_mm = 68,
			.height_mm = 151,
		},
		.reset_ms = { 5, 5, 5 },
		INIT_COMMANDS(nt36525b_hlt_boe_on, sleep_20_120),
		.max_brightness = 2047,
		.touch_firmware = "tp/19631/nt_hlt_fw.bin",
	},
	{
		.name = "dsi_nt36525b_hlt_boe_gg3_video_display",
		.mode = {
			.clock = 892 * 1866 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 80,
			.hsync_end = 720 + 80 + 8,
			.htotal = 720 + 80 + 8 + 84,
			.vdisplay = 1600,
			.vsync_start = 1600 + 10,
			.vsync_end = 1600 + 10 + 2,
			.vtotal = 1600 + 10 + 2 + 254,
			.width_mm = 68,
			.height_mm = 151,
		},
		.reset_ms = { 5, 5, 5 },
		INIT_COMMANDS(nt36525b_hlt_boe_on, sleep_20_120),
		.max_brightness = 2047,
		.touch_firmware = "tp/19743/nt_hltg_fw.bin",
	},
	{
		.name = "dsi_ili9881h_truly_auo_gg3_video_display",
		.mode = {
			.clock = 736 * 1856 * 60 / 1000,
			.hdisplay = 720,
			.hsync_start = 720 + 6,
			.hsync_end = 720 + 6 + 4,
			.htotal = 720 + 6 + 4 + 6,
			.vdisplay = 1600,
			.vsync_start = 1600 + 236,
			.vsync_end = 1600 + 236 + 4,
			.vtotal = 1600 + 236 + 4 + 16,
			.width_mm = 68,
			.height_mm = 151,
		},
		.reset_ms = { 1, 2, 5 },
		INIT_COMMANDS(ili9881h_truly_auo_on, sleep_20_120),
		.brightness_shift = 1,
		.max_brightness = 2047,
	},
};

static const struct trinket_panel_variant *trinket_panel_detected;

static int __init trinket_panel_parse_name(char *str)
{
	size_t len = strcspn(str, ": ");
	int i;

	for (i = 0; i < ARRAY_SIZE(trinket_panel_variants); i++) {
		const char *name = trinket_panel_variants[i].name;

		if (strlen(name) == len && !strncmp(name, str, len))
			trinket_panel_detected = &trinket_panel_variants[i];
	}

	if (!trinket_panel_detected)
		pr_warn("realme-trinket-panel: unknown panel %.*s\n", (int)len, str);

	return 0;
}
early_param("msm_drm.dsi_display0", trinket_panel_parse_name);

/* The name and the value are not copied: pass strings that stay */
static void __init trinket_panel_set_property(struct device_node *np,
					      char *name, const char *value)
{
	struct property *prop;

	if (!np)
		return;

	prop = kzalloc(sizeof(*prop), GFP_KERNEL);
	if (!prop)
		return;

	prop->name = name;
	prop->value = (void *)value;
	prop->length = strlen(value) + 1;
	if (of_update_property(np, prop))
		pr_err("realme-trinket-panel: cannot set %s of %pOF\n", name, np);
}

/*
 * Probing the display controller or its clock controller is enough to turn the
 * screen off. Runs before the platform devices are created.
 */
static int __init trinket_panel_keep_bootloader_image(void)
{
	struct device_node *panel, *dsi, *mdss, *dispcc;

	panel = of_find_compatible_node(NULL, NULL, "realme,trinket-panel");
	if (!panel)
		return 0;

	if (!trinket_panel_detected) {
		pr_warn("realme-trinket-panel: keeping the bootloader's framebuffer\n");
		dsi = of_get_parent(panel);
		mdss = of_get_parent(dsi);
		dispcc = of_find_compatible_node(NULL, NULL, "qcom,sm6125-dispcc");
		trinket_panel_set_property(mdss, "status", "disabled");
		trinket_panel_set_property(dispcc, "status", "disabled");
		of_node_put(dispcc);
		of_node_put(mdss);
		of_node_put(dsi);
	}

	of_node_put(panel);
	return 0;
}
arch_initcall(trinket_panel_keep_bootloader_image);

/*
 * The touch controller is part of the panel, so which one there is and what
 * firmware it takes follow from the panel.
 */
static int __init trinket_panel_enable_touch(void)
{
	struct device_node *touch;

	if (!trinket_panel_detected || !trinket_panel_detected->touch_firmware)
		return 0;

	touch = of_find_compatible_node(NULL, NULL, "novatek,nt36xxx-spi");
	trinket_panel_set_property(touch, "firmware-name",
				   trinket_panel_detected->touch_firmware);
	trinket_panel_set_property(touch, "status", "okay");
	of_node_put(touch);

	return 0;
}
arch_initcall(trinket_panel_enable_touch);

static inline struct trinket_panel *to_trinket_panel(struct drm_panel *panel)
{
	return container_of(panel, struct trinket_panel, panel);
}

static int trinket_panel_send(struct trinket_panel *ctx, const u8 *cmd, size_t size)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };
	const u8 *end = cmd + size;

	while (cmd < end) {
		u8 type = cmd[0], delay = cmd[1], len = cmd[2];

		if (type == MIPI_DSI_GENERIC_LONG_WRITE)
			mipi_dsi_generic_write_multi(&dsi_ctx, cmd + 3, len);
		else
			mipi_dsi_dcs_write_buffer_multi(&dsi_ctx, cmd + 3, len);
		if (delay)
			mipi_dsi_msleep(&dsi_ctx, delay);
		cmd += 3 + len;
	}

	return dsi_ctx.accum_err;
}

static int trinket_panel_prepare(struct drm_panel *panel)
{
	struct trinket_panel *ctx = to_trinket_panel(panel);
	const struct trinket_panel_variant *variant = ctx->variant;
	int ret;

	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	msleep(variant->reset_ms[0]);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	msleep(variant->reset_ms[1]);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	msleep(variant->reset_ms[2]);

	ret = trinket_panel_send(ctx, variant->on, variant->on_size);
	if (ret)
		return ret;

	mutex_lock(&ctx->lock);
	ctx->awake = true;
	mutex_unlock(&ctx->lock);

	return 0;
}

/*
 * The touch controller is in the same chip and shares the reset line and the
 * supplies, so the vendor driver only puts the panel to sleep.
 */
static int trinket_panel_disable(struct drm_panel *panel)
{
	struct trinket_panel *ctx = to_trinket_panel(panel);

	mutex_lock(&ctx->lock);
	ctx->awake = false;
	mutex_unlock(&ctx->lock);

	return trinket_panel_send(ctx, ctx->variant->off, ctx->variant->off_size);
}

static int trinket_panel_get_modes(struct drm_panel *panel, struct drm_connector *connector)
{
	return drm_connector_helper_get_modes_fixed(connector,
						    &to_trinket_panel(panel)->variant->mode);
}

static const struct drm_panel_funcs trinket_panel_funcs = {
	.prepare = trinket_panel_prepare,
	.disable = trinket_panel_disable,
	.get_modes = trinket_panel_get_modes,
};

static int trinket_panel_update_brightness(struct backlight_device *bl)
{
	struct trinket_panel *ctx = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl) << ctx->variant->brightness_shift;

	/* The brightness is sent again when the panel is enabled */
	guard(mutex)(&ctx->lock);
	if (!ctx->awake)
		return 0;

	return mipi_dsi_dcs_set_display_brightness_large(ctx->dsi, brightness);
}

static const struct backlight_ops trinket_panel_backlight_ops = {
	.update_status = trinket_panel_update_brightness,
};

static int trinket_panel_probe(struct mipi_dsi_device *dsi)
{
	const struct trinket_panel_variant *variant = trinket_panel_detected;
	struct backlight_properties props = { .type = BACKLIGHT_RAW };
	struct device *dev = &dsi->dev;
	struct trinket_panel *ctx;
	int ret;

	if (!variant)
		return -ENODEV;

	ctx = devm_drm_panel_alloc(dev, struct trinket_panel, panel, &trinket_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->dsi = dsi;
	ctx->variant = variant;
	mutex_init(&ctx->lock);
	mipi_dsi_set_drvdata(dsi, ctx);

	ret = devm_regulator_get_enable(dev, "vddio");
	if (ret)
		return dev_err_probe(dev, ret, "Failed to enable vddio\n");

	/* The bootloader has already released reset */
	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio), "Failed to get reset GPIO\n");

	dsi->lanes = 3;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_LPM |
			  MIPI_DSI_CLOCK_NON_CONTINUOUS | variant->mode_flags;

	/* The commands are sent before the video stream starts */
	ctx->panel.prepare_prev_first = true;

	props.max_brightness = variant->max_brightness;
	props.brightness = variant->max_brightness / 2;
	ctx->panel.backlight = devm_backlight_device_register(dev, dev_name(dev), dev, ctx,
							      &trinket_panel_backlight_ops, &props);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "Failed to register backlight\n");

	drm_panel_add(&ctx->panel);

	ret = mipi_dsi_attach(dsi);
	if (ret) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "Failed to attach to DSI host\n");
	}

	dev_info(dev, "panel %s\n", variant->name);
	return 0;
}

static void trinket_panel_remove(struct mipi_dsi_device *dsi)
{
	struct trinket_panel *ctx = mipi_dsi_get_drvdata(dsi);

	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id trinket_panel_of_match[] = {
	{ .compatible = "realme,trinket-panel" },
	{ }
};
MODULE_DEVICE_TABLE(of, trinket_panel_of_match);

static struct mipi_dsi_driver trinket_panel_driver = {
	.probe = trinket_panel_probe,
	.remove = trinket_panel_remove,
	.driver = {
		.name = "panel-realme-trinket",
		.of_match_table = trinket_panel_of_match,
	},
};
module_mipi_dsi_driver(trinket_panel_driver);

MODULE_DESCRIPTION("DRM driver for the panels of the realme 5 series");
MODULE_LICENSE("GPL");
