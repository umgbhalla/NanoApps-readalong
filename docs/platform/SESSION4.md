# RC6 device session 4

Claude coordinates physical tests. This update assumes RetailOS 1.1.2
build 39A10023, ABI 2 and a working NanoApps disk bootstrap. Stop if
any of those checks fail. No firmware, bootstrap or installer is included.
Never copy the archive wholesale to the device.

## Verify and back up

1. Check the ZIP SHA-256 against docs/platform/RELEASE.md. Extract on
   the Mac into an empty directory. In that directory run
   `shasum -a 256 -c SHA256SUMS`. Every entry must pass. Keep the
   instructions, build.json and checksums on the Mac.
2. Stop playback and sync activity. Confirm the mounted nano by identity
   and build. Check the existing Library/resident.hbapp. Record free space,
   the original Home layout, the reader version and the active book.
3. Make a dated Mac backup of Library, Apps and Data including hidden
   files, ReadAlong progress and Data/????????.hb0 and .hb1 checkpoints.
   Compare file names, sizes and SHA-256 values against the volume.
   Record any missing targets. Keep the original resident and matching
   services together. Stop if backup verification or space checks fail.

## Install the disk runtime

1. In the existing Library directory, stage resident.hbapp, audiod.hbapp,
   positiond.hbapp, resumed.hbapp and speechd.hbapp from RC6 under
   unused temporary names. Leave every other file alone. Speechd loads
   on demand. It can be omitted for recording-only tests if absent before.
2. Use `cmp` on each staged file against the verified Mac copy. On a
   mismatch, leave all originals intact. Rename services first and the
   resident last. If a rename fails, restore the previous set before reboot.
3. Run `sync`, compare every final file again, eject cleanly and restart.
   The resident and loaded services persist until reboot. Check Home,
   the primary reader and stock controls before proceeding.

## Test the primary reader first

Use the session's current cue-enabled app with a P8-compatible recording.
App gestures and snapshot display require a reader built with those APIs.
The optional reader below is a separate speech test.

- Compare an in-app Home request with the physical button. Check one exit,
  normal Home navigation, no stuck surface, no stray key and uninterrupted
  P8. Check the launch image for the pressed tile on repeated launches.
- In the reader and at Home, try single to pause or resume, double for
  next and triple for previous or restart after two seconds. A paused
  seek stays paused. Check one action per gesture, no Music overlay and
  live reattachment. Verify normal volume, holds and stock keys after close.
- With a long recording, leave Home untouched for over three minutes.
  Repeat after manual screen-off. Check advancing audio, then normal
  sleep when paused. At low volume test wired removal in the app, at
  Home and with the screen dark. Reconnect must stay paused.
- Save while held, restart and check the same recording and time. Only a
  foreground checkpoint is durable. Stock Now Playing publication is
  unsupported. Leave the stock queue untouched.

## Optional trials

Use only the specified subtrees under optional. Stage each complete
folder under a temporary name outside Apps, compare it to the Mac copy,
then move it into place. Sync, verify and eject before every test.

- **Landscape** goes in Apps/Landscape.nanoapp. Skip if already present.
  Tilt before tapping to check 90 and 270 in separate launches. Check
  sensor sign with Home on the left for 270. After the first tap the
  demo selects 270, then returns to portrait after the second. Check
  the highlighted target, Home and unchanged stock orientation.
- **Vocalizer** requires the RC6 speechd. The bundled ReadAlong app uses
  the same hb.readalong identity as the primary reader. It is based on
  cdcdeea and predates F10 through F13. Stop recording playback. Back up
  the latest reader and its data again. Move the primary ReadAlong.nanoapp
  and Data/ReadAlong aside to separate, verified storage outside Apps
  and Data. Keep only one reader identity visible. Stage
  optional/Apps/ReadAlong.nanoapp into Apps and optional/Data/ReadAlong
  into Data. Restart and open The Lantern Keeper. Start speech, return
  Home during the first sentence and listen through the chapter change.
  Test single, double and triple separately. Reopen during chapter two,
  check the live highlight and use Library to stop. Speech position does
  not persist across a reboot. Save the trial data separately and restore
  the primary reader and its latest data before normal use.

## Roll back

On a bad readback, launch failure, stalled audio, leaked key or stuck
screen, stop the trial. Remount the same verified volume. Save new
progress and diagnostic files separately before restoring anything.

1. Stage and compare the backed-up services and original resident using
   temporary names. Restore services first and resident last. Remove a
   newly introduced file only if its original absence is recorded and
   its hash still matches RC6. Preserve unexpected changes for review.
2. Restore any displaced app and data as a matched pair. Keep all user
   books and the latest progress. Move trial data out separately. Check
   all restored files against the backup inventory.
3. Sync, eject, restart and confirm the old Home layout, reader launch,
   saved book and stock controls. If the volume cannot be mounted or a
   comparison fails, stop and report the failure. Do not flash.
