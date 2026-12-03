/* LOOPSTART / smpltrek-loopstart patch.   SmplTrek SYSTEM 3.2.174 ONLY.
 * Appended-section payload linked at 0xC3F00000 (link.ld). Hooks = the LoopTrack render word 0xC16C4BDC (SILENCE, silmod.h) and three words of the AppLoopTrackView vtable (vptr 0xC16C5978):
 * close (slot 1, word 0xC16C597C), handleEncoder (+28, word 0xC16C5994) and draw (+56, word 0xC16C59B0).
 *
 * Facts established in the emulator on the stock firmware (KNOWLEDGE_BASE.md):
 *   - the START POS sub-page is a MODE of AppLoopTrackView: *(DP+300)==1 while it is open (B pressed), 0 after OK/CLR
 *   - *(DP+296) = track index of the clip being edited
 *   - the stock START knob starts from the clip table, writes it at once; step = file/128, maximum = file - 3000 frames
 *   - the page's own START copy (view+24) is stale until the first turn after opening
 * Rules: no libc (divide via firmware __c6xabi_divu; libgcc only for the compiler's register save/restore helpers), B14 is never changed;
 * a few data-page words are written with single stw instructions.
 *
 * One translation unit, split by subject. The ORDER of these includes matters (definitions before use). */
#include "fw.h"
#include "grid.h"
#include "readout.h"
#include "page.h"
#include "loops.h"
#include "silence.h"
#include "silmod.h"
#include "silfile.h"
#include "list.h"
#include "silpage.h"
#include "hooks.h"
