// ================================================================== BENNY'S ORIGINAL MOTOR WORKS (stage 1)
// Port of "Benny's Original Motor Works" (SHVDN, VB.NET): blip, garage door, drive-in cutscene,
// workshop with orbit camera, drive-out cutscene. The PC script uses Script.Wait(); here it is a
// state machine driven every frame from extra_tick().
// Coordinates / headings / camera spots are the ones from the original Helper.vb.

#define N_GET_INTERIOR_AT_COORDS            0x15f1260
#define N_SET_STATE_OF_CLOSEST_DOOR_OF_TYPE 0x16b522c
#define N_CREATE_CAM_WITH_PARAMS            0x15723e8
#define N_SET_CAM_ACTIVE                    0x1572938
#define N_RENDER_SCRIPT_CAMS                0x1572260
#define N_POINT_CAM_AT_ENTITY               0x1574910
#define N_POINT_CAM_AT_COORD                0x1574720
#define N_DESTROY_ALL_CAMS                  0x15727c4
#define N_SET_CAM_COORD                     0x1573100
#define N_SET_CAM_FOV                       0x1573218
#define N_SET_CAM_ACTIVE_WITH_INTERP        0x1575c18
#define N_SHAKE_CAM                         0x1575df0
#define N_DO_SCREEN_FADE_OUT                0x15770ac
#define N_DO_SCREEN_FADE_IN                 0x1576fdc
#define N_IS_SCREEN_FADED_OUT               0x1576f34
#define N_TASK_VEHICLE_DRIVE_TO_COORD       0x1792b84
#define N_CLEAR_PED_TASKS                   0x17943cc
#define N_ADD_BLIP_FOR_COORD                0x15e6ec0
#define N_SET_BLIP_SPRITE                   0x15e7194
#define N_SET_BLIP_AS_SHORT_RANGE           0x15e7d58
#define N_SET_BLIP_COLOUR_B                 0x15e7660
#define N_REMOVE_BLIP_B                     0x15e7e6c
#define N_START_AUDIO_SCENE                 0x1562600
#define N_STOP_AUDIO_SCENE                  0x1562674
#define N_IS_AUDIO_SCENE_ACTIVE             0x15626a8
#define N_HIDE_HUD_AND_RADAR_THIS_FRAME     0x15e8ad8
#define N_SET_NEW_WAYPOINT_B                0x15e8398
#define N_ON_ENTER_MP                       0x15cc1d4
#define N_IS_SCREEN_FADED_IN_B              0x1576f60
#define N_GET_IS_LOADING_SCREEN_ACTIVE_B    0x15cbea0
#define N_SET_INSTANCE_PRIORITY_MODE_B      0x16071c0
#define N_BRING_VEHICLE_TO_HALT             0x17d3e60
#define N_CREATE_PED                        0x16f3dbc
#define N_DELETE_PED                        0x16f3e00
#define N_TASK_LOOK_AT_ENTITY               0x1793c38
#define N_PLAY_PED_AMBIENT_SPEECH_WITH_VOICE_NATIVE 0x155d474
#define N_BEGIN_TEXT_COMMAND_SET_BLIP_NAME  0x15e449c
#define N_END_TEXT_COMMAND_SET_BLIP_NAME    0x15e44d4
#define N_SET_VEHICLE_ON_GROUND_PROPERLY_B  0x17d0230
#define N_GET_DISABLED_CONTROL_NORMAL       0x16c26c4
#define N_DISABLE_ALL_CONTROL_ACTIONS       0x16c3da0
#define N_SET_ENTITY_AS_MISSION_ENTITY_B    0x15a3258
#define N_IS_VEHICLE_ATTACHED_TO_TRAILER_B  0
#define N_REQUEST_MODEL_B                   0x176c690
#define N_HAS_MODEL_LOADED_B                0x176c6b8
#define N_SET_MODEL_AS_NO_LONGER_NEEDED_B   0x176c8cc

