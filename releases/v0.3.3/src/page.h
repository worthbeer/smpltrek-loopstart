/* page.h - our own page object. Part of payload.c (included, not compiled alone). */
/* ---------------- our own page (the clip list): how it is built and opened ----------------
 * object + vtable live in OUR section. The vtable is a copy of AppSystemInfo's (most slots are shared do-nothing stubs)
 * with three slots replaced: 4 buttons, 14 draw content, 15 draw title. Opened with the firmware's own push_page from a chord (FUNC + knob D)
 * on the clip EDIT page; CLR (or the REC key, like AppSystemInfo) closes it with the firmware's close_page. */
static u32 page_vt[24]  = { 0xFFFFFFFFu };     // non-zero initialiser keeps these in the loaded .data, not .bss
static u32 page_obj[96] = { 0xFFFFFFFFu };

static void page_text(void *canvas, const char *s, int x, int y) {
    int xy[2] = { x, y };
    FN(void, FW_DRAW_TEXT, (void*,const char*,const int*,int,int))(canvas, s, xy, GREY, 1);
}
static void clips_draw(void *self, void *canvas);
static void clips_title(void *self, void *canvas);
static int  clips_buttons(void *self, const u8 *msg);
static int  clips_enc(void *self, int enc, int delta);
#define TRK_STATE(tr) (*(volatile u32 *)(TRK_TABLE + 72u * (u32)(tr) + 8u))   // per loop track play state: 2 idle, 32 playing, 64 one-shot finished [EMU]
static u32 clips_play = 0xFFFFFFFFu;   // set by clips_draw: some listed track is playing or finished (= transport running)
static u32 clips_sel = 0xFFFFFFFFu;   // selected track index (validated on use); non-zero initial value keeps it in the loaded data
static void list_open(void *parent) {
    for (int i = 0; i < 20; i++) page_vt[i] = ((const u32 *)SYSINFO_VTABLE)[i];   // header words + 18 slots (rebuilt on every open: same result)
    page_vt[2 + 4]  = (u32)(void *)clips_buttons;
    page_vt[2 + 7]  = (u32)(void *)clips_enc;
    page_vt[2 + 14] = (u32)(void *)clips_draw;
    page_vt[2 + 15] = (u32)(void *)clips_title;
    for (int i = 0; i < 96; i++) page_obj[i] = 0;
    clips_sel = (u32)dp296();                                                       // start the selection on the clip you came from
    FN(void*, FW_BASE_CTOR, (void*))(page_obj);
    page_obj[0] = (u32)(void *)&page_vt[2];                                       // vptr = first slot
    ((u32 *)parent)[2] = (u32)(void *)page_obj;                                    // what push_page does: parent.child = us,
    page_obj[1] = (u32)parent;                                                     //                    us.parent = parent,
    ((void (*)(void *))(((u32 *)page_obj[0])[0]))(page_obj);                      //                    then call our open (slot 0)
}
