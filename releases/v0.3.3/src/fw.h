/* fw.h - types, firmware functions, memory addresses and the data-page accessors. Part of payload.c (included, not compiled alone). */
typedef unsigned int u32;
typedef int s32;
typedef unsigned char u8;

#define FW_ENC_ORIG      0xC1560350u   // void handleEncoder(void *this, int enc, int delta)
#define FW_DRAW_ORIG     0xC1561554u   // void draw(void *this, void *canvas)
#define FW_STORE         0xC155FF50u   // void store_start(int value)  writes the clip table (via 0xC15BC938); stock base for the next click
#define FW_REFRESH       0xC155F36Cu   // void *refresh(int track)  returns the clip object
#define FW_APPLY         0xC1569680u   // void apply(void *obj, int value, int one)
#define FW_PREVIEW       0xC1568970u   // void preview(void *obj, int value, float quarter)
#define FW_CLIP_LEN      0xC15C56E4u   // unsigned clip_frames(int track)
#define FW_TEMPO_X10     0xC1611428u   // int project_get_tempo_x10(void)
#define FW_DIVU          0xC1690640u   // unsigned __c6xabi_divu(unsigned a, unsigned b)
#define FW_DRAW_TEXT     0xC166F4E0u   // void draw_text(void *canvas, const char *s, const int *xy, int grey, int mode)

#define FW_STORE_SCENE   0xC1570F60u   // int current_scene(void)  (= *(DP+684))
#define HELD_ADDR        0xC1501DF0u   // g_control_switch_state (u64): bit 19 = FUNC
#define TRACK_TYPES      0xC16ED768u   // int[15]: 1 = LOOP
#define CLIP_TABLE       0xC13DAF08u   // + track*4416 + scene*276 : [+0 START][+4 END (0 = empty clip)]
#define MAX_TRACKS       10
#define MAX_SCENES       16
#define FW_CLOSE_PAGE    0xC16953C0u   // void close_page(void *page)                calls the page's close (slot 1) and detaches it from its parent
#define FW_BASE_CTOR     0xC15D3B24u   // void *ApplicationController base constructor(this)
#define FW_PAGE_TITLE    0xC15D3240u   // void draw_page_title(canvas, const char *title, int style)
#define SYSINFO_VTABLE   0xC16C5330u   // AppSystemInfo vtable: 2 header words, then 18 slots (vptr = +8)
#define HOME_CTRL        0xC15037F0u   // the home grid controller object: +24 track cursor, +28 scene cursor
#define POS_LATENCY      4096          // the position field runs this far ahead of what is audible (a parked clip sits at START + 4096)
#define MAX_GUARD        3000          // stock: START <= file_frames - 3000
#define BEATS_PER_BAR    4             // v1: 4/4 assumed (time signature is per scene)
#define FRAMES_X10_BPM   28800000u     // 48000*60*10
#define READOUT_X        92
#define READOUT_Y        100
#define GREY             15
#define FLAG_TOL         16            // frames: a value this close to a line counts as on it

/* Memory the patch reads or writes directly (found and checked in the emulator; docs: docs/knowledge-base.md) */
#define TRK_TABLE        0xC14EB798u   // + 72*n: per loop track state. +8 play state, +36 pointer to the playback record; bank B is entry n + 10
#define LOOP_REC_BASE    0xC143A6E8u   // + track*140 + scene*1400: loop record. Byte +2 = LEN, byte +4 = NOTE code
#define NOTE_CACHE_BASE  0xC1434678u   // + track*0x4D4: the engine's cached NOTE length (72 per quarter)

#define FN(ret,addr,args)   ((ret(*)args)(addr))

static inline u32 divu(u32 a, u32 b) { return FN(u32, FW_DIVU, (u32,u32))(a, b); }

static inline s32 dp296(void) { s32 v; __asm__ volatile("ldw .D2T1 *+B14(296), %0\n\tnop 4" : "=a"(v)); return v; }
static inline s32 dp300(void) { s32 v; __asm__ volatile("ldw .D2T1 *+B14(300), %0\n\tnop 4" : "=a"(v)); return v; }
static inline s32 dp304(void) { s32 v; __asm__ volatile("ldw .D2T1 *+B14(304), %0\n\tnop 4" : "=a"(v)); return v; }   // 1 right after B toggled the page to END
static inline void dp296_set(s32 v) { __asm__ volatile("stw .D2T1 %0, *+B14(296)" :: "a"(v)); }
static inline void dp680_set1(void) { s32 t = 1; __asm__ volatile("stw .D2T1 %0, *+B14(680)" :: "a"(t)); }   // the scene auto-advance flag (0 = hold)
static inline void dp504_set(s32 v) { __asm__ volatile("stw .D2T1 %0, *+B14(504)" :: "a"(v)); }   // mirror of the home grid's track cursor
static inline void dp1240_set60(void) { s32 t = 60; __asm__ volatile("stw .D2T1 %0, *+B14(1240)" :: "a"(t)); }
