# v0.3.3 - clip list PLAY fix, safety guard (work in progress)
- Base: official SmplTrek 3.2.174 only. Expected output image sha256 `594f2a784c202ecaef9d2d51a9f6b3d452faa0a893b4dfad66c6505727008b4a`.
- **Fix (v0.3 to v0.3.2):** pressing PLAY while the clip list was open started the whole song from the first scene that is on. It now behaves like PLAY on
  the EDIT page: the scene you are viewing plays and stays.
- **Safety:** if the track or scene number is ever outside the unit's tables, the patch changes nothing (the stock knobs still work).
- Screen: the list's `OK=GO` hint is gone (space); `WARP ON` and `NO LOOPS` share the bottom line.
- Source is split by subject (`src/payload.c` includes `fw.h`, `grid.h`, `readout.h`, `page.h`, `loops.h`, `list.h`, `hooks.h`). Payload 8,160 bytes.

## What has been checked
- **On the test unit: the author's full checklist passed** (boot, normal playback, START POS first actions, clip list, modulo loop heard, WARP, restore at
  1.1, timeline continues after leaving EDIT, PLAY from the list, values after save + power cycle).
- Logic tests against a simulated unit, build checks, and 70 emulator checks through the unit's controls, including playback and what Save writes.

## Known behaviour
- A START change made during playback takes effect at the next repeat, with a short pause just before it; later repeats are seamless.
- In the emulator a track has been seen to read "stopped" for under 0.05 bar at a restart; whether that is audible is not known.
- Loops behave predictably while the scene is held in EDIT; on the timeline some leave gaps.
- A START change through the patch replaces that clip's SEQ loop length; SAVE stores it. 4 beats per bar is assumed.
