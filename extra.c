// Player / Weapons / Teleport / World / Misc / Mods / Settings sections (port of MenyooSP menus, GPLv3).
// Included from menyoo.c after vehicles.c, so it can use the engine (m_opt, m_toggle...) and vehicle helpers.
#include "data.h"

static int PID(void) { return N0(N_PLAYER_ID); }

// ================================================================== trainer bridge (libgsl_alloc_hook.so)
static int br_tried, br_ok;
static int *t_mods_refresh, *t_mods_count, *t_mods_gen, *t_mods_busy, *t_mods_type, *t_mods_avail, *t_restore_req, *t_restore_status;
static char *t_mods_names, *t_mods_model;
static u32 *t_skin_req, *t_spawn_req;
static void *bsym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) LOGI("bridge: missing %s", n); return p; }
static void bridge_init(void) {
    if (br_tried) return;
    br_tried = 1;
#if !defined(HOST_TEST) && !defined(NO_TRAINER)
    void *h = dlopen("libgsl_alloc_hook.so", 2);
    if (!h) { LOGI("bridge: trainer not loaded"); return; }
    t_mods_refresh = bsym(h, "g_mods_refresh_request"); t_mods_count = bsym(h, "g_mods_count");
    t_mods_gen = bsym(h, "g_mods_gen"); t_mods_busy = bsym(h, "g_mods_busy"); t_mods_type = bsym(h, "g_mods_type");
    t_mods_avail = bsym(h, "g_mods_avail"); t_mods_names = bsym(h, "g_mods_names"); t_mods_model = bsym(h, "g_mods_model");
    t_restore_req = bsym(h, "g_mods_restore_request"); t_restore_status = bsym(h, "g_mods_restore_status");
    t_skin_req = bsym(h, "g_skin_model_request"); t_spawn_req = bsym(h, "g_spawn_request");
    br_ok = t_mods_count && t_mods_busy && t_mods_type && t_mods_names && t_mods_model;
    LOGI("bridge: trainer %s", br_ok ? "ok" : "incomplete");
#endif
}

// old ImGui trainer overlay: hidden while files/menu_off.txt exists (the trainer checks every 2 s)
static char k_menu_off_buf[400];
#define k_menu_off mm_path(k_menu_off_buf, sizeof k_menu_off_buf, "menu_off.txt")
static int o_old_ui;   // 1 = old trainer menu visible
static void apply_old_ui(void) {
#ifdef NO_TRAINER
    return;
#endif
    if (o_old_ui) remove(k_menu_off);
    else { FILE *f = fopen(k_menu_off, "w"); if (f) { fputs("menyoo\n", f); fclose(f); } }
}

// ================================================================== common helpers
static void load_model(u32 h) { N1(N_REQUEST_MODEL, (int)h); }
static int model_ready(u32 h) { return N1(N_HAS_MODEL_LOADED, (int)h); }
static void teleport_to(float x, float y, float z) {
    int ped = player_ped(), veh = player_veh();
    int e = veh ? veh : ped;
    pi(0, e); pf(1, x); pf(2, y); pf(3, z); pi(4, 0); pi(5, 0); pi(6, 1); callN(N_SET_ENTITY_COORDS_NO_OFFSET, 7);
    pf(0, x); pf(1, y); pf(2, z); callN(N_REQUEST_COLLISION_AT_COORD, 3);
}
static float ground_z(float x, float y, float z) {
    u64 out = 0;
    pf(0, x); pf(1, y); pf(2, z); pp(3, &out); pi(4, 0); pi(5, 0); callN(N_GET_GROUND_Z_FOR_3D_COORD, 6);
    if (!ri()) return -1000.0f;
    union { u32 u; float f; } c; c.u = (u32)out; return c.f;
}

// teleport with ground search over several frames (waypoint)
static int tp_state, tp_t; static float tp_x, tp_y, tp_h;
static void tp_ground_start(float x, float y) { tp_x = x; tp_y = y; tp_h = 1000.0f; tp_state = 1; tp_t = 0; }
static void tp_tick(int now) {
    if (!tp_state) return;
    if (now - tp_t < 50) return;
    tp_t = now;
    teleport_to(tp_x, tp_y, tp_h);
    float g = ground_z(tp_x, tp_y, tp_h);
    if (g > -999.0f) { teleport_to(tp_x, tp_y, g + 1.0f); tp_state = 0; return; }
    tp_h -= 50.0f;
    if (tp_h < -50.0f) { teleport_to(tp_x, tp_y, 120.0f); tp_state = 0; }
}


// ================================================================== FUEL (settings live in libfuel.so)
struct FuelApi {
    int version;
    int *enabled, *blips;
    float *consumption, *price, *refuel_speed, *dx, *dy, *h;
    void (*save)(void);
    float (*get_level)(int veh);
    void (*set_level)(int veh, float pct);
    int *realistic;     // version >= 2
};
static struct FuelApi *fapi; static int fapi_tried;
static void fuel_bridge(void) {
    if (fapi_tried) return;
    fapi_tried = 1;
#ifndef HOST_TEST
    void *h = dlopen("libfuel.so", 2);
    if (h) fapi = (struct FuelApi *)dlsym(h, "fuel_api");
#endif
    LOGI("fuel api %p", (void *)fapi);
}
static float fuel_lvl_edit;
static void sub_fuel(void) {
    m_title("Fuel");
    fuel_bridge();
    if (!fapi || fapi->version < 1) { m_break("Fuel system not available"); return; }
    if (m_toggle("Fuel system", *fapi->enabled)) { *fapi->enabled = !*fapi->enabled; fapi->save(); }
    int veh = player_veh();
    if (veh) {
        float l = fapi->get_level(veh);
        if (l >= 0) {
            fuel_lvl_edit = (float)(int)(l + 0.5f);
            if (m_float("Fuel level %", &fuel_lvl_edit, 0.0f, 100.0f, 5.0f, 0)) fapi->set_level(veh, fuel_lvl_edit);
            if (m_opt("Fill tank")) { fapi->set_level(veh, 100.0f); notify("Rezervor plin"); }
            if (m_opt("Empty tank")) fapi->set_level(veh, 0.0f);
        } else m_break("Vehicle not tracked yet");
    } else m_break("Get in a vehicle for fuel level");
    m_break("Settings");
    if (m_float("Consumption x", fapi->consumption, 0.0f, 5.0f, 0.1f, 1)) fapi->save();
    if (m_float("Price $/L", fapi->price, 0.0f, 50.0f, 0.5f, 1)) fapi->save();
    if (m_float("Refuel speed L/s", fapi->refuel_speed, 1.0f, 30.0f, 1.0f, 0)) fapi->save();
    if (fapi->version >= 2 && m_toggle("Get out to refuel (pump nozzle)", *fapi->realistic)) { *fapi->realistic = !*fapi->realistic; fapi->save(); }
    if (m_opt("Give jerry can (20 L)")) {
        int ped = player_ped(); u32 h = joaat("weapon_petrolcan");
        pi(0, ped); pi(1, (int)h); pi(2, 4500); pi(3, 0); pi(4, 1); callN(N_GIVE_WEAPON_TO_PED, 5);
        pi(0, ped); pi(1, (int)h); pi(2, 4500); callN(N_SET_PED_AMMO, 3);
        notify("Canistra plina (20 L)");
    }
    if (m_toggle("Gas station blips (restart)", *fapi->blips)) { *fapi->blips = !*fapi->blips; fapi->save(); }
    if (m_float("Bar offset X", fapi->dx, -0.2f, 0.2f, 0.005f, 3)) fapi->save();
    if (m_float("Bar offset Y", fapi->dy, -0.2f, 0.2f, 0.005f, 3)) fapi->save();
    if (m_float("Bar height", fapi->h, 0.004f, 0.03f, 0.0005f, 4)) fapi->save();
}




