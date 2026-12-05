# How this patch is tested, and what "tested" means in the status tables

The patch changes a real instrument, so a change is only called **passed** when it has been through every layer below. The README status tables use these words exactly.

## The layers (each one catches what the one before can't)
1. **Logic tests (host computer).** The maths of the patch (silence edges, the looper's record/replay, the loop length rules) is compiled for the computer and run against thousands of random cases with the address sanitizer on. A planted fault must make the test fail (we check the test can fail). Sample-exact: every output sample is compared with the rule.
2. **Build checks.** The payload is rebuilt from the published source and must match byte for byte; the update file must change only what the recipe says (checksums resealed, nothing else touched); size must stay inside the proven limit; the public folder must hold no firmware, audio or personal details.
3. **Emulator tests (the unit's own firmware, run on a simulated unit).** Driven only through the unit's own buttons and knobs, never by poking the patch's variables. They check what you would see and hear: the page layout (screenshots), the saved file on the simulated card, playback through the audio output (a tone per beat so a repeat can be identified by ear-equivalent analysis), power-cycle reloads, resets, project switching, stress (many arm/disarm/switch/drop rounds while it plays), and old saved files still loading.
4. **Unit tests (a real SmplTrek).** A written checklist run by hand on a copy of a project. Every item records what was heard and where. A saved result is read back from the card and compared with what was done.

## The release gate
A version is published as **work in progress** when: layers 1-3 pass with no failures, the build check passes, and every feature is listed in the README with one of these labels:
- **passed** = layer 4 done on the unit for that feature; - **emulator only** = layers 1-3 only; - **untested** = not covered yet.
It is called **stable** only when nothing in the status table is "emulator only" or "untested". Anything found on the unit becomes a test in layer 1-3 first (the PUSH/INS drift bug on short tracks was found this way: emulator test, fix, test kept).

## Rules we follow
- A card is backed up and snapshotted before every install; the installed file is checked against the build (sha256 and the container checksums) and the card is ejected before it is moved.
- Nothing is published until the person running the unit says so; firmware images are never published, only source, the small payload and hashes.
- Every release lists what was NOT tested.

## Re-running it yourself
The host logic tests are plain C (`gcc -fsanitize=address,undefined`). The emulator is [seawaffle/smpltrek-re](https://github.com/seawaffle/smpltrek-re). The unit checklist for v0.4 is in this folder's release notes (unit items and what to write down). *(The test scripts are not in this repository yet.)*
