/* silfile.h - SILENCE saved per project, in SmplTrek/Project/<name>/SILENCE.DAT. Part of payload.c (included, not compiled alone). */
/* WHEN: written after the silence page was used, as soon as nothing is playing (never during playback: the loops stream from the same card).
 * Loaded when the open project changes (checked continuously from the home screen, and when the EDIT page, clip list or page draw). Only ever our own
 * file is written. A missing, short or damaged file means no silence. Runs in the screen task only, never in the audio routine. */
#define FILE_OPEN   0xC1602B88u            // void *file_open(const char *path, int mode)
#define FILE_READ   0xC1602B80u            // int file_read(void *f, void *buf, u32 *n)
#define FILE_WRITE  0xC1602AE0u            // int file_write(void *f, const void *buf, u32 *n)
#define FILE_CLOSE  0xC1602B0Cu            // int file_close(void *f)
#define PROJECT_NUM   0xC16F3840u          // number of the OPEN project (0 = first list entry): moves on a switch, not on browsing, kept after a restart [EMU]
#define PROJECT_NAMES 0xC1415650u          // the project list: 256 bytes per entry, the folder name
#define PROJECT_MAX   256u
#define NAME_MAX_     80u
#define SIL_MAGIC   0x314C4953u            // "SIL1"
#define SIL_VERSION 2u
#define PATH_MAX_   120u                   // 17 + name (< 80) + 13
static volatile u32 sil_key = 1, sil_dirty = 2;                    // which project the block belongs to; 1 = unsaved changes
static char sil_path[PATH_MAX_] = { 'x' };

