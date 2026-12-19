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
    if (crimson) {
        c_titlebox.r = 100; c_titlebox.g = 16;  c_titlebox.b = 28;  c_titlebox.a = 250;
        c_bg.r       = 0;   c_bg.g       = 0;   c_bg.b       = 0;   c_bg.a       = 220;
        c_opt.r      = 231; c_opt.g      = 231; c_opt.b      = 231; c_opt.a      = 255;
        c_selhi.r    = 255; c_selhi.g    = 48;  c_selhi.b    = 72;  c_selhi.a    = 235;
    } else {
        c_titlebox.r = 42;  c_titlebox.g = 166; c_titlebox.b = 185; c_titlebox.a = 250;
        c_bg.r       = 0;   c_bg.g       = 0;   c_bg.b       = 0;   c_bg.a       = 180;
        c_opt.r      = 255; c_opt.g      = 255; c_opt.b      = 255; c_opt.a      = 255;
        c_selhi.r    = 255; c_selhi.g    = 62;  c_selhi.b    = 0;   c_selhi.a    = 211;
    }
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
        sound("SELECT"); m_push(sub_picker);
        st_sel[depth + 1 < MAXDEPTH ? depth + 1 : 0] = *idx + 1;
    }
    return 0;
}

// ------------------------------------------------------------------ input
static int ctl_dp(int c) { return N2(N_IS_DISABLED_CONTROL_PRESSED, 2, c) || N2(N_IS_DISABLED_CONTROL_PRESSED, 0, c); }
static int ctl_djp(int c) { return N2(N_IS_DISABLED_CONTROL_JUST_PRESSED, 2, c) || N2(N_IS_DISABLED_CONTROL_JUST_PRESSED, 0, c); }
static int hold_dir, hold_next;
static void read_pad(int now) {
    ev_accept = ctl_djp(201);
    ev_back = ctl_djp(194) || ctl_djp(202);
    int d = 0;
    if (ctl_dp(188)) d = 1; else if (ctl_dp(187)) d = 2; else if (ctl_dp(189)) d = 3; else if (ctl_dp(190)) d = 4;
    int fire = 0;
    if (d && d != hold_dir) { fire = 1; hold_next = now + 350; }
    else if (d && now >= hold_next) { fire = 1; hold_next = now + 80; }
    hold_dir = d;
    if (fire) { ev_up = d == 1; ev_down = d == 2; ev_left = d == 3; ev_right = d == 4; }
}
static const int k_disable[] = { 0, 1, 2, 19, 20, 22, 23, 24, 25, 26, 27, 37, 44, 45, 68, 69, 70, 73, 74, 75, 80, 85, 91, 92, 99, 100,
    114, 140, 141, 142, 143, 157, 158, 159, 160, 161, 162, 163, 164, 165, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181,
    187, 188, 189, 190, 194, 199, 200, 201, 202, 203, 204, 237, 238, 257, 263, 264 };
static void disable_controls(void) {
    for (unsigned i = 0; i < sizeof k_disable / sizeof k_disable[0]; i++) {
        int c = k_disable[i];
        if (!touch_mode && (c <= 2 || c == 24 || c == 25 || c == 257 || c == 26)) continue;
        N3(N_DISABLE_CONTROL_ACTION, 0, c, 1);
    }
    N3(N_DISABLE_CONTROL_ACTION, 2, 199, 1); N3(N_DISABLE_CONTROL_ACTION, 2, 200, 1);
    for (int c = 187; c <= 202; c++) N3(N_DISABLE_CONTROL_ACTION, 2, c, 1);
    callN(N_HIDE_HELP_TEXT_THIS_FRAME, 0);
}

