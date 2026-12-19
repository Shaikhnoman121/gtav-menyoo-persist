// libmenyoo.so - a Menyoo (PC) style menu drawn by the game, for the Android GTA V port.
// Layout, colours and fonts follow MenyooSP's Menu.cpp + the user's menyooConfig.ini.
// Called every GET_PLAYER_PED hook through libfuel.so as menyoo_tick(ctx, gamebase).
#include "core.h"

struct Info g_I;
u64 g_P[24];
u64 g_R[8];
u64 g_base;

// ------------------------------------------------------------------ engine internals (libgtav)
#define D_TOUCH_STATE_PTR   0x3f8eee0   // rage::(anon)::State* used by grcAndroidTouch*
#define D_TOUCH_STATE_GUARD 0x3f8eee8
#define D_TOUCH_SURFACE_W   0x3f8eb98   // int, touch surface size (pointer coords are clamped to it)
#define D_TOUCH_SURFACE_H   0x3f8eb9c
#define F_TOUCH_PHYSICAL_LAST 0x286270c // bool grcAndroidTouchPhysicalLast()

// ------------------------------------------------------------------ config
#include "mmpath.h"
static char g_dir_buf[400];
#define g_dir mm_path(g_dir_buf, sizeof g_dir_buf, "menyooStuff")
static float cfg_pad_x = 0.20f, cfg_pad_top = 0.019f, cfg_pad_scale = 1.0f;   // menuPosX=0, menuPosY=1.7
static float cfg_touch_x = 0.34f, cfg_touch_top = 0.06f, cfg_touch_scale = 1.2f;
static float cfg_btn_x = 0.56f, cfg_btn_y = 0.075f;   // right of the port's pause button
static int cfg_touch_button = 1;
typedef struct { u8 r, g, b, a; } RGBA;
static RGBA c_titlebox = {42, 166, 185, 250}, c_bg = {0, 0, 0, 180}, c_titletext = {255, 255, 255, 255},
            c_opt = {255, 255, 255, 255}, c_seltext = {255, 255, 255, 255}, c_breaks = {255, 255, 255, 240},
            c_count = {255, 255, 255, 255}, c_selhi = {255, 62, 0, 211};
static int f_title = 7, f_opt = 4, f_sel = 4, f_break = 1;

/* Crimson theme: colour values by JINHONG (collaborator). Select with `theme=crimson` (or `theme=classic`) in menyooConfig.ini;
   explicit *_R/_G/_B/_A keys placed after it still override. */
static void set_theme(int crimson) {
    if (crimson) { c_titlebox = (RGBA){100, 
