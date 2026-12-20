# P2b. Volume and button feedback

## Firmware evidence before the experiment

Use the 39A10023 image identified in P2. Thumb 0x08419284 loads the
volume manager from [0x08812cd8 + 8]. Its vtable is 0x087a04b0.
0x081e47fc and 0x081e480c store the applied level at manager+0x6c.
The route maximum at vtable+0x84 is 0x081e44ad, with returns of 168,
232 or 256. Use the active route maximum for display. The user limit
is separate. Read the OS key cache at 0x089a54a0 + 6*24 as in hb_button.c.
A frame poll can timestamp first observation of an edge, not the hardware
interrupt. A complete press between frames can go unseen.

Side down/up strings at 0x0823e9a4..0x0823e9f8 compare at 0x0823e67c
through 0x0823e6a8. Down handlers eventually enter 0x08240746 and
0x08240494. Both call the gain setter at manager vtable+0x74 with r2=1.
Thumb 0x081e4a0c passes this flag in r3 to 0x081e47a8. The branch at
0x081e4836 skips notification sends at 0x081e4842 and 0x081e4856 when
zero. The level store and route update at 0x081e485a remain intact.
This is a candidate for an emulator A/B experiment. The flag can affect
other listeners and must not be treated as a verified HUD-only switch.

The TVolumeOverlayUnveiler constructor at 0x08026efc installs 0x087b217c.
0x0802ebf0 caches the object at 0x08812b5c. The comparison at 0x0840ab90
is also used for navigator decisions. Neither this comparison nor the
DismissVolumeOverlay string proves a safe presentation-only interception.

Both r794ff0 and r3b146a falsified the notification hypothesis. In the
second run volume increased to 136/256 while the stock panel appeared
with stale 128/256. Discard that change.

A separate presentation path runs immediately before both gain steps.
0x08241cc6 and 0x08241a8c call 0x083ec8d4. The latter calls a controller
permission check at 0x083ec8f4. Zero branches to the return before push
(0x083ec912), latch (+0x138), and two-second timer (+0x124). The check
at 0x0822c38c queries vtable+0x13c and returns 0 or 1. Test returning
zero only for that exact caller and an opted-in foreground app. Preserve
the permission result for every other caller. Leave the volume manager
and volume keys intact.

## Result and use

NanoEmu r98d4d0 passed with the permission check. The return address
was 0x083ec8f9. After opt-in, Volume Up moved 128 to 136 of 256 and
two screenshots showed only the left bar. After opt-out, Volume Down
returned to 128 and the stock panel appeared. HBDOWN and HBUP preceded
RAKEYEV and HBKEY. This is a frame-sampled indication of the physical
button. Remote press timing is unavailable through this cache.

Call hb_feedback_poll once per frame with a zeroed hb_feedback_t.
HB_VOLUME_CHANGED includes initial acquisition and changes in maximum.
Use level only when valid. HB_PLAY_DOWN and HB_PLAY_UP expose independent
down_us and up_us values. This API needs no media claim.

Suppression remains experimental and off by default. To reproduce in the
guest, clean and rebuild system/silver_resident with
`EXTRA_CFLAGS="-DHB_RAWMSG_TRACE -DHB_VOLUME_EXPERIMENT"` and
`CHECK_NO_THUMB_FP=1`. Use the P1 audio_demo package with feedback.json.
Top-right opts in and top-left opts out. hb_feedback_custom_hud returns
zero if unavailable. The resident checks both Thumb signatures and
clears the opt-in on teardown. Restore the normal build with a clean
rebuild. No physical test has been made.

## Edge Press drop-in

Copy sdk/hb_key_edges.h alongside the existing SDK or include it directly.
No additional C file, resident update or claim is required. Read once per
UI frame. HB_RAW_PLUS_DOWN/UP, HB_RAW_PLAY_DOWN/UP and HB_RAW_MINUS_DOWN/UP
are separate from recognized click codes. Use unsigned timestamp subtraction.

```c
static hb_edges_t cursor;
hb_edge_t edges[3];
unsigned count = hb_key_edges(&cursor, edges);
for (unsigned i = 0; i < count; ++i)
    edge_press(edges[i].code, edges[i].seq, edges[i].time_us);
```

The app supplies edge_press. A held key on first poll generates a down.
The code samples GPIO for volume and the OS cache for Play/Pause. It
does not intercept events or report wired remote edges.