// ================================================================== VEHICLE HUD (speedometer / personal vehicle, in libfuel.so)
struct VehHudApi {
    int version;
    int *speedo, *mph, *personal;
    float *x, *y, *scale;
    void (*save)(void);
    void (*bring)(void);
    int (*has_personal)(void);
};
static struct VehHudApi *vapi; static int vapi_tried;
static void sub_vhud(void) {
    m_title("Speedometer & Personal Vehicle");
    if (!vapi_tried) {
        vapi_tried = 1;
#ifndef HOST_TEST
        void *h = dlopen("libfuel.so", 2);
        if (h) vapi = (struct VehHudApi *)dlsym(h, "vhud_api");
#endif
    }
    if (!vapi || vapi->version < 1) { m_break("Not available"); return; }
    m_break("Speedometer");
    if (m_toggle("Show speedometer", *vapi->speedo)) { *vapi->speedo = !*vapi->speedo; vapi->save(); }
    if (m_toggle("Use MPH", *vapi->mph)) { *vapi->mph = !*vapi->mph; vapi->save(); }
    if (m_float("Position X", vapi->x, 0.05f, 0.99f, 0.005f, 3)) vapi->save();
    if (m_float("Position Y", vapi->y, 0.02f, 0.95f, 0.005f, 3)) vapi->save();
    if (m_float("Size", vapi->scale, 0.5f, 2.0f, 0.05f, 2)) vapi->save();
    m_break("Personal vehicle");
    if (m_toggle("Keep last driven vehicle", *vapi->personal)) { *vapi->personal = !*vapi->personal; vapi->save(); }
    if (m_opt("Bring personal vehicle here")) {
        if (!vapi->has_personal()) notify("You don't have a personal vehicle yet");
        else if (player_veh()) notify("Get out of your vehicle first");
        else { vapi->bring(); notify("Personal vehicle brought to you"); }
    }
}


// ================================================================== GRAPHICS & PERFORMANCE HUD (in libfuel.so)
struct GfxApi {
    int version;
    int *preset; float *strength, *lod, *shadow;
    int *hud, *hud_fps, *hud_power, *hud_temp, *hud_batt;
    float *hx, *hy, *hscale;
    void (*save)(void);
    int (*preset_count)(void);
    const char *(*preset_name)(int i);
    int (*preset_found)(void);
};
static struct GfxApi *gapi; static int gapi_tried;
static const char *gx_get(int i) { return gapi->preset_name(i); }
static void gx_set(int i) { (void)i; gapi->save(); }
static void sub_perfhud(void) {
    m_title("Performance HUD");
    if (m_toggle("Show HUD", *gapi->hud)) { *gapi->hud = !*gapi->hud; gapi->save(); }
    if (m_toggle("FPS", *gapi->hud_fps)) { *gapi->hud_fps = !*gapi->hud_fps; gapi->save(); }
    if (m_toggle("Power used (W)", *gapi->hud_power)) { *gapi->hud_power = !*gapi->hud_power; gapi->save(); }
    if (m_toggle("Battery temperature", *gapi->hud_temp)) { *gapi->hud_temp = !*gapi->hud_temp; gapi->save(); }
    if (m_toggle("Battery %", *gapi->hud_batt)) { *gapi->hud_batt = !*gapi->hud_batt; gapi->save(); }
    if (m_float("Position X", gapi->hx, 0.0f, 0.9f, 0.005f, 3)) gapi->save();
    if (m_float("Position Y", gapi->hy, 0.0f, 0.95f, 0.005f, 3)) gapi->save();
    if (m_float("Size", gapi->hscale, 0.5f, 2.0f, 0.05f, 2)) gapi->save();
}
static void sub_graphics(void) {
    m_title("Graphics");
    if (!gapi_tried) {
        gapi_tried = 1;
#ifndef HOST_TEST
        void *h = dlopen("libfuel.so", 2);
        if (h) gapi = (struct GfxApi *)dlsym(h, "gfx_api");
#endif
    }
    if (!gapi || gapi->version < 1) { m_break("Not available"); return; }
    m_break("Visual preset");
    m_list("Preset", gapi->preset, gapi->preset_count(), gx_get, gx_set);
    if (m_float("Strength", gapi->strength, 0.0f, 2.0f, 0.05f, 2)) gapi->save();
    if (!gapi->preset_found()) m_break("~r~This preset is not in this game version");
    m_break("Distance (higher = lower FPS)");
    if (m_float("Detail distance (LOD)", gapi->lod, 0.5f, 5.0f, 0.25f, 2)) gapi->save();
    if (m_float("Shadow distance", gapi->shadow, 0.5f, 5.0f, 0.25f, 2)) gapi->save();
    m_sub("Performance HUD", sub_perfhud);
}


// ================================================================== STANCE (VStancer-like, in libfuel.so)
struct StanceApi {
    int version;
    int *enabled;
    float *vals;
    int (*has_vehicle)(void);
    int (*has_saved)(void);
    void (*save)(void);
    void (*remove)(void);
    void (*reset)(void);
    void (*save_settings)(void);
    const char *(*info)(void);
    void (*save_plate)(void);
    int (*has_saved_plate)(void);
    void (*remove_plate)(void);
    const char *(*plate)(void);
    const char *(*source)(void);
    int (*reload_vs)(void);
    int (*export_vs)(void);
    const char *(*export_path)(void);
    const char *(*config_dir)(void);
};
static struct StanceApi *sapi; static int sapi_tried;
static void sub_stance(void) {
    m_title("Stance");
    if (!sapi_tried) {
        sapi_tried = 1;
#ifndef HOST_TEST
        void *h = dlopen("libfuel.so", 2);
        if (h) sapi = (struct StanceApi *)dlsym(h, "stance_api");
#endif
    }
    if (!sapi || sapi->version < 1) { m_break("Not available"); return; }
    if (m_toggle("Stance enabled", *sapi->enabled)) { *sapi->enabled = !*sapi->enabled; sapi->save_settings(); }
    if (!sapi->has_vehicle()) { m_break("~c~Get in a vehicle first"); return; }
    float *v = sapi->vals;
    m_break("Front");
    m_float("Front camber (deg)", &v[0], -15.0f, 10.0f, 0.25f, 2);
    m_float("Front track width (m)", &v[1], -0.20f, 0.25f, 0.005f, 3);
    m_float("Front height (m)", &v[2], -0.15f, 0.08f, 0.005f, 3);
    m_break("Rear");
    m_float("Rear camber (deg)", &v[3], -15.0f, 10.0f, 0.25f, 2);
    m_float("Rear track width (m)", &v[4], -0.20f, 0.25f, 0.005f, 3);
    m_float("Rear height (m)", &v[5], -0.15f, 0.08f, 0.005f, 3);
    if (m_opt("Save for this model")) { sapi->save(); notify("Stance saved for this model"); }
    if (sapi->version >= 2 && sapi->plate()[0]) {
        char b[48]; snprintf(b, sizeof b, "Save for this plate [%s]", sapi->plate());
        if (m_opt(b)) { sapi->save_plate(); notify("Stance saved for plate %s", sapi->plate()); }
    }
    if (m_opt("Reset (not saved)")) sapi->reset();
    if (sapi->version >= 2 && sapi->has_saved_plate() && m_opt("~r~Delete plate stance")) { sapi->remove_plate(); notify("Stance pe numar sters"); }
    if (sapi->has_saved() && m_opt("~r~Delete model stance")) { sapi->remove(); notify("Stance sters"); }
    if (sapi->version >= 2) {
        m_break("VStancer");
        if (m_opt("Reload VStancer configs")) notify("VStancer: %d configs loaded", sapi->reload_vs());
        if (m_opt("Export as VStancer .ini")) {
            if (sapi->export_vs()) notify("Exported: %s", sapi->export_path());
            else notify("~r~Export failed");
        }
        if (sapi->version >= 3) {
            m_break("~c~Put VStancer .ini files in:");
            m_break(sapi->config_dir());
        }
        char b[96]; snprintf(b, sizeof b, "Source: %s", sapi->source());
        m_break(b);
    } else m_break(sapi->has_saved() ? "Saved: yes (applies automatically)" : "Saved: no");
    m_break(sapi->info());
}

