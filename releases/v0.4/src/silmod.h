/* silmod.h - SILENCE: the one cut the user has set, and the hook on the loop track's audio routine. Part of payload.c (included, not compiled alone). */
/* Each loop track of ONE scene may have its own cut: silent from beat sil_from[t] up to (not including) beat sil_to[t] of the MAP - the
 * longest loop of that scene - returning every time the map comes round. A row is silenced when its bit in sil_rows is set and the master
 * switch sil_on is on. Rows live in memory only: gone at power-off, nothing is written to the project. */
#define FW_LOOP_RENDER  0xC1552260u        // LoopTrack render(obj, ctx, dry, send): vtable word 0xC16C4BDC
#define SL_LEAD         4095               // the engine position leads the audio by this many frames [EMU]
/* Everything that is SAVED lives in one block, in the unused memory above our code (it is not part of the program file). It is only read
 * once sil_ready is 1, which sil_sync (silfile.h) sets after clearing and loading it. Layout = the layout of SILENCE.DAT. */
typedef unsigned short u16;
typedef struct {
    u32 magic, version, sum;                       // sum covers every word after itself
    u32 on;                                        // the master switch: 1 on, 2 off
    u32 rows[MAX_SCENES];                          // bit t: track t's row is switched on (has an X)
    u16 from[MAX_SCENES][MAX_TRACKS], to[MAX_SCENES][MAX_TRACKS];     // map beats; to == 0: no cut set
    s32 end[MAX_SCENES][MAX_TRACKS];               // the clip's END when the row was switched on: another take = row ignored
    /* version 2 adds the second line of a track: a LOOP line (COVER / PUSH). Version 1 files stop above and load with these empty. */
    u32 lrows[MAX_SCENES];                         // bit t: track t's loop line is armed (has an X)
    u16 lfrom[MAX_SCENES][MAX_TRACKS], lto[MAX_SCENES][MAX_TRACKS];   // map beats; lto == 0: no loop set
    s32 lend[MAX_SCENES][MAX_TRACKS];
    u8 lmode[MAX_SCENES][MAX_TRACKS], lplays[MAX_SCENES][MAX_TRACKS]; // lmode 1 = COVER, 2 = PUSH; lplays 2..8 = times the section is heard
} sil_data;
#define SIL_V1_BYTES 1360u                         // size of a version 1 file
#define SD ((volatile sil_data *)0xC3F20000u)
/* The looper's memory: one record per line (scene x track) in unused memory above the saved block, and the recordings themselves from the unit's heap,
 * reserved when a line is armed and given back when it is switched off, edited, cleared or the project changes. Never touched by the audio routine. */
#define RT ((volatile sl_loop_rt *)0xC3F21000u)
#define RT_AT(sc, t) (RT + (sc) * MAX_TRACKS + (t))
#define BIOS_MEMALIGN   0xC1694760u        // void *bios_memalign(u32 align, u32 size)
#define BIOS_FREE       0xC16A4820u        // void bios_free(void *)
#define SIL_MEM_BUDGET  (40u << 20)        // all recordings together: the unit showed about 47 MB free on real projects [HW]
#define SIL_MAX_SECTION 32u                // beats: 8 bars
static volatile u32 sil_mem = 1;           // bytes of recordings held + 1 (non-zero keeps it in the loaded data)
static volatile u32 sil_rt_ready = 2;      // 1 once the records have been cleared
static volatile u32 sil_ready = 2;                 // non-zero initial values keep these in the loaded data
static volatile u32 sil_scene = 1, sil_sel = 1;    // the scene and row the page is showing
/* The sequencer keeps a position for every track (frames into that track's own loop, wrapping at its LEN x NOTE) at SEQ_POS + 4 x track,
 * advanced by the audio routine each block WHETHER OR NOT the track is rendered [EMU]. The map track's value minus 127 is the map position,
 * so no track has to wait for another: this is what lets a stem rendered on its own carry every row. */
#define SEQ_POS         0xC1503458u
#define SEQ_LAG         127u               // the counter runs this many frames ahead of the first audible frame of a block [EMU]

static inline s32 dp688(void) { s32 v; __asm__ volatile("ldw .D2T1 *+B14(688), %0\n\tnop 4" : "=a"(v)); return v; }   // the scene-repeat pass counter

/* The sequencer's counters stand still (all zero) while the unit EXPORTS audio [HW 2026-12-01], but each track's own position keeps running
 * and the scene number follows the song. So when the counter is not running, the map position is rebuilt from the track's own position:
 * the frames since its scene (or scene-repeat pass) began = (loop wraps counted so far) x (its loop length) + (position in the loop).
 * Every audio block of an exported track arrives in order, so the count cannot miss a wrap. */