/* A number for the open project (from its name) and its SILENCE.DAT path in `out`; 0 if there is no sensible name */
static u32 sil_project(char *out) {
    u32 num = *(volatile u32 *)PROJECT_NUM;
    if (num >= PROJECT_MAX) return 0;
    const char *name = (const char *)(PROJECT_NAMES + 256u * num), *pre = "SmplTrek/Project/", *file = "/SILENCE.DAT";
    u32 n = 0, key = 2166136261u;
    for (; n < 17u; n++) out[n] = pre[n];
    u32 len = 0;
    while (len < NAME_MAX_ && name[len]) {
        u8 c = (u8)name[len++];
        if (c < 32u || c == '/' || c == 92u) return 0;
        out[n++] = (char)c; key = (key ^ c) * 16777619u;
    }
    if (len == 0 || len >= NAME_MAX_) return 0;
    for (int i = 0; i < 13; i++) out[n + (u32)i] = file[i];
    return key | 2u;
}
static u32 sil_sum_n(u32 bytes) {                                   // checksum of the first `bytes` of the block (version 1 files stop at SIL_V1_BYTES)
    const volatile u32 *w = &SD->on; u32 words = (bytes - 12u) >> 2, s = 0x5349u;
    for (u32 i = 0; i < words; i++) s = (s << 5) - s + w[i];
    return s;
}
static u32 sil_sum(void) { return sil_sum_n(sizeof(sil_data)); }
static void sil_clear(void) {
    volatile u32 *w = (volatile u32 *)SD;
    for (u32 i = 0; i < (sizeof(sil_data) >> 2); i++) w[i] = 0;
    SD->magic = SIL_MAGIC; SD->version = SIL_VERSION; SD->on = 1;
}
static int sil_valid(void) {
    if (SD->magic != SIL_MAGIC || (SD->on != 1u && SD->on != 2u)) return 0;
    if (SD->version == 1u) { if (SD->sum != sil_sum_n(SIL_V1_BYTES)) return 0; }
    else if (SD->version != SIL_VERSION || SD->sum != sil_sum()) return 0;
    for (int s = 0; s < MAX_SCENES; s++) {                                        // the looper's lines (empty in a version 1 file)
        if (SD->lrows[s] >> MAX_TRACKS) return 0;
        for (int t = 0; t < MAX_TRACKS; t++) {
            u32 m = SD->lmode[s][t], p = SD->lplays[s][t], lt = SD->lto[s][t];
            if (m > 2u || (p != 0u && (p < 2u || p > 8u)) || lt > 4096u) return 0;
            if (lt && (SD->lfrom[s][t] >= lt || lt - SD->lfrom[s][t] > SIL_MAX_SECTION || m == 0u || p == 0u)) return 0;
            if (((SD->lrows[s] >> t) & 1u) && !lt) return 0;
        }
    }
    for (int s = 0; s < MAX_SCENES; s++) {
        if (SD->rows[s] >> MAX_TRACKS) return 0;
        for (int t = 0; t < MAX_TRACKS; t++)
            if (SD->to[s][t] && (SD->from[s][t] >= SD->to[s][t] || SD->to[s][t] > 4096)) return 0;
    }
    return 1;
}
/* move the whole block to or from the file in small pieces; returns the bytes moved */
static u32 sil_io(const char *path, int writing) {
    void *f = FN(void*, FILE_OPEN, (const char*,int))(path, writing ? 0x0A : 0x01);
    if (!f) return 0;
    u32 done = 0, len = sizeof(sil_data);
    while (done < len) {
        u32 want = (len - done > 256u) ? 256u : len - done, n = want;
        int r = writing ? FN(int, FILE_WRITE, (void*,const void*,u32*))(f, (const u8 *)0xC3F20000u + done, &n)
                        : FN(int, FILE_READ, (void*,void*,u32*))(f, (u8 *)0xC3F20000u + done, &n);
        if (r != 0) break;
        done += n;
        if (n != want) break;
    }
    if (FN(int, FILE_CLOSE, (void*))(f) != 0) return 0;
    return done;
}
static int sil_playing(void) {
    for (u32 n = 0; n < 2u * MAX_TRACKS; n++) if (TRK_STATE(n) >= 32u) return 1;
    return 0;
}
/* write unsaved changes to the file of the project they belong to, but only while nothing plays; one attempt per change */
static void sil_flush(void) {
    if (sil_ready != 1u || sil_dirty != 1u || sil_playing()) return;
    sil_dirty = 2;
    SD->version = SIL_VERSION;
    SD->sum = sil_sum();
    sil_io(sil_path, 1);
}
/* the open project changed (or this is the first look): save what is unsaved to the old one, then load the new one's file */
static void sil_sync(void) {
    char path[PATH_MAX_];
    u32 key = sil_project(path);
    if (key == 0 || key == sil_key) return;
    sil_flush();
    sil_ready = 2; sil_dirty = 2;
    sil_loop_free_all();                                            // the old project's recordings go back to the heap
    sil_clear();
    u32 got = sil_io(path, 0);
    if ((got != sizeof(sil_data) && got != SIL_V1_BYTES) || !sil_valid()) sil_clear();
    for (u32 i = 0; i < PATH_MAX_; i++) sil_path[i] = path[i];
    sil_key = key; sil_ready = 1;
}
/* give the armed loop lines their recordings (after a load, or when the tempo only just became known); a line that cannot get memory is switched off in memory */
static void sil_loop_ensure(void) {
    if (sil_ready != 1u) return;
    u32 t10 = (u32)FN(s32, FW_TEMPO_X10, (void))();
    if (t10 < 300u || t10 > 3000u) return;
    for (u32 sc = 0; sc < MAX_SCENES; sc++) {
        u32 bits = SD->lrows[sc];
        for (u32 t = 0; bits && t < MAX_TRACKS; t++) {
            if (!((bits >> t) & 1u) || RT_AT(sc, t)->ptr) continue;
            u32 mode = SD->lmode[sc][t], fr = sil_section_frames(SD->lfrom[sc][t], SD->lto[sc][t], t10);
            if ((mode != 1u && mode != 2u) || !fr || !sil_loop_alloc(sc, t, fr, SD->lplays[sc][t], mode == 2u)) SD->lrows[sc] &= ~(1u << t);
        }
    }
}
static void sil_tick(void) { sil_sync(); sil_loop_ensure(); sil_flush(); }
/* Home screen render (vtable word 0xC16C5D68): the shared stock render, then keep the silence file in step. This one runs about 100 times a
 * second while the home screen is up. (The home DRAW routine runs only when something on screen changes: it missed loading [EMU].) */
u32 loopstart_home(void *self, void *canvas, u32 third) {
    u32 r = ((u32 (*)(void *, void *, u32))0xC15D3638u)(self, canvas, third);
    sil_tick();
    return r;
}