// ================================================================== MOD MANAGER (new build, no old trainer)
//  files/mods_state.txt   "off <pack>"  -> DLC pack skipped at boot (read by libfuel.so hooks)
//                         "mod <name>"  -> replacement mod installed
//  files/mods/<name>/...  replacement mod; mirrors paths relative to the game folder
//  files/mods_backup/orig/<relpath>   untouched original of every replaced file
//  files/mods_backup/<name>.list      "B <relpath>" (original backed up) / "N <relpath>" (new file)
#define MM_FILES mm_dir()
static char mm_game[300];
static char mm_pbuf[400];
static void mm_init_paths(void) {
    if (mm_game[0]) return;
    char c[300];
    char u[320];
    if (getcwd(c, sizeof c) && c[1] && snprintf(u, sizeof u, "%s/update", c) > 0 && mmp_access(u, 0) == 0) snprintf(mm_game, sizeof mm_game, "%s", c);
    else snprintf(mm_game, sizeof mm_game, "%s/game", MMP_OLD);
    LOGI("mods: game folder %s", mm_game);
}
// ---- state file
#define MM_MAX 96
static char mm_off[MM_MAX][48]; static int mm_off_n;
static char mm_on[MM_MAX][48]; static int mm_on_n;
static int mm_state_loaded;
static int mm_in(char l[][48], int n, const char *s) { for (int i = 0; i < n; i++) if (!strcasecmp(l[i], s)) return i; return -1; }
static void mm_load_state(void) {
    mm_state_loaded = 1; mm_off_n = mm_on_n = 0;
    FILE *f = fopen(mm_path(mm_pbuf, sizeof mm_pbuf, "mods_state.txt"), "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        char *p = line; int n = 0;
        while (p[n] && p[n] != '\n' && p[n] != '\r') n++;
        p[n] = 0;
        if (n > 4 && !strncmp(p, "off ", 4) && mm_off_n < MM_MAX) snprintf(mm_off[mm_off_n++], 48, "%s", p + 4);
        else if (n > 4 && !strncmp(p, "mod ", 4) && mm_on_n < MM_MAX) snprintf(mm_on[mm_on_n++], 48, "%s", p + 4);
    }
    fclose(f);
}
static void mm_save_state(void) {
    FILE *f = fopen(mm_path(mm_pbuf, sizeof mm_pbuf, "mods_state.txt"), "w");
    if (!f) { notify("Cannot write mods_state.txt"); return; }
    fputs("# off <dlcpack> = pack disabled | mod <folder> = replacement mod installed\n", f);
    for (int i = 0; i < mm_off_n; i++) fprintf(f, "off %s\n", mm_off[i]);
    for (int i = 0; i < mm_on_n; i++) fprintf(f, "mod %s\n", mm_on[i]);
    fclose(f);
}
static void mm_list_del(char l[][48], int *n, int i) { for (int k = i; k < *n - 1; k++) memcpy(l[k], l[k + 1], 48); (*n)--; }

// ---- DLC packs
static char packs[MM_MAX][48]; static unsigned char packs_dir[MM_MAX]; static int packs_n = -1;
static int (*mp_count)(void); static const char *(*mp_name)(int); static int (*mp_flags)(int); static int mp_tried;
static void mm_pack_bridge(void) {
    if (mp_tried) return;
    mp_tried = 1;
#ifndef HOST_TEST
    void *h = dlopen("libfuel.so", 2);
    if (h) { mp_count = dlsym(h, "mods_pack_count"); mp_name = dlsym(h, "mods_pack_name"); mp_flags = dlsym(h, "mods_pack_flags"); }
#endif
}
static int mm_pack_flags(const char *n) {   // 1 loaded, 2 auto-added, 4 skipped; -1 unknown
    if (!mp_count || !mp_name || !mp_flags) return -1;
    int c = mp_count();
    for (int i = 0; i < c; i++) if (!strcasecmp(mp_name(i), n)) return mp_flags(i);
    return 0;
}
static int is_vanilla_pack(const char *n) {
    return !strncasecmp(n, "mp", 2) || !strncasecmp(n, "patchday", 8) || !strncasecmp(n, "spupgrade", 9) ||
           !strncasecmp(n, "patch", 5) || !strcasecmp(n, "spgunrunning") || !strcasecmp(n, "spgunrunningupgrade");
}
static void scan_packs(void) {
    mm_init_paths();
    packs_n = 0;
    const char *sub[] = { "update/android/dlcpacks", "update/x64/dlcpacks", 0 };
    for (int k = 0; sub[k]; k++) {
        char dir[400]; snprintf(dir, sizeof dir, "%s/%s", mm_game, sub[k]);
        DIR *d = opendir(dir);
        if (!d) continue;
        struct dirent *e;
        while ((e = readdir(d)) && packs_n < MM_MAX) {
            if (e->d_name[0] == '.' || mm_in(packs, packs_n, e->d_name) >= 0) continue;
            packs_dir[packs_n] = (unsigned char)k;
            snprintf(packs[packs_n++], 48, "%s", e->d_name);
        }
        closedir(d);
    }
}
static int pk_changed;
static void pack_row(int i) {
    const char *n = packs[i];
    int off = mm_in(mm_off, mm_off_n, n) >= 0;
    int fl = mm_pack_flags(n);
    char b[96];
    const char *st = fl < 0 ? "" : (fl & 4) ? " ~c~(off)" : (fl & 2) ? " ~g~(auto)" : (fl & 1) ? " ~g~(loaded)" : " ~o~(not loaded)";
    snprintf(b, sizeof b, "%s%s", n, st);
    if (m_toggle(b, !off)) {
        int j = mm_in(mm_off, mm_off_n, n);
        if (j >= 0) mm_list_del(mm_off, &mm_off_n, j);
        else if (mm_off_n < MM_MAX) snprintf(mm_off[mm_off_n++], 48, "%s", n);
        mm_save_state(); pk_changed = 1;
        notify("%s %s - restart the game", n, j >= 0 ? "ON" : "OFF");
    }
}
static void sub_packs_game(void) {
    m_title("Game DLC packs");
    m_break("~o~Turning these off can break");
    m_break("~o~saves / missions. Careful!");
    for (int i = 0; i < packs_n; i++) if (is_vanilla_pack(packs[i])) pack_row(i);
}
static void sub_packs(void) {
    m_title("Add-on packs (DLC)");
    if (!mm_state_loaded) mm_load_state();
    mm_pack_bridge();
    if (packs_n < 0) scan_packs();
    if (m_opt("Rescan")) { scan_packs(); mm_load_state(); }
    if (!mp_count) m_break("~o~DLC manager not active");
    if (pk_changed) m_break("~y~Restart the game to apply");
    if (packs_n <= 0) { m_break("No dlcpacks folder found"); return; }
    int u = 0;
    for (int i = 0; i < packs_n; i++) if (!is_vanilla_pack(packs[i])) { pack_row(i); u++; }
    if (!u) m_break("No add-on packs found");
    m_sub("Game DLC packs (advanced)", sub_packs_game);
    if (m_opt("Enable all packs")) { mm_off_n = 0; mm_save_state(); pk_changed = 1; notify("All packs ON - restart the game"); }
    if (m_opt("Disable all add-on packs")) {
        for (int i = 0; i < packs_n; i++)
            if (!is_vanilla_pack(packs[i]) && mm_in(mm_off, mm_off_n, packs[i]) < 0 && mm_off_n < MM_MAX) snprintf(mm_off[mm_off_n++], 48, "%s", packs[i]);
        mm_save_state(); pk_changed = 1; notify("Add-ons OFF - restart the game");
    }
}

