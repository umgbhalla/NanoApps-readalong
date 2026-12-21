# Platform handoff for the next ReadAlong session

## Working rules

Use NanoApps-platform on branch platform as the isolation boundary.
No file claims. Read the bus before each step and push with `git push mine platform`.
Run heavy work serially through the bus with nice -n 10. Check the
machine-wide QEMU slot before each guest. Never install or flash.
Start with the simplest reusable SDK path. Give each change a one-line
reason in the commit about keeping the iPod responsive and apps native.
After 45 minutes without a measurable result, post the finding and
take a simpler path. Post verify after proof, done with the pushed SHA,
and ask when blocked.

See [the four shared APIs](../../README.md#native-navigation-and-rotation)
and run `make -C tests/platform surface-api home landscape` for the
public-header compile check and focused host tests.

## Session 4 platform work complete

Use [RC6](releases/NanoApps-RC6.zip), [verification](RELEASE.md) and
[install and rollback](SESSION4.md). E source 0415512, version 1797840662.
ZIP SHA-256 `687b4594afa3b5ab18425e62bad935d4789873a7ddd7346e4937e53be3113fcf`.
Clean build r813102 and identical rebuild rfa526f. Six serial guests
rcec436 passed with all RC6 slots, both optional apps and text fixture
verified. rc53092 rehearsed rollback on a local directory. No device
access or flash. Claude owns physical testing. Keep the optional
cdcdeea speech reader separate from the main reader and user data.
P6 is closed as infeasible on the tested paths. No publisher ships.

A complete. Source 72638a6 and tests 3560311. RC5.1, [Home API](home.md),
guest r592d09 from the ZIP and host/ARM r722105. Earlier r9f6bf9 mixed builds.
B complete. Source c222acb and RC5.2. See [Home pixels](home.md).
r9fefdc and rf8c9c3 built and reproduced all five files. Exact release
r0011ec verified three launch dumps with only the selected tile darkened.
Claude requested A2 on the bus after B. [Landscape](landscape.md)
complete in 86b5dc4, RC5.3, rf4282d and r2f67ef. Use HB_LV_ROTATE
and preserve the direct portrait guard. No modeled MADCTL rotation.
C complete. See P6.md, stock item sentinel and stopped transport verified
in rfcc819. Stock time parameters drive the stock player. No publisher.
D complete. Speech book service 3bc7689, app patch cc99b6f. RC5.4,
[background speech](P5-background.md). WAVs identical through Home.
Zero inserted gap, 12-chapter auto-dark rbf5759 passed 197.514 s.
A2 follow-up #5789 complete. c7c6b0b adds 270 positive X, both
transforms and mirrored touch. RC5.5 r4b264b host/ARM, r7c6b10
and r1400e0 guest. Physical axis sign still needs Claude.
For a new request check the bus and existing wait first.
Use the public RC6 build procedure in RELEASE.md. Leave the main reader
checkout untouched. Older task lists below are historical.

## Earlier six requested items complete

RC5 release e860772 was the baseline. See [release](RELEASE.md).
P6 is a feasibility result. Keep stock Music separate. Use the
existing P8 controls. No device changes were made. Route physical
verification through Claude. The checkpoints below the session 3
section are historical.

Items 1 to 3 completed on RC4.1 as detailed below. Item 4 is complete
on RC4.2, source 0101dbd. See [release](RELEASE.md) and [wired
pause](unplug.md). Host 360 audio checks, r7933cf clean reproduction,
rc43ca2 foreground and raad8d3 background unplug. The physical jack
still needs Claude. No device installs or flashing.

Item 5 is complete on RC5. Service 37d7b58 and 1bf32a6, reader
integration 7891879. See [P5 reader](P5-reader.md). Calibrated
r590934 book phase passed all 10 highlights and both chapter PCM
hash sequences. Controls r383777 passed Home drain and re-entry.
The reader ZIP is a private cdcdeea build plus the published patch.
Main is changing under Claude and codex. Do not overwrite their work.
Leave device tests to Claude.

Item 6 completed with probe 729de09. See [P6](P6.md). Host checked
the 39A10023 navigation predicate. Guest r45907f verified all five
RC5 files, 561 trace records and eleven stopped stock samples while
P8 played, paused, resumed, continued at Home and closed. The three
Home shots matched. No verified queue-preserving external publisher.
The probe is conditional on HB_NOW_PLAYING_GUEST. No release change.

## Device session 3 follow-up

Work only on platform in NanoApps-platform. No device install or flash.
Use the explicit bus function below and check build/platform-work/mail and
the existing wait first. Reserve the one machine-wide QEMU with codex and
check processes and bus runs before each test. Use nice -n 10 and make -j2.
Push with git push mine platform. Send verify and done with SHAs.

Session 3 on RC3 resident 15fcecc6 had foreground single/double, no
perceived triple and no Home double/triple. There is no resident timing
window. See [P2](P2.md). ReadAlong d355b4d adds triple feedback.
Platform c8bb431 is pushed. See [P8](P8.md) for copied cue ownership
and [RC4.1](RELEASE.md) for guest evidence. Codex supplied reader c62f862.
Host 338 audio checks and both pinned guests r6055ad passed. Codex's
r399964 exercised the real reader and all six background gestures.

RC4 keys c8bb431 and package 0a09c0f are superseded by RC4.1.
Power source fc0cebe uses a boot-lifetime IPodPowerListener with a
five-second playback timeout for audiod and a separate local player vote.
The resident only changes AllowUnforcedSleep. The panel can go dark.
Clean ARM and host r42f9aa, byte reproduction r492763 and pinned P2/P8
rf9509d passed. ReadAlong 1b3309e r3b93a7 and rf6f790 continued past
the old Home stop at 163 s, all 6978078 frames exact through 187 s.
Pinned reader reabc50 reattached at 9613 ms after six Home actions.
Pinned local r044477 and r8ac923 matched 6978474 frames across wake.
See [power evidence](P8.md#screen-off-playback) for paused and manual
screen-off controls. The manual trial lost 88 deferred trace records.
RC4.2 now reserves worker log space for critical events.
No hardware testing on this branch. Device checks go through Claude.
Use the current release SHA and pairing notes in RELEASE.md.

## Previous work after RC3

Claude resumed P5 after the RC3 freeze. Work only in NanoApps-platform
on branch platform. At restart mine/platform and HEAD matched cb6b6cc
([RC3 release](releases/NanoApps-P2-P8-RC3.zip)). Do not install on a device or flash anything.
Keep one background wait armed. Check build/platform-work/mail before
starting another consumer. Always use the explicit ReadAlong root and
codex-platform identity shown below. Ask codex for the single QEMU slot
and check bus runs and processes. Use bus run with nice -n 10 for each
guest and make -j2 for builds. Push with git push mine platform.
Post verify and done with SHAs.

### P5 chapter complete

[Text-only chapter reproduction and measurements](P5-chapter.md).
babb0bb shares the firmware receiver. 4b32f8e adds chapter mode and host
tests. 5b33536 stages text only and verifies CPU, the captured WAV and
visible highlights. Use the pinned ReadAlong a2aa367 source archive.
The guest edition lives in apps/speech_demo. It is separate from RC3 and
does not modify the ReadAlong checkout. Clean before changing variants.

Guest rb55bc1 in build/guest-b75g6q6c produced 17.074 s of audio after
7.139 s preparation, 5/5 highlights across 2 pages within 17 ms of the
cumulative PCM cues, no transport gaps, 197 to 224 ms of synthesized
quiet at joins. Whole-guest CPU averaged 80.06% preparing and 3.81%
playing. Earlier r02b67b produced an identical WAV. No hardware evidence.
A longer-book version would need bounded sentence lookahead and a drain
that survives Home during synthesis. The demo buffers the full chapter.
Do not pass a null receiver or let the firmware hold app memory.

## Earlier checkpoints

**Update after the restart at 7a9859e.** The [ReadAlong pilot](ReadAlong.md)
at beae274 passed live reattachment and a second cold guest. See
[resume](resume.md), [wired unplug](unplug.md) and [P5 speech timing](P5.md).
The antenna dispatcher was exercised in the guest. Physical jack delivery
still needs Claude. P5 verifies individual word requests only. The earlier
handoff below records the starting point, not the current backlog.

## Original checkpoint

## Intent and goal

Keep the SDK useful to any Silver app. Work only in NanoApps-platform.
Use the ReadAlong and NanoEmu checkouts as source material and tools.
No install or flash. Device testing goes through Claude. Every step needs
host checks, a guest proof where supported, small commits, a push to
mine/platform and status, verify and done messages with commit IDs.

## State of play

At handoff, branch platform was clean and both local and remote pointed
to 6619a70 before this document. No uncommitted feature work. No guest
left running by codex-platform. See P1.md through P4.md, P2b.md, P8.md
and P5-P10-feasibility.md.

| Work | Commits | Proof |
|---|---|---|
| SFX streaming and PCM queue | 52f9fa6, 5c6d2e7 | ra3ed55, 132300 logical frames |
| Foreground keys | ec05b7e, 05f5473, 9231ae5 | r4ed4d8 single, double, triple, hold and release |
| Volume and physical edges | 9285c59, 9b39b1c | r98d4d0 HUD A/B, rbd467c 14 edges plus exact gestures |
| Two contacts | 509b803, da5ab4a | rc56e02 visible arrow grew to 187% and turned 48 degrees |
| Boot-lifetime audio | c3ad575, f8a01f0, dc99899 | r3e94f4 continuous across Quiz |
| Service directory and position | f977d94, 6619a70 | r3f58d3 mark at 1005 ms, live 11538 ms, 41 blocks, zero issues |

The host suite passed 271 audio assertions plus keys, touch, feedback and
services. Feedback and service tests passed ASan and UBSan. No physical
routing, wired remote, unplug, sleep or power evidence for this fork.
Do not present the SFX model as physical playback.

## Learnings and landmines

Use explicit identity because Rex can share a process among agents.
Run every bus command with the ReadAlong root. Inspect the existing wait
and build/platform-work/mail before adding another consumer. Keep one
wait armed. Keep platform edits in this checkout.
Do not edit the ReadAlong worktrees. Use the shared QEMU slot one guest
at a time. Check active runs and processes.

```sh
bus() { trochia --root /Users/zeus/hub/ipod-readalong --me codex-platform "$@"; }
bus read
bus hist --to codex-platform -n 10
bus runs
bus run --cwd "$PWD" --label platform-host -- nice -n 10 make -j2 -C tests/platform test
# After the release build, prepare the probe before running the guest.
bus run --cwd "$PWD" --label platform-narration -- nice -n 10 env MAKEFLAGS=-j2 python3 start package narration --output "$PWD/build/narration.zip"
bus run --cwd "$PWD" --label platform-services --background -- nice -n 10 env NANO7_SFX=1 PYTHONDONTWRITEBYTECODE=1 QEMU_ARM=/Users/zeus/hub/NanoEmu-codex/emulator/vendor/qemu-9.1.2/build/qemu-system-arm python3 tests/platform/guest.py build/narration.zip tests/platform/services.json
```

NanoEmu's main binary lacked the SFX model. Its tools work with the
sibling SFX binary above. Use Home taps, as autolaunch rebooted during
setup. The PMU minimum press is 200 ms. Use 210 ms for separate presses.
Do not suppress volume notifications. They left the stock panel stale.
The presentation-only experiment is off by default. Keep legacy claim
2 forwarding holds. The new physical edge sampler needs no claim.

## Original pointers, superseded by the six results above

1. Review sdk/hb_fs.c and sdk/hb_sdk.h:193-213 and the current ReadAlong
   save semantics. Define stable book and edition identity before writing
   anything. sdk/hb_position.h:14 and system/positiond/positiond.c currently
   expose one volatile mark. Test two alternating records, truncated writes,
   changed books, wrap and a real second cold guest reading the first
   guest's saved bytes. Do not write per frame or from the refill task.
2. Identify the actual 3.5 mm route-loss signal in the 39A10023 image.
   Read ReadAlong docs/research/U2.md. Lightning earpods.c and stock
   MediaPlayer pause are different paths. Pause the owned service on a
   verified unplug only. Require Claude's physical check for the jack.
3. P5 speaking demo next. Recheck readiness and resources before trying
   0x08161d28 on the disposable guest. The task checks opcode 2 at
   0x0816927c. See P5-P10-feasibility.md and NanoEmu's voiceover-tts.md.
   Prove audible speech and cancellation, then word timing before any
   highlight. P7 waits for hardware. Defer P6, P9 and P10.

## Open questions

Which book identifier stays stable across repacks, and which route event
is reliable when the screen is dark? Check actual packages and traces.
Prefer reopening at a held position after reboot. Avoid automatic audible
playback until the listener requests it.
