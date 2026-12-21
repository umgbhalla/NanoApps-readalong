# RC6 ReadAlong platform for session 4

[Download NanoApps-RC6.zip](releases/NanoApps-RC6.zip) and read the
[install, test and rollback steps](SESSION4.md) before staging. The
same guide is in the archive. Only Claude handles authorized device
trials. This disk update requires the existing NanoApps bootstrap on
RetailOS 1.1.2 (39A10023), ABI 2. It contains no firmware or installer.

**Use the primary reader first.** Copy only the selected Library files
as described in the guide. The current main reader stays separate.
The optional Vocalizer build uses the same app identity and predates
F10 through F13. Keep its app and test data isolated from user progress.

| File inside the ZIP | Bytes | Role |
|---|---:|---|
| Library/resident.hbapp | 61268 | Foreground priority, Home routing and power listener |
| Library/audiod.hbapp | 60068 | Playback, sentence map, wired pause and power updates |
| Library/positiond.hbapp | 188 | Book position for the current boot |
| Library/resumed.hbapp | 1168 | Two validated disk checkpoints per recording |
| Library/speechd.hbapp | 62024 | Optional foreground and background Vocalizer |
| optional/Apps/ReadAlong.nanoapp | 452488 | [Vocalizer reader](P5-background.md) built from cdcdeea plus the RC6 patch |
| optional/Data/ReadAlong/books/lantern-voice | 1200 | Two text chapters and a manifest, no recording |
| optional/Apps/Landscape.nanoapp | 259444 | [Orientation and touch demo](landscape.md) |

[App-requested Home and the launch snapshot](home.md) require a client
built with hb_home.h. The recording path uses [P2 keys](P2.md) and
[P8](P8.md). Use a cue-enabled client for next and previous. Without
a cue map the daemon consumes both gestures without seeking. Local
playback stops at Home. See [wired pause](unplug.md) and [durable
checkpoints](resume.md). [Stock Now Playing](P6.md) has no usable
external provider on the paths tested. RC6 leaves the stock queue alone.

## Verify on the Mac

Run from NanoApps-platform. The ZIP is 550111 bytes. Every file except
the checksum list itself has a SHA-256 entry.

```sh
set -eu
ZIP=docs/platform/releases/NanoApps-RC6.zip
echo "687b4594afa3b5ab18425e62bad935d4789873a7ddd7346e4937e53be3113fcf  $ZIP" | shasum -a 256 -c -
mkdir -p build
STAGE=$(mktemp -d "$PWD/build/session4-XXXXXX")
unzip -q "$ZIP" -d "$STAGE"
(cd "$STAGE" && shasum -a 256 -c SHA256SUMS)
cmp "$STAGE/SESSION4.md" docs/platform/SESSION4.md
printf '%s\n' "$STAGE"
```

## Reproduce the release

Source `0415512ac6ae63d7e0dbde0a0007cf28fac67468`, ARM GCC 16.2.0.
The five HRL1 images carry HBVR version 1797840662 (`0x6b28df16`),
firmware 0x00010102 and a trailing checksum. Use the wrapped files
in the ZIP. Run the following after verification in the same shell.
The packer compares every raw image with RC5.5, validates both archived
app manifests and builds the text edition from commit cdcdeea in the
sibling ipod-readalong repository. It reads Git objects only there.

```sh
for name in silver_resident audiod positiond resumed speechd; do
    nice -n 10 make -j2 -C "system/$name" clean
    nice -n 10 make -j2 -C "system/$name" CHECK_NO_THUMB_FP=1
done
nice -n 10 python3 tools/package_session4.py 0415512ac6ae63d7e0dbde0a0007cf28fac67468 "$STAGE/rebuilt.zip"
cmp "$STAGE/rebuilt.zip" "$ZIP"
nice -n 10 make -j2 -C tests/platform test
```

## RC6 evidence

Build r813102 passed all five ARM gates, 360 audio checks and the
platform host suite. Clean rebuild rfa526f matched the complete archive
byte for byte. Local rehearsal rc53092 used a temporary directory with
RC4.2 files. A truncated stage left originals intact. The five RC6
files, isolated reader trial and rollback preserved the prior inventory,
including progress and the absence of speechd. Physical installation,
rollback, audio routing and sensor sign still require Claude.

Serial guest run rcec436 passed all six replays on the calibrated
39A10023 model. All five staged slots matched RC6 in each run. Both
optional apps came from this ZIP and all three text edition files
matched their staged copies. The Home and P6 probes are guest-only.

| Scenario in tests/platform | Result |
|---|---|
| snapshot | Two requested exits and one button exit, clean claims, five matching Home images and P8 reattachment. Three launch dumps differed only on the pressed tile. |
| landscape | Both transforms landed within one logical pixel of the target. Direct portrait resumed. |
| now_playing | 572 trace records. The stock item remained invalid through playback, Home and close. |
| vocalizer_away | Unloaded on the first sentence, reattached in chapter two. |
| vocalizer_keys | Home delivered single, double, triple and single. Library stopped the mixer. |
| vocalizer | Ten highlights, 376472 and 349393 mono frames. Zero inserted frames at the join. Foreground and Home WAVs matched byte for byte. |

The longer 197.514-second [screen-off test](P5-background.md) used
RC5.4. It is separate from the six RC6 replays.

## Release history

Earlier releases are [RC5.5](releases/NanoApps-RC5.5.zip),
[NanoApps-RC5.4.zip](releases/NanoApps-RC5.4.zip),
[NanoApps-RC5.3.zip](releases/NanoApps-RC5.3.zip),
[NanoApps-RC5.2.zip](releases/NanoApps-RC5.2.zip),
[NanoApps-RC5.1.zip](releases/NanoApps-RC5.1.zip),
[NanoApps-P2-P5-P8-RC5.zip](releases/NanoApps-P2-P5-P8-RC5.zip),
[RC4.2](releases/NanoApps-P2-P8-RC4.2.zip), [RC4.1](releases/NanoApps-P2-P8-RC4.1.zip),
[RC4 keys only](releases/NanoApps-P2-P8-RC4.zip)
and [RC3](releases/NanoApps-P2-P8-RC3.zip).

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
