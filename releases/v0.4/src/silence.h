/* silence.h - the SILENCE engine: which samples of one 128-frame block of one loop track are muted (pure arithmetic, no firmware calls
 * except divu). Cuts are whole beats. The MAP loop (the longest one) says WHICH beat; each track's own position says exactly WHERE that
 * beat starts and ends (loops restart on their own block edges, so their beats sit a few ms apart) [EMU 2026-11-30]. */
#define SL_BLOCK 128
#define SL_RAMP  96u                       /* frames (2 ms) faded out before a cut and back in after it */

/* frames from the start of the beat that holds frame `pos`; f16 = frames per beat x 16 */
static u32 sl_phase(u32 pos, u32 f16) {
    u32 k = divu((pos << 4) + 15u, f16);
    return pos - ((k * f16) >> 4);
}
/* audible frame inside a loop, counted from its START. The engine's position leads the audio by `lead` frames and restarts with each pass. */
static u32 sl_audible(s32 pos, s32 start, u32 len, s32 lead) {
    s32 a = pos - start - lead;
    if (a < 0) a += (s32)len;
    if (a < 0) a = 0;
    while ((u32)a >= len) a -= (s32)len;
    return (u32)a;
}
/* the map frame this track's first sample belongs to: the map position moved (by less than half a beat) onto the track's own beat phase */
static u32 sl_snap(u32 map, u32 own_phase, u32 f16, u32 map_len) {
    s32 beat = (s32)(f16 >> 4), d = (s32)own_phase - (s32)sl_phase(map, f16);
    if (d >= (beat >> 1)) d -= beat;
    if (d < -(beat >> 1)) d += beat;
    s32 g = (s32)map + d;
    if (g < 0) g += (s32)map_len;
    if ((u32)g >= map_len) g -= (s32)map_len;
    return (u32)g;
}
/* gain of map frame g for the cut [a, b). Both 2 ms ramps sit BEFORE their beat line, so every downbeat keeps its whole attack:
 * the beat at `a` is gone from its first sample, the beat at `b` is whole from its first sample. A cut of the whole map is plain silence. */
static float sl_gain(u32 g, u32 a, u32 b, u32 map_len) {
    if (b - a >= map_len) return 0.0f;
    u32 to_a = (g < a) ? a - g : a + map_len - g;                       /* frames until the cut begins */
    if (g >= a && g < b) {
        u32 to_b = b - g;
        return (to_b > SL_RAMP) ? 0.0f : (float)(s32)(SL_RAMP - to_b + 1u) * (1.0f / (float)(SL_RAMP + 1u));
    }
    return (to_a > SL_RAMP) ? 1.0f : (float)(s32)to_a * (1.0f / (float)(SL_RAMP + 1u));
}
/* apply the cut [from, to) (map BEATS) to one block. g = map frame of the first sample. Returns without touching a block that is clear of it. */
static void sl_block(float *l, float *r, float *sl, float *sr, u32 g, u32 from, u32 to, u32 f16, u32 map_len) {
    u32 a = (from * f16) >> 4, b = (to * f16) >> 4;
    if (b > map_len) b = map_len;
    if (a >= b) return;                                                  /* the cut lies beyond the map */
    u32 to_cut = (g < a) ? a - g : a + map_len - g;
    if (!(g >= a && g < b) && to_cut >= SL_RAMP + SL_BLOCK) return;
    for (int i = 0; i < SL_BLOCK; i++) {
        float k = sl_gain(g, a, b, map_len);
        l[i] *= k; r[i] *= k; sl[i] *= k; sr[i] *= k;
        if (++g >= map_len) g = 0;
    }
}

/* ---------------- the LOOPER: record a section as it plays, replay it ----------------
 * A section is map frames [a, b). While it plays it is recorded (16-bit, stereo) into a buffer of `cap` frames. COVER (push = 0): the next
 * (plays - 1) x len frames are the recording again, in place of what the track plays. PUSH: the same, and the track's own sound is held back
 * by that much and comes out afterwards (a ring of (plays - 1) x len frames behind the section buffer); the part of the pass the map's end
 * cuts off is lost. A repeat is only played when the whole section has been recorded in this run of the song (valid), a PUSH only while its
 * hold-back is unbroken since the repeats began (ring_ok); otherwise the track plays as it is. The effects SEND is the replayed sound scaled by
 * the live send/dry level ratio of the block (the send block is the dry sound times the track's send level). */
