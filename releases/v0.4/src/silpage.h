/* silpage.h - the SILENCE / LOOPER page. Part of payload.c (included, not compiled alone). */
/* Opened from the clip list with FUNC + knob C. A track has up to TWO lines: a LOOP line (MASK = covers, INS = inserts: a section of 1 to 8 bars is
 * recorded as it plays and repeated) and a SIL line (silence). Knob D (or UP/DOWN) picks the line, A = its IN, B = its OUT (a fast turn moves
 * whole bars), OK = arm / disarm the line (the X), knob C right/left = the whole feature on / off, CLR = leave (lines stay as set).
 * FUNC + knob A = PLAYS (loop lines, 2-8: times the section is heard, the original included), FUNC + knob C = MODE (SIL, COV, PSH),
 * FUNC + knob D = add (right) / drop (left, asks) the track's other line. Changing an armed loop line disarms it: its recording is released.
 * RESET (asks twice): FUNC + DOWN clears the selected track's lines, FUNC + OK this scene's, FUNC + CLR every scene's; any other control cancels.
 * Title: OFF, ARM (no X yet), ON. IN 20.1 / OUT 20.4 = from bar 20 beat 1 through the end of beat 4. Every scene keeps its own lines; they are saved
 * with the project (silfile.h). The looper's added length (PUSH) must stay inside the unit's 128 bars. */
static u32 sil_vt[24]  = { 0xFFFFFFFFu };
static u32 sil_obj[96] = { 0xFFFFFFFFu };
static volatile u32 sil_slot = 1, sil_show = 1;     // the cursor's line: 0 = SIL, 1 = LOOP (non-zero initial values keep these in the loaded data); lines shown while still empty
static const char *sil_msg = "";                    // a short refusal shown instead of NOW until the next key
static volatile u32 sil_confirm = 2;                // the reset waiting for its second press: 2 none, 3 scene, 5 all, 7 the track's lines, 9 drop this line