// ------------------------------------------------------------------ raw touch
typedef struct { int down; float sx, sy, x, y; int t0; int moved; float dragacc; } Finger;
static Finger fing[10];
static int touch_tap_valid; static float tap_x, tap_y;
static int drag_rows;
static int touch_logged;
static int g_menu_drag_only;
static int read_touch(int now) {
    touch_tap_valid = 0; drag_rows = 0;
    u8 guard = *(volatile u8 *)(g_base + D_TOUCH_STATE_GUARD);
    u64 st = *(volatile u64 *)(g_base + D_TOUCH_STATE_PTR);
    if (!(guard & 1) || !st) return 0;
    int sw = *(volatile int *)(g_base + D_TOUCH_SURFACE_W), sh = *(volatile int *)(g_base + D_TOUCH_SURFACE_H);
    if (sw < 100 || sh < 100) return 0;
    for (int i = 0; i < 10; i++) {
        u8 *p = (u8 *)(st + 0x48 + i * 0x40);
        int active = p[4] != 0;
        float x = *(float *)(p + 0xc) / (float)sw, y = *(float *)(p + 0x10) / (float)sh;
        Finger *f = &fing[i];
        if (active && !f->down) {
            f->down = 1; f->sx = f->x = x; f->sy = f->y = y; f->t0 = now; f->moved = 0; f->dragacc = 0;
            if (touch_logged < 40) { touch_logged++; LOGI("touch down slot=%d x=%.3f y=%.3f mode=%d (surface %dx%d)", i, x, y, p[5], sw, sh); }
        } else if (active && f->down) {
            float dy = y - f->y;
            f->x = x; f->y = y;
            float ax = f->x - f->sx, ay = f->y - f->sy;
            if (ax * ax + ay * ay > 0.0004f) f->moved = 1;
            f->dragacc += dy;
            float rh = 0.035f * L_s;
            if (g_menu_drag_only && f->sx > X(0.28f)) { f->dragacc = 0; continue; }
            while (f->moved && f->dragacc <= -rh) { drag_rows++; f->dragacc += rh; }
            while (f->moved && f->dragacc >= rh) { drag_rows--; f->dragacc -= rh; }
        } else if (!active && f->down) {
            f->down = 0;
            if (!f->moved && now - f->t0 < 600) { touch_tap_valid = 1; tap_x = f->x; tap_y = f->y; }
        }
    }
    return 1;
}
static int in_rect(float x, float y, float cx, float cy, float w, float h) {
    return x >= cx - w / 2 && x <= cx + w / 2 && y >= cy - h / 2 && y <= cy + h / 2;
}

// ------------------------------------------------------------------ frame
static void draw_frame_back(void) {
    rect(X(0.16f), Y(0.1175f), W(0.20f), W(0.083f), c_titlebox);
    int vis = total > MAXOP ? MAXOP : total;
    if (vis > 0) rect(X(0.16f), Y(vis * 0.035f / 2 + 0.159f), W(0.20f), W(vis * 0.035f), c_bg);
    float footy = Y((vis + 1) * 0.035f + 0.1415f);
    rect(X(0.16f), footy, W(0.20f), W(0.0345f), c_titlebox);
    rect(X(0.16f), Y(vis * 0.035f + 0.1589f), W(0.20f), W(0.0011f), (RGBA){255, 255, 255, 255});
    if (total > MAXOP)
        sprite("CommonMenu", "shop_arrows_upanddown", X(0.16f), footy, W(0.0125f) * 1.6f, W(0.022f) * 1.6f, 0.0f, c_count.r, c_count.g, c_count.b, 255);
    int hr = row_of(cur);
    if (hr && total > 0) rect(X(0.16f), row_centre_y(hr), W(0.20f), W(0.035f), c_selhi);
}
static void draw_frame_front(void) {
    int vis = total > MAXOP ? MAXOP : total;
    size_t len = strlen(cur_title);
    float sc = 0.75f, off = 0;
    if (len >= 15 && len < 19) { sc = 0.62f; off = 0.006f; }
    else if (len >= 19 && len < 23) { sc = 0.51f; off = 0.011f; }
    else if (len >= 23) { sc = 0.40f; off = 0.015f; }
    text_setup(f_title, W(sc), c_titletext, 1, 0, 0.0f, 1.0f, c_titletext.r > 240 && c_titletext.g > 240 && c_titletext.b > 240);
    text_draw(cur_title, X(0.16f), Y(0.092f + off));
    text_setup(0, W(0.25f), c_titletext, 1, 0, 0.0f, 1.0f, 0);
    text_draw("Open / close: RB + D-pad Left", X(0.16f), Y(0.1355f));
    char cnt[24]; snprintf(cnt, sizeof cnt, "%d / %d", cur, total);
    text_setup(0, W(0.26f), c_count, 0, 1, 0.0f, right_edge(), 0);
    text_draw(cnt, 0, Y((vis + 1) * 0.035f + 0.1415f - 0.0124f));
}

