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
    if (crimson) { c_titlebox = (RGBA){100, 16, 28, 250}; c_bg = (RGBA){0, 0, 0, 220}; c_opt = (RGBA){231, 231, 231, 255}; c_selhi = (RGBA){255, 48, 72, 235}; }
    else { c_titlebox = (RGBA){42, 166, 185, 250}; c_bg = (RGBA){0, 0, 0, 180}; c_opt = (RGBA){255, 255, 255, 255}; c_selhi = (RGBA){255, 62, 0, 211}; }
}
static void parse_cfg(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[200];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq || line[0] == ';' || line[0] == '[') continue;
        char key[64]; int n = 0;
        for (char *s = line; s < eq && n < 63; s++) if (*s != ' ' && *s != '\t') key[n++] = *s;
        key[n] = 0;
        char *v = eq + 1; while (*v == ' ') v++;
        float fv = (float)strtod(v, 0); int iv = (int)fv;
        struct { const char *k; u8 *p; } cols[] = {
            {"titlebox_R", &c_titlebox.r}, {"titlebox_G", &c_titlebox.g}, {"titlebox_B", &c_titlebox.b}, {"titlebox_A", &c_titlebox.a},
            {"BG_R", &c_bg.r}, {"BG_G", &c_bg.g}, {"BG_B", &c_bg.b}, {"BG_A", &c_bg.a},
            {"titletext_R", &c_titletext.r}, {"titletext_G", &c_titletext.g}, {"titletext_B", &c_titletext.b}, {"titletext_A", &c_titletext.a},
            {"optiontext_R", &c_opt.r}, {"optiontext_G", &c_opt.g}, {"optiontext_B", &c_opt.b}, {"optiontext_A", &c_opt.a},
            {"selectedtext_R", &c_seltext.r}, {"selectedtext_G", &c_seltext.g}, {"selectedtext_B", &c_seltext.b}, {"selectedtext_A", &c_seltext.a},
            {"optionbreaks_R", &c_breaks.r}, {"optionbreaks_G", &c_breaks.g}, {"optionbreaks_B", &c_breaks.b}, {"optionbreaks_A", &c_breaks.a},
            {"optioncount_R", &c_count.r}, {"optioncount_G", &c_count.g}, {"optioncount_B", &c_count.b}, {"optioncount_A", &c_count.a},
            {"selectionhi_R", &c_selhi.r}, {"selectionhi_G", &c_selhi.g}, {"selectionhi_B", &c_selhi.b}, {"selectionhi_A", &c_selhi.a},
        };
        for (unsigned k = 0; k < sizeof cols / sizeof cols[0]; k++)
            if (!strcmp(key, cols[k].k)) *cols[k].p = (u8)iv;
        if (!strcmp(key, "theme")) { char *t = v; while (*t == ' ') t++; set_theme(!strncmp(t, "crimson", 7)); }
        else if (!strcmp(key, "menuPosX")) { if (fv != 0.0f) cfg_pad_x = 0.1002f + fv / 100.0f; }
        else if (!strcmp(key, "android_pad_x")) cfg_pad_x = fv;
        else if (!strcmp(key, "menuPosY")) cfg_pad_top = 0.076f + fv / 100.0f - 0.074f;
        else if (!strcmp(key, "title")) f_title = iv;
        else if (!strcmp(key, "options")) f_opt = iv;
        else if (!strcmp(key, "selection")) f_sel = iv;
        else if (!strcmp(key, "breaks")) f_break = iv;
        else if (!strcmp(key, "android_menu_scale")) cfg_pad_scale = fv;
        else if (!strcmp(key, "android_touch_x")) cfg_touch_x = fv;
        else if (!strcmp(key, "android_touch_top")) cfg_touch_top = fv;
        else if (!strcmp(key, "android_touch_scale")) cfg_touch_scale = fv;
        else if (!strcmp(key, "android_touch_button")) cfg_touch_button = iv;
        else if (!strcmp(key, "android_button_x")) cfg_btn_x = fv;
        else if (!strcmp(key, "android_button_y")) cfg_btn_y = fv;
    }
    fclose(f);
}
static void load_cfg(void) {
    char path[400];
    snprintf(path, sizeof path, "%s/menyooConfig.ini", g_dir); parse_cfg(path);
    snprintf(path, sizeof path, "%s/androidConfig.ini", g_dir); parse_cfg(path);
}
static void save_android_cfg(void) {
    char path[400];
    mkdir(g_dir, 0777);
    snprintf(path, sizeof path, "%s/androidConfig.ini", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) { notify("Cannot save %s", path); return; }
    fprintf(f, "[android]\nandroid_menu_scale=%.3f\nandroid_touch_x=%.3f\nandroid_touch_top=%.3f\nandroid_touch_scale=%.3f\n"
               "android_touch_button=%d\nandroid_button_x=%.3f\nandroid_button_y=%.3f\nandroid_pad_x=%.3f\n",
            cfg_pad_scale, cfg_touch_x, cfg_touch_top, cfg_touch_scale, cfg_touch_button, cfg_btn_x, cfg_btn_y, cfg_pad_x);
    fclose(f);
    notify("Settings saved");
}
void notify(const char *fmt, ...);

