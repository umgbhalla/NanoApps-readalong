# RC3 platform release for device session 3

[Download the P2 + P8 runtime](releases/NanoApps-P2-P8-RC3.zip).
Use only with an existing NanoApps disk bootstrap on RetailOS 1.1.2
(39A10023), ABI 2. This is a disk runtime update. It contains no firmware,
ReadAlong app, books or speech demo. No device was used for this release.

**App dependency.** ReadAlong main at `234815a` claims the P2 ring but
uses its own ra_refill player. Installing this runtime alone will not make
that player continue across Home or use the P8 unplug watcher. The
[ReadAlong pilot](ReadAlong.md) demonstrates opt-in at 1x. Keep that test
app separate from the RC3 speed build.

| File inside the ZIP | Bytes | Role |
|---|---:|---|
| Library/resident.hbapp | 59940 | P2 foreground dispatch and P8 service loader |
| Library/audiod.hbapp | 59060 | Background MP3 playback and opt-in wired pause |
| Library/positiond.hbapp | 188 | Book position for the current boot |
| Library/resumed.hbapp | 1168 | Two validated disk checkpoints per recording |

Build source `ed1b3f94a9ad8ee8d48e76842eeebfeb1bcd5a64`.
All four HRL1 images have HBVR metadata, version 1797801674
(`0x6b2846ca`), firmware `0x00010102` and a checked trailing checksum.
Use the wrapped files from the ZIP. The raw make outputs lack the wrapper.

## Verify on the Mac

Run in NanoApps-platform. These commands operate only on a fresh local
directory. Keep build.json and SHA256SUMS on the Mac.

```sh
set -e
ZIP=docs/platform/releases/NanoApps-P2-P8-RC3.zip
echo "9ea9659bfe08e182dc3173184c0ebbee260e4f1e8662625547fdf318f8e6052d  $ZIP" | shasum -a 256 -c -
mkdir -p build
STAGE=$(mktemp -d "$PWD/build/rc3-XXXXXX")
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
and one triple goes back. Check RAKEYABI 2, RAKEYEV 1/2/3 and one matching
RAPHK per gesture. Holds, volume and Home retain stock behavior with
ReadAlong claim 2. Check stock handling again after exit.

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
remove only the RC3 copy after its hash matches the release. Preserve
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
      "system/$name/build/$name.hbapp" "build/rc3-rebuilt/Library/$slot.hbapp" \
      --version 1797801674
    cmp "build/rc3-rebuilt/Library/$slot.hbapp" "$STAGE/Library/$slot.hbapp"
done
nice -n 10 make -j2 -C tests/platform audio keys services resume
```

The pinned version above is only for reproducing this source. Use a new
source timestamp for a later release.

| Check | Result |
|---|---|
| r9a15af and r77a277 | Clean ARM builds passed the Thumb FP gate. The commands above reproduced all four wrapped files byte for byte. Host keys, services, resume and 295 audio checks passed. |
| r1bb4a2 | Audio Demo received exactly single, double, triple, hold and release with 14 physical edges. Its resident matched the ZIP. |
| r0de5da | All four files matched the ZIP. The isolated ReadAlong pilot continued across Home and Quiz, reattached at 15168 ms and saved generation 2 at 17430 ms after a single pause. |
| r096252 and r5a46ff | Prior guests with identical unwrapped code and earlier wrapper timestamps restored 17417 ms held after cold boot and paused on an injected tuner disconnect at 1725 ms, respectively. |

The last row uses separate experiments. No physical plug, device installation
or rollback was tested. See [resume](resume.md) and [unplug](unplug.md).
