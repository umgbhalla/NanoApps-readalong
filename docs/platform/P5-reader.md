# P5 reading without an audiobook

Use [RC5](RELEASE.md) and its separate [ReadAlong app](releases/ReadAlong-Vocalizer-RC5.zip)
on an isolated 39A10023 guest. This is a patch to ReadAlong cdcdeea,
not a merge into the shared reader. It predates the newer layout work.
The [earlier demo](P5-chapter.md) used one fixed chapter.

## Create a book

Supply UTF-8 English text with one sentence per line. Leave a blank
line between paragraphs. File order is chapter order. File stems are
chapter titles. Pick a new short ID for the edition so a recording and
its progress remain separate. For example, run this in NanoApps-platform.

```sh
nice -n 10 python3 tools/vocalizer_book.py build/lantern-voice \
  --title 'The Lantern Keeper' --author 'ReadAlong Fixture Authors' \
  ../ipod-readalong/fixture/dist/the-lantern-keeper/chapters/ch0[12].txt
```

The generated folder belongs under Data/ReadAlong/books in a staged guest.
It contains manifest.json with top-level "narration" set to "vocalizer"
and only plain chapter files. Limits are 128 chapters, 768 sentences
and 98,303 bytes per chapter. An ordinary book missing its cue sheet
still fails validation. The reader rejects mixed speech and timed audio,
figures and inline images.

Open the book and press Play/Pause or tap a sentence. Single toggles
pause. Double starts the next sentence and triple starts the previous
one in this chapter. A tap starts that sentence. The active sentence
follows the output counter across pages. Chapter end loads the next
text and starts a new synthesis. Library and Home stop speech. The
mode has one voice and speed, with no recording checkpoint or word
timing. P8 narration and speech cannot claim the output together.

## Lifetime and limits

The resident loads speechd only on START. The service copies the entire
chapter into its own heap. It splits long lines at spaces or UTF-8
boundaries up to 144 bytes. Each request has a 12-second PCM limit
and 20-second watchdog. Slower or overlong utterances can fail. It
drains a cancelled request before reusing the receiver. A stuck
firmware job may require reboot. The service keeps the initialized
voice and worker for this boot and releases chapter storage after stop
and drain. It rejects an already active firmware voice on cold start.
Stock VoiceOver coexistence and physical audio routing are unverified.

Three rotating buffers feed one SFX chain. Retire a buffer when the
playhead crosses it, so resume can discard rendered lead without
skipping words. An exceptionally slow request can still leave a gap.
The 2,072,976-byte chapter allocation needs a contiguous block. Another
1.5 MiB must remain free in total. In the guest the largest free block
fell from 4 MiB to 2 MiB by chapter two, with over 6 MiB free in total.

## Reproduce

Apply [the reader patch](readalong-vocalizer.patch) to a private source
archive. Use a disposable, dependency-ready platform checkout for
SDK_ROOT because the reader build writes its apps/readalong directory.

```sh
R=$(mktemp -d "$PWD/build/reader-XXXXXX")
git -C ../ipod-readalong archive cdcdeea app ui core third_party | tar -xf - -C "$R"
patch -d "$R" -p1 < docs/platform/readalong-vocalizer.patch
nice -n 10 make -C tests/platform vocalizer-book RA_SOURCE="$R"
nice -n 10 bash "$R/app/build_nanoapp.sh" "$SDK_ROOT"
```

Use the release build steps first. Reserve the single QEMU slot.
Run each scenario serially through the bus with nice -n 10,
SOURCE_DATE_EPOCH=1797836804 and the replay-enabled QEMU_ARM.
Pass tests/platform/guest.py the reader ZIP and either
tests/platform/vocalizer.json or tests/platform/vocalizer_controls.json.

| Session 1 guest | Observed result |
|---|---|
| r590934, book phase | Ten sentence highlights across five pages, nine distinct consecutive screenshot bands. Both channels and repeats agreed. PCM hashes matched 376472 and 349393 mono frames excluding only the initial 80 ms fade of each chapter. No intra-chapter mixer gap. Chapter break 2164 ms. |
| r383777, controls | Resume from frame 24938, double to sentence two, tap then Home during synthesis, 44737 stale native frames drained, relaunch spoke again with one voice initialization. |

The controls phase in r590934 originally failed an assertion requiring
both launches in the final trace ring. The first launch had wrapped.
The early replay snapshot checks the first launch. The final ring
checks unload, relaunch and successful speech. Both captures passed
the corrected checks. No hardware was used.