static volatile u32 e_scene[20] = { 99 }, e_pass[20] = { 1 }, e_wraps[20] = { 1 }, e_last[20] = { 1 }, e_valid[20] = { 2 };   // non-zero first words keep them in the loaded data; 1 = valid
static u32 sil_unwrapped(u32 n, s32 ownp, s32 start, u32 ol, u32 sc) {
    s32 r = ownp - start - SL_LEAD; if (r < 0) r = 0;
    u32 pass = (u32)dp688();
    if (e_valid[n] != 1u || e_scene[n] != sc || e_pass[n] != pass) e_wraps[n] = 0;
    else if ((u32)r + (ol >> 1) < e_last[n]) e_wraps[n]++;          // jumped back by more than half a loop: it wrapped
    e_valid[n] = 1; e_scene[n] = sc; e_pass[n] = pass; e_last[n] = (u32)r;
    return e_wraps[n] * ol + (u32)r;
}
static inline s32 dp684(void) { s32 v; __asm__ volatile("ldw .D2T1 *+B14(684), %0\n\tnop 4" : "=a"(v)); return v; }   // the scene that is playing / viewed

static void sil_loop_free(u32 sc, u32 t) {
    volatile sl_loop_rt *p = RT_AT(sc, t);
    if (p->ptr) { FN(void, BIOS_FREE, (void *))((void *)p->ptr); sil_mem -= p->size; }
    p->ptr = 0; p->cap = 0; p->size = 0; p->cap_pos = 0; p->valid = 0; p->ring_next = 0; p->ring_ok = 0; p->sgain_bits = 0;
}
/* reserve the recording for one loop line: `frames` = the section's length; PUSH also needs the hold-back. 0 = no room */
static u32 sil_loop_alloc(u32 sc, u32 t, u32 frames, u32 plays, u32 push) {
    volatile sl_loop_rt *p = RT_AT(sc, t);
    sil_loop_free(sc, t);
    u32 size = frames * 4u * (push ? plays : 1u);
    if (frames == 0 || size / 4u / (push ? plays : 1u) != frames || sil_mem - 1u + size > SIL_MEM_BUDGET) return 0;
    void *m = FN(void *, BIOS_MEMALIGN, (u32, u32))(8u, size);
    if (!m) return 0;
    p->ptr = (u32)m; p->cap = frames; p->size = size; sil_mem += size;
    return 1;
}
static void sil_loop_free_all(void) {
    if (sil_rt_ready != 1u) {                                       // first time: the records hold whatever the memory held at power-on
        volatile u32 *w = (volatile u32 *)RT;
        for (u32 i = 0; i < MAX_SCENES * MAX_TRACKS * (sizeof(sl_loop_rt) >> 2); i++) w[i] = 0;
        sil_rt_ready = 1; sil_mem = 1;
        return;
    }
    for (u32 sc = 0; sc < MAX_SCENES; sc++) for (u32 t = 0; t < MAX_TRACKS; t++) sil_loop_free(sc, t);
}
/* the section [from, to) of a loop line, in frames at this tempo; 0 if it makes no sense */
static u32 sil_section_frames(u32 from, u32 to, u32 t10) {
    if (to <= from || to - from > SIL_MAX_SECTION || t10 < 300u || t10 > 3000u) return 0;
    u32 f16 = divu(FRAMES_X10_BPM * 16u + (t10 >> 1), t10);
    return ((to * f16) >> 4) - ((from * f16) >> 4);
}
/* loop length of a clip in 24ths of a beat (SEQ LEN x NOTE); 0 = no loop clip there */
static u32 sil_units(u32 tr, u32 sc) {
    static const u8 nv24[11] = { 96, 48, 36, 24, 18, 16, 12, 9, 8, 6, 3 };
    if (!is_loop((int)tr) || clip_rec((int)tr, (int)sc)[1] <= 0) return 0;
    volatile u8 *q = SEQ_REC(tr, sc);
    u32 len = q[2], code = q[4];
    if (len < 1u || len > 128u || code > 10u) return 0;
    return len * nv24[code];
}
/* the map: the scene's longest loop (the first of them on a tie). Returns its length in 24ths, 0 = no loops */
static u32 sil_map(u32 sc, u32 *track) {
    u32 best = 0;
    for (u32 t = 0; t < MAX_TRACKS; t++) {
        u32 u = sil_units(t, sc);
        if (u > best) { best = u; *track = t; }
    }
    return best;
}
/* frames in `units` 24ths of a beat at tempo t10 (BPM x 10): floor(units x 1200000 / t10), without overflow */
static u32 sil_frames(u32 units, u32 t10) {
    u32 q = divu(1200000u, t10), r = 1200000u - q * t10;
    return units * q + divu(units * r, t10);
}
/* a loop track's engine record for this bank (n = 0..9 bank A, 10..19 bank B); 0 if the pointer is not where records live */
static volatile s32 *sil_engine(u32 n) {
    u32 tr = (n >= 10u) ? n - 10u : n;
    u32 rec = *(volatile u32 *)(TRK_TABLE + 72u * tr + 36u);
    if (rec < 0xC14A0000u || rec > 0xC14C0000u || (rec & 3u)) return 0;
    return (volatile s32 *)(rec + ((n >= 10u) ? 180u : 68u));
}

