/* loops.h - moving STARTs and setting loop lengths (everything that writes into the project). Part of payload.c (included, not compiled alone). */
/* ---------------- loop clips: START moves and loop lengths ----------------
 * FUNC + knob A  = SHIFT : every OTHER loop clip of the scene moves by the same number of beats.
 * FUNC + knob B  = SET ALL: every other loop clip goes to this clip's bar.
 * A clip too short for the result wraps (modulo its own length). Afterwards each clip loops what is left (or, with WARP on, see loops_all).
 * START writes go through the stock store/apply sequence with DP+296 (the "current clip track") temporarily pointed at each track. */
static int func_held(void) { return (int)((*(volatile u32 *)HELD_ADDR >> 19) & 1u); }
static volatile s32 *clip_rec(int tr, int sc) { return (volatile s32 *)(CLIP_TABLE + (u32)tr * 4416u + (u32)sc * 276u); }
static int is_loop(int tr) { return *(volatile s32 *)(TRACK_TYPES + 4u * (u32)tr) == 1; }

static void commit_other(int tr, s32 v) {
    s32 save = dp296();
    dp296_set(tr);
    FN(void, FW_STORE, (int))(v);
    void *obj = FN(void*, FW_REFRESH, (int))(tr);
    FN(void, FW_APPLY, (void*,int,int))(obj, v, 1);
    FN(void*, FW_REFRESH, (int))(tr);
    dp296_set(save);
}

static u32 clip_len(int tr, s32 end) {
    u32 len = FN(u32, FW_CLIP_LEN, (int))(tr);
    if (len == 0 || len > 0x7FFFFFFFu) len = (u32)end + 1u;
    return len;
}

/* Loop length ("MODLOOP"): the live SEQ record of a clip (track x scene) = the store that playback and SAVE use [EMU]. Byte +2 = LEN, BYTE +4 = NOTE code (byte +5 holds something else, 0xFF in some projects: never touch it). */
#define SEQ_REC(tr, sc) ((volatile u8 *)(LOOP_REC_BASE + (u32)(tr) * 140u + (u32)(sc) * 1400u))
/* After a clip's START moved: loop what is left of the clip (clip length - START, in beats). START at beat 1 restores the whole clip.
 * full != 0 keeps the WHOLE clip length instead (WARP: the clip plays to its end, then stays silent until its own length has elapsed).
 * LEN is 1..128, so: quarter notes up to 128 beats, half notes to 256, whole bars beyond (a remainder that does not fit is rounded UP). */
static u32 clips_warp = 2;                           // 1 = WARP on, 2 = off (non-zero initial value keeps it in the loaded data); not saved
static u32 beats_of(int tr, s32 sc, u32 *start_beat) {  // clip length in beats (0 = empty slot); START as the nearest beat
    volatile s32 *r = clip_rec(tr, sc);
    s32 end = r[1];
    if (end <= 0) return 0;
    u32 len = clip_len(tr, end), f = fpb16(len);
    s32 st = r[0]; if (st < 0) st = 0;
    *start_beat = divu(((u32)st << 4) + (f >> 1), f);
    return divu((len << 4) + (f >> 1), f);
}
static void set_loop(int tr, int full) {
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    u32 sb = 0, nbeats = beats_of(tr, sc, &sb);
    if (nbeats == 0) return;
    if (full) sb = 0;
    u32 rem = (sb < nbeats) ? nbeats - sb : 1;
    u32 code = 3;                                    // 1/4
    if (rem > 256) { rem = (rem + 3) >> 2; code = 0; if (rem > 128) rem = 128; }   // 1/1
    else if (rem > 128) { rem = (rem + 1) >> 1; code = 1; }                       // 1/2
    if (rem < 1) rem = 1;
    volatile u8 *q = SEQ_REC(tr, sc);
    q[2] = (u8)rem;
    q[4] = (u8)code;
    /* The engine reads LEN from the record but takes the NOTE length from a per-track cache that is only rebuilt when the scene is loaded: write the
     * cache too (72 units per quarter; the unit's own SEQ screen also updates the 36-per-quarter copy and the copy 0x370 further on) [EMU] */
    u32 v = 288u >> ((code == 3u) + (code != 0u));      // 1/4 = 72, 1/2 = 144, 1/1 = 288
    volatile u32 *c = (volatile u32 *)(NOTE_CACHE_BASE + 0x4D4u * (u32)tr);
    c[0] = v;
    c[-3] = v >> 1;
    c[0x374 / 4 + 1] = v;
}
/* After a scene-wide move (or a WARP switch): set every loop clip's loop. With WARP on, the clips the global start has PASSED - the longest clip's
 * START is at or beyond their end - keep their whole length; all others loop what is left. */
static void loops_all(void) {
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    u32 longest = 0, lead = 0, sb = 0;
    for (int tr = 0; tr < MAX_TRACKS; tr++) {
        u32 n = is_loop(tr) ? beats_of(tr, sc, &sb) : 0;
        if (n > longest) { longest = n; lead = sb; }
    }
    for (int tr = 0; tr < MAX_TRACKS; tr++) {
        if (!is_loop(tr)) continue;
        u32 n = beats_of(tr, sc, &sb);
        if (n) set_loop(tr, clips_warp == 1u && lead >= n);
    }
}

/* Move every OTHER loop clip of the scene: SHIFT (absolute = 0: by `beats` from its own nearest beat) or SET ALL (absolute = 1: to beat `beats`).
 * A clip too short for the result wraps: modulo its own length in beats. */
static void macro_move(int cur, s32 beats, int absolute) {
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    for (int tr = 0; tr < MAX_TRACKS; tr++) {
        if (tr == cur || !is_loop(tr)) continue;
        u32 sb = 0, nbeats = beats_of(tr, sc, &sb);
        if (nbeats == 0) continue;                    // empty clip slot
        s32 nk = beats + (absolute ? 0 : (s32)sb);
        if (nk >= 0) nk = (s32)((u32)nk - divu((u32)nk, nbeats) * nbeats);                 // wrap into [0, nbeats)
        else         nk = nk + (s32)(divu((u32)(-nk) + nbeats - 1, nbeats) * nbeats);
        volatile s32 *r = clip_rec(tr, sc);
        u32 len = clip_len(tr, r[1]), f = fpb16(len);
        s32 nv = (s32)line_of((u32)nk, f);
        s32 hi = (s32)len - MAX_GUARD; if (hi < 0) hi = 0;
        if (nv > hi) nv = (s32)line_of(beat_floor((u32)hi, f), f);    // safety: never past the stock maximum
        if (nv != r[0]) commit_other(tr, nv);
    }
}