// ------------------------------------------------------------------ game helpers
int player_ped(void) { return N0(N_PLAYER_PED_ID); }
int player_veh(void) {
    int ped = player_ped();
    if (!N2(N_IS_PED_IN_ANY_VEHICLE, ped, 0)) return 0;
    return N2(N_GET_VEHICLE_PED_IS_IN, ped, 0);
}
static char s_lbl[128];
const char *label_text(const char *label) {
    if (!label || !*label) return 0;
    pp(0, label); callN(N_DOES_TEXT_LABEL_EXIST, 1);
    if (!ri()) return 0;
    pp(0, label); callN(N_GET_FILENAME_FOR_AUDIO_CONVERSATION, 1);
    const char *s = rs();
    if (!s || !*s || !strcmp(s, "NULL")) return 0;
    snprintf(s_lbl, sizeof s_lbl, "%s", s);
    return s_lbl;
}
void notify(const char *fmt, ...) {
    char buf[200]; va_list ap; __builtin_va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); __builtin_va_end(ap);
    pp(0, "STRING"); callN(N_BEGIN_TEXT_COMMAND_THEFEED_POST, 1);
    pp(0, buf); callN(N_ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, 1);
    pi(0, 0); pi(1, 1); callN(N_END_TEXT_COMMAND_THEFEED_POST_TICKER, 2);
    LOGI("notify: %s", buf);
}
static void sound(const char *name) {
    pi(0, -1); pp(1, name); pp(2, "HUD_FRONTEND_DEFAULT_SOUNDSET"); pi(3, 0); callN(N_PLAY_SOUND_FRONTEND, 4);
}

// ------------------------------------------------------------------ onscreen keyboard
static void (*kb_cb)(const char *);
static int kb_active;
void kb_start(const char *title, const char *def, int maxlen, void (*done)(const char *)) {
    (void)title;
    pi(0, 0); pp(1, "FMMC_KEY_TIP8"); pp(2, ""); pp(3, def ? def : ""); pp(4, ""); pp(5, ""); pp(6, ""); pi(7, maxlen);
    callN(N_DISPLAY_ONSCREEN_KEYBOARD, 8);
    kb_cb = done; kb_active = 1;
}
static void kb_poll(void) {
    if (!kb_active) return;
    int st = N0(N_UPDATE_ONSCREEN_KEYBOARD);
    if (st == 0) return;
    kb_active = 0;
    if (st == 1) {
        callN(N_GET_ONSCREEN_KEYBOARD_RESULT, 0);
        const char *s = rs();
        if (s && kb_cb) kb_cb(s);
    }
}