static char bn_ini_buf[400];
#define BN_INI mm_path(bn_ini_buf, sizeof bn_ini_buf, "bennys.ini")

// --- small math (no libm)
static float bn_wrap(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static float bn_sin(float a) {
    a = bn_wrap(a);
    float s = a < 0 ? -1.0f : 1.0f; if (a < 0) a = -a;
    if (a > 1.5707963f) a = 3.14159265f - a;
    float a2 = a * a;
    return s * a * (1.0f - a2 / 6.0f * (1.0f - a2 / 20.0f * (1.0f - a2 / 42.0f * (1.0f - a2 / 72.0f))));
}
static float bn_cos(float a) { return bn_sin(a + 1.5707963f); }
static float bn_dist2(V3 a, float x, float y, float z) { float dx = a.x - x, dy = a.y - y, dz = a.z - z; return dx * dx + dy * dy + dz * dz; }

// --- settings
static int bn_enabled = 1, bn_blip_on = 1, bn_cutscenes = 1, bn_mpmaps, bn_mp_done, bn_free, bn_frame;
static int *bn_nr_hooked;   // libfuel: bigger name registrars active (set at game start when mpmaps=1)
static int bn_inside;   // 1 = real Benny's interior available (MP map data), 0 = workshop on the forecourt
static void bn_save(void) {
    FILE *f = fopen(BN_INI, "w");
    if (!f) return;
    fprintf(f, "enabled=%d\nblip=%d\ncutscenes=%d\nmpmaps=%d\nfree=%d\n", bn_enabled, bn_blip_on, bn_cutscenes, 0, bn_free);
    fclose(f);
}
static void bn_load(void) {
    FILE *f = fopen(BN_INI, "r");
    if (!f) return;
    char l[64];
    while (fgets(l, sizeof l, f)) {
        char *e = strchr(l, '='); if (!e) continue;
        int v = e[1] != '0'; *e = 0;
        if (!strcmp(l, "enabled")) bn_enabled = v;
        else if (!strcmp(l, "blip")) bn_blip_on = v;
        else if (!strcmp(l, "cutscenes")) bn_cutscenes = v;
        else if (!strcmp(l, "mpmaps")) bn_mpmaps = 0;
        else if (!strcmp(l, "free")) bn_free = v;
    }
    fclose(f);
}

// --- natives with float args
static V3 bn_coords(int ent) { pi(0, ent); pi(1, 1); callN(N_GET_ENTITY_COORDS, 2); return rv(); }
static void bn_place(int ent, float x, float y, float z, float h) {
    pi(0, ent); pf(1, x); pf(2, y); pf(3, z); pi(4, 0); pi(5, 0); pi(6, 0); pi(7, 1); callN(N_SET_ENTITY_COORDS, 8);
    N1i1f(N_SET_ENTITY_HEADING, ent, h);
}
static void bn_fade_out(int ms) { pi(0, ms); callN(N_DO_SCREEN_FADE_OUT, 1); }
static void bn_fade_in(int ms) { pi(0, ms); callN(N_DO_SCREEN_FADE_IN, 1); }
static int bn_faded_out(void) { return N0(N_IS_SCREEN_FADED_OUT); }
static void bn_drive(int ped, int veh, float x, float y, float z, float speed, float radius) {
    pi(0, ped); pi(1, veh); pf(2, x); pf(3, y); pf(4, z); pf(5, speed); pi(6, 0);
    pi(7, N1(N_GET_ENTITY_MODEL, veh)); pi(8, 0); pf(9, radius); pf(10, -1.0f);
    callN(N_TASK_VEHICLE_DRIVE_TO_COORD, 11);
}
static int bn_cam(float x, float y, float z, float fov) {
    pp(0, "DEFAULT_SCRIPTED_CAMERA"); pf(1, x); pf(2, y); pf(3, z); pf(4, 0); pf(5, 0); pf(6, 0); pf(7, fov); pi(8, 0); pi(9, 2);
    callN(N_CREATE_CAM_WITH_PARAMS, 10);
    return ri();
}
static void bn_cam_point_ent(int cam, int ent) { pi(0, cam); pi(1, ent); pf(2, 0); pf(3, 0); pf(4, 0); pi(5, 1); callN(N_POINT_CAM_AT_ENTITY, 6); }
static void bn_render(int on) { pi(0, on); pi(1, 0); pi(2, 0); pi(3, 1); pi(4, 0); pi(5, 0); callN(N_RENDER_SCRIPT_CAMS, 6); }
static void bn_cams_off(void) { bn_render(0); pi(0, 0); callN(N_DESTROY_ALL_CAMS, 1); }
static void bn_audio_scene(int on) {
    pp(0, "CAR_MOD_RADIO_MUTE_SCENE"); callN(N_IS_AUDIO_SCENE_ACTIVE, 1);
    int act = ri() & 0xff;
    if (on && !act) { pp(0, "CAR_MOD_RADIO_MUTE_SCENE"); callN(N_START_AUDIO_SCENE, 1); }
    if (!on && act) { pp(0, "CAR_MOD_RADIO_MUTE_SCENE"); callN(N_STOP_AUDIO_SCENE, 1); }
}
static void bn_door(int locked) {
    pi(0, -427498890); pf(1, -205.6828f); pf(2, -1310.683f); pf(3, 30.29572f); pi(4, locked); pf(5, 0.0f); pf(6, 50.0f); pi(7, 0);
    callN(N_SET_STATE_OF_CLOSEST_DOOR_OF_TYPE, 8);
}
static int bn_interior(void) { pf(0, -211.798f); pf(1, -1324.292f); pf(2, 30.37535f); callN(N_GET_INTERIOR_AT_COORDS, 3); return ri(); }

// --- Benny (the ped)
static int bn_ped;
static void bn_speech(const char *s) {
    if (!bn_ped || !N1(N_DOES_ENTITY_EXIST, bn_ped)) return;
    pi(0, bn_ped); pp(1, s); pp(2, "BENNY"); pp(3, "SPEECH_PARAMS_FORCE_SHOUTED"); pi(4, 0);
    callN(N_PLAY_PED_AMBIENT_SPEECH_WITH_VOICE_NATIVE, 5);
}
static void bn_ped_delete(void) {
    if (bn_ped && N1(N_DOES_ENTITY_EXIST, bn_ped)) { u64 h = (u32)bn_ped; pp(0, &h); callN(N_DELETE_PED, 1); }
    bn_ped = 0;
}
static int bn_ped_spawn(int look_at) {
    u32 m = joaat("ig_benny");
    pi(0, (int)m); callN(N_REQUEST_MODEL_B, 1);
    if (!N1(N_HAS_MODEL_LOADED_B, (int)m)) return 0;
    bn_ped_delete();
    if (bn_inside) { pi(0, 26); pi(1, (int)m); pf(2, -216.0945f); pf(3, -1319.185f); pf(4, 30.89038f); pf(5, 219.5891f); }
    else { pi(0, 26); pi(1, (int)m); pf(2, -204.6f); pf(3, -1307.6f); pf(4, 30.3f); pf(5, 314.0f); }
    pi(6, 0); pi(7, 1);
    callN(N_CREATE_PED, 8);
    bn_ped = ri();
    pi(0, (int)m); callN(N_SET_MODEL_AS_NO_LONGER_NEEDED_B, 1);
    if (bn_ped && look_at) { pi(0, bn_ped); pi(1, look_at); pi(2, -1); pi(3, 2048); pi(4, 3); callN(N_TASK_LOOK_AT_ENTITY, 5); }
    return 1;
}

// --- blip
static int bn_blip;
static void bn_blip_update(void) {
    int want = bn_enabled && bn_blip_on;
    static int chk;
    if (bn_blip && ++chk >= 60) { chk = 0; if (!N1(N_DOES_BLIP_EXIST, bn_blip)) bn_blip = 0; }
    if (want && !bn_blip) {
        pf(0, -205.5417f); pf(1, -1307.118f); pf(2, 30.26981f); callN(N_ADD_BLIP_FOR_COORD, 3);
        bn_blip = ri();
        if (bn_blip) {
            N2(N_SET_BLIP_SPRITE, bn_blip, 446);
            N2(N_SET_BLIP_COLOUR_B, bn_blip, 5);
            N2(N_SET_BLIP_AS_SHORT_RANGE, bn_blip, 0);
            pp(0, "STRING"); callN(N_BEGIN_TEXT_COMMAND_SET_BLIP_NAME, 1);
            pp(0, "Benny's Original Motor Works"); callN(N_ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, 1);
            pi(0, bn_blip); callN(N_END_TEXT_COMMAND_SET_BLIP_NAME, 1);
        }
    } else if (!want && bn_blip) {
        u64 h = (u32)bn_blip; pp(0, &h); callN(N_REMOVE_BLIP_B, 1); bn_blip = 0;
    }
}

// --- state machine
enum { BN_IDLE, BN_IN_FADE, BN_IN_SPAWN, BN_IN_CUT, BN_IN_FADE2, BN_SHOP, BN_OUT_FADE, BN_OUT_CUT, BN_OUT_FADE2 };
static int bn_state, bn_veh, bn_t0, bn_armed = 1, bn_step;
static int bn_cam_shop; static float bn_yaw = 0.6f, bn_pitch = 0.18f, bn_zoom = 5.5f; static int bn_campos;
static int bn_shop_menu_seen;
static float bn_tx0, bn_ty0; static int bn_touch_f = -1;

static void sub_bennys_shop(void);
static void pv_restore(void); static void pv_tick(void);

static int bn_veh_ok(int veh) {
    int c = N1(N_GET_VEHICLE_CLASS, veh);
    return c != 13 && c != 14 && c != 15 && c != 16 && c != 21;   // no cycles, boats, helis, planes, trains
}
static void bn_controls_off(void) { pi(0, 0); callN(N_DISABLE_ALL_CONTROL_ACTIONS, 1); }

static void bn_shop_cam_update(void) {
    if (!bn_cam_shop) {
        bn_cam_shop = bn_cam(-205.0f, -1320.0f, 32.0f, 50.0f);
        pi(0, bn_cam_shop); pi(1, 1); callN(N_SET_CAM_ACTIVE, 2);
        bn_render(1);
    }
    // pad: right stick orbit, LT/RT zoom
    pi(0, 0); pi(1, 1); callN(N_GET_DISABLED_CONTROL_NORMAL, 2); float lx = rf(0);
    pi(0, 0); pi(1, 2); callN(N_GET_DISABLED_CONTROL_NORMAL, 2); float ly = rf(0);
    if (lx > 0.12f || lx < -0.12f) bn_yaw -= lx * 0.045f;
    if (ly > 0.12f || ly < -0.12f) bn_pitch += ly * 0.025f;
    if (N2(N_IS_DISABLED_CONTROL_PRESSED, 2, 208)) bn_zoom -= 0.06f;
    if (N2(N_IS_DISABLED_CONTROL_PRESSED, 2, 207)) bn_zoom += 0.06f;
    // touch: drag outside the menu column rotates
    int fi = -1;
    for (int i = 0; i < 10; i++) if (fing[i].down && fing[i].sx > X(0.30f)) { fi = i; break; }
    if (fi >= 0) {
        if (fi == bn_touch_f) { bn_yaw -= (fing[fi].x - bn_tx0) * 5.0f; bn_pitch += (fing[fi].y - bn_ty0) * 2.5f; }
        bn_touch_f = fi; bn_tx0 = fing[fi].x; bn_ty0 = fing[fi].y;
    } else bn_touch_f = -1;
    if (bn_pitch < -0.05f) bn_pitch = -0.05f;
    if (bn_pitch > 1.2f) bn_pitch = 1.2f;
    if (bn_zoom < 3.0f) bn_zoom = 3.0f;
    if (bn_zoom > 9.0f) bn_zoom = 9.0f;
    V3 c = bn_coords(bn_veh);
    float h = N1f(N_GET_ENTITY_HEADING, bn_veh) * 0.01745329f;
    float x, y, z;
    if (bn_campos == 4) {               // interior: driver seat-ish
        x = c.x - bn_sin(h) * 0.2f - bn_cos(h) * 0.35f; y = c.y + bn_cos(h) * 0.2f - bn_sin(h) * 0.35f; z = c.z + 0.65f;
        pi(0, bn_cam_shop); pf(1, x); pf(2, y); pf(3, z); callN(N_SET_CAM_COORD, 4);
        pi(0, bn_cam_shop); pf(1, c.x - bn_sin(h) * 3.0f); pf(2, c.y + bn_cos(h) * 3.0f); pf(3, c.z + 0.4f); callN(N_POINT_CAM_AT_COORD, 4);
        return;
    }
    float a = h + bn_yaw, r = bn_zoom * bn_cos(bn_pitch);
    x = c.x - bn_sin(a) * r; y = c.y + bn_cos(a) * r; z = c.z + 0.3f + bn_zoom * bn_sin(bn_pitch);
    pi(0, bn_cam_shop); pf(1, x); pf(2, y); pf(3, z); callN(N_SET_CAM_COORD, 4);
    pi(0, bn_cam_shop); pf(1, c.x); pf(2, c.y); pf(3, c.z + 0.2f); callN(N_POINT_CAM_AT_COORD, 4);
}
static void bn_set_campos(int p) {
    bn_campos = p;
    static const float yaw[4] = { 0.0f, 3.14159f, 1.5708f, 0.6f }, pit[4] = { 0.15f, 0.15f, 0.12f, 1.05f };
    if (p < 4) { bn_yaw = yaw[p]; bn_pitch = pit[p]; }
}

static void bn_enter_begin(int veh) {
    bn_veh = veh; bn_state = BN_IN_FADE; bn_t0 = 0;
    pi(0, veh); pf(1, 1.0f); pi(2, 1); pi(3, 0); callN(N_BRING_VEHICLE_TO_HALT, 4);
    bn_audio_scene(1);
    bn_fade_out(1000);
    g_menu_drag_only = 1;
}
static void bn_shop_begin(int now) {
    int ped = player_ped();
    pi(0, ped); callN(N_CLEAR_PED_TASKS, 1);
    bn_cams_off();
    if (bn_inside) bn_place(bn_veh, -211.798f, -1324.292f, 30.37535f, 150.2801f);
    else bn_place(bn_veh, -200.2561f, -1303.021f, 30.66544f, 312.8701f);
    N2(N_SET_VEHICLE_ON_GROUND_PROPERLY_B, bn_veh, 0);
    N2(N_FREEZE_ENTITY_POSITION, bn_veh, 1);
    N2(N_SET_VEHICLE_MOD_KIT, bn_veh, 0);
    bn_cam_shop = 0; bn_set_campos(3); bn_zoom = 5.5f;
    bn_shop_cam_update();
    bn_fade_in(1000);
    bn_state = BN_SHOP; bn_t0 = now; bn_shop_menu_seen = 0;
    menu_open_fn(sub_bennys_shop);
}
static void bn_exit_begin(void) {
    if (bn_state != BN_SHOP) return;
    pv_restore();
    bn_state = BN_OUT_FADE; bn_t0 = 0;
    bn_fade_out(1000);
}
static void bn_finish(void) {
    bn_cams_off(); bn_cam_shop = 0;
    if (bn_veh && N1(N_DOES_ENTITY_EXIST, bn_veh)) N2(N_FREEZE_ENTITY_POSITION, bn_veh, 0);
    pi(0, player_ped()); callN(N_CLEAR_PED_TASKS, 1);
    bn_audio_scene(0);
    if (bn_inside) bn_ped_delete();
    if (bn_faded_out()) bn_fade_in(1000);
    bn_state = BN_IDLE; bn_armed = 0; g_menu_drag_only = 0;
}

// diagnostics: vehicles without a shader effect (lights guard in libfuel) and player vehicles that vanish
static volatile u32 *bn_vlg;
static void bn_veh_label(int veh, char *out, int n) {
    u32 m = (u32)N1(N_GET_ENTITY_MODEL, veh);
    pi(0, (int)m); callN(N_GET_DISPLAY_NAME_FROM_VEHICLE_MODEL, 1);
    snprintf(out, n, "%s/%08x", rs() ? rs() : "?", m);
}
static void bn_diag_tick(int now) {
    static int t_chk, last_veh; static u32 last_hits; static char last_lbl[48];
    if (now - t_chk < 500) return;
    t_chk = now;
    int veh = player_veh();
    if (last_veh && veh != last_veh && !N1(N_DOES_ENTITY_EXIST, last_veh))
        LOGI("diag: player vehicle %d (%s) no longer exists (now in %d)", last_veh, last_lbl, veh);
    if (veh && veh != last_veh) bn_veh_label(veh, last_lbl, sizeof last_lbl);
    last_veh = veh;
    if (bn_vlg && bn_vlg[0] != last_hits) {
        LOGI("diag: lights guard hits %u (+%u), CVehicle %08x%08x, player veh %d (%s)", bn_vlg[0], bn_vlg[0] - last_hits,
             bn_vlg[3], bn_vlg[2], veh, veh ? last_lbl : "-");
        last_hits = bn_vlg[0];
    }
}

static void bennys_tick(int now) {
    static int inited;
    if (!inited) {
        inited = 1; bn_load();
#ifndef HOST_TEST
        void *h = dlopen("libfuel.so", 2);
        if (h) bn_nr_hooked = (int *)dlsym(h, "fuel_nr_hooked");
        if (h) bn_vlg = (volatile u32 *)dlsym(h, "fuel_vlights_guard");
#endif
    }
    bn_diag_tick(now);
    static int t_start;
    if (!t_start) t_start = now;
    if (now - t_start < 6000) return;           // let the game finish loading first
    bn_blip_update();
    bn_frame++;
    pv_tick();
    if (!bn_enabled) { if (bn_state != BN_IDLE) bn_finish(); return; }
    int ped = player_ped();
    if (bn_state != BN_IDLE && (!bn_veh || !N1(N_DOES_ENTITY_EXIST, bn_veh) || N1(N_IS_ENTITY_DEAD, ped))) { bn_finish(); bn_fade_in(500); return; }

    if (bn_state == BN_IDLE) {
        V3 p = bn_coords(ped);
        float d2 = bn_dist2(p, -205.6828f, -1310.683f, 30.29572f);
        if (bn_ped && d2 > 60.0f * 60.0f) bn_ped_delete();
        if (d2 > 250.0f * 250.0f) return;
        int veh = player_veh();
        if (d2 < 60.0f * 60.0f) bn_door(!(veh && d2 <= 15.0f * 15.0f && bn_veh_ok(veh)));
        if (!veh || N2(N_GET_PED_IN_VEHICLE_SEAT, veh, -1) != ped || !bn_veh_ok(veh)) return;
        V3 v = bn_coords(veh);
        float t2 = bn_dist2(v, -205.6f, -1306.0f, 30.6f);
        if (t2 > 9.0f * 9.0f) bn_armed = 1;
        if (bn_armed && t2 <= 4.5f * 4.5f) {
            bn_inside = 0;   // garage interior dropped (MP maps unstable on Android)
            bn_enter_begin(veh);
        }
        return;
    }

    if (bn_inside) bn_door(0);   // keep the garage door open while entering / in the shop / driving out
    switch (bn_state) {
    case BN_IN_FADE:
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        if (!bn_faded_out()) return;
        if (!bn_cutscenes && bn_inside) { bn_shop_begin(now); return; }
        bn_state = BN_IN_SPAWN; bn_t0 = now;
        return;
    case BN_IN_SPAWN:
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        if (!bn_ped_spawn(bn_veh) && now - bn_t0 < 3000) return;
        if (!bn_inside) { bn_shop_begin(now); if (bn_cutscenes) bn_speech("SHOP_NICE_VEHICLE"); return; }
        bn_place(bn_veh, -205.4903f, -1313.958f, 31.02291f, 180.3224f);
        {
            int c1 = bn_cam(-201.1808f, -1321.512f, 32.20821f, 50.0f), c2 = bn_cam(-200.7804f, -1316.474f, 32.08001f, 50.0f);
            bn_cam_point_ent(c1, bn_veh); bn_cam_point_ent(c2, bn_veh);
            pi(0, c1); pi(1, 1); callN(N_SET_CAM_ACTIVE, 2);
            bn_render(1);
            pi(0, c2); pi(1, c1); pi(2, 5000); pi(3, 1); pi(4, 1); callN(N_SET_CAM_ACTIVE_WITH_INTERP, 5);
            pi(0, c2); pp(1, "HAND_SHAKE"); pf(2, 0.4f); callN(N_SHAKE_CAM, 3);
        }
        bn_fade_in(1000);
        bn_state = BN_IN_CUT; bn_t0 = now; bn_step = 0;
        return;
    case BN_IN_CUT: {
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        int t = now - bn_t0;
        if (bn_step == 0 && t >= 2000) { bn_step = 1; bn_drive(ped, bn_veh, -207.155f, -1320.521f, 30.8904f, 2.3f, 0.1f); bn_speech("SHOP_NICE_VEHICLE"); }
        if (bn_step == 1 && t >= 4000) { bn_step = 2; bn_drive(ped, bn_veh, -211.798f, -1324.292f, 30.37535f, 2.0f, 0.1f); }
        if (bn_step == 2 && t >= 8000) { bn_step = 3; bn_fade_out(1000); bn_state = BN_IN_FADE2; }
        return;
    }
    case BN_IN_FADE2:
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        if (!bn_faded_out()) return;
        bn_shop_begin(now);
        return;
    case BN_SHOP:
        N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        bn_shop_cam_update();
        if (depth >= 0) bn_shop_menu_seen = 1;
        else if (bn_shop_menu_seen || now - bn_t0 > 1500) bn_exit_begin();   // menu closed -> leave
        return;
    case BN_OUT_FADE:
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        if (!bn_faded_out()) return;
        if (depth >= 0) depth = -1;
        bn_cams_off(); bn_cam_shop = 0;
        N2(N_FREEZE_ENTITY_POSITION, bn_veh, 0);
        if (!bn_inside) {
            bn_place(bn_veh, -200.2561f, -1303.021f, 30.66544f, 312.8701f);
            N2(N_SET_VEHICLE_ON_GROUND_PROPERLY_B, bn_veh, 0);
            bn_speech("SHOP_GOODBYE");
            bn_finish(); return;
        }
        bn_place(bn_veh, -205.8678f, -1321.805f, 30.41191f, 358.6677f);
        N2(N_SET_VEHICLE_ON_GROUND_PROPERLY_B, bn_veh, 0);
        if (!bn_cutscenes) {
            bn_place(bn_veh, -200.2561f, -1303.021f, 30.66544f, 312.8701f);
            bn_finish(); return;
        }
        if (!bn_ped) bn_ped_spawn(bn_veh);
        bn_drive(ped, bn_veh, -205.743f, -1303.657f, 30.84998f, 5.0f, 0.5f);
        {
            int c1 = bn_cam(-201.1865f, -1299.761f, 31.41244f, 50.0f), c2 = bn_cam(-197.5533f, -1297.754f, 32.29234f, 50.0f);
            bn_cam_point_ent(c1, bn_veh); bn_cam_point_ent(c2, bn_veh);
            pi(0, c1); pi(1, 1); callN(N_SET_CAM_ACTIVE, 2);
            bn_render(1);
            pi(0, c2); pi(1, c1); pi(2, 5000); pi(3, 1); pi(4, 1); callN(N_SET_CAM_ACTIVE_WITH_INTERP, 5);
            pi(0, c2); pp(1, "HAND_SHAKE"); pf(2, 0.4f); callN(N_SHAKE_CAM, 3);
        }
        bn_fade_in(1000);
        bn_speech("SHOP_GOODBYE");
        bn_state = BN_OUT_CUT; bn_t0 = now; bn_step = 0;
        return;
    case BN_OUT_CUT: {
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        int t = now - bn_t0;
        if (bn_step == 0 && t >= 5000) { bn_step = 1; bn_drive(ped, bn_veh, -200.2561f, -1303.021f, 30.66544f, 2.0f, 0.1f); }
        if (bn_step == 1 && t >= 9000) {
            V3 v = bn_coords(bn_veh);
            if (bn_dist2(v, -200.2561f, -1303.021f, 30.66544f) > 4.0f) { bn_fade_out(1000); bn_state = BN_OUT_FADE2; return; }
            bn_finish();
        }
        return;
    }
    case BN_OUT_FADE2:
        bn_controls_off(); N0(N_HIDE_HUD_AND_RADAR_THIS_FRAME);
        if (!bn_faded_out()) return;
        pi(0, ped); callN(N_CLEAR_PED_TASKS, 1);
        bn_place(bn_veh, -200.2561f, -1303.021f, 30.66544f, 312.8701f);
        N2(N_SET_VEHICLE_ON_GROUND_PROPERLY_B, bn_veh, 0);
        bn_finish();
        return;
    }
}

// --- menus
static const char *bn_campos_name(int i) { static const char *n[] = { "Front", "Rear", "Side", "Top", "Interior" }; return n[i]; }
static void bn_campos_apply(int i) { bn_set_campos(i); }
static void bn_teleport(void) {
    int veh = player_veh(), e = veh ? veh : player_ped();
    bn_place(e, -204.0f, -1298.0f, 30.8f, 180.0f);
    if (veh) N2(N_SET_VEHICLE_ON_GROUND_PROPERLY_B, veh, 0);
    bn_armed = 1;
}
static void sub_bennys_settings(void) {
    m_title("Benny's Motor Works");
    if (m_toggle("Enabled", bn_enabled)) { bn_enabled = !bn_enabled; bn_save(); }
    if (m_toggle("Map blip", bn_blip_on)) { bn_blip_on = !bn_blip_on; bn_save(); }
    if (m_toggle("Free upgrades", bn_free)) { bn_free = !bn_free; bn_save(); }
    if (m_toggle("Cutscenes", bn_cutscenes)) { bn_cutscenes = !bn_cutscenes; bn_save(); }
    if (m_opt("Set waypoint to Benny's")) { pf(0, -205.6f); pf(1, -1300.0f); callN(N_SET_NEW_WAYPOINT_B, 2); notify("Waypoint setat la Benny's"); }
    if (m_opt("Teleport to Benny's")) bn_teleport();
    m_break("~c~Workshop: in front of the garage");
    m_break("~c~Drive up to the garage door to enter");
}

#include "bennys_shop.c"