static void root_menu(void);
static int open_frames;
static void menu_open(void) {
    depth = 0; st_fn[0] = root_menu; st_sel[0] = 1; cur = 1; total = 0;
    sound("SELECT"); open_frames = 0;
}
static int close_guard;
static void menu_close(void) { depth = -1; sound("BACK"); close_guard = 12; }
static void menu_open_fn(void (*fn)(void)) {
    depth = 0; st_fn[0] = fn; st_sel[0] = 1; cur = 1; total = 0; open_frames = 0; hold_dir = 0;
}
static void close_guard_tick(void) {
    if (close_guard <= 0) return;
    static const int g[] = { 0, 26, 80, 177, 194, 200, 202 };
    for (unsigned i = 0; i < sizeof g / sizeof g[0]; i++) { N3(N_DISABLE_CONTROL_ACTION, 0, g[i], 1); N3(N_DISABLE_CONTROL_ACTION, 2, g[i], 1); }
    int held = N2(N_IS_DISABLED_CONTROL_PRESSED, 2, 202) || N2(N_IS_DISABLED_CONTROL_PRESSED, 2, 177) || N2(N_IS_DISABLED_CONTROL_PRESSED, 0, 80);
    if (held) close_guard = 6; else close_guard--;
}

static void touch_button(int now) {
    (void)now;
    if (!cfg_touch_button) return;
    float w = 0.034f, h = 0.05f;
    rect(cfg_btn_x, cfg_btn_y, w, h, (RGBA){0, 0, 0, 150});
    rect(cfg_btn_x, cfg_btn_y + h / 2 - 0.003f, w, 0.006f, c_titlebox);
    text_setup(f_title, 0.45f, c_titletext, 1, 0, 0.0f, 1.0f, 1);
    text_draw("M", cfg_btn_x, cfg_btn_y - 0.024f);
}

void veh_root_entries(void);
void veh_tick(int now);
void vp_root_entry(void);
void veh_persist_tick(int now);
void extra_root_player(void);
void extra_root_entries(void);
void extra_tick(int now);

static void vp_root_entry_safe(void) {
    if (!g_base) return;
    vp_root_entry();
}

static void veh_persist_tick_safe(int now, int fr) {
    if (!g_base || fr < 300 || now < 15000) return;
    veh_persist_tick(now);
}

static void root_menu(void) {
    m_title("Menyoo");
    extra_root_player();
    veh_root_entries();
    vp_root_entry_safe();
    extra_root_entries();
}