// ------------------------------------------------------------------ drawing primitives
static void rect(float x, float y, float w, float h, RGBA c) {
    pf(0, x); pf(1, y); pf(2, w); pf(3, h); pi(4, c.r); pi(5, c.g); pi(6, c.b); pi(7, c.a); pi(8, 0);
    callN(N_DRAW_RECT, 9);
}
static void sprite(const char *dict, const char *name, float x, float y, float w, float h, float rot, int r, int g, int b, int a) {
    pp(0, dict); pp(1, name); pf(2, x); pf(3, y); pf(4, w); pf(5, h); pf(6, rot);
    pi(7, r); pi(8, g); pi(9, b); pi(10, a); pi(11, 0); pi(12, 0);
    callN(N_DRAW_SPRITE, 13);
}
static void text_setup(int font, float scale, RGBA c, int centre, int right, float wrap_l, float wrap_r, int outline) {
    pi(0, font); callN(N_SET_TEXT_FONT, 1);
    pf(0, scale); pf(1, scale); callN(N_SET_TEXT_SCALE, 2);
    pi(0, c.r); pi(1, c.g); pi(2, c.b); pi(3, c.a); callN(N_SET_TEXT_COLOUR, 4);
    pi(0, centre); callN(N_SET_TEXT_CENTRE, 1);
    pi(0, right); callN(N_SET_TEXT_RIGHT_JUSTIFY, 1);
    pf(0, wrap_l); pf(1, wrap_r); callN(N_SET_TEXT_WRAP, 2);
    pi(0, 0); pi(1, 0); pi(2, 0); pi(3, 0); pi(4, 0); callN(N_SET_TEXT_DROPSHADOW, 5);
    pi(0, 0); pi(1, 0); pi(2, 0); pi(3, 0); pi(4, 0); callN(N_SET_TEXT_EDGE, 5);
    if (outline) callN(N_SET_TEXT_OUTLINE, 0);
}
static void text_draw(const char *s, float x, float y) {
    pp(0, "STRING"); callN(N_BEGIN_TEXT_COMMAND_DISPLAY_TEXT, 1);
    char chunk[100]; size_t n = strlen(s);
    for (size_t o = 0; o < n; o += 99) {
        size_t k = n - o < 99 ? n - o : 99;
        memcpy(chunk, s + o, k); chunk[k] = 0;
        pp(0, chunk); callN(N_ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, 1);
    }
    pf(0, x); pf(1, y); pi(2, 0); callN(N_END_TEXT_COMMAND_DISPLAY_TEXT, 3);
}

// ------------------------------------------------------------------ menu engine
typedef void (*subfn)(void);
#define MAXOP 14
#define SCROLLOP 8
#define BETOP 6
#define MAXDEPTH 24
static subfn st_fn[MAXDEPTH];
static int st_sel[MAXDEPTH];
static int depth = -1;            // -1 = closed
static int cur = 1, total = 0, printing = 0, lastdir = 1;
static int ev_up, ev_down, ev_left, ev_right, ev_accept, ev_back;
static int tap_opt = -1, tap_zone;
static int touch_mode;
static float L_x, L_top, L_s;
static subfn pending_push;
static int pending_pop;
static const char *cur_title = "";

static float X(float menyoo_x) { return L_x + (menyoo_x - 0.16f) * L_s; }
static float Y(float menyoo_y) { return L_top + (menyoo_y - 0.076f) * L_s; }
static float W(float w) { return w * L_s; }
static float right_edge(void) { return X(0.26f) - W(0.002f); }
static float left_text(void) { return X(0.066f); }

static int row_of(int p) {
    int r = 0;
    if ((cur < SCROLLOP && p <= MAXOP) || total <= MAXOP) r = p;
    else if (cur >= SCROLLOP) {
        if (cur > total - BETOP) r = SCROLLOP + (BETOP - (total - p));
        else r = SCROLLOP + (p - cur);
    }
    if (r > MAXOP || r <= 0) return 0;
    return r;
}
static int opt_of_row(int r) {
    for (int p = 1; p <= total; p++) if (row_of(p) == r) return p;
    return -1;
}
static float row_text_y(int r) { return Y(r * 0.035f + 0.125f); }
static float row_centre_y(int r) { return Y(r * 0.035f + 0.1415f); }

