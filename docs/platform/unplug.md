# Pause on removal of wired headphones

On 39A10023 the Radio action at 0x0825c1dc reaches
GoToRadioNoAntennaScreen if the tuner type is 2 and its antenna is absent.
0x08423c4c reads the manager at 0x088135f0. 0x0841c160 and 0x0840e048
follow +0x324 to the tuner. Vtable 0x087ed424 slots +0x38 and +0x34
read type +0x39c and antenna +0x390. Ignore the developer override at
0x08a91cc8. Dispatcher 0x08473790 handles 0x60001/2 and 0x60003.
0x084735d0 and 0x084735e8 set and clear the byte for selector 1 only,
then publish 0x20004 and 0x20005. A Mikey model string alone is unreliable.
0x0813c82c can clear that model during button handling.

Opt in after OPEN with HB_BG_JACK and ms=1 from the originating app.
Disable with ms=0. The message size and previous operations are unchanged.
The SDK player has the same option through hb_audio_pause_on_unplug(1).
The read-only sampler refuses incompatible objects. The worker requires
three consecutive valid samples on each side and pauses its own playing
stream under the engine gate. No UI, storage, Music command or automatic
restart is involved. Changing streams resets the option. Reconnect alone
does not play. This is an antenna presence signal, not an active output
selector. Enable only for wired listening. Bluetooth and Lightning are
outside this test.

Use the P1 guest procedure with audiod, unplug.json and a disposable
Narration ZIP built after make -j2 -C apps/narration clean with
EXTRA_CFLAGS=-DHB_JACK_GUEST in the environment. Clean again after packaging.
The test build invokes the stock dispatcher on the guest tuner. Never use
it on hardware. In r5a46ff selector 2 left presence high. Selector 1
removal triggered one UNPLUG and RAPAUS at 1725 ms, unchanged on replug.
The host suite covers bounce, unavailable reads and caller ownership.
Claude still needs to check the physical jack, screen off and after Home.


## RC4.2 hardening

An unknown sample resets only the candidate count. A stable connected
baseline survives the read failure. Three new absent observations are
still necessary. Repeating an enabled request leaves the baseline intact.
Disable, CLOSE and replacement OPEN reset the watch. A first opt-in with
an unavailable tuner still returns zero. The worker records UNPLUG from
the held clock after pause and releases its power vote on that tick.

The deferred worker log holds 128 ordinary events. After saturation it
retains the latest RAUND, RAHWERR, RADEC, RAERR, RAEND, RASTOP, RAPAUS
and UNPLUG, in order. RALOST still counts omitted or replaced records.
The host test fills the queue with 200 reports, interrupts a disconnect
with unknown samples and reissues opt-in. It verifies one pause on return,
no automatic restart and two subsequent debounce cycles.

For the background test build Narration with EXTRA_CFLAGS=-DHB_JACK_AWAY
in the environment. Package it separately and clean the app build.
Use tests/platform/unplug_away.json with guest.py. The harness stages
a second instance under the Quiz tile on the disposable disk. This
observer sends stock tuner events only after the original surface leaves.
It makes no service calls. Its selector 2 event leaves the antenna high.
Selector 1 removes it, then a later event restores it. The test checks
the held sample on re-entry and the silent WAV tail.