// ---- replacement mods (background worker)
static char mm_mods[MM_MAX][48]; static int mm_mods_n = -1;
static void scan_file_mods(void) {
    mm_mods_n = 0;
    DIR *d = opendir(mm_path(mm_pbuf, sizeof mm_pbuf, "mods"));
    if (!d) { mkdir(mm_path(mm_pbuf, sizeof mm_pbuf, "mods"), 0777); return; }
    struct dirent *e;
    while ((e = readdir(d)) && mm_mods_n < MM_MAX) {
        if (e->d_name[0] == '.' || e->d_type != 4) continue;
        snprintf(mm_mods[mm_mods_n++], 48, "%s", e->d_name);
    }
    closedir(d);
}
static volatile int mmj_busy, mmj_done, mmj_err, mmj_files;   // done: 0 none, 1 ok, 2 errors
static int mmj_kind; static char mmj_name[48];               // kind: 1 install, 2 uninstall, 3 restore all
static char mmj_cur[160];
static unsigned char mm_buf[1 << 20];
static int mm_exists(const char *p) { FILE *f = fopen(p, "rb"); if (!f) return 0; fclose(f); return 1; }
static void mm_mkdirs(const char *path) {   // mkdir -p of the parent folders of path
    char t[600]; snprintf(t, sizeof t, "%s", path);
    for (char *p = t + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(t, 0777); *p = '/'; }
}
static int mm_copy(const char *src, const char *dst) {   // atomic: dst.tmp then rename
    char tmp[620]; snprintf(tmp, sizeof tmp, "%s.mmtmp", dst);
    FILE *in = fopen(src, "rb");
    if (!in) return 0;
    mm_mkdirs(dst);
    FILE *out = fopen(tmp, "wb");
    if (!out) { fclose(in); return 0; }
    int ok = 1; size_t n;
    while ((n = fread(mm_buf, 1, sizeof mm_buf, in)) > 0) if (fwrite(mm_buf, 1, n, out) != n) { ok = 0; break; }
    fclose(in);
    if (fclose(out) != 0) ok = 0;
    if (!ok || rename(tmp, dst) != 0) { remove(tmp); return 0; }
    return 1;
}
// does another installed mod (not `except`) contain relpath? -> copies its file into out
static int mm_other_owner(const char *rel, const char *except, char *out, int outn) {
    for (int i = 0; i < mm_on_n; i++) {
        if (!strcasecmp(mm_on[i], except)) continue;
        snprintf(out, outn, "%s/mods/%s/%s", MM_FILES, mm_on[i], rel);
        if (mm_exists(out)) return 1;
    }
    return 0;
}
static FILE *mmj_list;
static void mm_install_walk(const char *root, const char *rel) {
    char dir[600]; snprintf(dir, sizeof dir, "%s%s%s", root, rel[0] ? "/" : "", rel);
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char r[400]; snprintf(r, sizeof r, "%s%s%s", rel, rel[0] ? "/" : "", e->d_name);
        if (e->d_type == 4) { mm_install_walk(root, r); continue; }
        if (!rel[0] && (!strcasecmp(e->d_name, "readme.txt") || !strcasecmp(e->d_name, "mod.txt"))) continue;
        char src[700], dst[700], bak[700];
        snprintf(src, sizeof src, "%s/%s", root, r);
        snprintf(dst, sizeof dst, "%s/%s", mm_game, r);
        snprintf(bak, sizeof bak, "%s/mods_backup/orig/%s", MM_FILES, r);
        snprintf(mmj_cur, sizeof mmj_cur, "%s", r);
        int had = mm_exists(dst), backed = mm_exists(bak);
        if (had && !backed) {
            // only back up a real original: if another mod already replaced it, the backup exists already
            if (!mm_copy(dst, bak)) { mmj_err++; LOGI("mods: backup failed %s", r); continue; }
            backed = 1;
        }
        if (!mm_copy(src, dst)) { mmj_err++; LOGI("mods: copy failed %s", r); continue; }
        fprintf(mmj_list, "%c %s\n", backed ? 'B' : 'N', r);
        mmj_files++;
    }
    closedir(d);
}
static void mm_uninstall(const char *name) {
    char lp[400]; snprintf(lp, sizeof lp, "%s/mods_backup/%s.list", MM_FILES, name);
    FILE *f = fopen(lp, "r");
    if (!f) return;
    char line[500];
    while (fgets(line, sizeof line, f)) {
        int n = 0; while (line[n] && line[n] != '\n' && line[n] != '\r') n++;
        line[n] = 0;
        if (n < 3) continue;
        const char *r = line + 2;
        char dst[700], bak[700], other[700];
        snprintf(dst, sizeof dst, "%s/%s", mm_game, r);
        snprintf(bak, sizeof bak, "%s/mods_backup/orig/%s", MM_FILES, r);
        snprintf(mmj_cur, sizeof mmj_cur, "%s", r);
        if (mm_other_owner(r, name, other, sizeof other)) { if (!mm_copy(other, dst)) mmj_err++; }
        else if (mm_exists(bak)) { if (mm_copy(bak, dst)) remove(bak); else mmj_err++; }
        else if (line[0] == 'N') remove(dst);
        mmj_files++;
    }
    fclose(f);
    remove(lp);
}
static void mm_restore_walk(const char *rel) {   // put back every original still in the backup folder
    char dir[600]; snprintf(dir, sizeof dir, "%s/mods_backup/orig%s%s", MM_FILES, rel[0] ? "/" : "", rel);
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char r[400]; snprintf(r, sizeof r, "%s%s%s", rel, rel[0] ? "/" : "", e->d_name);
        if (e->d_type == 4) { mm_restore_walk(r); continue; }
        char bak[700], dst[700];
        snprintf(bak, sizeof bak, "%s/mods_backup/orig/%s", MM_FILES, r);
        snprintf(dst, sizeof dst, "%s/%s", mm_game, r);
        snprintf(mmj_cur, sizeof mmj_cur, "%s", r);
        if (mm_copy(bak, dst)) remove(bak); else mmj_err++;
        mmj_files++;
    }
    closedir(d);
}
static void *mm_worker(void *arg) {
    (void)arg;
    mmj_err = 0; mmj_files = 0;
    mkdir(mm_path(mm_pbuf, sizeof mm_pbuf, "mods_backup"), 0777);
    if (mmj_kind == 1) {
        char lp[400]; snprintf(lp, sizeof lp, "%s/mods_backup/%s.list", MM_FILES, mmj_name);
        mm_uninstall(mmj_name);            // re-install cleanly if it was already installed
        mmj_files = 0;
        mmj_list = fopen(lp, "w");
        if (mmj_list) {
            char root[400]; snprintf(root, sizeof root, "%s/mods/%s", MM_FILES, mmj_name);
            mm_install_walk(root, "");
            fclose(mmj_list);
        } else mmj_err++;
        if (mm_in(mm_on, mm_on_n, mmj_name) < 0 && mm_on_n < MM_MAX) snprintf(mm_on[mm_on_n++], 48, "%s", mmj_name);
    } else if (mmj_kind == 2) {
        int i = mm_in(mm_on, mm_on_n, mmj_name);
        if (i >= 0) mm_list_del(mm_on, &mm_on_n, i);   // remove first so it is not its own "other owner"
        mm_uninstall(mmj_name);
    } else if (mmj_kind == 3) {
        // uninstall every mod (removes added files), then any leftover originals
        while (mm_on_n > 0) { char n[48]; memcpy(n, mm_on[mm_on_n - 1], 48); mm_on_n--; mm_uninstall(n); }
        DIR *d = opendir(mm_path(mm_pbuf, sizeof mm_pbuf, "mods_backup"));
        if (d) {
            struct dirent *e; char lists[MM_MAX][48]; int ln = 0;
            while ((e = readdir(d)) && ln < MM_MAX) {
                int l = (int)strlen(e->d_name);
                if (l > 5 && l < 48 && !strcmp(e->d_name + l - 5, ".list")) { snprintf(lists[ln], 48, "%s", e->d_name); lists[ln++][l - 5] = 0; }
            }
            closedir(d);
            for (int i = 0; i < ln; i++) mm_uninstall(lists[i]);
        }
        mm_restore_walk("");
    }
    mm_save_state();
    LOGI("mods: job %d '%s' done, %d files, %d errors", mmj_kind, mmj_name, mmj_files, mmj_err);
    mmj_done = mmj_err ? 2 : 1;
    mmj_busy = 0;
    return 0;
}
static void mm_start(int kind, const char *name) {
    if (mmj_busy) { notify("Asteapta, alta operatie ruleaza"); return; }
    mm_init_paths();
    if (!mm_state_loaded) mm_load_state();
    mmj_kind = kind; snprintf(mmj_name, sizeof mmj_name, "%s", name ? name : "");
    mmj_busy = 1; mmj_done = 0; mmj_cur[0] = 0;
#ifdef HOST_TEST
    pthread_t t;
#else
    u64 t;
#endif
    if (pthread_create(&t, 0, mm_worker, 0) != 0) { mm_worker(0); return; }
    pthread_detach(t);
}
static void mm_status_rows(void) {
    char b[200];
    if (mmj_busy) { snprintf(b, sizeof b, "~y~Working... %d files", mmj_files); m_break(b); if (mmj_cur[0]) m_break(mmj_cur); }
    else if (mmj_done == 1) m_break("~g~Done - restart the game");
    else if (mmj_done == 2) { snprintf(b, sizeof b, "~o~Done, %d errors - see log", mmj_err); m_break(b); }
}
static int mmj_notified;
static void sub_file_mods(void) {
    m_title("Replacement mods");
    if (!mm_state_loaded) mm_load_state();
    if (mm_mods_n < 0) scan_file_mods();
    if (m_opt("Rescan")) { scan_file_mods(); mm_load_state(); }
    mm_status_rows();
    if (mmj_done && !mmj_notified) { mmj_notified = 1; notify(mmj_done == 1 ? "Done. Restart the game." : "Finished with errors. Restart the game."); }
    if (!mm_mods_n) { m_break("No mods in files/mods/"); m_break("Put each mod in its own folder"); m_break("mirroring the game folder"); return; }
    for (int i = 0; i < mm_mods_n; i++) {
        int on = mm_in(mm_on, mm_on_n, mm_mods[i]) >= 0;
        if (m_toggle(mm_mods[i], on) && !mmj_busy) { mmj_notified = 0; mm_start(on ? 2 : 1, mm_mods[i]); notify("%s: %s...", mm_mods[i], on ? "dezinstalare" : "instalare"); }
    }
}
static int restore_confirm;
static void sub_mods_restore(void) {
    m_title("Restore originals");
    m_break("Uninstalls all replacement mods,");
    m_break("puts back every original file");
    m_break("and turns all DLC packs on.");
    mm_status_rows();
    if (m_opt(restore_confirm ? "~r~Press again to confirm" : "~r~Restore original files")) {
        if (!restore_confirm) restore_confirm = 1;
        else {
            restore_confirm = 0; mmj_notified = 0;
            if (!mm_state_loaded) mm_load_state();
            mm_off_n = 0;    // all packs back on
            mm_start(3, "all");
            notify("Restore started...");
        }
    }
    if (mmj_done && !mmj_notified) { mmj_notified = 1; notify(mmj_done == 1 ? "Originals restored. Restart the game." : "Restore finished with errors. Restart the game."); }
}

