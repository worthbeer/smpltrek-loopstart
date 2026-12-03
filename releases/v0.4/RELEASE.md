# v0.4 - SILENCE and LOOPER (work in progress)
- Base: official SmplTrek 3.2.174 only. Expected output image sha256 `3b179e33ed3b7b610225f821434bfcfc99047d191e304f4bade414a2844e2c74`.
- Payload 27,656 bytes (v0.3.3 was 8,160). The largest build that has run on the test unit is 27,664 bytes (the build one step before this one).
- **SILENCE** (playback only, nothing is recorded or changed in your audio): on the loop clip list, FUNC + knob C opens a page. Per track and per scene you can
  mute a stretch (IN to OUT, whole beats) of the scene's longest loop; the track returns every time the loop comes round. Saved with the project
  (`SILENCE.DAT` in the project folder). Works in the mixdown and in stems.
- **LOOPER**: a loop line records a section of 1 to 8 bars as it plays and repeats it. **MASK** plays N copies in place of the following bars (those bars are
  hidden); **INS** plays N copies and holds the track's own sound back, so the music comes out afterwards (the song gets longer; kept inside the unit's 128 bars).
  N = 2 to 8 counts the original. A track can have one loop line and one silence line at the same time.
- Page keys: FUNC + knob D right adds the track's other line, left drops the line under the cursor (asks twice when it has a range); knob A / B = IN / OUT; FUNC + knob A = N;
  FUNC + knob C = SIL / MASK / INS; OK = arm (X); knob C = whole feature on / off; CLR = leave. Resets (press twice): FUNC + DOWN the track, FUNC + OK the scene, FUNC + CLR everything.
- Everything is hooked by vtable words; no stock code is edited. The recordings use the unit's heap while a line is armed and are given back when it is switched off.

## What has been checked
- **On the test unit:** SILENCE (per track, per scene, saved and reloaded, resets, mixdown and stems export). LOOPER: MASK heard working on a 1-beat and on longer sections; MASK and INS
  switched live on an 8-bar pattern (previous build, 27,664 bytes). Saved loop lines were read back from the card.
- **Emulator only (not yet heard on the unit):** the MASK / INS names and dropping a single line (this build); a loop line on a track whose own loop is shorter than the map; 12 rounds of
  arming, switching and dropping lines while the scene plays (still plays, memory accounted for, saved file valid).
- Logic tests (1,500 random cases of the looper maths with the address sanitizer, 4,600 of the silence maths), build checks, and the emulator suites through the unit's controls.

## Not tested yet
- Effects sends on a masked or inserted track (the copy carries the send scaled by the live send level, unverified).
- AUDIO EXPORT with a loop line armed; projects with Global tracks / takes; scenes set to REPEAT; a loop line near the 128-bar limit.
- Playback of a saved loop line after a power cycle on the unit (the file is written and was read back; replay after power-on is tested in the emulator).

## Known behaviour
- There can be a small click where a copy starts or ends over sound underneath (no edge fades yet).
- The copy is the level the track had when it was recorded, so it can sit differently against the scene it lands in.
- The loop copies what the track plays: a section that is a whole multiple of a short loop sounds the same as the loop; pick a section that differs from its surroundings.
- A saved file written by this version (3,024 bytes) is read by this version; files from the silence-only builds (1,360 bytes) still load. Editing an armed loop line switches it off (press OK to arm again).
