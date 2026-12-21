# What to build after background playback

For the later results see [P5 text-only ReadAlong](P5-reader.md)
and [P6 publication](P6.md). The following estimates predate those tests.

These are estimates of active engineering hours for a first working result.
They exclude waiting for hardware. The ranking favors a useful ReadAlong
result that we can check. The addresses below use the same 39A10023 SDRAM
capture as P2, mapped at 0x08000000. No device was accessed.

| Rank | Proposal | Hours | Decision |
|---|---|---|---|
| 1 | P8 resident services | 4-8 | Generalize the proven audio service first. |
| 2 | P5 on-device speech | 8-16 | Try one sentence. Allow 12-24 more for highlighting if timing exists. |
| 3 | P7 Bluetooth headphones | 2-4 | Test the existing audio route on hardware. Allow 12-24 more for routing work. |
| 4 | P10 stock library | 8-16 | Read the catalog first. Allow 16-32 more for playing a selection. |
| 5 | P6 stock Now Playing | 16-32 | Research only. No verified way to publish an external item. |
| 6 | P9 live USB | 40-80+ | Defer. First demonstrate a read-only link without a volume handoff. |

## Evidence and first tests

**P8.** P4 guest r3e94f4 delivered 578,592 stereo frames across Home and
Quiz with zero SFX issues. Thumb 0x0802b6be calls a worker independently
of draws. The resident already loads netd and audiod in checked, separate
arenas. A boot-lifetime service can own data without needing a worker.
Use a fixed directory, one checked load per service, caller ID from the
foreground surface and versioned, size-checked messages. Keep the P4 API.
Test both audio and a saved listening position across surface teardown.
This is cooperative service hosting. There is no process isolation.

**P5.** NanoEmu docs/research/voiceover-tts.md identifies Vocalizer.
Rechecked Thumb 0x08161d28. The routine first tests a readiness byte at
0x08161d40. It copies text, terminates it, stores a byte and another word,
then posts opcode 2 to 0x08990530 at 0x08161d7e. The task at 0x08169238
branches on 2 at 0x0816927c. The firmware names VocalizerProcessText at
0x086cecbe. These facts support a speech trial. They do not establish
voice resources, initialization, the fourth argument's lifetime, audio
delivery or word offsets. Require a recorded phrase and cancellation
before trying a chapter. Sentence boundaries are the first timing target.

**P7.** BT A2DPService and BT A2DP Send Thread appear at 0x08044c94 and
0x0804cbbc. MeCCAOutputTask appears at 0x080a221c. AAP in
system/silver_resident/aap_transport.c handles accessory messages. It
does not establish an SFX-to-A2DP path. NanoEmu's SFX model bypasses
the physical route. Ask Claude to test paired stock Music, then stop Music
and try the same headset with Audio Demo, including disconnect and wake.

**P10.** The literal at 0x081d467c points to iTunes Library.itlp/Library.itdb.
NanoEmu docs/research/itunes-sync.md describes the fixture's SQLite bundle,
compressed iTunesCDB and empty iTunesDB stub. First compare read-only titles
and persistent IDs with a known library. sdk/hb_media.c can control an
existing queue. Selecting an arbitrary title still needs a verified API.

**P6.** TPodMediaPlayer appears at 0x081f7b88. Thumb 0x082676cc queries
a virtual method at +0x84. The SDK controls transport via 0x0841bfb4.
ReadAlong's SFX entry is 0x0841828c. None of these shows how to publish
metadata or a clock to stock Music. Require a reversible guest proof
with the user's prior queue intact before considering a device trial.

**P9.** The iAP Interface string at 0x08148f34 and the existing SCSI
tools do not prove concurrent app access. NanoEmu's
docs/research/interfaces-feasibility.md distinguishes a guest block
image from USB device enumeration. A live trace channel needs a transport
that leaves RetailOS in charge of the disk. Never test simultaneous host
and firmware filesystem writes.

Before the lower-ranked work, prioritize reliable resume after reboot
and pause on confirmed route loss. RAM-only services cannot restore a
position after power loss. The 3.5 mm unplug signal still needs hardware
evidence independent of the Lightning accessory task.
