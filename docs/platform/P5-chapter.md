# P5. A chapter without an audiobook

The guest edition of Speech Demo links the actual ReadAlong core, LVGL
reader and fonts from a2aa367. Its input is the five sentence lines in
The Lantern Keeper, chapter 1. The harness stages only ch01.txt and a book
ID in the guest package. No MP3, original cue sheet, demo clock or network
voice is involved. This prototype is separate from ReadAlong main and RC3.

## From text to highlight

1. Split on newlines and preserve paragraph breaks. Post one sentence at a
   time to the firmware Vocalizer task with voice 7. Drain the receiver into
   16 kHz mono samples and resample each completed request to 22050 Hz.
2. Join the spans in one SDK PCM queue. Derive each cue boundary from
   cumulative generated frames, rounded up to milliseconds. Assign the
   normal ReadAlong text IDs. Paginate with the real reader fonts.
3. Use only fresh hb_audio_get_state snapshots to drive ra_ui_update.
   Record the UI's visible sentence and page when the highlight changes.
   The end of playback clears the highlight. The reader handles seek and
   pause through the SDK. The one-book Library button opens Contents.

The app prepares all speech first. It accepts one fixed chapter path, up
to 8192 bytes, 32 nonempty lines, 512 bytes and 12 seconds per sentence,
and 34 seconds of rendered speech in total. ReadAlong rejects duplicate
sentence IDs. This is a bounded proof, not a long-book player. The cold
global task and mid-synthesis exit limits in [P5](P5.md) still apply.
Use only in the private guest.

## Reproduce

Run from NanoApps-platform. The optional RA_SOURCE selects the chapter
variant. Clean before changing variants. The original three-word smoke
test uses the same receiver with RA_SOURCE unset.

```sh
set -e
R=/Users/zeus/hub/ipod-readalong
mkdir -p build
SRC=$(mktemp -d "$PWD/build/voice-src-XXXXXX")
git -C "$R" archive a2aa367 core ui | tar -xf - -C "$SRC"
nice -n 10 make -j2 -C tests/platform test chapter RA_SOURCE="$SRC"
nice -n 10 make -j2 -C system/silver_resident CHECK_NO_THUMB_FP=1
nice -n 10 make -j2 -C apps/speech_demo clean
nice -n 10 env RA_SOURCE="$SRC" MAKEFLAGS=-j2 CHECK_NO_THUMB_FP=1 \
    python3 start package speech_demo --output "$PWD/build/chapter.zip"
```

After reserving the one machine-wide slot and checking that it is free,
run the guest through the ReadAlong bus. Release the slot after exit.

```sh
trochia --root /Users/zeus/hub/ipod-readalong run --cwd "$PWD" \
    --label platform-chapter --background -- nice -n 10 env NANO7_SFX=1 \
    QEMU_ARM=/Users/zeus/hub/NanoEmu-codex/emulator/vendor/qemu-9.1.2/build/qemu-system-arm \
    python3 -B tests/platform/guest.py build/chapter.zip tests/platform/chapter.json
```

Read chapter-report.json, trace.txt, out.wav, out.wav.csv and the
nano7-run-*/page*.png captures in the printed guest directory.

## Guest proof

![The five sentence highlights in reading order](P5-chapter.png)

The strip shows the top 240 x 432 display pixels from guest rb55bc1,
captures 06, 09, 11, 13 and 15. The separate emulator HUD is cropped.
The grader checks five ordered marker bands, two page indices, all input
text hashes and the removal of the highlight at the end.

| Sentence | First whole cue ms | First highlighted media ms | Lag in ms |
|---|---:|---:|---:|
| Every evening | 0 | 0 | 0 |
| She carried | 5066 | 5066 | 0 |
| At the top | 7761 | 7777 | 16 |
| Its warm golden beam | 10557 | 10561 | 4 |
| The fishermen | 14143 | 14160 | 17 |

Lag measures the first fresh UI state reporting the visible sentence,
relative to its PCM boundary. It excludes panel scanout. A request can
include leading silence. No word offsets inside sentences are assumed.

| Phase | Complete HUD windows | Guest CPU mean | Peak |
|---|---:|---:|---:|
| Synthesis and conversion | 20 | 80.06% | 94.0% |
| Playback and reader | 49 | 3.81% | 14.0% |

NanoEmu uses shift 2, no CPU scaling, 250 us reads and host audio off.
Each HUD window counts 250 samples of the virtual CPU halted flag.
Bracket complete windows using timestamped display events inside each
phase and discard the first partial window. Anchors were 19.096 to
24.531 guest seconds and 26.361 to 42.089. This measures whole-guest
busy time, including RetailOS. It is not a physical CPU or battery test.

Startup from SAYBEGIN to SAYPLAY was 7138.91 ms. Playback delivered
752944 stereo frames in 17073.56 ms. All 54 descriptors completed with
zero gaps, replacements or padding. Each sentence's PCM fingerprint
matched the WAV, excluding the initial 80 ms SDK fade. The four joins
contained 224.04, 196.78, 221.32 and 221.32 ms of quiet audio (absolute
sample value at most 100 on signed 16-bit PCM). These samples were present
in the synthesized spans. No extra silence was inserted between spans.

The first guest r02b67b and final rb55bc1 produced byte-identical WAVs,
SHA-256 eb70772d58f414f3717ab5fcc35c51bbe2cbaf4566a3251c68e62992bc30c102.
Unprompted local Whisper tiny.en recognized all five sentences with
differences including Mara/Mayor and fishermen/fisherman. That transcript
does not establish pronunciation accuracy. The host sanitizer test checks
actual text IDs, malformed and oversized input, the 12-second resampling
limit, cumulative boundaries, paused state and rewind.