// ================================================================== MODS (from the old trainer)
static int mods_seen_gen = -1, mods_req_frame;
static int mods_last_status = -1;
static void sub_tr_restore(void) {
    m_title("Restore Originals");
    m_break("Removes installed mods");
    m_break("and restores original files.");
    if (m_opt("~r~Confirm restore")) {
        if (t_restore_req) { if (t_restore_status) *t_restore_status = 0; *t_restore_req = 1; mods_last_status = 0; notify("Restore started..."); }
        else notify("Trainer is not loaded");
    }
    if (t_restore_status && mods_last_status == 0) {
        int s = *t_restore_status;
        if (s == 1) { notify("Originals restored. Restart the game."); mods_last_status = 1; }
        else if (s == 2) { notify("Restore finished with errors. Restart the game."); mods_last_status = 2; }
        else if (s == 3) { notify("Nothing to restore."); mods_last_status = 3; }
    }
    if (mods_last_status == 0) m_break("~y~Working...");
    else if (mods_last_status == 1) m_break("~g~Done - restart the game");
    else if (mods_last_status == 2) m_break("~o~Done with errors - restart");
    else if (mods_last_status == 3) m_break("Nothing to restore");
}
static void sub_mods(void) {
    m_title("Mods");
    bridge_init();
    if (!br_ok) {
        char b[48]; snprintf(b, sizeof b, "Add-on vehicles (%d)", addons_n + repl_n);
        build_vdb(); arch_scan_start();
        m_sub(b, sub_addons);
        m_sub("Add-on packs (DLC) on/off", sub_packs);
        m_sub("Replacement mods on/off", sub_file_mods);
        m_sub("~r~Restore original files", sub_mods_restore);
        m_break("New packs: copy to dlcpacks");
        m_break("and restart (auto-loaded).");
        return;
    }
    int fr = N0(N_GET_FRAME_COUNT);
    if (mods_seen_gen < 0 && t_mods_refresh && fr - mods_req_frame > 120) { *t_mods_refresh = 1; mods_req_frame = fr; mods_seen_gen = 0; }
    if (m_opt("Refresh list") && t_mods_refresh) { *t_mods_refresh = 1; mods_req_frame = fr; }
    m_sub("Restore originals", sub_tr_restore);
    if (*t_mods_busy) { m_break("~y~Loading..."); return; }
    int n = *t_mods_count; if (n > 16) n = 16; if (n < 0) n = 0;
    if (!n) { m_break("No mods installed"); return; }
    m_break("Installed mods");
    for (int i = 0; i < n; i++) {
        const char *name = t_mods_names + i * 64, *model = t_mods_model + i * 48;
        int ty = t_mods_type[i];
        int av = t_mods_avail ? t_mods_avail[i] : -1;
        char b[120];
        snprintf(b, sizeof b, "%s%s %s", av == 0 ? "~c~" : "", ty == 1 ? "[Car]" : ty == 2 ? "[Ped]" : "[File]", name[0] ? name : model);
        if (m_opt(b)) {
            if (ty == 1 && model[0] && t_spawn_req) { *t_spawn_req = joaat(model); notify("Spawn: %s", model); }
            else if (ty == 2 && model[0] && t_skin_req) { *t_skin_req = joaat(model); notify("Skin: %s", model); }
            else notify("%s: file replaced (active after restart)", name);
        }
    }
}

