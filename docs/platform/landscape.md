# App-local landscape left

Build LVGL apps with EXTRA_CFLAGS += -DHB_LV_ROTATE. Include hb_sdk.h
and hb_lv_surface.h. Keep the default direct portrait target for fast
portrait transitions. Rotation reserves 414720 bytes of app BSS for a
logical landscape canvas. No display preference or panel register changes.

```c
/* From the UI frame callback, before LVGL refresh. */
int angle = hb_orientation();
if (hb_orientation_changed() && hb_display_set_rotation(angle)) {
    /* Reflow app content using hb_lv_fb_width() and hb_lv_fb_height(). */
}
```

Poll each frame. Zero is portrait and 90 is HB_LANDSCAPE_LEFT, with
the top of the device to the left. A stable dominant gravity component
above 0.4 g with 0.15 g separation needs 200 ms of consecutive polls.
A gap over 150 ms cancels the candidate. Flat and diagonal poses retain
the last state. The event flag is consumed on read. No sensor subscription
or app callback survives unload. Only these two poses are supported.

LVGL rotates pointer events once. Code reading the physical mailbox
itself calls hb_display_map_touch(&x, &y) on each point. In landscape
this maps (x, y) to (y, 239-x). The inverse dirty-rectangle copy writes
sequential physical rows. The physical buffer remains 240 by 432 at
lv_display_get_user_data(). Only use a portrait post-render hook while
hb_lv_fb_width() is 240 and the visible and logical pointers agree.
On return to portrait HB_LV_ROTATE restores direct drawing. An explicit
HB_LV_BACKBUF stays buffered. GPU compositor mode rejects rotation.

## Evidence

On 39A10023 the Accelerometer Data Proc Task enters at 0x0800641c.
The dispatcher at 0x0800cbd0 writes three words to the pointer literal
at 0x0800cc50 (0x08a91e50) and uses 0x37800000 at 0x0800cc54 to
scale by 1/65536. The app samples the same words as hb_accel_read_raw.
NanoEmu models the LIS3DH FIFO and PMU watermark. Calibrated guest
r2f67ef read (-32768, -2048, 55296), matching the emulator sensor log.
It changed once after 204515 us. Physical (62,366) mapped to (366,177).
The LVGL button received (365,178) after touch sampling. The test checked
the colored button on both axes, direct pointer restoration and Home.

| Full frame flush on the calibrated guest | Median us | Range us |
|---|---:|---:|
| Direct portrait, 8 frames | 4320 | 4318 to 4543 |
| Clockwise copy, 8 frames | 4943 | 4924 to 5293 |

These are copy costs. Rasterization and LCD presentation are separate.
The calibrated guest's nano7_lcd.c accepts DCS 0x2a, 0x2b, 0x2c and
0x3c. It implements neither MADCTL 0x36 nor a transpose in lcd_window.
A hardware-rotated timing cannot be measured here. Direct portrait
provides the no-transpose baseline. Changing global panel addressing
would also affect stock screens between app draws. Physical axis sign,
cache cost and sensor availability during sleep still need device tests.

Use [the demo](releases/Landscape-RC5.3.zip) with landscape.json and
the guest procedure in P6.md. The fixture pins NANO7_TILT=0. It returns
to portrait after a successful tap. Build with make -j2 -C apps/landscape
CHECK_NO_THUMB_FP=1. The host landscape target checks invalid samples,
timer wrap, a complete transpose and a one-pixel update under sanitizers.