void m_push(subfn f) { pending_push = f; }
void m_pop(void) { pending_pop = 1; }
void m_title(const char *t) { cur_title = t; }

static int g_row;
static int g_selected;
static int option_base(const char *text, int is_sub) {
    printing++;
    g_row = row_of(printing);
    g_selected = printing == cur;
    if (g_row) {
        char buf[160];
        snprintf(buf, sizeof buf, "%s%s", text, is_sub ? "  ~b~>" : "");
        text_setup(g_selected ? f_sel : f_opt, W(f_opt == 0 ? 0.33f : 0.4f), g_selected ? c_seltext : c_opt, 0, 0, 0.0f, 1.0f, 0);
        text_draw(buf, left_text(), row_text_y(g_row));
    }
    if (!g_selected) return 0;
    if (ev_accept) return 1;
    if (tap_opt == printing && tap_zone == 0) return 1;
    return 0;
}
int m_opt(const char *text) { int r = option_base(text, 0); if (r) sound("SELECT"); return r; }
int m_sub(const char *text, subfn f) {
    if (option_base(text, 1)) { sound("SELECT"); m_push(f); return 1; }
    return 0;
}
static void draw_status_globe(int on) {
    if (!g_row) return;
    float w = W(0.022f), h = W(0.03f);
    sprite("mprankbadge", "rankglobe_21x21_colour", right_edge() - w / 2, Y(g_row * 0.035f + 0.125f) + W(0.0166f), w, h, 0.0f,
           on ? 102 : 255, on ? 255 : 102, 102, 250);
}
int m_toggle(const char *text, int on) {
    int r = option_base(text, 0);
    if (!r && g_selected && tap_opt == printing && tap_zone) r = 1;
    draw_status_globe(on);
    if (r) sound("SELECT");
    return r;
}
int m_tick(const char *text, int on) {
    int r = option_base(text, 0);
    if (!r && g_selected && tap_opt == printing && tap_zone) r = 1;
    if (g_row && on) {
        float w = W(0.025f), h = W(0.044f);
        RGBA c = g_selected ? c_seltext : c_opt;
        sprite("CommonMenu", "shop_tick_icon", right_edge() - w / 2, Y(g_row * 0.035f + 0.125f) + W(0.016f), w, h, 0.0f, c.r, c.g, c.b, c.a);
    }
    if (r) sound("SELECT");
    return r;
}
int m_price(const char *text, const char *right, int owned) {
    int r = option_base(text, 0);
    if (!r && g_selected && tap_opt == printing && tap_zone) r = 1;
    if (g_row) {
        RGBA c = g_selected ? c_seltext : c_opt;
        if (owned) {
            float w = W(0.025f), h = W(0.044f);
            sprite("CommonMenu", "shop_tick_icon", right_edge() - w / 2, Y(g_row * 0.035f + 0.125f) + W(0.016f), w, h, 0.0f, c.r, c.g, c.b, c.a);
        } else if (right && *right) {
            text_setup(0, W(0.26f), c, 0, 1, 0.0f, right_edge() - W(0.0024f), 0);
            text_draw(right, 0, Y(g_row * 0.035f + 0.125f) + W(0.0056f));
        }
    }
    if (r) sound("SELECT");
    return r;
}
void m_break(const char *text) {
    printing++;
    int row = row_of(printing);
    if (printing == cur && !touch_mode) {
        if (lastdir < 0) cur = cur <= 1 ? total : cur - 1;
        else cur = cur >= total ? 1 : cur + 1;
    }
    if (row) {
        text_setup(f_break, W(0.4f), c_breaks, 1, 0, 0.0f, 1.0f, 0);
        text_draw(text, X(0.16f), row_text_y(row));
    }
}
static int value_base(const char *text, const char *val) {
    int acc = option_base(text, 0);
    if (g_row) {
        float y = Y(g_row * 0.035f + 0.125f) + W(0.0056f);
        RGBA c = g_selected ? c_seltext : c_opt;
        if (g_selected) {
            float aw = W(0.0125f), ah = W(0.022f);
            float xr = right_edge() - aw / 2 + W(0.002f);
            sprite("CommonMenu", "arrowright", xr, Y(g_row * 0.035f + 0.125f) + W(0.016f), aw, ah, 0.0f, c.r, c.g, c.b, c.a);
            text_setup(0, W(0.26f), c, 0, 1, 0.0f, xr - aw / 2, 0);
            text_draw(val, 0, y);
            pp(0, "STRING"); callN(N_BEGIN_TEXT_COMMAND_GET_SCREEN_WIDTH_OF_DISPLAY_TEXT, 1);
            pp(0, val); callN(N_ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, 1);
            text_setup(0, W(0.26f), c, 0, 0, 0.0f, 1.0f, 0);
            pi(0, 1); callN(N_END_TEXT_COMMAND_GET_SCREEN_WIDTH_OF_DISPLAY_TEXT, 1);
            float tw = rf(0);
            sprite("CommonMenu", "arrowleft", xr - aw - tw, Y(g_row * 0.035f + 0.125f) + W(0.016f), aw, ah, 0.0f, c.r, c.g, c.b, c.a);
        } else {
            text_setup(0, W(0.26f), c, 0, 1, 0.0f, right_edge() - W(0.0024f), 0);
            text_draw(val, 0, y);
        }
    }
    if (!g_selected) return 0;
    if (ev_left) return -1;
    if (ev_right) return 1;
    if (tap_opt == printing && tap_zone == 1) return -1;
    if (tap_opt == printing && tap_zone == 2) return 1;
    if (acc) return 2;
    return 0;
}
int m_int(const char *text, int *v, int mn, int mx, int step) {
    char b[32]; snprintf(b, sizeof b, "%d", *v);
    int r = value_base(text, b);
    if (r == 2) r = 1;
    if (r == 1 || r == -1) {
        int n = *v + r * step;
        if (n > mx) n = mn; else if (n < mn) n = mx;
        *v = n; sound("NAV_LEFT_RIGHT"); return 1;
    }
    return 0;
}
int m_float(const char *text, float *v, float mn, float mx, float step, int dec) {
    char b[32]; snprintf(b, sizeof b, "%.*f", dec, *v);
    int r = value_base(text, b);
    if (r == 2) r = 1;
    if (r == 1 || r == -1) {
        float n = *v + r * step;
        if (n > mx + 1e-4f) n = mn; else if (n < mn - 1e-4f) n = mx;
        *v = n; sound("NAV_LEFT_RIGHT"); return 1;
    }
    return 0;
}

static const char *(*pk_get)(int);
static int pk_n, *pk_val;
static void (*pk_apply)(int);
static const char *pk_title;
static void sub_picker(void) {
    m_title(pk_title);
    for (int i = 0; i < pk_n; i++) {
        const char *s = pk_get(i);
        if (m_tick(s ? s : "?", *pk_val == i)) { *pk_val = i; if (pk_apply) pk_apply(i); }
    }
}
int m_list(const char *text, int *idx, int n, const char *(*get)(int), void (*apply)(int)) {
    if (n <= 0) { value_base(text, "-"); return 0; }
    if (*idx < 0 || *idx >= n) *idx = 0;
    const char *s = get(*idx);
    int r = value_base(text, s ? s : "?");
    if (r == 1 || r == -1) {
        *idx = (*idx + r + n) % n; sound("NAV_LEFT_RIGHT");
        if (apply) apply(*idx);
        return 1;
    }
    if (r == 2) {
        pk_get = get; pk_n = n; pk_val = idx; pk_apply = apply; pk_title = text;
        sound("SELECT"); m_push(sub_