#ifndef SL_PTR
#define SL_PTR(p) (p)                 /* on the unit a buffer pointer is the address itself; the host test maps it onto its own array */
#endif
#define SL_JITTER 256u                  /* the position of a block may differ from the one expected by up to this many frames (own-beat snapping at a short track's loop wrap) */
typedef short s16;
typedef struct { u32 ptr, cap, size, cap_pos, valid, ring_next, ring_ok, sgain_bits; } sl_loop_rt;      // 32 bytes per line
static s16 sl_to16(float x) {
    float v = x * 32767.0f;
    if (v > 32767.0f) v = 32767.0f;
    if (v < -32767.0f) v = -32767.0f;
    return (s16)(v + (v >= 0.0f ? 0.5f : -0.5f));
}
static void sl_loop_block(float *l, float *r, float *sl, float *sr, u32 g, u32 a, u32 b, u32 plays, int push, volatile sl_loop_rt *st, u32 map_len) {
    volatile s16 *buf = (volatile s16 *)SL_PTR(st->ptr);
    u32 len = b - a, D = (plays - 1u) * len, cap = st->cap;
    if (!buf || len == 0 || len > cap || plays < 2u || a >= b || b > map_len) return;
    volatile s16 *ring = buf + 2u * cap;
    float sd = 0.0f, ss = 0.0f, gain;
    for (int i = 0; i < SL_BLOCK; i++) { sd += (l[i] < 0 ? -l[i] : l[i]) + (r[i] < 0 ? -r[i] : r[i]); ss += (sl[i] < 0 ? -sl[i] : sl[i]) + (sr[i] < 0 ? -sr[i] : sr[i]); }
    union { u32 u; float f; } cv; cv.u = st->sgain_bits;
    if (sd > 0.0001f) { cv.f = ss / sd; st->sgain_bits = cv.u; }
    gain = cv.f;
    u32 c = 0, k = 0; int inside = 0;
    u32 f = g;
    for (int i = 0; i < SL_BLOCK; i++, f++) {
        if (f >= map_len) f -= map_len;
        if (f >= a && f < b) {                                          // record
            u32 idx = f - a;
            buf[2u * idx] = sl_to16(l[i]); buf[2u * idx + 1u] = sl_to16(r[i]);
            if (idx - st->cap_pos + SL_JITTER <= 2u * SL_JITTER) st->cap_pos = idx + 1u; else st->cap_pos = (idx == 0u) ? 1u : 0u;      // a few frames of drift are tolerated
            if (st->cap_pos == len) st->valid = 1;
            inside = 0;
        } else if (f >= b && st->valid) {
            u32 d = f - b;
            if (!inside) { c = d - divu(d, len) * len; k = push ? d - divu(d, D) * D : 0u; inside = 1; }
            if (push) {
                if (d == 0u) { st->ring_next = 1u; st->ring_ok = 1; } else if (d - st->ring_next + SL_JITTER <= 2u * SL_JITTER) st->ring_next = d + 1u; else st->ring_ok = 0;
                if (st->ring_ok) {
                    float il = l[i], ir = r[i], ol, orr;
                    if (d < D) { ol = (float)buf[2u * c] * (1.0f / 32768.0f); orr = (float)buf[2u * c + 1u] * (1.0f / 32768.0f); }
                    else { ol = (float)ring[2u * k] * (1.0f / 32768.0f); orr = (float)ring[2u * k + 1u] * (1.0f / 32768.0f); }
                    ring[2u * k] = sl_to16(il); ring[2u * k + 1u] = sl_to16(ir);
                    l[i] = ol; r[i] = orr; sl[i] = ol * gain; sr[i] = orr * gain;
                }
                if (++k >= D) k = 0;
            } else if (d < D) {
                float ol = (float)buf[2u * c] * (1.0f / 32768.0f), orr = (float)buf[2u * c + 1u] * (1.0f / 32768.0f);
                l[i] = ol; r[i] = orr; sl[i] = ol * gain; sr[i] = orr * gain;
            }
            if (++c >= len) c = 0;
        } else inside = 0;
    }
}
