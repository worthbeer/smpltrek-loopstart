# v0.3.2 - START POS page fixes (work in progress)
> **Superseded by [v0.3.3](../v0.3.3/RELEASE.md):** pressing PLAY while the clip list is open starts the song from the first scene that is on.
- Base: official SmplTrek 3.2.174 only. Expected output image sha256 `66bc2efe5b88273974ac4c4b9b0f2b46e85e6a8bcf4b09911584a316f483a7aa`.
- **Fix (all earlier releases):** on the START POS page the patch read the page's own copy of START, which is not refreshed when the page opens. The FIRST knob
  action after opening was therefore worked out from an old value: a wrong jump or step size, FUNC + B sending clips to the wrong bar, or FUNC + A not
  moving the other clips. START is now read from the stored clip value.
- **Fix:** a fast right turn with START in the last bar moved it backwards; it now goes to the last beat that fits.
- Payload 8,104 bytes.

## What has been checked
Logic tests (the patch's functions run against a simulated unit) and the emulator through the controls: 12 START POS cases (v0.3.1 got 8 wrong, v0.3.2 none
once the expected value for two last-bar cases is the last beat line), loop playback, WARP, leaving EDIT, clip list.
Unit: published with the author's approval; results of the new checks are not itemised here.

## Known behaviour
- The `B..` readout on the page can show an old value until the first knob turn (display only).
- Loops behave predictably while the scene is held in EDIT; on the timeline some leave gaps.
- A START change through the patch replaces that clip's SEQ loop length; SAVE stores it.
