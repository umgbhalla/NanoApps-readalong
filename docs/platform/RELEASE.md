# RC5.5 ReadAlong platform

[Download the P2 + P5 + P8 runtime](releases/NanoApps-RC5.5.zip).
Use only with an existing NanoApps disk bootstrap on RetailOS 1.1.2
(39A10023), ABI 2. This is a disk runtime update. It contains no firmware,
ReadAlong app, books or speech demo. No device was used for this release.

**For text-only books**, use the separate [Vocalizer reader](releases/ReadAlong-Vocalizer-RC5.4.zip)
and the [P5 instructions](P5-background.md). The app is an isolated build
on ReadAlong cdcdeea. It predates F10 and F11. Keep it separate from
current main. Speech is optional and guest-tested only. Leave speechd
out of physical P2/P8 trials pending review with Claude.

**For recordings**, pair with a cue-enabled ReadAlong build. The RC4.1 reference app was
`1b3309e` at 1x with a single recording and no figures. A P8 client
without a cue map can pause and resume at Home. Double and triple are
consumed without a seek. Local playback stops on Home. RC4.2 allows
the display to turn off during P8 playback and asks RetailOS to defer
unforced system sleep. See [power checks](P8.md#screen-off-playback).
RC4.2 retains a confirmed jack connection across transient read failures
and reserves worker trace space for pause and error events. See [wired
pause](unplug.md). Earlier releases are [NanoApps-RC5.4.zip](releases/NanoApps-RC5.4.zip),
[NanoApps-RC5.3.zip](releases/NanoApps-RC5.3.zip),
[NanoApps-RC5.2.zip](releases/NanoApps-RC5.2.zip),
[NanoApps-RC5.1.zip](releases/NanoApps-RC5.1.zip),
[NanoApps-P2-P5-P8-RC5.zip](releases/NanoApps-P2-P5-P8-RC5.zip),
[RC4.2](releases/NanoApps-P2-P8-RC4.2.zip), [RC4.1](releases/NanoApps-P2-P8-RC4.1.zip),
[RC4 keys only](releases/NanoApps-P2-P8-RC4.zip)
and [RC3](releases/NanoApps-P2-P8-RC3.zip).

| File inside the ZIP | Bytes | Role |
|---|---:|---|
| Library/resident.hbapp | 61268 | Foreground priority, Home routing and power listener |
| Library/audiod.hbapp | 60068 | Playback, sentence map, wired pause and power updates |
| Library/positiond.hbapp | 188 | Book position for the current boot |
| Library/resumed.hbapp | 1168 | Two validated disk checkpoints per recording |
| Library/speechd.hbapp | 62024 | Optional foreground and background Vocalizer |

Build source `c7c6b0b9f916bea5a5def72c844a28837d98e7cc`.
All five HRL1 images have HBVR metadata, version 1797840508
(`0x6b28de7c`), firmware `0x00010102` and a checked trailing checksum.
Use the wrapped files from the ZIP. The raw make outputs lack the wrapper.

## Verify on the Mac

Run in NanoApps-platform. These commands operate only on a fresh local
directory. Keep build.json and SHA256SUMS on the Mac.

```sh
set -e
ZIP=docs/platform/releases/NanoApps-RC5.5.zip
echo "7bc364600dad60dea99abe311f8f8a067b7fc43ba496ca384fa21f49901b2845  $ZIP" | shasum -a 256 -c -
echo "4d58a1442ca1c32af1e41a497ec8f7b0dc0e512e67dd10f250177299be392cc2  docs/platform/releases/ReadAlong-Vocalizer-RC5.4.zip" | shasum -a 256 -c -
mkdir -p build
STAGE=$(mktemp -d "$PWD/build/runtime-XXXXXX")
unzip -q "$ZIP" -d "$STAGE"
(cd "$STAGE" && shasum -a 256 -c SHA256SUMS)
printf '%s\n' "$STAGE"
```

## P2/P8 only during an authorized device session with Claude

1. Confirm the device, build, disk bootstrap and mounted volume. Do not
   assume a previous mount name or disk number. Stop playback and sync
   activity. If the build differs or the existing resident is missing, stop.
2. Make a dated backup on the Mac of Library, Apps/ReadAlong.nanoapp and
   Data/ReadAlong. Include any existing Data/????????.hb0 and .hb1 marks.
   Record which of the four runtime files existed, their sizes and SHA-256
   values. Compare the backup with the originals. Verify the prior resident
   can be restored before changing anything.
3. Copy the four verified P2/P8 files (exclude speechd) to **temporary names** in the volume's
   existing Library directory. Do not replace the directory. Compare each
   temporary file with the Mac copy using `cmp`. If any copy fails, leave
   the original names intact. Rename the three services into place first,
   then resident.hbapp last. Keep the backup until the session is accepted.
4. Run `sync`. Compare all four final files with the Mac copies again.
   Eject cleanly and restart the nano. The resident and loaded services
   live for one boot. Returning to Home alone does not reload them.
   Do not flash firmware or run the full installer.

## Acceptance and rollback

In a G4 book, verify that single toggles play and double goes next.
Triple goes back or restarts when more than two seconds into a sentence.
Check RAKEYABI 2, RAKEYEV 1/2/3 and one RAPHK per gesture. Holds,
volume and Home retain stock behavior with ReadAlong claim 2. At Home,
repeat the gestures with P8 playing and paused. Confirm one BGKEY/BGRESULT
pair per action, no Music overlay and live reattachment at the new position.
Check stock handling after CLOSE.
With a long recording, leave Home untouched for over three minutes.
Check that the display goes dark, the audio continues and the position
advances. Repeat after manual screen-off. Pause and check normal sleep.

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
remove only the release copy after its hash matches the release. Preserve
unrelated files and reading progress. Restore the paired app if it changed
and needs the newer resident. Sync, compare with the backup hashes, eject
and restart. Check the prior Home screen, app launch and stock controls.
If the volume cannot be mounted, stop and report the failure.

## Build and evidence

Clean each target separately before building it. Use the default Makefiles
with ARM GCC 16.2.0, no experimental HUD flag and no test injections.

```sh
for name in silver_resident audiod positiond resumed speechd; do
    nice -n 10 make -j2 -C "system/$name" clean
    nice -n 10 make -j2 -C "system/$name" CHECK_NO_THUMB_FP=1
    slot=$name
    if [ "$name" = silver_resident ]; then slot=resident; fi
    nice -n 10 python3 tools/wrap_resident_slot.py \
      "system/$name/build/$name.hbapp" "build/runtime-rebuilt/Library/$slot.hbapp" \
      --version 1797840508
    cmp "build/runtime-rebuilt/Library/$slot.hbapp" "$STAGE/Library/$slot.hbapp"
done
nice -n 10 make -j2 -C tests/platform test
```

The pinned version above is only for reproducing this source. Use a new
source timestamp for a later release.

### RC5.1

Foreground apps can [request Home](home.md). Exact ZIP guest r592d09 verified two requested exits, one physical exit and P8 reattachment. Clean build r722105.

### RC5.2

Interactive launches can copy [Home pixels](home.md#home-pixels-before-the-first-draw) during initialization. Build r9fefdc ran the full host suite. Clean reproduction rf8c9c3 matched all five files. Exact ZIP guest r0011ec verified three launch dumps and the Home regression.

### RC5.3

The [landscape SDK and demo](landscape.md) preserve direct portrait drawing. Host/ARM rf4282d and calibrated r2f67ef passed. Orientation lives in the app. The five runtime slots carry the new build version.

### RC5.4

The [background speech reader](P5-background.md) prefetches across chapter boundaries. Build r509e09 and exact ZIP keys replay r9c56d6 passed.

### RC5.5

The [landscape demo](landscape.md) supports 90 and 270 degrees. Host/ARM r4b264b and exact release guest r1400e0 passed. Only the app SDK changed. The five services have fresh version and checksum words.

### RC5

Build ra18c0f and clean rebuild r9864f8 passed. All five wrapped files
matched the release byte for byte. The host suite passed 360 audio
checks and the speech lifecycle and chapter tests passed ASan and UBSan.
The resident and speechd matched the ZIP in r590934 and r383777.
See [P5 guest evidence](P5-reader.md#reproduce).

### Earlier RC4.2 evidence

The release contains no tuner stimulus. The guest tests put it only in
disposable surface builds. The only changed unwrapped service is audiod.
The other three files have new version and checksum words.

Build rf2b207 and clean rebuild r7933cf passed the ARM gate and all
360 host audio checks. All four wrapped files reproduced byte for byte.
The resident and audiod matched the ZIP in both guest checks.

| Check | Result |
|---|---|
| rc43ca2, foreground phase | Selector 2 ignored. Selector 1 paused at 1694 ms through reconnect. The second phase lost an early launch record to trace wrap. |
| raad8d3 | Early launch and unload checked before wrap. A second surface sent removal and reconnect with no service poll. Held at 6839 ms after return. The WAV was silent from second 8 through the end. |

### Earlier RC4.1 evidence

| Check | Result |
|---|---|
| r42f9aa and r492763 | Clean ARM builds passed the Thumb FP gate. All four wrapped images reproduced byte for byte. The host suite passed 338 audio checks plus keys, services, power, resume, touch, feedback and speech. The power test also passed ASan and UBSan. |
| rf9509d | Both guests used the ZIP resident. P2 delivered 14 edges and exactly single, double, triple, hold and release. Narration used matching audiod and positiond. It paused at 6213 ms, sought to 7488 then 0 held, resumed, advanced to 7488 and restarted from 10447 at 7488. Home images matched byte for byte. It reattached playing at 8962 ms. |
| r3b93a7 and rf6f790 | ReadAlong 1b3309e on Art played 6,978,078 reference-matched frames through 187 seconds. No wake input after Home. The panel was black at 125, 163 and 187 seconds. RC4 alone stopped at 163.487 seconds. |
| reabc50 and r06ab8e | The full Lantern reader published nine text intervals. At Home single paused at 4640 ms, double sought to 7488 held, triple sought to 0 held, single resumed, double advanced to 7488 and triple restarted at 7488. The seven Home screenshots matched. It reattached playing at 9613 ms. All 985,517 audio frames matched the reference. |
| r044477 and r8ac923 | Local playback with the new reader power call matched 6,978,474 frames across manual screen-off and wake. The worker dropped 88 diagnostic records during the dark interval, limiting timing analysis. |

The reader ZIP for the pinned tests had SHA-256
`c2a2015a68ffa870d58b16150c02ca1849067c9dfd1791384f73e15c3e10377a`.
It is separate from the runtime. The earlier RC4 full reader guest
r399964 on c62f862 matched all 985533 output frames through six Home
actions. See [P8](P8.md) for the paused control and trace limits.

See [P2 timing](P2.md), [P8 ownership](P8.md), [resume](resume.md)
and [unplug](unplug.md). Guest evidence covers firmware dispatch and
the modeled SFX output. Physical key delivery, Music routing, unplug,
installation and rollback still require an authorized device session.
