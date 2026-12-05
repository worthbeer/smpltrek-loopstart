# Unit test checklist - v0.4 / out49 (tick as you go; write the result next to each)
Card: backed up before every install. Test on a COPY of a project you can lose (SAVE AS is not covered by this patch; use a spare project). Recovery: HOLD HOME + power -> BOOT MODE -> SYSTEM UPDATE with the official SmplTrek.bin.

## A. Already passed on the unit  [x]
- [x] Boots with out48/out49; old silence rows load.   - [x] SIL per track/scene, save + reload, resets, export (earlier builds).
- [x] MASK heard (1 beat N=8, longer sections).  - [x] INS heard; MASK/INS switched live.  - [x] Loop lines saved to SILENCE.DAT.  - [x] Drop one line (empty, set, other line untouched).

## B. Core sound (do each on a section that differs from its surroundings)
- [ ] B1 MASK 1 bar, N=4 on the rhythm track: bars 3,4,5,6 all = bar 3's groove, then the song carries on in time.   Note: any click, gap, late return?
- [ ] B2 INS same section, N=4: groove returns exactly 3 bars late, nothing missing.
- [ ] B3 MASK 4 bars N=2 on a long track: bars 5-8 replay bars 1-4.
- [ ] B4 MASK and SIL on one track: a silent beat inside the copy goes quiet.
- [ ] B5 N = 2 and N = 8 on a short section (extremes).   - [ ] B6 section = whole 8 bars (the longest allowed).
- [ ] B7 INS near the end of a scene (copies run past the scene end): what happens at the next scene? Note exactly.

## C. Power and saving
- [ ] C1 Arm a MASK, leave page, STOP, wait 2 s, power off/on: the repeat plays WITHOUT opening the page.
- [ ] C2 Switch to another project and back: lines return; no stutter, no freeze.
- [ ] C3 Change a line while playing, then STOP, wait, power off: the change is saved (read back from the card by me).
- [ ] C4 Power off immediately after a change while playing (no STOP): note what was saved (expected: the older state, not a broken file).
- [ ] C5 PROJECT > SAVE with lines armed: project saves normally and the lines stay.   (SAVE AS: note only, not supported yet.)

## D. Stress (try to break it)
- [ ] D1 Arm/disarm/OK 30 times quickly while playing. - [ ] D2 Switch mode MASK/INS/SIL while playing, ten times.
- [ ] D3 Arm lines on 6+ tracks in one scene, play, change scenes. Watch for NO MEMORY, glitches, slowdown.
- [ ] D4 Change tempo while a loop line is armed. - [ ] D5 Change the loop's START / length (v0.3 features) under an armed line: the line should switch itself off or ignore (note which).
- [ ] D6 Scene with REPEAT 2 or 4 and a loop line: does the MASK/INS act on every pass? Note.
- [ ] D7 Reset keys while playing (FUNC+DOWN / OK / CLR twice).

## E. Not yet tested anywhere on the unit (the important ones)
- [ ] E1 Effects SEND turned up on a masked track: does the copy carry the send? Louder/quieter than the live track? 
- [ ] E2 AUDIO EXPORT mixdown with MASK, then with INS: do the copies appear in the file? Listen to the exported file.
- [ ] E3 Stems export: same, each stem.
- [ ] E4 Global tracks / takes: record a take over a scene, play back; then with a loop line armed.
- [ ] E5 INS that lengthens the scene: does the Global take stay in time? Does the timeline/header read right?
- [ ] E6 THE 128-BAR LIMIT (use a scene whose longest loop is 120 bars = LEN 120 x 1/1; emulator already passed these four cases):
    - [ ] E6a INS 1 bar, N=8 (adds 7 bars, total 127): arms (X). Play to the end: nothing breaks.
    - [ ] E6b INS 2 bars, N=5 (adds 8, total exactly 128): arms. Play to the end; note what happens in the last bar and at the loop around.
    - [ ] E6c INS 2 bars, N=6 (adds 10, total 130): refused, message OVER 128 BARS, X stays "-", nothing reserved.
    - [ ] E6d two INS lines on two tracks that together pass 128: the second is refused.
    - [ ] E6e after a refusal, lower N: it arms normally.

## F. Meters and limits
- [ ] F1 Audio meter while 4 lines are armed (stock load must stay under 75%).  - [ ] F2 Longest session (30 min) with lines armed: any drift, glitch, memory message.

## What to write down for each failed item
Scene/track, mode, IN/OUT/N, what you heard and at which bar, the NOW readout, any message, and (if you can) a photo of the screen. Then: leave page, STOP, wait 2 s, power off, card in the reader, tell me.
