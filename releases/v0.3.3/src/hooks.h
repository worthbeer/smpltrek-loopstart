/* hooks.h - hooks: the START POS knobs and leaving the EDIT page. Part of payload.c (included, not compiled alone). */
/* Write the edited clip's START on the START POS page: same sequence as the stock handler. */
static void commit_edit(void *self, int track, s32 v) {
    FN(void, FW_STORE, (int))(v);
    ((s32*)self)[6] = v;
    void *obj = FN(void*, FW_REFRESH, (int))(track);
    FN(void, FW_APPLY, (void*,int,int))(obj, v, 1);
    obj = FN(void*, FW_REFRESH, (int))(track);
    FN(void, FW_PREVIEW, (void*,int,float))(obj, v, 0.25f);
    dp1240_set60();
}


/* After the stock handler: if the pending START moved, put it on a beat line (a bigger turn = whole bars). */
void loopstart_enc(void *self, int enc, int delta) {
    if (enc == 3 && func_held()) { list_open(self); return; }      // FUNC + knob D: open the clip list
    int track = dp296();
    /* SAFETY: a track or scene number outside the unit's tables means the patch reads and writes NOTHING (the stock knob still runs). */
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    int ok = (u32)track < MAX_TRACKS && (u32)sc < MAX_SCENES;
    /* The page's own START copy (self+24) is STALE until the first turn after opening: take the START from the clip table, which is also what the
     * stock knob starts from and writes to [EMU, measured]. */
    s32 v0 = ok ? clip_rec(track, sc)[0] : 0;
    FN(void, FW_ENC_ORIG, (void*,int,int))(self, enc, delta);

    if (!ok || dp300() != 1 || dp304() != 0) return;                 // only the START POS page: never touch END-mode edits
    s32 v1 = clip_rec(track, sc)[0];
    int setall = (enc == 1 && func_held());
    if (!setall && v1 == v0) return;
    u32 len = FN(u32, FW_CLIP_LEN, (int))(track);
    u32 f = fpb16(len);
    u32 barfr = line_of(BEATS_PER_BAR, f);
    s32 hi = (s32)len - MAX_GUARD;   // stock maximum
    if (hi < 0) hi = 0;

    if (setall) {                                                       // FUNC + knob B: SET ALL (this clip included) to one bar
        u32 cur = (u32)(v0 < 0 ? 0 : v0);
        u32 bi = divu(cur + (barfr >> 1), barfr);                      // nearest bar to this clip's START
        s32 tc = (s32)line_of(bi * BEATS_PER_BAR, f);
        if (tc > hi) {                                                  // last whole bar that fits this clip
            bi = divu(beat_floor((u32)hi, f), BEATS_PER_BAR);
            tc = (s32)line_of(bi * BEATS_PER_BAR, f);
        }
        macro_move(track, (s32)(bi * BEATS_PER_BAR), 1);
        if (tc != v1) {
            commit_edit(self, track, tc);
        }
        loops_all();
        return;
    }
    int up = v1 > v0;
    u32 mag = up ? (u32)(v1 - v0) : (u32)(v0 - v1);
    u32 unit = (mag >= (barfr >> 1)) ? BEATS_PER_BAR : 1;           // lines per step, in beats
    u32 ustep = line_of(unit, f);
    u32 n = divu(mag + (ustep >> 1), ustep);
    if (n < 1) n = 1;

    u32 base = (u32)(v0 < 0 ? 0 : v0);
    u32 k = beat_floor(base, f);                    // last line at or before base
    int on = (base - line_of(k, f) <= FLAG_TOL);
    if (!on && line_of(k + 1, f) - base <= FLAG_TOL) { k += 1; on = 1; }
    u32 kt;
    if (up) {
        kt = align_down(k + 1 + (n - 1) * unit, unit);
        if (kt <= k) kt = k + unit;
    } else {
        u32 first = on ? (k ? k - 1 : 0) : k;        // first line strictly below base
        u32 back = (n - 1) * unit;
        kt = align_down((first > back) ? first - back : 0, unit);
    }
    s32 t = (s32)line_of(kt, f);
    if (t > hi) {                                   // back off to the last aligned line that fits
        u32 kh = (hi > 0) ? beat_floor((u32)hi, f) : 0;
        u32 kl = align_down(kh, unit);
        if (up && kl <= k) kl = kh;                 // that bar line is not AHEAD of us (START is in the last bar): go to the last beat that fits
        t = (s32)line_of(kl, f);
    }
    if (t < 0) t = 0;

    if (t != v1) {
        commit_edit(self, track, t);
    }
    if (t != v0) after_knob(track, v0, t, f);       // loop what remains; FUNC + knob A shifts every other clip too
}

/* Leaving the clip EDIT page (vtable slot 1): the stock page latches the scene HOLD flag (DP+680 = 0) when you enter it during playback and never
 * releases it until STOP. Release it here so the timeline carries on from the home screen. The hold still applies while the EDIT page is open. */
void loopstart_leave(void *self) {
    FN(void, 0xC15608B4u, (void*))(self);
    dp680_set1();
}
