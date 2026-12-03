# smpltrek-loopstart cheat sheet (v0.4, work in progress)

Unofficial patch for the Sonicware SmplTrek, system 3.2.174. One-page reference for every control the patch adds. Tested on one unit only; read the README first and back up your card.
Notation: **A / B / C / D** = the four knobs under the screen. **FUNC + knob** = hold FUNC and turn (or push) the knob.

## 1. START POS page (loop clip: EDIT on the track, then push knob B)
| Do | Result |
|---|---|
| knob A | START moves in beats (a faster turn moves whole bars); shown as bar.beat |
| FUNC + knob A | **Shift**: every loop clip in the scene moves by the same number of beats |
| FUNC + knob B | **Set all**: every loop clip goes to this clip's bar (shorter clips wrap) |

## 2. Clip list (on a loop clip's EDIT page: FUNC + turn knob D)
- Title `SCENE n PLAY/STOP`. Columns: T track, STRT start, NOW play position, LN audio length (bars), SEQ loop length (bars).
- UP/DOWN or the VALUE knob selects a row. Knob A moves the selected start; FUNC + knob A moves the others with it. OK opens that clip. CLR closes. PLAY plays the viewed scene.
- **WARP**: FUNC + turn knob B (right = on, left = off; off at power-on).
- Modulo looping: after a START change the clip loops what is left; START at 1.1 restores the whole clip.

## 3. SILENCE / LOOPER page (v0.4) - open it from the clip list: FUNC + knob C
**Columns:** `T` track, `MODE` (SIL, MASK or INS), `IN`, `OUT`, `N`, `X` (armed). IN and OUT are bar.beat counted from the loop's own start. `OUT 1.4` means "through the end of beat 4".
`NOW 5.2 /22` (top line) = where the longest loop of the scene is now, and how many bars it has (`+n` = bars an INS adds).
Title: `SCn SILENCE ON` / `ARM` (on but no line armed yet) / `OFF`.

**What the three kinds do**
- **SIL** mutes the stretch IN to OUT (playback only; the track comes back each time the loop comes round).
- **MASK** records the section as it plays, then plays copies **in place of** the next bars (those bars are hidden).
- **INS** records the section, plays copies, and **holds the track's own sound back** so it comes out after them (the song gets longer; stays inside 128 bars).
- **N** (2 to 8) = how many times you hear the section in total, the original included. A loop section is 1 to 8 bars. Everything is whole beats.

**Program a line**
| Do | Result |
|---|---|
| FUNC + knob D right | add the track's other line (a track can have one SIL line and one MASK/INS line) |
| knob A / knob B | IN / OUT (a fast turn moves whole bars) |
| FUNC + knob A | N (2 to 8) on a loop line |
| FUNC + knob C | change this line's kind: SIL, MASK, INS (a SIL line with a range becomes a loop line with the same range) |
| OK | arm / disarm the line (the X); arming a loop line reserves its recording memory |
| knob C (no FUNC) | whole feature on (right) / off (left) |
| knob D (no FUNC) or UP/DOWN | move the cursor to the next line |
| CLR | leave the page (settings are kept) |

**Remove and clear**
| Do | Result |
|---|---|
| FUNC + knob D left | remove the line under the cursor: an empty line goes at once; a line with a range asks `AGAIN: DROP LINE`, press again to remove it (its settings are wiped, the track's other line is untouched) |
| FUNC + DOWN, twice | clear **both lines of the selected track** |
| FUNC + OK, twice | clear **every line of this scene** |
| FUNC + CLR, twice | clear **every scene** |
| any other control after the first press | cancels the question |

**Messages:** `NO MEMORY` (recordings would not fit), `OVER 128 BARS` (an INS would make the scene longer than the unit allows), `TOO LONG` (section over 8 bars), `LOOP LINE USED` / `SIL LINE USED` (the other slot is taken), `NO LOOPS` (no loop clips in this scene).

## 4. Good habits
- Press **OK** after you finish editing: changing IN, OUT, N or the kind of an armed loop line switches it off again.
- To hear MASK or INS, pick a section that **differs** from what is around it. A 4-bar loop copying its own 4 bars sounds identical.
- Settings are saved with the project (`SILENCE.DAT` in the project's folder) when you leave the page **and nothing is playing**. After a change made while playing: press STOP, wait 2 seconds, then power off.
- Old silence-only files still load. Editing a project saved by this version and opening it in an older build of the patch is not supported.
- The page counts bars from the loop's own start (a 22-bar part that starts at audio bar 61 is bars 1-22 on this page).

## 5. Known limits (see releases/v0.4/RELEASE.md)
Not yet tested: effects sends on a masked/inserted track, audio export with a loop armed, Global tracks and takes, scenes on REPEAT, loops near 128 bars. A small click can occur at the start or end of a copy. The copy keeps the level the track had when it was recorded.

## 6. If something goes wrong
Hold HOME and power for BOOT MODE, then run SYSTEM UPDATE with the official `SmplTrek.bin` (see [flashing-and-recovery.md](flashing-and-recovery.md)). Unofficial and at your own risk; not affiliated with Sonicware.