static u32 sil_beats(u32 sc) { u32 m = 0, u = sil_map(sc, &m); return divu(u, 24u); }   // whole beats in the map
static u32 sil_isset(u32 sc, u32 t, u32 slot) { return slot ? SD->lto[sc][t] != 0 : SD->to[sc][t] != 0; }
static u32 sil_armed(u32 sc, u32 t, u32 slot) { return ((slot ? SD->lrows[sc] : SD->rows[sc]) >> t) & 1u; }
static u32 sil_visible(u32 t, u32 slot) { return sil_isset(sil_scene, t, slot) || ((sil_show >> (2u * t + slot)) & 1u); }
/* the lines on the page, in order: for each loop track its LOOP line then its SIL line; an empty track shows one empty SIL line */
static u32 sil_lines(u8 *lt, u8 *ls) {
    u32 n = 0;
    for (u32 t = 0; t < MAX_TRACKS; t++) {
        if (!sil_units(t, sil_scene)) continue;
        u32 any = 0;
        for (int s = 1; s >= 0; s--) if (sil_visible(t, (u32)s)) { lt[n] = (u8)t; ls[n++] = (u8)s; any = 1; }
        if (!any) { lt[n] = (u8)t; ls[n++] = 0; }
    }
    return n;
}
static void sil_pick(int dir) {                        // move the cursor over the lines, with wrap
    u8 lt[2 * MAX_TRACKS], ls[2 * MAX_TRACKS]; u32 n = sil_lines(lt, ls), cur = 0;
    if (!n) return;
    for (u32 i = 0; i < n; i++) if (lt[i] == sil_sel && ls[i] == sil_slot) cur = i;
    cur = (dir > 0) ? ((cur + 1u >= n) ? 0u : cur + 1u) : (cur ? cur - 1u : n - 1u);
    sil_sel = lt[cur]; sil_slot = ls[cur];
}
static void sil_fix_cursor(void) {                     // keep the cursor on a line that exists
    u8 lt[2 * MAX_TRACKS], ls[2 * MAX_TRACKS]; u32 n = sil_lines(lt, ls);
    for (u32 i = 0; i < n; i++) if (lt[i] == sil_sel && ls[i] == sil_slot) return;
    for (u32 i = 0; i < n; i++) if (lt[i] == sil_sel) { sil_slot = ls[i]; return; }
    if (n) { sil_sel = lt[0]; sil_slot = ls[0]; }
}
static void sil_disarm_loop(u32 sc, u32 t) { SD->lrows[sc] &= ~(1u << t); sil_loop_free(sc, t); }
static void sil_wipe_slot(u32 sc, u32 t, u32 slot) {   // forget one line
    if (slot) {
        sil_disarm_loop(sc, t); SD->lfrom[sc][t] = 0; SD->lto[sc][t] = 0; SD->lend[sc][t] = 0; SD->lmode[sc][t] = 0; SD->lplays[sc][t] = 0;
    } else { SD->rows[sc] &= ~(1u << t); SD->from[sc][t] = 0; SD->to[sc][t] = 0; SD->end[sc][t] = 0; }
    sil_dirty = 1;
}
static void sil_wipe_row(u32 sc, u32 t) { sil_wipe_slot(sc, t, 0); sil_wipe_slot(sc, t, 1); }
static void sil_wipe(u32 sc) { for (u32 t = 0; t < MAX_TRACKS; t++) sil_wipe_row(sc, t); }
/* a line always satisfies 0 <= IN < OUT <= map; a loop line is also at most 8 bars and has a mode and plays */
static void sil_clamp(u32 sc, u32 t, u32 slot, u32 beats) {
    if (beats == 0 || !sil_isset(sc, t, slot)) return;
    volatile u16 *fr = slot ? &SD->lfrom[sc][t] : &SD->from[sc][t], *to = slot ? &SD->lto[sc][t] : &SD->to[sc][t];
    if (*fr >= beats) *fr = (u16)(beats - 1u);
    if (*to > beats) *to = (u16)beats;
    if (*to <= *fr) *to = (u16)(*fr + 1u);
    if (slot && *to - *fr > SIL_MAX_SECTION) *to = (u16)(*fr + SIL_MAX_SECTION);
}
static void sil_new_line(u32 sc, u32 t, u32 slot, u32 beats) {   // an empty line starts as the first bar
    if (sil_isset(sc, t, slot)) return;
    if (slot) { SD->lfrom[sc][t] = 0; SD->lto[sc][t] = 4; SD->lmode[sc][t] = 1; SD->lplays[sc][t] = 2; }
    else { SD->from[sc][t] = 0; SD->to[sc][t] = 4; }
    sil_clamp(sc, t, slot, beats);
}
/* one click = one beat; a faster turn = whole bars, landing on bar lines (`first` = the beat of the bar the point snaps to: 0 IN, 3 OUT) */
static u32 sil_step(u32 beat, int delta, u32 first, u32 beats) {
    s32 v = (s32)beat;
    if (delta == 1 || delta == -1) v += delta;
    else {
        s32 bars = delta / 2;
        s32 line = (v - (s32)first + ((delta < 0) ? 3 : 0)) >> 2;       // the bar line at or behind the point, as seen from the turn
        v = (line + bars) * 4 + (s32)first;
    }
    if (v < 0) v = 0;
    if (v >= (s32)beats) v = (s32)beats - 1;
    return (u32)v;
}
static char *sil_pos(char *o, u32 beat) {              // "20.1"
    o = put_dec(o, (beat >> 2) + 1u); *o++ = '.'; *o++ = (char)('1' + (beat & 3u)); return o;
}
/* where the map is now, in beats from its start; -1 = not playing, or you are looking at another scene */
static s32 sil_now(u32 sc) {
    u32 m = 0, mu = sil_map(sc, &m), t10 = (u32)FN(s32, FW_TEMPO_X10, (void))();
    if (!mu || (u32)dp684() != sc || t10 < 300u || t10 > 3000u) return -1;
    u32 clk = *(volatile u32 *)(SEQ_POS + 4u * m), len = sil_frames(mu, t10), f16 = divu(FRAMES_X10_BPM * 16u + (t10 >> 1), t10);
    if (clk <= SEQ_LAG || clk >= 0x40000000u || len < SL_BLOCK || !sil_playing()) return -1;
    u32 g = clk - SEQ_LAG; g -= divu(g, len) * len;
    return (s32)divu((g << 4) + 15u, f16);
}
/* beats a scene's armed PUSH lines add: (plays - 1) x section, summed; one more line is counted when `extra` is set */
static u32 sil_added(u32 sc, u32 skip_t, u32 extra) {
    u32 sum = extra;
    for (u32 t = 0; t < MAX_TRACKS; t++)
        if (t != skip_t && ((SD->lrows[sc] >> t) & 1u) && SD->lmode[sc][t] == 2u) sum += (u32)(SD->lplays[sc][t] - 1u) * (u32)(SD->lto[sc][t] - SD->lfrom[sc][t]);
    return sum;
}
static void sil_title(void *self, void *canvas) {
    (void)self;
    char b[24]; char *o = put_str(b, "SC"); o = put_dec(o, sil_scene + 1u);
    // OFF: knob C is left. ARM: on, but no line has an X yet. ON: on and at least one line has an X - something will happen.
    int rows = 0;
    for (u32 t = 0; t < MAX_TRACKS; t++) {
        if (((SD->rows[sil_scene] >> t) & 1u) && sil_units(t, sil_scene) && clip_rec((int)t, (int)sil_scene)[1] == SD->end[sil_scene][t]) rows = 1;
        if (((SD->lrows[sil_scene] >> t) & 1u) && sil_units(t, sil_scene) && clip_rec((int)t, (int)sil_scene)[1] == SD->lend[sil_scene][t]) rows = 1;
    }
    o = put_str(o, " SILENCE "); o = put_str(o, SD->on != 1u ? "OFF" : (rows ? "ON" : "ARM")); *o = 0;
    FN(void, FW_PAGE_TITLE, (void*,const char*,int))(canvas, b, 0);
}
static void sil_draw(void *self, void *canvas) {
    (void)self;
    u32 sc = sil_scene, beats = sil_beats(sc), view = (u32)dp684();
    char b[32]; char *o;
    if (sil_confirm != 2u) {                            // the first press of a reset: say what the second one will do
        o = put_str(b, "AGAIN: ");
        if (sil_confirm == 3u) { o = put_str(o, "CLEAR SC"); o = put_dec(o, sc + 1u); }
        else if (sil_confirm == 7u) { o = put_str(o, "CLEAR T"); o = put_dec(o, sil_sel + 1u); }
        else if (sil_confirm == 9u) o = put_str(o, "DROP LINE");
        else o = put_str(o, "CLEAR ALL");
        *o = 0; page_text(canvas, b, 6, 16);
    } else if (*sil_msg) page_text(canvas, sil_msg, 6, 16);
    if (beats == 0) { page_text(canvas, "NO LOOPS", 6, 40); return; }
    if (sil_confirm == 2u && !*sil_msg) {               // "NOW 12.3 /128 +6": the map position / its length in bars / bars PUSH adds
        o = put_str(b, "NOW ");
        if (view != sc) { o = put_str(o, "(VIEW SC"); o = put_dec(o, view + 1u); *o++ = ')'; }
        else {
            s32 now = sil_now(sc);
            if (now < 0 || (u32)now >= beats) o = put_str(o, "--"); else o = sil_pos(o, (u32)now);
            o = put_str(o, " /"); o = put_dec(o, beats >> 2);
            if (beats & 3u) { *o++ = '+'; o = put_dec(o, beats & 3u); }
            u32 add = sil_added(sc, 99u, 0u);
            if (add) { o = put_str(o, " +"); o = put_dec(o, (add + 3u) >> 2); }
        }
        *o = 0; page_text(canvas, b, 6, 16);
    }
    page_text(canvas, "T", 6, 27); page_text(canvas, "MODE", 15, 27); page_text(canvas, "IN", 42, 27); page_text(canvas, "OUT", 72, 27);
    page_text(canvas, "N", 102, 27); page_text(canvas, "X", 114, 27);
    u8 lt[2 * MAX_TRACKS], ls[2 * MAX_TRACKS]; u32 n = sil_lines(lt, ls), cur = 0;
    for (u32 i = 0; i < n; i++) if (lt[i] == sil_sel && ls[i] == sil_slot) cur = i;
    u32 first = (cur >= 10u) ? cur - 9u : 0u;           // ten lines fit; scroll when there are more
    for (u32 i = first; i < n && i < first + 10u; i++) {
        u32 t = lt[i], slot = ls[i]; int y = 37 + 9 * (int)(i - first);
        if (i == cur) page_text(canvas, ">", 0, y);
        *put_dec(b, t + 1u) = 0; page_text(canvas, b, 6, y);
        page_text(canvas, slot ? (SD->lmode[sc][t] == 2u ? "INS" : "MASK") : "SIL", 15, y);
        if (!sil_isset(sc, t, slot)) { page_text(canvas, "--", 42, y); continue; }
        u32 fr = slot ? SD->lfrom[sc][t] : SD->from[sc][t], to = slot ? SD->lto[sc][t] : SD->to[sc][t];
        *sil_pos(b, fr) = 0; page_text(canvas, b, 42, y);
        *sil_pos(b, to - 1u) = 0; page_text(canvas, b, 72, y);
        if (slot) { b[0] = (char)('0' + SD->lplays[sc][t]); b[1] = 0; page_text(canvas, b, 102, y); }
        page_text(canvas, sil_armed(sc, t, slot) ? "X" : "-", 114, y);
    }
}
static int sil_enc(void *self, int enc, int delta) {
    (void)self;
    u32 sc = sil_scene, beats = sil_beats(sc), t = sil_sel, slot = sil_slot;
    u32 was = sil_confirm;
    sil_confirm = 2; sil_msg = "";                      // turning anything cancels a waiting reset and clears a message
    if (beats == 0 || delta == 0 || t >= MAX_TRACKS) return 1;
    int fn = func_held();
    if (enc == 2 && !fn) { SD->on = (delta > 0) ? 1u : 2u; sil_dirty = 1; return 1; }
    if (enc == 3 && fn) {                               // FUNC + D: add the track's other line (right) / drop this one (left, asks)
        if (delta > 0) { u32 other = slot ^ 1u; if (sil_units(t, sc) && !sil_visible(t, other)) { sil_show |= 1u << (2u * t + other); sil_slot = other; } }
        else if (!sil_isset(sc, t, slot)) { sil_show &= ~(1u << (2u * t + slot)); sil_slot = slot ^ 1u; sil_fix_cursor(); }   // an empty line just goes away
        else if (was == 9u) { sil_wipe_slot(sc, t, slot); sil_show &= ~(1u << (2u * t + slot)); sil_slot = slot ^ 1u; sil_fix_cursor(); }   // second press: only this line is dropped
        else sil_confirm = 9u;                                                                                                     // first press: ask
        return 1;
    }
    if (enc != 0 && enc != 1 && enc != 2) { sil_pick(delta > 0 ? +1 : -1); return 1; }
    if (!sil_units(t, sc)) return 1;
    if (enc == 2) {                                     // FUNC + C: the line's mode, SIL -> MASK -> INS -> SIL (moving between the SIL and LOOP slots)
        u32 mode = slot ? SD->lmode[sc][t] : 0u;        // 0 = SIL, 1 = MASK, 2 = INS
        u32 want = (delta > 0) ? ((mode + 1u) % 3u) : ((mode + 2u) % 3u);
        if (slot == 0u && want != 0u) {                 // silence -> loop line: needs the loop slot free
            if (sil_isset(sc, t, 1u)) { sil_msg = "LOOP LINE USED"; return 1; }
            if (sil_isset(sc, t, 0u) && SD->to[sc][t] - SD->from[sc][t] > SIL_MAX_SECTION) { sil_msg = "OVER 8 BARS"; return 1; }
            if (sil_isset(sc, t, 0u)) { SD->lfrom[sc][t] = SD->from[sc][t]; SD->lto[sc][t] = SD->to[sc][t]; SD->lplays[sc][t] = 2; sil_wipe_slot(sc, t, 0u); SD->lto[sc][t] = SD->lto[sc][t]; }
            else sil_new_line(sc, t, 1u, beats);
            SD->lmode[sc][t] = (u8)want; if (!SD->lplays[sc][t]) SD->lplays[sc][t] = 2; sil_slot = 1;
            sil_show &= ~(1u << (2u * t));
        } else if (slot == 1u && want == 0u) {          // loop line -> silence: needs the silence slot free
            if (sil_isset(sc, t, 0u)) { sil_msg = "SIL LINE USED"; return 1; }
            u32 f = SD->lfrom[sc][t], o = SD->lto[sc][t];
            sil_wipe_slot(sc, t, 1u); SD->from[sc][t] = (u16)f; SD->to[sc][t] = (u16)o; sil_slot = 0;
        } else if (slot == 1u) { sil_disarm_loop(sc, t); SD->lmode[sc][t] = (u8)want; }
        sil_dirty = 1; return 1;
    }
    if (fn && enc == 0) {                               // FUNC + A: PLAYS (loop lines)
        if (!slot || !sil_isset(sc, t, 1u)) return 1;
        u32 p = SD->lplays[sc][t]; p = (delta > 0) ? ((p < 8u) ? p + 1u : 8u) : ((p > 2u) ? p - 1u : 2u);
        if (p != SD->lplays[sc][t]) { sil_disarm_loop(sc, t); SD->lplays[sc][t] = (u8)p; sil_dirty = 1; }
        return 1;
    }
    if (fn || (enc != 0 && enc != 1)) return 1;
    sil_new_line(sc, t, slot, beats);
    if (slot) sil_disarm_loop(sc, t);                   // changing an armed loop line releases its recording
    volatile u16 *fr = slot ? &SD->lfrom[sc][t] : &SD->from[sc][t], *to = slot ? &SD->lto[sc][t] : &SD->to[sc][t];
    if (enc == 0) {
        *fr = (u16)sil_step(*fr, delta, 0u, beats);
        if (slot && *to > *fr + SIL_MAX_SECTION) *to = (u16)(*fr + SIL_MAX_SECTION);
    } else {
        u32 last = sil_step(*to - 1u, delta, 3u, beats);
        if (last < *fr) last = *fr;
        *to = (u16)(last + 1u);
    }
    sil_clamp(sc, t, slot, beats);
    sil_dirty = 1;
    return 1;
}
/* arm a loop line: reserve its recording and check it fits; returns a refusal text or 0 */
static const char *sil_arm_loop(u32 sc, u32 t, u32 beats) {
    u32 t10 = (u32)FN(s32, FW_TEMPO_X10, (void))();
    sil_new_line(sc, t, 1u, beats);
    u32 from = SD->lfrom[sc][t], to = SD->lto[sc][t], mode = SD->lmode[sc][t], plays = SD->lplays[sc][t];
    u32 fr = sil_section_frames(from, to, t10);
    if (!fr || (mode != 1u && mode != 2u)) return "TOO LONG";
    if (mode == 2u && beats + sil_added(sc, t, (plays - 1u) * (to - from)) > 512u) return "OVER 128 BARS";
    if (!sil_loop_alloc(sc, t, fr, plays, mode == 2u)) return "NO MEMORY";
    SD->lend[sc][t] = clip_rec((int)t, (int)sc)[1]; SD->lrows[sc] |= 1u << t;
    return 0;
}
static int sil_buttons(void *self, const u8 *msg) {
    u32 lo = *(const u32 *)(msg + 4), hi = *(const u32 *)(msg + 8);
    u32 code = (u32)msg[12] | ((u32)msg[13] << 8);
    if (lo & (1u << 22)) { sil_confirm = 2; return clips_buttons((void *)((u32 *)self)[1], msg); }      // PLAY: as on the list underneath
    if (code != 1 || hi != 0) return 0;
    if (!(lo & (1u << 23 | 1u << 30 | 1u << 26 | 1u << 25 | 1u << 17))) return 0;      // not ours (FUNC itself): leaves a reset waiting
    sil_msg = "";
    if (func_held() && (lo & (1u << 23 | 1u << 30 | 1u << 25))) {          // FUNC + OK / CLR / DOWN: a reset, on the second press
        u32 want = (lo & (1u << 23)) ? 3u : ((lo & (1u << 30)) ? 5u : 7u);
        if (sil_confirm != want) sil_confirm = want;
        else {
            sil_confirm = 2;
            if (want == 7u) { if (sil_sel < MAX_TRACKS) sil_wipe_row(sil_scene, sil_sel); }
            else if (want == 3u) sil_wipe(sil_scene);
            else for (u32 s = 0; s < MAX_SCENES; s++) sil_wipe(s);
            sil_show = 0; sil_fix_cursor();
        }
        return 1;
    }
    if (lo & (1u << 23) && sil_confirm == 9u) {                                       // OK while "DROP LINE" waits: no
        sil_confirm = 2; return 1;
    }
    sil_confirm = 2;
    if (lo & (1u << 23)) {                                                          // OK: arm / disarm this line
        u32 t = sil_sel, sc = sil_scene, slot = sil_slot, beats = sil_beats(sc);
        if (beats && t < MAX_TRACKS && sil_units(t, sc)) {
            if (slot == 0u) {
                if ((SD->rows[sc] >> t) & 1u) SD->rows[sc] &= ~(1u << t);
                else { sil_new_line(sc, t, 0u, beats); SD->end[sc][t] = clip_rec((int)t, (int)sc)[1]; SD->rows[sc] |= 1u << t; }
            } else if ((SD->lrows[sc] >> t) & 1u) sil_disarm_loop(sc, t);
            else sil_msg = sil_arm_loop(sc, t, beats) ? sil_arm_loop(sc, t, beats) : "";
            sil_dirty = 1;
        }
        return 1;
    }
    if (lo & (1u << 25 | 1u << 17)) { sil_pick((lo & (1u << 25)) ? +1 : -1); return 1; }
    if (!(lo & (1u << 30 | 1u << 26))) return 0;
    sil_flush();                                   // leaving: save now, or as soon as playback stops
    FN(void, FW_CLOSE_PAGE, (void*))(self);
    return 1;
}
static void sil_open(void *parent) {
    sil_sync();
    u32 view = (u32)dp684(), tr = (u32)dp296();
    if (sil_ready != 1u || view >= MAX_SCENES || tr >= MAX_TRACKS) return;
    sil_scene = view; sil_sel = tr; sil_confirm = 2; sil_msg = ""; sil_show = 0;
    if (!sil_units(sil_sel, sil_scene)) { u8 lt[2 * MAX_TRACKS], ls[2 * MAX_TRACKS]; if (sil_lines(lt, ls)) sil_sel = lt[0]; }
    sil_slot = sil_isset(sil_scene, sil_sel, 1u) ? 1u : 0u;
    for (u32 t = 0; t < MAX_TRACKS; t++) { sil_clamp(sil_scene, t, 0u, sil_beats(sil_scene)); sil_clamp(sil_scene, t, 1u, sil_beats(sil_scene)); }
    sil_fix_cursor();
    page_open(parent, sil_vt, sil_obj, sil_buttons, sil_enc, sil_draw, sil_title);
}