// ================================================================== PLAYER
static int o_god, o_neverwanted, o_noragdoll, o_superjump, o_fastrun, o_fastswim, o_invis, o_ignored, o_unlimstam, o_explmelee;
static int o_noclip_dummy;
static float o_moverate = 1.0f;
static int wanted_lvl;
static void set_skin(u32 h);
static u32 skin_pending; static int skin_t0;
static void skin_tick(int now) {
    if (!skin_pending) return;
    if (!model_ready(skin_pending)) { load_model(skin_pending); if (now - skin_t0 > 8000) { notify("Model did not load"); skin_pending = 0; } return; }
    pi(0, PID()); pi(1, (int)skin_pending); callN(N_SET_PLAYER_MODEL, 2);
    N1(N_SET_PED_DEFAULT_COMPONENT_VARIATION, player_ped());
    N1(N_SET_MODEL_AS_NO_LONGER_NEEDED, (int)skin_pending);
    skin_pending = 0;
}
static void set_skin(u32 h) {
    if (!N1(N_IS_MODEL_IN_CDIMAGE, (int)h) || !N1(N_IS_MODEL_A_PED, (int)h)) { notify("Model invalid"); return; }
    skin_pending = h; skin_t0 = N0(N_GET_GAME_TIMER); load_model(h);
}
static int pedcat_i;
static void sub_pedlist(void) {
    const Cat *c = &k_pedcats[pedcat_i];
    m_title(c->name);
    for (int i = 0; i < c->n; i++) {
        const PedEnt *p = &k_peds[c->start + i];
        if (m_opt(p->caption[0] ? p->caption : p->model)) set_skin(joaat(p->model));
    }
}
static void kb_skin(const char *s) { if (s && *s) set_skin(joaat(s)); }
static void sub_models(void) {
    m_title("Model Changer");
    if (m_opt("Input model name")) kb_start("Model", "", 64, kb_skin);
    for (int i = 0; i < N_PEDCATS; i++) {
        if (m_sub(k_pedcats[i].name, sub_pedlist)) pedcat_i = i;
    }
}
// wardrobe
static const char *const k_comp_names[12] = {"Head", "Beard/Mask", "Hair", "Torso", "Legs", "Hands/Back", "Shoes", "Accessories", "Undershirt", "Body Armour", "Decals", "Tops"};
static const char *const k_prop_names[5] = {"Hats", "Glasses", "Ears", "", ""};
static void sub_wardrobe(void) {
    m_title("Wardrobe");
    int ped = player_ped();
    if (m_opt("Default outfit")) N1(N_SET_PED_DEFAULT_COMPONENT_VARIATION, ped);
    if (m_opt("Random outfit")) N2(N_SET_PED_RANDOM_COMPONENT_VARIATION, ped, 0);
    m_break("Components");
    for (int c = 0; c < 12; c++) {
        int nd = N2(N_GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS, ped, c);
        if (nd <= 0) continue;
        int d = N2(N_GET_PED_DRAWABLE_VARIATION, ped, c), t = N2(N_GET_PED_TEXTURE_VARIATION, ped, c);
        char b[48];
        snprintf(b, sizeof b, "%s", k_comp_names[c]);
        int dv = d;
        if (m_int(b, &dv, 0, nd - 1, 1)) { pi(0, ped); pi(1, c); pi(2, dv); pi(3, 0); pi(4, 0); callN(N_SET_PED_COMPONENT_VARIATION, 5); }
        int nt = N3(N_GET_NUMBER_OF_PED_TEXTURE_VARIATIONS, ped, c, d);
        if (nt > 1) {
            snprintf(b, sizeof b, "   %s texture", k_comp_names[c]);
            int tv = t;
            if (m_int(b, &tv, 0, nt - 1, 1)) { pi(0, ped); pi(1, c); pi(2, d); pi(3, tv); pi(4, 0); callN(N_SET_PED_COMPONENT_VARIATION, 5); }
        }
    }
    m_break("Props");
    for (int c = 0; c < 3; c++) {
        int nd = N2(N_GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS, ped, c);
        if (nd <= 0) continue;
        int d = N3(N_GET_PED_PROP_INDEX, ped, c, 0);
        int dv = d;
        if (m_int(k_prop_names[c], &dv, -1, nd - 1, 1)) {
            if (dv < 0) { pi(0, ped); pi(1, c); pi(2, 0); callN(N_CLEAR_PED_PROP, 3); }
            else { pi(0, ped); pi(1, c); pi(2, dv); pi(3, 0); pi(4, 1); callN(N_SET_PED_PROP_INDEX, 5); }
        }
    }
}
static void money_add(int amount) {
    int model = 0; pi(0, player_ped()); callN(N_GET_ENTITY_MODEL, 1); model = ri();
    const char *stat = (u32)model == joaat("player_one") ? "SP1_TOTAL_CASH" : (u32)model == joaat("player_two") ? "SP2_TOTAL_CASH" : "SP0_TOTAL_CASH";
    u32 h = joaat(stat);
    u64 cur = 0; pi(0, (int)h); pp(1, &cur); pi(2, -1); callN(N_STAT_GET_INT, 3);
    long long v = (long long)(int)(u32)cur + amount;
    if (v > 2147483647LL) v = 2147483647LL; if (v < 0) v = 0;
    pi(0, (int)h); pi(1, (int)v); pi(2, 1); callN(N_STAT_SET_INT, 3);
    notify("Bani: $%lld", v);
}
static int money_step = 1000000;
static void sub_player(void) {
    m_title("Player Options");
    int ped = player_ped(), pid = PID();
    m_sub("Model Changer", sub_models);
    m_sub("Wardrobe", sub_wardrobe);
    if (m_opt("Heal & Armour")) {
        pi(0, ped); pi(1, N1(N_GET_ENTITY_MAX_HEALTH, ped)); pi(2, 0); callN(N_SET_ENTITY_HEALTH, 3);
        N2(N_SET_PED_ARMOUR, ped, N1(N_GET_PLAYER_MAX_ARMOUR, pid));
        N1(N_CLEAR_PED_BLOOD_DAMAGE, ped);
    }
    if (m_toggle("Invincibility", o_god)) { o_god = !o_god; if (!o_god) N2(N_SET_PLAYER_INVINCIBLE, pid, 0); }
    if (m_toggle("Never Wanted", o_neverwanted)) { o_neverwanted = !o_neverwanted; if (!o_neverwanted) N1(N_SET_MAX_WANTED_LEVEL, 5); }
    wanted_lvl = N1(N_GET_PLAYER_WANTED_LEVEL, pid);
    if (m_int("Wanted Level", &wanted_lvl, 0, 5, 1)) {
        if (!wanted_lvl) N1(N_CLEAR_PLAYER_WANTED_LEVEL, pid);
        else { N3(N_SET_PLAYER_WANTED_LEVEL, pid, wanted_lvl, 0); N2(N_SET_PLAYER_WANTED_LEVEL_NOW, pid, 0); }
    }
    if (m_toggle("Ignored by Everyone", o_ignored)) { o_ignored = !o_ignored; N2(N_SET_EVERYONE_IGNORE_PLAYER, pid, o_ignored); N2(N_SET_POLICE_IGNORE_PLAYER, pid, o_ignored); }
    if (m_toggle("No Ragdoll", o_noragdoll)) { o_noragdoll = !o_noragdoll; N2(N_SET_PED_CAN_RAGDOLL, ped, !o_noragdoll); }
    if (m_toggle("Super Jump", o_superjump)) o_superjump = !o_superjump;
    if (m_toggle("Fast Run", o_fastrun)) { o_fastrun = !o_fastrun; pi(0, pid); pf(1, o_fastrun ? 1.49f : 1.0f); callN(N_SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER, 2); }
    if (m_toggle("Fast Swim", o_fastswim)) { o_fastswim = !o_fastswim; pi(0, pid); pf(1, o_fastswim ? 1.49f : 1.0f); callN(N_SET_SWIM_MULTIPLIER_FOR_PLAYER, 2); }
    if (m_toggle("Unlimited Stamina", o_unlimstam)) o_unlimstam = !o_unlimstam;
    if (m_toggle("Explosive Melee", o_explmelee)) o_explmelee = !o_explmelee;
    if (m_toggle("Invisibility", o_invis)) { o_invis = !o_invis; N3(N_SET_ENTITY_VISIBLE, ped, !o_invis, 0); }
    m_float("Movement Speed", &o_moverate, 1.0f, 3.0f, 0.1f, 1);
    if (m_int("Money step", &money_step, 100000, 10000000, 100000)) {}
    if (m_opt("Add money")) money_add(money_step);
    if (m_opt("Remove money")) money_add(-money_step);
    if (m_opt("Clean Player")) { N1(N_CLEAR_PED_BLOOD_DAMAGE, ped); }
    if (m_opt("Suicide")) { pi(0, ped); pi(1, 0); pi(2, 0); callN(N_SET_ENTITY_HEALTH, 3); }
    (void)o_noclip_dummy;
}
static void player_tick(int now) {
    (void)now;
    int ped = player_ped(), pid = PID();
    if (o_god) { N2(N_SET_PLAYER_INVINCIBLE, pid, 1); }
    if (o_neverwanted) { N1(N_CLEAR_PLAYER_WANTED_LEVEL, pid); N1(N_SET_MAX_WANTED_LEVEL, 0); }
    if (o_superjump) N1(N_SET_SUPER_JUMP_THIS_FRAME, pid);
    if (o_explmelee) N1(N_SET_EXPLOSIVE_MELEE_THIS_FRAME, pid);
    if (o_unlimstam) N1(N_RESET_PLAYER_STAMINA, pid);
    if (o_noragdoll) N2(N_SET_PED_CAN_RAGDOLL, ped, 0);
    if (o_invis) N3(N_SET_ENTITY_VISIBLE, ped, 0, 0);
    if (o_moverate > 1.01f) N1i1f(N_SET_PED_MOVE_RATE_OVERRIDE, ped, o_moverate);
    skin_tick(now);
}

// ================================================================== WEAPONS
static int o_infammo, o_explammo, o_fireammo, o_rapidrefill, o_onehit;
static float o_dmg = 1.0f;
static void give_weapon(const char *name) {
    u32 h = joaat(name);
    pi(0, player_ped()); pi(1, (int)h); pi(2, 9999); pi(3, 0); pi(4, 1); callN(N_GIVE_WEAPON_TO_PED, 5);
}
static int weapcat_i;
static void sub_weaplist(void) {
    const Cat *c = &k_weapcats[weapcat_i];
    m_title(c->name);
    int ped = player_ped();
    for (int i = 0; i < c->n; i++) {
        const PedEnt *w = &k_weapons[c->start + i];
        int has = N3(N_HAS_PED_GOT_WEAPON, ped, (int)joaat(w->model), 0);
        if (m_tick(w->caption, has)) {
            if (has) { N2(N_REMOVE_WEAPON_FROM_PED, ped, (int)joaat(w->model)); }
            else give_weapon(w->model);
        }
    }
}
static int tint_i;
static void sub_weapons(void) {
    m_title("Weapon Options");
    int ped = player_ped();
    if (m_opt("Give all weapons")) { for (int i = 0; i < N_WEAPONS; i++) give_weapon(k_weapons[i].model); notify("Toate armele primite"); }
    if (m_opt("Remove all weapons")) N2(N_REMOVE_ALL_PED_WEAPONS, ped, 1);
    if (m_opt("Max ammo (current)")) {
        u64 w = 0; pi(0, ped); pp(1, &w); pi(2, 1); callN(N_GET_CURRENT_PED_WEAPON, 3);
        u64 mx = 0; pi(0, ped); pi(1, (int)(u32)w); pp(2, &mx); callN(N_GET_MAX_AMMO, 3);
        pi(0, ped); pi(1, (int)(u32)w); pi(2, (int)(u32)mx ? (int)(u32)mx : 9999); pi(3, 0); callN(N_SET_PED_AMMO, 4);
    }
    for (int i = 0; i < N_WEAPCATS; i++) if (m_sub(k_weapcats[i].name, sub_weaplist)) weapcat_i = i;
    m_break("Ammo");
    if (m_toggle("Infinite Ammo", o_infammo)) { o_infammo = !o_infammo; N2(N_SET_PED_INFINITE_AMMO_CLIP, ped, o_infammo); }
    if (m_toggle("Explosive Ammo", o_explammo)) o_explammo = !o_explammo;
    if (m_toggle("Fire Ammo", o_fireammo)) o_fireammo = !o_fireammo;
    if (m_toggle("One Hit Kill", o_onehit)) { o_onehit = !o_onehit; if (!o_onehit) { pi(0, PID()); pf(1, 1.0f); callN(N_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 2); } }
    if (m_float("Damage multiplier", &o_dmg, 1.0f, 20.0f, 0.5f, 1)) {
        pi(0, PID()); pf(1, o_dmg); callN(N_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 2);
        pi(0, PID()); pf(1, o_dmg); pi(2, 1); callN(N_SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER, 3);
    }
    static const char *const tints[] = {"Normal", "Green", "Gold", "Pink", "Army", "LSPD", "Orange", "Platinum"};
    char b[32]; snprintf(b, sizeof b, "%s", tints[tint_i]);
    int t = tint_i;
    if (m_int("Weapon tint", &t, 0, 7, 1)) {
        tint_i = t;
        u64 w = 0; pi(0, ped); pp(1, &w); pi(2, 1); callN(N_GET_CURRENT_PED_WEAPON, 3);
        N3(N_SET_PED_WEAPON_TINT_INDEX, ped, (int)(u32)w, t);
        notify("Tint: %s", tints[t]);
    }
}
static void weapons_tick(void) {
    int pid = PID(), ped = player_ped();
    if (o_infammo) N2(N_SET_PED_INFINITE_AMMO_CLIP, ped, 1);
    if (o_explammo) N1(N_SET_EXPLOSIVE_AMMO_THIS_FRAME, pid);
    if (o_fireammo) N1(N_SET_FIRE_AMMO_THIS_FRAME, pid);
    if (o_onehit) { pi(0, pid); pf(1, 999.0f); callN(N_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 2); }
    (void)o_rapidrefill;
}

