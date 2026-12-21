# Background Vocalizer books

Use the [speech reader](releases/ReadAlong-Vocalizer-RC5.4.zip) with
the RC5.4 or RC6 runtime. This reference build comes from an isolated
ReadAlong cdcdeea archive and [this patch](readalong-vocalizer-rc6.patch).
It predates F10 through F13. Preserve the current reader and use a
separate test edition. See the [book builder](P5-reader.md#create-a-book).
Keep the folder name equal to the manifest book ID and use generated
chapters/chNN.txt paths. Use English sentence lines. An explicit
vocalizer edition has no recording, timed cues or figures.

Open the book and press Play/Pause or tap a sentence. Home keeps the
book speaking. Single pauses or resumes. Double moves ahead one sentence.
Triple restarts after two seconds or moves back. Navigation stays in the
current chapter and a held reader stays held at Home. Return to the
app to follow the live chapter and sentence. Library explicitly stops
speech. No spoken-book position survives reboot. The engine remains
initialized for the boot. Stop narration before editing the book.

## Lifetime

HB_SAY_BOOK copies up to 128 chapter names and the book ID. Only the
service owns the text, receiver, file reads and audio queue. The original
HB_SAY_START stays foreground-only. A separate speech power vote expires
after five seconds without refresh. Pausing drops the vote. The service
monitors the same debounced jack latch as P8. The foreground owner gets
first refusal of physical keys. P8 and speech cannot own service output
at the same time. A loading error or unreadable chapter stops speech.

After the last request from one chapter drains, speechd can reuse the
text buffer for the next file while prior PCM still plays. Each of three
slots carries its own chapter and sentence. UI position changes only as
the hardware playhead crosses the slot. A pause, navigation or cancellation
can discard queued audio. The service drains the in-flight synthesis
before reuse. The 12-second utterance bound and 20-second watchdog still
apply. Very short phrases or slow storage can exhaust the queued audio.

## Guest evidence

| Check | Result |
|---|---|
| reb7676 | All ten highlights across five pages. The chapter join at mono frame 376472 had zero inserted mixer frames, down from 2164 ms. The synthesized speech itself includes about 185 ms of quiet at amplitude <=100. |
| r3f7e44 | Home on the first sentence, UI unloaded, chapter change at Home, live return in chapter two. Both runs produced the same WAV, 1451730 output frames, SHA-256 65877876cdb235ca39c4f05f3bb40c476d337b41f3ea0603aed8502a0d8709fa. |
| r9c56d6 | RC5.4 ZIP. The reader received the initial key. After unload speechd received single, double, triple and single. Home images matched. The app reattached and Library stopped the mixer. |
| rbf5759 | RC5.4 ZIP. Twelve chapters at Home, black panel after 127 and 182 seconds, 8710380 frames over 197.514 seconds. All six passes matched after the startup fade, with one final drain. |
| rc72ab0 | Clean reconstruction of all five wrapped files. Host ASan/UBSan covered copied paths, held keys, lookahead and cancellation. |

Use the [original build procedure](P5-reader.md#reproduce) with the RC6
patch instead of the foreground patch. For tests/platform/guest.py use
--runtime with the runtime ZIP and the paired reader. Run vocalizer.json,
vocalizer_away.json, vocalizer_keys.json and vocalizer_dark.json serially
in the reserved guest slot. The older vocalizer_controls.json checks
the foreground-only app. No device tests have run on this implementation.
