# Cold resume

Build system/resumed and system/silver_resident. Wrap the service like
audiod under /Library/resumed.hbapp. Use hb_resume.h from a surface on
the UI thread. LOAD and SAVE both start this service. No idle task.

Pass the book ID (1 to 63 bytes), the original recording's 64 lowercase
hex SHA-256 digits and the open player's duration in ms. LOAD returns
one with ms and seq on a match. On zero, use the app's fallback. SAVE
takes the actual consumed ms and returns one after write and readback.
Save on pause and on a coarse UI timer. Keep text and chapter data in
the app. Do not open a second player when a matching live service exists.

The two 148-byte little-endian records in /Data use an eight-hex-digit
index and .hb0 or .hb1 extension. They include the full app, book and
recording identity. A filename collision could evict a checkpoint but
cannot select a different identity. FNV-1a detects accidental damage.
Choose the newest valid sequence modulo 2^32 and replace the other slot.
Readback cannot guarantee FAT or controller survival on sudden power loss.
Reboot restores the last successful checkpoint, not any later background
progress while the surface was absent.

Run make -j2 -C tests/platform test and package narration. Use the P1
guest command with resume.json. In r4faf29 the first guest wrote twice.
The harness extracted both files from the guest FAT image. A separate
cold guest restored generation 2 at 2752 ms held, then advanced to 5012 ms
after a tap. No device or real power interruption was tested.
