/* list.h - the clip list page. Part of payload.c (included, not compiled alone). */
/* ---------------- clip list page: contents and controls ----------------
 * The loop clips of the current scene: track, START as bar.beat on that clip's own grid, play position, audio length, loop length.
 * Reads the live tables every frame, so it follows any edit. Opened by FUNC + knob D on the clip EDIT page; CLR closes it. */
static char *put_str(char *o, const char *s) { while (*s) *o++ = *s++; return o; }

static void sil_open(void *parent);                       // silpage.h
static int clips_pick(s32 sc, int dir) {            // the selected track if it is still a listed clip (else the first one), moved dir rows with wrap; -1 = none
    signed char v[MAX_TRACKS]; int n = 0, i = 0;
    for (int tr = 0; tr < MAX_TRACKS; tr++)
        if (is_loop(tr) && clip_rec(tr, sc)[1] > 0) { if (tr == (int)clips_sel) i = n; v[n++] = (signed char)tr; }
    if (n == 0) return -1;
    i += dir;
    if (i < 0) i = n - 1;
    if (i >= n) i = 0;
    return v[i];
}
static void clips_move(s32 sc, int dir) {
    int tr = clips_pick(sc, dir);
    if (tr >= 0) clips_sel = (u32)tr;
}

static int clips_buttons(void *self, const u8 *msg) {   // UP/DOWN move the selection, OK jumps to that clip's page, CLR/REC leave
    u32 lo = *(const u32 *)(msg + 4), hi = *(const u32 *)(msg + 8);
    u32 code = (u32)msg[12] | ((u32)msg[13] << 8);
    if (lo & (1u << 22)) {      // PLAY: let the EDIT page underneath handle it (otherwise it starts the whole song from the first scene) [EMU]
        void *p = (void *)((u32 *)self)[1];                                                  // our parent page; slot 4 = its button handler
        return ((int (*)(void *, const u8 *))(((u32 *)*(u32 *)p)[4]))(p, msg);
    }
    if (code != 1 || hi != 0) return 0;
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    if (lo & (1u << 25 | 1u << 17)) { clips_move(sc, (lo & (1u << 25)) ? +1 : -1); return 1; }   // DOWN / UP
    if (lo & (1u << 23)) {                                           // OK: make this clip the one the edit page shows, then go back to it
        int tr = clips_pick(sc, 0);
        if (tr >= 0) {                                   // the home grid's track cursor (HOME+24), its DP mirror and the edit page's track
            *(volatile s32 *)(HOME_CTRL + 24) = tr;
            dp504_set(tr);
            dp296_set(tr);
        }
    } else if (!(lo & (1u << 30 | 1u << 26))) return 0;               // CLR or REC close too; anything else is not ours
    FN(void, FW_CLOSE_PAGE, (void*))(self);
    return 1;
}

/* After a START knob moved clip `tr` from `from` to `to` frames: alone it loops what remains; with FUNC held all the other clips follow. */
static __attribute__((noinline)) void after_knob(int tr, s32 from, s32 to, u32 f) {
    if (!func_held()) { set_loop(tr, 0); return; }
    s32 d = to - from; u32 ad = d < 0 ? (u32)(-d) : (u32)d;
    s32 nb = (s32)divu((ad << 4) + (f >> 1), f);
    macro_move(tr, d < 0 ? -nb : nb, 0);
    loops_all();
}

static int clips_enc(void *self, int enc, int delta) {  // knob A: START of the selected clip +/- beats (FUNC held: all other loop clips follow); VALUE knob: move selection
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    if ((u32)sc >= MAX_SCENES) return 0;      // SAFETY: see loopstart_enc
    if (enc == 2 && func_held()) { sil_open(self); return 1; }   // FUNC + knob C: the SILENCE page
    if (enc == 4) { clips_move(sc, delta > 0 ? +1 : -1); return 1; }
    if (enc == 1 && func_held()) { clips_warp = delta > 0 ? 1u : 2u; loops_all(); return 1; }   // FUNC + knob B: right = WARP on, left = off
    if (enc != 0) return 0;
    int tr = clips_pick(sc, 0);
    if (tr < 0) return 0;
    volatile s32 *r = clip_rec(tr, sc);
    u32 k = 0;
    if (beats_of(tr, sc, &k) == 0) return 0;                        // k = nearest beat line to the current START
    u32 len = clip_len(tr, r[1]), f = fpb16(len);
    s32 old = r[0]; if (old < 0) old = 0;
    s32 nk = (s32)k + delta; if (nk < 0) nk = 0;
    s32 nv = (s32)line_of((u32)nk, f);
    s32 hi = (s32)len - MAX_GUARD; if (hi < 0) hi = 0;
    if (nv > hi) nv = (s32)line_of(beat_floor((u32)hi, f), f);      // last line that fits
    if (nv == old) return 1;
    commit_other(tr, nv);
    after_knob(tr, old, nv, f);
    return 1;
}