static int last_frame = -1, inited;
__attribute__((visibility("default"))) void menyoo_tick(void *ctx, u64 gamebase) {
    (void)ctx;
    if (!gamebase) return;
    g_base = gamebase;
    int fr = N0(N_GET_FRAME_COUNT);
    if (fr == last_frame) return;
    last_frame = fr;
    if (!inited) {
        inited = 1;
        mkdir(g_dir, 0777);
        load_cfg();
        LOGI("menyoo loaded, base=%llx", gamebase);
    }
    if (N0(N_IS_PAUSE_MENU_ACTIVE)) return;
    int now = N0(N_GET_GAME_TIMER);
    kb_poll();
    veh_tick(now);
    veh_persist_tick_safe(now, fr);
    extra_tick(now);
    if (kb_active) return;

#ifdef HOST_TEST
    extern int host_touch_mode; touch_mode = host_touch_mode;
#else
    touch_mode = !((int (*)(void))(g_base + F_TOUCH_PHYSICAL_LAST))();
#endif
    if (touch_mode) { L_x = cfg_touch_x; L_top = cfg_touch_top; L_s = cfg_touch_scale; }
    else { L_x = cfg_pad_x; L_top = cfg_pad_top; L_s = cfg_pad_scale; }
    if (L_x - 0.10f * L_s < 0.06f) L_x = 0.06f + 0.10f * L_s;
    if (L_x + 0.10f * L_s > 0.94f) L_x = 0.94f - 0.10f * L_s;
    int have_touch = read_touch(now);

    ev_up = ev_down = ev_left = ev_right = ev_accept = ev_back = 0; tap_opt = -1; tap_zone = 0;
    int combo = N2(N_IS_DISABLED_CONTROL_PRESSED, 2, 206) && N2(N_IS_DISABLED_CONTROL_JUST_PRESSED, 2, 189);
    if (depth < 0) {
        close_guard_tick();
        if (touch_mode) touch_button(now);
        if (combo || (have_touch && touch_tap_valid && touch_mode && cfg_touch_button && in_rect(tap_x, tap_y, cfg_btn_x, cfg_btn_y, 0.05f, 0.07f))) {
            menu_open();
            hold_dir = 0;
        }
        return;
    }
    if (combo) { menu_close(); return; }
    open_frames++;

    disable_controls();
    read_pad(now);
    if (touch_mode) touch_button(now);
    for (const char **d = (const char *[]){"CommonMenu", "mprankbadge", 0}; *d; d++) {
        pp(0, *d); callN(N_HAS_STREAMED_TEXTURE_DICT_LOADED, 1);
        if (!ri()) { pp(0, *d); pi(1, 0); callN(N_REQUEST_STREAMED_TEXTURE_DICT, 2); }
    }

    if (have_touch && open_frames > 2) {
        int vis = total > MAXOP ? MAXOP : total;
        if (touch_tap_valid) {
            float tx = tap_x, ty = tap_y;
            float l = X(0.06f), r = X(0.26f);
            if (cfg_touch_button && in_rect(tx, ty, cfg_btn_x, cfg_btn_y, 0.05f, 0.07f)) { menu_close(); return; }
            if (tx >= l && tx <= r) {
                if (ty >= Y(0.076f) && ty < Y(0.159f)) ev_back = 1;
                else if (ty >= Y(0.159f) && ty < Y(0.159f + vis * 0.035f)) {
                    int row = (int)((ty - Y(0.159f)) / W(0.035f)) + 1;
                    int p = opt_of_row(row);
                    if (p > 0) {
                        if (p != cur) { cur = p; sound("NAV_UP_DOWN"); }
                        else { tap_opt = p; tap_zone = tx < X(0.16f) ? 0 : (tx < X(0.215f) ? 1 : 2); }
                    }
                } else if (ty >= Y(0.159f + vis * 0.035f) && ty < Y(0.159f + (vis + 1) * 0.035f)) {
                    if (tx < X(0.16f)) { cur -= MAXOP - 1; if (cur < 1) cur = 1; }
                    else { cur += MAXOP - 1; if (cur > total) cur = total; }
                    sound("NAV_UP_DOWN");
                }
            }
        }
        if (drag_rows) {
            cur += drag_rows;
            if (cur < 1) cur = 1;
            if (cur > total) cur = total;
            sound("NAV_UP_DOWN");
        }
    }

    if (ev_back) {
        sound("BACK");
        if (depth == 0) { menu_close(); return; }
        depth--; cur = st_sel[depth];
        ev_back = 0;
    }
    if (total > 0) {
        if (ev_up) { cur = cur <= 1 ? total : cur - 1; lastdir = -1; sound("NAV_UP_DOWN"); }
        if (ev_down) { cur = cur >= total ? 1 : cur + 1; lastdir = 1; sound("NAV_UP_DOWN"); }
    }
    if (cur < 1) cur = 1;
    if (total > 0 && cur > total) cur = total;

    draw_frame_back();
    printing = 0;
    pending_push = 0; pending_pop = 0;
    st_fn[depth]();
    total = printing;
    if (cur > total) cur = total > 0 ? total : 1;
    draw_frame_front();
    st_sel[depth] = cur;

    if (pending_pop && depth > 0) { depth--; cur = st_sel[depth]; total = 0; }
    else if (pending_push && depth + 1 < MAXDEPTH) {
        depth++;
        st_fn[depth] = pending_push;
        if (pending_push == sub_picker) cur = st_sel[depth] > 0 ? st_sel[depth] : 1;
        else cur = 1;
        st_sel[depth] = cur; total = 0;
    }
}

#include "vehicles.c"
#include "bennys.c"
#include "extra.c"
#include "veh_persist.c"