// ================================================================== TELEPORT
static int telecat_i;
static void ipls_apply(const TeleEnt *t) {
    for (int i = 0; i < t->rn; i++) { pp(0, k_ipls[t->rs + i]); callN(N_REMOVE_IPL, 1); }
    for (int i = 0; i < t->ln; i++) { pp(0, k_ipls[t->ls + i]); callN(N_REQUEST_IPL, 1); }
}
static void sub_telelist(void) {
    const Cat *c = &k_telecats[telecat_i];
    m_title(c->name);
    for (int i = 0; i < c->n; i++) {
        const TeleEnt *t = &k_tele[c->start + i];
        if (m_opt(t->name)) { ipls_apply(t); teleport_to(t->x, t->y, t->z); }
    }
}
static void tp_waypoint(void) {
    int blip = N1(N_GET_FIRST_BLIP_INFO_ID, 8);
    if (!N1(N_DOES_BLIP_EXIST, blip)) { notify("No waypoint set"); return; }
    pi(0, blip); callN(N_GET_BLIP_INFO_ID_COORD, 1);
    V3 v = rv();
    tp_ground_start(v.x, v.y);
}
static void tp_forward(void) {
    int ped = player_ped();
    pi(0, ped); pf(1, 0); pf(2, 5.0f); pf(3, 0); callN(N_GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, 4);
    V3 v = rv(); teleport_to(v.x, v.y, v.z);
}
static void kb_coords(const char *s) {
    float c[3] = {0, 0, 0}; int n = 0; char *e = (char *)s;
    while (n < 3 && *e) { c[n++] = (float)strtod(e, &e); while (*e == ' ' || *e == ',') e++; }
    if (n >= 2) { if (n == 2) tp_ground_start(c[0], c[1]); else teleport_to(c[0], c[1], c[2]); }
}
static void kb_coords_start(void) { kb_start("Coords", "", 64, kb_coords); }
static void sub_teleport(void) {
    m_title("Teleport Options");
    if (m_opt("Teleport to Waypoint")) tp_waypoint();
    if (m_opt("Teleport Forward")) tp_forward();
    if (m_opt("Input coordinates (x y z)")) kb_coords_start();
    if (m_opt("Show my coordinates")) {
        pi(0, player_ped()); pi(1, 1); callN(N_GET_ENTITY_COORDS, 2); V3 v = rv();
        notify("X %.2f  Y %.2f  Z %.2f", v.x, v.y, v.z);
    }
    m_break("Locations");
    for (int i = 0; i < N_TELECATS; i++) if (m_sub(k_telecats[i].name, sub_telelist)) telecat_i = i;
}

// ================================================================== WORLD (weather / time)
static const char *const k_weathers[] = {"EXTRASUNNY", "CLEAR", "CLOUDS", "SMOG", "FOGGY", "OVERCAST", "RAIN", "THUNDER", "CLEARING", "NEUTRAL", "SNOW", "BLIZZARD", "SNOWLIGHT", "XMAS", "HALLOWEEN"};
static const char *const k_weather_cap[] = {"Extra Sunny", "Clear", "Clouds", "Smog", "Foggy", "Overcast", "Rain", "Thunder", "Clearing", "Neutral", "Snow", "Blizzard", "Light Snow", "Xmas", "Halloween"};
static int weather_cur = -1, o_freeze_weather, o_pauseclock, o_blackout, o_nopeds, o_nocars, o_slowmo;
static float o_wind = 0.0f, o_rain = -1.0f;
static int time_h, time_m;
static void set_weather(int i) {
    weather_cur = i;
    callN(N_CLEAR_OVERRIDE_WEATHER, 0); callN(N_CLEAR_WEATHER_TYPE_PERSIST, 0);
    pp(0, k_weathers[i]); callN(N_SET_WEATHER_TYPE_NOW_PERSIST, 1);
    pp(0, k_weathers[i]); callN(N_SET_WEATHER_TYPE_NOW, 1);
    if (o_freeze_weather) { pp(0, k_weathers[i]); callN(N_SET_OVERRIDE_WEATHER, 1); }
}
static void sub_weather(void) {
    m_title("Weather Options");
    if (m_toggle("Freeze weather", o_freeze_weather)) {
        o_freeze_weather = !o_freeze_weather;
        if (!o_freeze_weather) callN(N_CLEAR_OVERRIDE_WEATHER, 0);
        else if (weather_cur >= 0) { pp(0, k_weathers[weather_cur]); callN(N_SET_OVERRIDE_WEATHER, 1); }
    }
    if (m_float("Wind speed", &o_wind, 0.0f, 12.0f, 1.0f, 0)) { pf(0, o_wind); callN(N_SET_WIND_SPEED, 1); }
    if (m_float("Rain level (-1 auto)", &o_rain, -1.0f, 1.0f, 0.1f, 1)) { pf(0, o_rain); callN(N_SET_RAIN, 1); }
    m_break("Weather");
    for (int i = 0; i < (int)(sizeof k_weathers / sizeof k_weathers[0]); i++)
        if (m_tick(k_weather_cap[i], weather_cur == i)) set_weather(i);
}
static void sub_time(void) {
    m_title("Time Options");
    time_h = N0(N_GET_CLOCK_HOURS); time_m = N0(N_GET_CLOCK_MINUTES);
    if (m_int("Hour", &time_h, 0, 23, 1)) N3(N_SET_CLOCK_TIME, time_h, time_m, 0);
    if (m_int("Minute", &time_m, 0, 59, 5)) N3(N_SET_CLOCK_TIME, time_h, time_m, 0);
    if (m_toggle("Pause clock", o_pauseclock)) { o_pauseclock = !o_pauseclock; N1(N_PAUSE_CLOCK, o_pauseclock); }
    if (m_opt("Morning (07:00)")) N3(N_SET_CLOCK_TIME, 7, 0, 0);
    if (m_opt("Noon (12:00)")) N3(N_SET_CLOCK_TIME, 12, 0, 0);
    if (m_opt("Evening (19:00)")) N3(N_SET_CLOCK_TIME, 19, 0, 0);
    if (m_opt("Midnight (00:00)")) N3(N_SET_CLOCK_TIME, 0, 0, 0);
    if (m_toggle("Slow motion", o_slowmo)) { o_slowmo = !o_slowmo; pf(0, o_slowmo ? 0.3f : 1.0f); callN(N_SET_TIME_SCALE, 1); }
}
static void world_tick(void) {
    if (o_pauseclock) N1(N_PAUSE_CLOCK, 1);
    if (o_blackout) N1(N_SET_ARTIFICIAL_LIGHTS_STATE, 1);
    if (o_nopeds) { pf(0, 0); callN(N_SET_PED_DENSITY_MULTIPLIER_THIS_FRAME, 1); pf(0, 0); pf(1, 0); callN(N_SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME, 2); }
    if (o_nocars) {
        pf(0, 0); callN(N_SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, 1);
        pf(0, 0); callN(N_SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, 1);
        pf(0, 0); callN(N_SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, 1);
    }
}

