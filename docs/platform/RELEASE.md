# RC4 background key release

[Download the P2 + P8 runtime](releases/NanoApps-P2-P8-RC4.zip).
Use only with an existing NanoApps disk bootstrap on RetailOS 1.1.2
(39A10023), ABI 2. This is a disk runtime update. It contains no firmware,
ReadAlong app, books or speech demo. No device was used for this release.

**Pair with a cue-enabled ReadAlong build.** The tested app was
`c62f862` at 1x with a single recording and no figures. A P8 client
without a cue map can pause and resume at Home. Double and triple are
consumed without a seek. Local playback stops on Home. This release
does not address prolonged screen-off suspension. The earlier
[RC3 bundle](releases/NanoApps-P2-P8-RC3.zip) remains available.

| File inside the ZIP | Bytes | Role |
|---|---:|---|
| Library/resident.hbapp | 60072 | P2 foreground priority and P8 background routing |
| Library/audiod.hbapp | 59772 | MP3 playback, copied sentence map and wired pause |
| Library/positiond.hbapp | 188 | Book position for the current boot |
| Library/resumed.hbapp | 1168 | Two validated disk checkpoints per recording |

Build source `c8bb4315dc632e5a655c3001d3f75df8188a6e21`.
All four HRL1 images have HBVR metadata, version 1797833318
(`0x6b28c266`), firmware `0x00010102` and a checked trailing checksum.
Use the wrapped files from the ZIP. The raw make outputs lack the wrapper.

## Verify on the Mac

Run in NanoApps-platform. These commands operate only on a fresh local
directory. Keep build.json and SHA256SUMS on the Mac.

```sh
set -e
ZIP=docs/platform/releases/NanoApps-P2-P8-RC4.zip
echo "2a36a17ea2c2ff6686f8eb57f6d786e15cba5b148eb74d271bb7e43f507f7ce5  $ZIP" | shasum -a 256 -c -
mkdir -p build
STAGE=$(mktemp -d "$PWD/build/rc4-XXXXXX")
unzip -q "$ZIP" -d "$STAGE"
(cd "$STAGE" && shasum -a 256 -c SHA256SUMS)
printf '%s\n' "$STAGE"
```

## Install during the authorized device session

1. Confirm the device, build, disk bootstrap and mounted volume. Do not
   assume a previous mount name or disk number. Stop playback and sync
   activity. If the build differs or the existing resident is missing, stop.
2. Make a dated backup on the Mac of Library, Apps/ReadAlong.nanoapp and
   Data/ReadAlong. Include any existing Data/????????.hb0 and .hb1 marks.
   Record which of the four runtime files existed, their sizes and SHA-256
   values. Compare the backup with the originals. Verify the prior resident
   can be restored before changing anything.
3. Copy the four verified files to **temporary names** in the volume's
   existing Library directory. Do not replace the directory. Compare each
   temporary file with the Mac copy using `cmp`. If any copy fails, leave
   the original names intact. Rename the three services into place first,
   then resident.hbapp last. Keep the backup until the session is accepted.
4. Run `sync`. Compare all four final files with the Mac copies again.
   Eject cleanly and restart the nano. The resident and loaded services
   live for one boot. Returning to Home alone does not reload them.
   Do not flash firmware or run the full installer.

## Acceptance and rollback

In a G4 book, verify one single click toggles play, one double goes next
and one triple goes back or restarts after two seconds. Check RAKEYABI 2, RAKEYEV 1/2/3 and one matching
RAPHK per gesture. Holds, volume and Home retain stock behavior with
ReadAlong claim 2. At Home with an active P8 recording, repeat the gestures while playing
and paused. Confirm one BGKEY/BGRESULT pair per action, no Music overlay
and live reattachment at the new position. Check stock handling after CLOSE.

With a P8-enabled client, play through Home and Quiz and return to the
advancing position. At low volume check physical wired removal with the
screen on, dark and after Home. Verify pause and no playback on reconnect.
Save while held and restart. Verify the same recording reopens held at
the saved time. Treat physical routing and power-loss behavior as unverified
until checked. Only a foreground checkpoint is durable.

If the device fails to launch, keys leak, audio stalls or any readback
differs, stop the trial. Remount the verified volume. Stage and compare
the backed-up files under temporary names. Restore the old resident and
each prior service before restarting. For a previously absent service,
remove only the RC4 copy after its hash matches the release. Preserve
unrelated files and reading progress. Restore the paired app if it changed
and needs the newer resident. Sync, compare with the backup hashes, eject
and restart. Check the prior Home screen, app launch and stock controls.
If the volume cannot be mounted, stop and report the failure.

## Build and evidence

Clean each target separately before building it. Use the default Makefiles
with ARM GCC 16.2.0, no experimental HUD flag and no test injections.

```sh
for name in silver_resident audiod positiond resumed; do
    nice -n 10 make -j2 -C "system/$name" clean
    nice -n 10 make -j2 -C "system/$name" CHECK_NO_THUMB_FP=1
    slot=$name
    if [ "$name" = silver_resident ]; then slot=resident; fi
    nice -n 10 python3 tools/wrap_resident_slot.py \
      "system/$name/build/$name.hbapp" "build/rc4-rebuilt/Library/$slot.hbapp" \
      --version 1797833318
    cmp "build/rc4-rebuilt/Library/$slot.hbapp" "$STAGE/Library/$slot.hbapp"
done
nice -n 10 make -j2 -C tests/platform audio keys services resume
```

The pinned version above is only for reproducing this source. Use a new
source timestamp for a later release.

| Check | Result |
|---|---|
| r38b72f | Clean ARM builds passed. All 338 host audio checks plus keys, services, resume, touch, feedback and speech passed in a separate local run. |
| r6055ad | The ZIP resident matched both guests. P2 delivered 14 edges and exactly single, double, triple, hold and release. Narration also matched audiod and positiond. At Home it paused at 6212 ms, sought to 7488 then 0 held, resumed, advanced to 7488 and restarted from 10448 at 7488. Home images matched byte for byte. It reattached playing at 8976 ms. |
| r399964 | Codex ran ReadAlong c62f862 with this ZIP. The reader published nine cues in 9096 us. After unload, the six gestures gave 4641, 7488, 0 ms held, then 0, 7488, 7488 ms playing. Reattachment was at 9614 ms. All seven Home screenshots matched. |

See [P2 timing](P2.md), [P8 ownership](P8.md), [resume](resume.md)
and [unplug](unplug.md). Guest evidence covers firmware dispatch and
the modeled SFX output. Physical key delivery, Music routing, unplug,
installation and rollback still require an authorized device session.