static char *put_pad(char *o, const char *s, int width) {
    int n = 0; while (*s) { *o++ = *s++; n++; }
    do { *o++ = ' '; } while (++n < width);   // always at least one space: columns never touch
    return o;
}

static void clips_title(void *self, void *canvas) {
    (void)self;
    char b[24]; char *o = put_str(b, "SCENE ");
    o = put_dec(o, (u32)FN(s32, FW_STORE_SCENE, (void))() + 1u);      // the home grid's scene cursor (it follows the song while playing)
    o = put_str(o, clips_play == 1u ? " PLAY" : " STOP");
    *o = 0;
    FN(void, FW_PAGE_TITLE, (void*,const char*,int))(canvas, b, 0);
}

static void clips_draw(void *self, void *canvas) {
    (void)self;
    sil_tick();
    s32 sc = FN(s32, FW_STORE_SCENE, (void))();
    page_text(canvas, "T STRT NOW   LN  SEQ", 6, 16);
    int cur = clips_pick(sc, 0);
    int row = 0;
    u32 play = 0;
    for (int tr = 0; tr < MAX_TRACKS; tr++) {
        if (!is_loop(tr)) continue;
        volatile s32 *r = clip_rec(tr, sc);
        s32 end = r[1];
        if (end <= 0) continue;                         // empty slot
        u32 len = clip_len(tr, end);
        u32 f = fpb16(len);
        char b[48]; char *o = b, tmp[16];
        o = put_dec(o, (u32)tr + 1u);
        *o++ = ' ';
        fmt_pos(tmp, r[0], len);                        // START, nearest beat: "B65.3"
        o = put_pad(o, tmp + 1, 5);                     // shown without the leading "B": the header names the column
        u32 rec = *(volatile u32 *)(TRK_TABLE + 72u * (u32)tr + 36u);      // the track record's pointer to its playback record (not always in track order)
        if (rec < 0xC14A0000u || rec > 0xC14C0000u) continue;
        u32 ea = rec + 68u, eb = ea + 112u;   // two banks per track (scenes alternate between them): the live one has an END, and the further-along one if both do
        volatile u32 *oa = (volatile u32 *)ea, *ob = (volatile u32 *)eb;
        u32 sa = TRK_STATE(tr), sb = TRK_STATE(tr + 10);                    // play state of bank A / bank B (the second bank's entry is 10 further on)
        volatile u32 *eo = (sb >= 32u && sa < 32u) ? ob : oa;              // the bank that is running
        u32 gs = (eo == ob) ? sb : sa;
        u32 pos = eo[2];                                                    // live playback position in the clip's file
        u32 st0 = eo[0];                                                    // the engine's copy of START
        if (gs >= 32u) play = 1;
        if (gs != 32u || pos <= st0 + POS_LATENCY + 64u) { tmp[0] = '-'; tmp[1] = '-'; tmp[2] = 0; }   // parked at START + read-ahead: stopped or finished
        else fmt_posf(tmp, pos - POS_LATENCY, f);
        u32 beats = divu((len << 4) + (f >> 1), f);
        o = put_pad(o, tmp[0] == 'B' ? tmp + 1 : tmp, 6);
        *put_dec(tmp, divu(beats + (BEATS_PER_BAR >> 1), BEATS_PER_BAR)) = 0;
        o = put_pad(o, tmp, 4);                         // clip (file) length in bars
        {   // loop length (SEQ LEN x NOTE) from the clip's record, in bars (a quarter note = 24 units, a bar = 96); one decimal below 10 bars,
            // "+" for a fraction above (screen width)
            static const u8 nv24[11] = { 96, 48, 36, 24, 18, 16, 12, 9, 8, 6, 3 };
            volatile u8 *q = SEQ_REC(tr, sc);
            u32 code = q[4]; if (code > 10u) code = 3u;
            u32 tenths = divu((u32)nv24[code] * (u32)q[2] * 10u + 48u, 96u);
            u32 whole = divu(tenths, 10u), frac = tenths - whole * 10u;
            o = put_dec(o, whole);
            if (frac) { if (whole < 10u) { *o++ = '.'; *o++ = (char)('0' + frac); } else *o++ = '+'; }
        }
        *o = 0;
        page_text(canvas, b, 6, 27 + 9 * row);
        if (tr == cur) page_text(canvas, ">", 0, 27 + 9 * row);
        row++;
    }
    clips_play = play;                                  // the title (drawn next) shows PLAY or STOP
    if (row == 0 || clips_warp == 1u) page_text(canvas, row ? "WARP ON" : "NO LOOPS", 12, 100);   // one bottom line for both
}