// ================================================================== MISC
static int o_hidehud, o_mobileradio, o_gravity;
static void clear_area(int what) {
    pi(0, player_ped()); pi(1, 1); callN(N_GET_ENTITY_COORDS, 2); V3 v = rv();
    pf(0, v.x); pf(1, v.y); pf(2, v.z); pf(3, 150.0f);
    if (what == 0) { pi(4, 1); pi(5, 0); pi(6, 0); pi(7, 0); callN(N_CLEAR_AREA, 8); }
    else if (what == 1) { pi(4, 0); pi(5, 0); pi(6, 0); pi(7, 0); pi(8, 0); pi(9, 0); pi(10, 0); callN(N_CLEAR_AREA_OF_VEHICLES, 11); }
    else if (what == 2) { pi(4, 0); callN(N_CLEAR_AREA_OF_PEDS, 5); }
    else { pi(4, 0); callN(N_CLEAR_AREA_OF_COPS, 5); }
}
static void sub_misc(void) {
    m_title("Misc Options");
    if (m_toggle("Hide HUD & radar", o_hidehud)) { o_hidehud = !o_hidehud; N1(N_DISPLAY_HUD, !o_hidehud); N1(N_DISPLAY_RADAR, !o_hidehud); }
    if (m_toggle("Mobile radio", o_mobileradio)) { o_mobileradio = !o_mobileradio; N1(N_SET_FRONTEND_RADIO_ACTIVE, o_mobileradio); }
    if (m_toggle("Blackout", o_blackout)) { o_blackout = !o_blackout; N1(N_SET_ARTIFICIAL_LIGHTS_STATE, o_blackout); }
    if (m_toggle("No pedestrians", o_nopeds)) o_nopeds = !o_nopeds;
    if (m_toggle("No traffic", o_nocars)) o_nocars = !o_nocars;
    if (m_toggle("Moon gravity", o_gravity)) { o_gravity = !o_gravity; N1(N_SET_GRAVITY_LEVEL, o_gravity ? 2 : 0); }
    m_break("Clear area");
    if (m_opt("Clear everything")) clear_area(0);
    if (m_opt("Clear vehicles")) clear_area(1);
    if (m_opt("Clear peds")) clear_area(2);
    if (m_opt("Clear cops")) clear_area(3);
}

// ================================================================== SAVE LOG (same report as Mods > Save log now)
struct stt_tm { int sec, min, hour, mday, mon, year, wday, yday, isdst; long gmtoff; const char *zone; };
static void stt_copy_file(FILE *o, const char *title, const char *name, int maxlines) {
    char p[400], l[300]; fprintf(o, "\n===== %s =====\n", title);
    FILE *f = fopen(mm_path(p, sizeof p, name), "r");
    if (!f) { fputs("(not present)\n", o); return; }
    int n = 0; while (fgets(l, sizeof l, f)) { if (n++ >= maxlines) { fputs("... (cut)\n", o); break; } fputs(l, o); }
    fclose(f);
}
#define STT_RING 3000
static char stt_ring[STT_RING][260];
static void stt_save_log(void) {
    void *h = dlopen("libc.so", 2);
    FILE *(*pop)(const char *, const char *) = h ? (FILE *(*)(const char *, const char *))dlsym(h, "popen") : 0;
    int (*pcl)(FILE *) = h ? (int (*)(FILE *))dlsym(h, "pclose") : 0;
    long (*tm_)(long *) = h ? (long (*)(long *))dlsym(h, "time") : 0;
    void *(*lt)(const long *, struct stt_tm *) = h ? (void *(*)(const long *, struct stt_tm *))dlsym(h, "localtime_r") : 0;
    const char *dl = "/storage/emulated/0/Download", *old = "/storage/emulated/0/Download/GTA5_Logs", *dir = "/storage/emulated/0/Download/GTA5STT_Logs";
    if (mmp_access(dir, 0) != 0 && mmp_access(old, 0) == 0) rename(old, dir);
    (void)dl; mkdir(dir, 0777);
    char name[500]; struct stt_tm t = {0}; long now = tm_ ? tm_(0) : 0;
    if (lt && now) lt(&now, &t);
    snprintf(name, sizeof name, "%s/stt_log_%04d%02d%02d_%02d%02d%02d.txt", dir, t.year + 1900, t.mon + 1, t.mday, t.hour, t.min, t.sec);
    FILE *o = fopen(name, "w");
    if (!o) { notify("Cannot save the log"); return; }
    fprintf(o, "GTA V STT log (saved from the game menu)\nSaved: %04d-%02d-%02d %02d:%02d:%02d\n", t.year + 1900, t.mon + 1, t.mday, t.hour, t.min, t.sec);
    stt_copy_file(o, "State written by the game (state.txt)", "state.txt", 40);
    stt_copy_file(o, "Game limits (pools.txt)", "pools.txt", 60);
    stt_copy_file(o, "Pool sizes the game used (pool_sizes.txt)", "pool_sizes.txt", 80);
    stt_copy_file(o, "Pack state (mods_state.txt)", "mods_state.txt", 200);
    fputs("\n===== Game log (GTA5STT / GTA5Fuel / GTA5Mods / crashes), newest last =====\n", o);
    FILE *lc = pop ? pop("logcat -d -v threadtime -t 20000 2>&1", "r") : 0;
    if (!lc) fputs("(logcat not available)\n", o);
    else {
        int n = 0; char l[300];
        while (fgets(l, sizeof l, lc)) {
            if (strstr(l, "GTA5STT") || strstr(l, "GTA5Fuel") || strstr(l, "GTA5Mods") || strstr(l, "GTA5Menyoo") || strstr(l, " GTAV ") ||
                strstr(l, "AndroidRuntime") || strstr(l, "Fatal") || strstr(l, "DEBUG")) {
                snprintf(stt_ring[n % STT_RING], sizeof stt_ring[0], "%s", l); n++;
            }
        }
        if (pcl) pcl(lc);
        if (!n) fputs("(no game log lines found)\n", o);
        for (int i = n > STT_RING ? n - STT_RING : 0; i < n; i++) fputs(stt_ring[i % STT_RING], o);
    }
    fclose(o);
    notify("Log saved to Download/GTA5STT_Logs");
}

// ================================================================== SETTINGS
static void sub_settings(void) {
    m_title("Settings");
#ifndef NO_TRAINER
    if (m_toggle("Old trainer menu (ImGui)", o_old_ui)) {
        o_old_ui = !o_old_ui; apply_old_ui();
        notify(o_old_ui ? "Old menu reappears in ~2 seconds" : "Old menu hidden");
    }
#endif
    if (m_toggle("Touch M button", cfg_touch_button)) cfg_touch_button = !cfg_touch_button;
    m_float("Button X", &cfg_btn_x, 0.02f, 0.98f, 0.01f, 2);
    m_float("Button Y", &cfg_btn_y, 0.02f, 0.98f, 0.01f, 2);
    m_float("Touch menu X", &cfg_touch_x, 0.10f, 0.90f, 0.01f, 2);
    m_float("Touch menu top", &cfg_touch_top, 0.0f, 0.5f, 0.01f, 2);
    m_float("Touch menu scale", &cfg_touch_scale, 0.6f, 2.0f, 0.05f, 2);
    m_float("Pad menu X", &cfg_pad_x, 0.10f, 0.90f, 0.01f, 2);
    m_float("Pad menu scale", &cfg_pad_scale, 0.6f, 2.0f, 0.05f, 2);
    if (m_opt("Save settings")) save_android_cfg();
    if (m_opt("Save log now")) stt_save_log();
}

#include "lc.c"

// ================================================================== root + tick
void extra_root_player(void) { m_sub("Player Options", sub_player); }
void extra_root_entries(void) {
    m_sub("Weapon Options", sub_weapons);
    m_sub("Teleport Options", sub_teleport);
    m_sub("Liberty City", sub_lc);
    m_sub("Weather Options", sub_weather);
    m_sub("Time Options", sub_time);
    m_sub("Misc Options", sub_misc);
    m_sub("Fuel", sub_fuel);
    m_sub("Speedometer & Personal Vehicle", sub_vhud);
    m_sub("Graphics", sub_graphics);
    m_sub("Benny's Motor Works", sub_bennys_settings);
    m_sub("Mods", sub_mods);
    m_sub("Settings", sub_settings);
    if (m_opt("Save log now")) stt_save_log();
}
static int extra_inited;
void extra_tick(int now) {
    if (!extra_inited) { extra_inited = 1; apply_old_ui(); bridge_init(); }
    player_tick(now);
    weapons_tick();
    world_tick();
    tp_tick(now);
    lc_tick(now);
    bennys_tick(now);
}
