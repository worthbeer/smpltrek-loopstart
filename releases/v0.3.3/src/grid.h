/* grid.h - the beat grid and bar.beat text (pure arithmetic). Part of payload.c (included, not compiled alone). */
/* Beat grid. A loop only plays right at the tempo it was recorded at, so the WAVE defines the grid:
 * bars = whole bars the file holds at the project tempo, beat = file_frames / (bars*4). Falls back to the
 * project tempo when the file is not (within 2%) a whole number of bars (imported audio).
 * Line k (beats from frame 0) is at (k*f16)>>4, f16 = frames per beat * 16 (sub-frame precision, no drift). */
static u32 fpb16(u32 len) {
    u32 t = FN(s32, FW_TEMPO_X10, (void))();
    if (t < 300 || t > 3000) t = 1200;
    u32 tempo16 = divu(FRAMES_X10_BPM * 16u, t);               // project-tempo beat, x16
    if (len == 0 || len > (0xFFFFFFFFu >> 4)) return tempo16;
    u32 bar16 = tempo16 * BEATS_PER_BAR;
    u32 bars = divu((len << 4) + (bar16 >> 1), bar16);          // nearest whole bars
    if (bars == 0) return tempo16;
    u32 want = bars * (bar16 >> 4);                              // frames those bars would take at project tempo
    u32 diff = (want > len) ? want - len : len - want;
    if (diff * 50 > len) return tempo16;                         // more than 2% off: not a bar-aligned loop
    return divu((len << 4) + ((bars * BEATS_PER_BAR) >> 1), bars * BEATS_PER_BAR);
}
static u32 line_of(u32 k, u32 f) { return (k * f) >> 4; }
static u32 beat_floor(u32 p, u32 f) { return divu(p << 4, f); }
static u32 align_down(u32 k, u32 u) { return divu(k, u) * u; }


static char *put_dec(char *o, u32 n) {
    char t[12]; int k = 0;
    do { u32 d = divu(n, 10); t[k++] = (char)('0' + (n - d * 10)); n = d; } while (n && k < 11);
    while (k) *o++ = t[--k];
    return o;
}
static void fmt_posf(char *o, u32 p, u32 f) {            // "B3.2": bar.beat the position p is IN (floor, not nearest)
    u32 beats = divu(p << 4, f);
    u32 bar = divu(beats, BEATS_PER_BAR), beat = beats - bar * BEATS_PER_BAR;
    *o++ = 'B'; o = put_dec(o, bar + 1); *o++ = '.'; *o++ = (char)('0' + beat + 1); *o = 0;
}
static void fmt_pos(char *o, s32 p, u32 len) {     // "B65.3": bar.beat (1-based) of the NEAREST beat line
    u32 f = fpb16(len);
    fmt_posf(o, (p < 0 ? 0u : (u32)p) + (f >> 5), f);      // half a beat further, then "the beat we are in"
}
