# ReadAlong adoption on 39A10023

[readalong.patch](readalong.patch) is a tested pilot for ReadAlong
`a2aa3679faa6d239d18ee6302381fecf4ca54121`. Apply to a source copy.
It changes app/readalong.c and splits clean and build in app/build_nanoapp.sh.
It leaves G4 recognition, local audio and the five-line position file in place.
Later branches move parsing into ra_manifest.c. Port by function there.
Keep the local backend for speed control and figures until audiod supports
those operations. This pilot targets one recording at 1x.

## Reproduce without changing a ReadAlong checkout

Run from NanoApps-platform on this Mac with the P1 dependencies present.
Use a fresh output directory. Build the resident and all three services.
The guest runner wraps each image for its private disk. Nothing goes to a device.

```sh
set -e
P="$PWD"
R=/Users/zeus/hub/ipod-readalong
mkdir -p "$P/build"
W=$(mktemp -d "$P/build/ra-pilot-XXXXXX")
mkdir -p "$W/ra" "$W/platform/apps"
git -C "$R" archive a2aa367 app core ui third_party | tar -x -C "$W/ra"
git -C "$W/ra" apply --no-index --check "$P/docs/platform/readalong.patch"
git -C "$W/ra" apply --no-index "$P/docs/platform/readalong.patch"
cp -cR start tools sdk lvgl data "$W/platform/"
for d in silver_resident audiod positiond resumed; do
    nice -n 10 make -j2 -C "system/$d" clean
    nice -n 10 make -j2 -C "system/$d" CHECK_NO_THUMB_FP=1
done
nice -n 10 env MAKEFLAGS=-j2 bash "$W/ra/app/build_nanoapp.sh" "$W/platform"
nice -n 10 make -j2 -C tests/platform test
```

Reserve the single QEMU slot on the ReadAlong bus first. Use your own bus
identity. Wait for the first run to exit, then use its PASS directory as
the argument of --cold-from. Release the slot after the last run.

```sh
guest() {
    trochia --root /Users/zeus/hub/ipod-readalong run --cwd "$P" \
      --label readalong-pilot --background -- nice -n 10 env \
      NANO7_SFX=1 PYTHONDONTWRITEBYTECODE=1 \
      QEMU_ARM=/Users/zeus/hub/NanoEmu-codex/emulator/vendor/qemu-9.1.2/build/qemu-system-arm \
      python3 tests/platform/guest.py "$W/ra/dist/ReadAlong.zip" \
      tests/platform/readalong.json "$@"
}
guest
# After PASS and a new slot reservation, replace the example directory.
guest --cold-from "$P/build/guest-EXAMPLE"
```

## Port the changes

1. Build against this fork's sdk, including hb_shared.h. Keep the app's
   org.nanoapps.readalong identity. Leave HB_AUDIO unset in the app.
   Its local ra_refill backend already links a decoder. Only audiod builds
   the daemon copy. Keep the existing app unload hook for local resources.
2. Include hb_key_edges.h. In on_frame_work, before key_frame and before
   any early return, pass each event to the Edge Press UI on the same frame.
   The patch logs RAEDGE(code, seq) and RAEDGET(seq, time_us) at this point.
   Replace those two logs with the UI call. Reset the cursor on surface
   creation. A held button on first sample reports down. Unsigned subtraction
   handles uptime wrap. A whole press between frames can be missed.
3. Keep ra_keys_claim and ra_key_collect for recognized gestures. Claim 2
   routes single, double and triple while forwarding holds. Do not also
   take hb_keys_claim (claim 3) or trigger transport from a raw edge.
   Keep the claim in Now reading, release on leaving the active book.
   Home clears the foreground claim even when the worker continues.

| Physical key | Down | Up |
|---|---:|---:|
| Volume up | 1 | 2 |
| Play/Pause | 3 | 4 |
| Volume down | 5 | 6 |

4. In parse_audio_file retain audio.files[].sha256 in a 65-byte field.
   Use the original recording hash, not a segment hash. Keep book.id across
   repacks. recording_id hashes both terminated strings to a nonzero track
   handle. This 32-bit hint can collide. The durable service compares full
   values. Keep the old file for chapter, text and progress. It has no edition
   ID. For changed audio under an old ID, migrate or explicitly invalidate
   the legacy media time before treating it as a fallback.
5. In open_book_index query HB_BG_STATUS before prepare_chapter. Prefer a
   live matching owner and track, then HB_RESUME_LOAD, then legacy state.
   Use chapter_at on that time and avoid clamping a gap to the old chapter.
   For a live match attach without OPEN, SEEK or PLAY. For a cold match OPEN
   and SEEK held. Suppress .autoopen autoplay for both. An unrelated owner
   blocks playback. Never open a competing local player behind it.
6. Route all controls through one backend. The pilot copies the identical
   a2aa367 stream and state layouts with size assertions. Map fields by name
   if either type changes. The directory supplies the caller. The P4 service
   still allows cooperative cross-app commands, so check owner and track
   before each control. Never retain a surface pointer in a service.

| ReadAlong call | Resident path |
|---|---|
| ra_refill_open | HB_BG_OPEN with root, stream, track. Then HB_BG_JACK with ms=1 for wired use. |
| ra_refill_frame / get_state | HB_BG_STATUS pumps diagnostics and returns freshness. Skip stale UI, key consumption and saves. |
| ra_refill_seek | HB_BG_SEEK with ms. Preserves play state. |
| ra_refill_start_at | SEEK then PLAY. For exact held-frame resume without repositioning, PLAY alone. |
| ra_refill_pause | HB_BG_PAUSE. Refresh the UI and save. |
| ra_refill_close | HB_BG_CLOSE on explicit stop or book replacement. Never close the daemon on Home. |
| ra_refill_try_hold / release | Local only. The patch selects local audio for books with figure tables. |

7. From save_position_file publish HB_POSITION_SAVE for boot-local readers
   and HB_RESUME_SAVE for reboot. Pass a fresh player time and duration.
   Save at the existing five-second cadence, on pause, and when leaving a
   book. Also detect playing to paused in the poll for worker-side unplug.
   Only the UI writes. While the surface is absent, live time advances but
   the last disk checkpoint can lag. Replug never resumes audio. See
   [resume](resume.md) and [wired route evidence](unplug.md).
8. If OPEN fails and no other stream is active, retain ra_refill_open.
   Local fallback does not provide Home playback or the daemon jack watcher.
   Never use a missing service, cached snapshot or the manifest clock to
   infer playing. Keep mock playback separate.

## Evidence and limits

The isolated ARM build rfa3662 produced a 332432-byte app. Guest rd0ddeb
opened the Lantern fixture, armed the watcher and saved before Home.
Screenshots showed Home, Quiz, then ReadAlong playing on page 2.
P8ATTACH reported 15154 ms playing. The raw Play/Pause edges were
(3,1) and (4,2) with distinct uptime stamps. A single RAKEYEV followed.
RAPAUS and P8SAVE agreed at 17417 ms, generation 2.

A separate cold guest r096252 received just the two records from that
FAT image. It loaded generation 2 and reported 17417 ms held three times.
One Play/Pause press resumed the stream to 18669 ms. This tests the
recording checkpoint without a legacy position file or a live daemon.
It does not prove device output, jack wiring, power-loss behavior, or
compatibility with later ReadAlong manifest and speed changes.
