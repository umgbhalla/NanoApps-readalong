/*
 * hb_lv_surface.h — reusable runtime for a relocatable LVGL Silver app.
 *
 * Each LVGL app is a self-contained relocatable blob (.hbapp = LVGL + this
 * runtime + the app, with LVGL's TLSF pool in .bss). The resident loads it into
 * an operator-new arena (hb_reloc) and runs it from there — no fixed VA. The
 * runtime owns the entry point, LVGL setup (DIRECT render into the resident's
 * framebuffer), the per-frame pump, the hardware tick, and the touch indev. The app
 * only implements lv_app_main() (and, optionally, registers a per-frame hook).
 *
 * ABI the resident drives:
 *   void *payload_entry(int op, void *fb, int w, int h)   // op 0: setup, returns &frame fn
 *   the returned fn is called once per OS-timer tick to advance + render.
 */
#ifndef HB_LV_SURFACE_H
#define HB_LV_SURFACE_H

/* Implement this in the app: build the LVGL UI on lv_screen_active(). Query the
 * screen size with lv_display_get_horizontal_resolution(lv_display_get_default())
 * etc. The runtime has already done lv_init() + created the display + indev. */
void lv_app_main(void);

/* HB_LV_ROTATE or HB_LV_BACKBUF. Use HB_PORTRAIT or either HB_LANDSCAPE_* between
 * frames. LVGL pointer events follow rotation. Returns zero if unsupported. */
int hb_display_set_rotation(int degrees);
/* For apps reading the native mailbox instead of the LVGL indev. */
void hb_display_map_touch(int *x, int *y);

/* Optional: register a callback the runtime invokes once per frame, before
 * lv_timer_handler (e.g. a game's logic/physics tick). Pass 0 to clear. */
void hb_lv_set_frame_cb(void (*cb)(void));

/* Optional: register a callback the runtime invokes AFTER lv_timer_handler —
 * the last thing to touch the framebuffer before it's composited, so it draws
 * ON TOP of LVGL (e.g. a hardware overlay via hb_compositor). Pass 0 to clear. */
void hb_lv_set_post_cb(void (*cb)(void));

/* Logical XRGB8888 draw buffer, w*h*4 bytes. Query again after rotation.
 * In landscape this is a 432x240 software canvas. Do not assume it is
 * the physical framebuffer or that the GPU can address it. */
void *hb_lv_framebuffer(void);
int   hb_lv_fb_width(void);
int   hb_lv_fb_height(void);

#endif /* HB_LV_SURFACE_H */