typedef void (*render_fn)(void *, int, float *, float *);
/* Replaces the loop track's render pointer: always runs the stock routine, then silences the cut. With nothing to silence in the playing
 * scene it does nothing else. */
void loopstart_render(void *obj, int ctx, float *dry, float *send) {
    u32 sc = 0, m = 0, mu = 0, n = 0, tr = 0, rows = 0;
    volatile s32 *eng = 0; s32 ownp = 0, start = 0; u32 state = 0;
    if (sil_ready == 1u && SD->on == 1u) {
        sc = (u32)dp684();
        if (sc < MAX_SCENES && (rows = (SD->rows[sc] | SD->lrows[sc])) != 0) {
            u32 off = (u32)obj - TRK_TABLE;
            n = divu(off, 72u);
            if (n < 20u && n * 72u == off && (mu = sil_map(sc, &m)) != 0 && (eng = sil_engine(n)) != 0) {
                tr = (n >= 10u) ? n - 10u : n;
                ownp = eng[2]; start = eng[0]; state = *(volatile u32 *)((u32)obj + 8u);
                if (state < 32u) e_valid[n] = 0;
            }
        }
    }
    ((render_fn)FW_LOOP_RENDER)(obj, ctx, dry, send);
    if (!eng || state < 32u || !((rows >> tr) & 1u)) return;
    u32 t10 = (u32)FN(s32, FW_TEMPO_X10, (void))();
    if (t10 < 300u || t10 > 3000u) return;
    u32 ou = sil_units(tr, sc);
    if (ou == 0) return;
    u32 f16 = divu(FRAMES_X10_BPM * 16u + (t10 >> 1), t10);
    u32 ml = sil_frames(mu, t10), ol = sil_frames(ou, t10);
    if (ml < SL_BLOCK || ol < SL_BLOCK) return;
    u32 clk = *(volatile u32 *)(SEQ_POS + 4u * m);                   // the MAP's own position counter: not read from any rendering track
#ifdef SIL_FORCE_E
    clk = 0;                                                         // test build: always rebuild the position from the track's own
#endif
    if (clk >= 0x40000000u) return;
    u32 g = (clk != 0u) ? ((clk > SEQ_LAG) ? clk - SEQ_LAG : 0u) : sil_unwrapped(n, ownp, start, ol, sc);
    g -= divu(g, ml) * ml;
    if (ou == divu(ou, 24u) * 24u) g = sl_snap(g, sl_phase(sl_audible(ownp, start, ol, SL_LEAD), f16), f16, ml);   // edges from this track's own beats
    /* a render block holds the frame count at +4, the left plane at +16 and the right plane at +528 */
    if (((SD->lrows[sc] >> tr) & 1u) && clip_rec((int)tr, (int)sc)[1] == SD->lend[sc][tr]) {     // the looper first ...
        u32 lf = SD->lfrom[sc][tr], lt = SD->lto[sc][tr], mode = SD->lmode[sc][tr];
        if (lt > lf && (mode == 1u || mode == 2u))
            sl_loop_block(dry + 4, dry + 132, send + 4, send + 132, g, ((lf * f16) >> 4), ((lt * f16) >> 4), SD->lplays[sc][tr], mode == 2u, RT_AT(sc, tr), ml);
    }
    if (((SD->rows[sc] >> tr) & 1u) && SD->to[sc][tr] > SD->from[sc][tr] && clip_rec((int)tr, (int)sc)[1] == SD->end[sc][tr])  // ... then the silence on what you hear
        sl_block(dry + 4, dry + 132, send + 4, send + 132, g, SD->from[sc][tr], SD->to[sc][tr], f16, ml);
}
