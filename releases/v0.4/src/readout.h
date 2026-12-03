/* readout.h - hook: the bar.beat readout on the START POS page. Part of payload.c (included, not compiled alone). */
static void sil_tick(void);                        // silfile.h
void loopstart_draw(void *self, void *canvas) {
    FN(void, FW_DRAW_ORIG, (void*,void*))(self, canvas);
    sil_tick();
    if (dp300() != 1 || dp304() != 0) return;       // only on the START POS sub-page, and only while START (not END) is shown
    s32 v = ((s32*)self)[6];
    if (v == 0) return;                             // stock shows no START line yet
    char buf[16]; int xy[2] = { READOUT_X, READOUT_Y };
    fmt_pos(buf, v, FN(u32, FW_CLIP_LEN, (int))(dp296()));
    FN(void, FW_DRAW_TEXT, (void*,const char*,const int*,int,int))(canvas, buf, xy, GREY, 1);
}
