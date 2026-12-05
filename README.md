# smpltrek-loopstart

> ## 🚧 Work in progress
> This is an early, experimental project, published as it stands. Expect rough edges, changes, and things that are untested (see **Status** below).
> It has been run on **one** SmplTrek only. Nothing here is finished or guaranteed.

A small, unofficial patch for the **Sonicware SmplTrek** (system **3.2.174**) for loop clips: START in beats and bars, scene-wide moves, a clip list
page, and "modulo" looping (a moved start loops what is left of each clip). It does **not** include any Sonicware firmware: you build the patched update
file yourself from your own official `SmplTrek.bin`.

> **Unofficial. Use at your own risk.** Not affiliated with or endorsed by Sonicware. Modifying firmware can leave a unit unusable until
> an official update is flashed again (it is recoverable, see [docs/flashing-and-recovery.md](docs/flashing-and-recovery.md)), and may void
> your warranty. Tested on **one** SmplTrek only (BOOT 1.0.17, SYSTEM 3.2.174, MCU 1.0.6). The builder refuses any other firmware version.

## Why this exists

This is a hobby exploration, not a product: a place to try out ideas for how a loop-based song-writing workflow on the SmplTrek could feel, based on
the author's own observations of the unit. It exists because **Sonicware** built a remarkable little instrument, and because
[seawaffle](https://github.com/seawaffle)'s open reverse-engineering work (the update format, the emulator, the safety notes) made it possible to look
inside safely. Thank you to both. Nothing here is meant to compete with, replace, or take anything away from Sonicware's work. If you enjoy the SmplTrek,
please buy and support Sonicware's products.

If Sonicware or any other rights holder has a concern about anything in this repository, please open an issue and it will be addressed promptly.

## What's new in v0.4 (work in progress): SILENCE and LOOPER

Open the page from the clip list with FUNC + knob C. **SILENCE** mutes a stretch of a loop track (playback only, saved per project and scene, also in exports).
**LOOPER** records a section of 1 to 8 bars as it plays: **MASK** plays copies in place of the next bars, **INS** plays copies and pushes the rest later.
One-page controls: [docs/cheatsheet.md](docs/cheatsheet.md). How things are tested and what the status words mean: [docs/testing.md](docs/testing.md). Full controls, test status and known behaviour: [releases/v0.4/RELEASE.md](releases/v0.4/RELEASE.md). Positions on the page count from the loop's own start.

| v0.4 | On the test unit | Emulator and tests |
|---|---|---|
| SILENCE: per track and scene, save + reload, resets, mixdown and stems export | **passed** | yes |
| LOOPER: MASK heard, MASK / INS switched live, saved lines read back | **passed** (previous build) | yes |
| MASK / INS names, dropping one line, live stress | not yet run on the unit | yes |
| Effects sends, export with a loop armed, Global tracks / takes, scenes on REPEAT, near 128 bars | **untested** | partly |

## What it does (v0.3.3)

> **If you built an earlier release, rebuild with v0.3.3.** Earlier releases could act on an old START value on the first knob action after opening the
> START POS page (fixed in v0.3.2), and from v0.3, PLAY with the clip list open started the song from the first scene (fixed in v0.3.3).

**On a loop clip's START POS page** (EDIT on the track, then push the **B** knob):

| Do this | Result |
|---|---|
| knob A | START moves in beats (a faster turn moves bars), shown as bar.beat such as `B2.2` |
| FUNC + knob A | **shift**: every loop clip in the scene moves by the same number of beats |
| FUNC + knob B | **set all**: every loop clip goes to this clip's bar (shorter clips wrap) |

**Clip list** (anywhere on a loop clip's EDIT page: hold FUNC and *turn* knob D): title `SCENE n PLAY/STOP`; columns T (track), STRT (start), NOW (play
position), LN (audio length, bars), SEQ (loop length, bars). UP/DOWN or the VALUE knob selects; knob A moves the selected start; FUNC + knob A moves the others
with it; OK opens that clip; CLR closes; PLAY plays the viewed scene, as on the EDIT page.

**Modulo looping:** after a START change the clip loops what is left (`clip length - start`); a start past a shorter clip's end wraps around it; START at 1.1
restores the whole clip. This replaces the clip's SEQ loop length (also one you set by hand), and SAVE stores it.

**WARP** (in the clip list: FUNC + turn knob B, right on, left off; off after power-on): on group moves, clips the global start has passed keep their full
length, so they play to their end, stay silent, then repeat. The others keep looping what is left.

**EDIT page:** while the song plays, EDIT still holds the scene; leaving EDIT now lets the timeline carry on.

## Status (read this)

| v0.3.3 | On the test unit | Emulator and tests |
|---|---|---|
| START POS page: beat snap, shift, set all (first action included) | **passed** | yes |
| Clip list, PLAY from the list, timeline continues after leaving EDIT | **passed** | yes |
| Modulo looping (heard), WARP switch, restore at 1.1 | **passed** | yes, on playback position |
| Loop starts and lengths after save + power cycle | **passed** | save writes only those values |
| Time signatures other than 4/4 | untested (4 beats per bar assumed) | untested |

"Passed" is the author's checklist on one unit. A START change made while playing takes effect at the next repeat, with a short pause just before it.
Loops behave predictably while the scene is held in EDIT; on the timeline some leave gaps. See [releases/v0.3.3/RELEASE.md](releases/v0.3.3/RELEASE.md).

The beat grid is each clip's own: beat = file length / (whole bars x 4), falling back to the project tempo when the file is not (within 2%)
a whole number of bars.

## Build the patched update file

You need your own official `SmplTrek.bin` for **3.2.174** (sha256 `3b6848b0f041bcf23c73d4b0357d2f3d6dc9e7e03752b32ff7322e91e6814e53`, 1,953,681 bytes)
from Sonicware, and Python 3. Prebuilt payloads are in `releases/`, so no compiler is needed:

```sh
python3 -I tools/build_image.py /path/to/official/SmplTrek.bin releases/v0.4/payload.bin releases/v0.4/symbols.txt out/SmplTrek.bin out/recipe.json
python3 -I vendor/sonicware_integrity.py verify --profile smpltrek out/SmplTrek.bin      # must say 2/2 integrity fields match
shasum -a 256 out/SmplTrek.bin    # v0.4: 3b179e33ed3b7b610225f821434bfcfc99047d191e304f4bade414a2844e2c74 (v0.3.3: 594f2a78...)
```

`build_image.py` checks the source hash, appends one code section (about 27 KB at `0xC3F00000` in v0.4), redirects five function pointers (the clip-edit page, the loop track's audio routine and the home screen), reseals the update file's CRCs, and verifies that nothing else changed
(older releases v0.1 and v0.2 were built with the builder of their own commit).
To rebuild the payload from source you need a `tic6x-elf` GCC (13.3.0 tested): `scripts/build_payload.sh`.

Then flash it like any official update, but **read [docs/flashing-and-recovery.md](docs/flashing-and-recovery.md) first**.

## Repository layout

- `src/`: the patch (C, no libc, runs inside the stock firmware's page handlers). `payload.c` includes the other files; `link.ld` places it.
- `tools/build_image.py`: makes the update file from your official one. `vendor/`: the container/CRC tool from smpltrek-re (MIT).
- `releases/`: prebuilt payloads, symbol lists, recipes and the expected output hashes. No firmware.
- `docs/knowledge-base.md`: what we learned about the firmware (addresses, data layouts, behaviours, how it was verified).
- `docs/flashing-and-recovery.md`: backup, flashing, recovery, and the hardware test list.

## Credits and licence

This project stands on the reverse-engineering done in [seawaffle/smpltrek-re](https://github.com/seawaffle/smpltrek-re)
(update-container and CRC scheme, symbol files, emulator, safety notes; MIT) and was checked with its emulator.
[seawaffle/enaga](https://github.com/seawaffle/enaga) (MIT) was used as reference documentation. See [NOTICE.md](NOTICE.md).
Code in this repository is released under the **MIT** licence ([LICENSE](LICENSE)). "Sonicware" and "SmplTrek" belong to their owners.
This README is not legal advice; if you are unsure about the rules where you live, check before modifying your device.
