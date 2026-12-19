// ================================================================== LIBERTY CITY (WorldTravel port)
// Port of the WorldTravel.asi level switch: Levels/<City>/*.txt lists -> IPLs, zones, radio, ambient zones,
// zoned peds/vehicles, train tracks. Lists are read from <mods_manager>/Levels or <game folder>/Levels.
// Work is spread over frames (a few hundred list entries per tick) and runs as a small state machine.
// Not ported yet: water (needs the CWaterData engine patch), far LODs, SP script restarts, LOD lights.
#define LCN_IS_IPL_ACTIVE       0x176d65c
#define LCN_GET_ZONE_ID         0x17fdb58
#define LCN_SET_ZONE_ENABLED    0x17fdd48
#define LCN_AMB_SET             0x156074c
#define LCN_AMB_IS              0x156086c
#define LCN_LOCK_RADIO          0x155fee0
#define LCN_PED_SUPPRESS        0x1704924
#define LCN_VEH_SUPPRESS        0x17d7784
#define LCN_PROLOGUE_NODES      0x16c81dc
#define LCN_HEIST_NODES         0x16c81f8
#define LCN_TRAIN_SWITCH        0x17d5b84
#define LCN_TRAIN_FREQ          0x17d5c10
#define LCN_MINIMAP_COMPONENT   0x15e860c
#define LCN_DISTANT_LIGHTS      0x15c8590
#define LCN_FADE_OUT            0x15770ac
#define LCN_FADE_IN             0x1576fdc
#define LCN_ADD_CLOCK           0x157a9e4
#define LCN_HASH                0x1603e28
#define LCN_MAPCULL             0x176dbac

typedef struct { char *buf; int *off; unsigned char *st; int n; int loaded; } LcList;
enum { LL_IPL, LL_IPLSP, LL_MOD, LL_ZONE, LL_PED, LL_VEH, LL_RADIO, LL_AMB, LL_LODL, LL_COUNT };
static const char *const lc_files[LL_COUNT] = { "IPLs.txt", "IPLsSP.txt", "ModIPLs.txt", "Zones.txt", "ZonedPeds.txt",
                                                "ZonedVehicles.txt", "ZonedRadioStations.txt", "AmbientZones.txt", "IPLsLODLights.txt" };
typedef struct { LcList l[LL_COUNT]; int ok; } LcLevel;
static LcLevel lc_ls, lc_lc;     // Los Santos, Liberty City
static int lc_loc;               // 0 = Los Santos, 1 = Liberty City, -1 = switching
static char lc_msg[96];

#define LC_POOL (700 * 1024)
#define LC_MAXN 4096
static char lc_pool[2][LC_POOL]; static int lc_pool_used[2];
static int lc_offs[2][LL_COUNT][LC_MAXN]; static unsigned char lc_sts[2][LL_COUNT][LC_MAXN];
static int lc_open_file(const char *level, const char *file, char *out, int on) {
    char rel[200], p[420];
    snprintf(rel, sizeof rel, "Levels/%s/%s", level, file);
    if (mm_path(p, sizeof p, rel) && !mmp_access(p, 0)) { snprintf(out, on, "%s", p); return 1; }
    snprintf(p, sizeof p, "./%s", rel);
    if (!mmp_access(p, 0)) { snprintf(out, on, "%s", p); return 1; }
    return 0;
}
static void lc_read_list(LcList *L, int lv, int li, const char *level, const char *file) {
    memset(L, 0, sizeof *L);
    char p[420];
    if (!lc_open_file(level, file, p, sizeof p)) return;
    FILE *f = fopen(p, "r"); if (!f) return;
    char *raw = lc_pool[lv] + lc_pool_used[lv];
    size_t room = (size_t)(LC_POOL - lc_pool_used[lv] - 2);
    size_t r = fread(raw, 1, room, f); fclose(f); raw[r] = 0;
    lc_pool_used[lv] += (int)r + 1;
    L->off = lc_offs[lv][li]; L->st = lc_sts[lv][li];
    memset(L->st, 0, LC_MAXN);
    L->buf = raw; int n = 0; char *s = raw;
    while (*s && n < LC_MAXN) {
        char *e = s; while (*e && *e != '\n') e++;
        char *t = e; if (*e) *e++ = 0;
        while (t > s && (t[-1] == '\r' || t[-1] == ' ' || t[-1] == '\t')) *--t = 0;
        if (*s) L->off[n++] = (int)(s - raw);
        s = e;
    }
    L->n = n; L->loaded = 1;
}
static int lc_load_level(LcLevel *lv, const char *level) {
    int total = 0, idx = (lv == &lc_ls) ? 0 : 1;
    lc_pool_used[idx] = 0;
    for (int i = 0; i < LL_COUNT; i++) { lc_read_list(&lv->l[i], idx, i, level, lc_files[i]); total += lv->l[i].n; }
    lv->ok = total > 0;
    LOGI("LC: level '%s': %d entries (IPL %d, SP %d, zones %d, radio %d, amb %d)", level, total,
         lv->l[LL_IPL].n, lv->l[LL_IPLSP].n, lv->l[LL_ZONE].n, lv->l[LL_RADIO].n, lv->l[LL_AMB].n);
    return lv->ok;
}
static const char *lc_name(LcList *L, int i) { return L->buf + L->off[i]; }

// ---- one list item operation
enum { OP_IPL_REMOVE, OP_IPL_REQUEST, OP_ZONE_SET, OP_AMB_SET, OP_PED_SUP, OP_VEH_SUP, OP_RADIO_LOCK, OP_TRAIN, OP_ONCE };
typedef struct { int kind; LcList *list; int flag; int arg; } LcStep;   // flag: save/check/enable; arg: misc
static LcStep lc_plan[48]; static int lc_plan_n, lc_step, lc_item;
static int lc_stage, lc_dest, lc_t0;
static const int lc_lc_tracks[6] = { 12, 13, 14, 16, 17, 18 };
static const int lc_ls_tracks[2] = { 0, 3 };

static void lc_add(int kind, LcList *l, int flag, int arg) {
    if (lc_plan_n >= 48) return;
    if (kind != OP_ONCE && kind != OP_TRAIN && (!l || !l->loaded || !l->n)) return;
    lc_plan[lc_plan_n++] = (LcStep){ kind, l, flag, arg };
}
// Level::UnloadLevel / LoadLevel equivalents (SP map, no MP session handling)
static void lc_plan_unload(LcLevel *lv, int isLS) {
    lc_add(OP_AMB_SET, &lv->l[LL_AMB], 0 | (isLS ? 2 : 0), 0);          // remove (bit1 = save state)
    lc_add(OP_IPL_REMOVE, &lv->l[LL_IPL], isLS, 0);
    lc_add(OP_IPL_REMOVE, &lv->l[LL_IPLSP], isLS, 0);
    lc_add(OP_IPL_REMOVE, &lv->l[LL_MOD], isLS, 0);
    if (!isLS) lc_add(OP_IPL_REMOVE, &lv->l[LL_LODL], 0, 0);   // Liberty City distant-light IPLs
    lc_add(OP_PED_SUP, &lv->l[LL_PED], 1, 0);
    lc_add(OP_RADIO_LOCK, &lv->l[LL_RADIO], 1, 0);
    lc_add(OP_VEH_SUP, &lv->l[LL_VEH], 1, 0);
    lc_add(OP_ZONE_SET, &lv->l[LL_ZONE], 0, 0);
    if (isLS) { lc_add(OP_TRAIN, 0, 0, 0); lc_add(OP_ONCE, 0, 0, 10); }   // 10: LS-leave extras
    else { lc_add(OP_TRAIN, 0, 0, 1); lc_add(OP_ONCE, 0, 0, 11); }        // 11: LC-leave extras
}
static void lc_plan_load(LcLevel *lv, int isLS) {
    lc_add(OP_AMB_SET, &lv->l[LL_AMB], 1 | (isLS ? 4 : 0), 0);          // request (bit2 = only if it was on before)
    lc_add(OP_IPL_REQUEST, &lv->l[LL_IPL], isLS, 0);
    lc_add(OP_IPL_REQUEST, &lv->l[LL_IPLSP], isLS, 0);
    lc_add(OP_IPL_REQUEST, &lv->l[LL_MOD], 0, 0);
    if (!isLS) lc_add(OP_IPL_REQUEST, &lv->l[LL_LODL], 0, 0);
    lc_add(OP_PED_SUP, &lv->l[LL_PED], 0, 0);
    lc_add(OP_RADIO_LOCK, &lv->l[LL_RADIO], 0, 0);
    lc_add(OP_VEH_SUP, &lv->l[LL_VEH], 1, 0);
    lc_add(OP_ZONE_SET, &lv->l[LL_ZONE], 1, 0);
    if (isLS) { lc_add(OP_TRAIN, 0, 1, 0); lc_add(OP_ONCE, 0, 0, 12); }
    else { lc_add(OP_TRAIN, 0, 1, 1); lc_add(OP_ONCE, 0, 0, 13); }
}
static int lc_hash(const char *s) { pp(0, s); callN(LCN_HASH, 1); return ri(); }
static void lc_once(int what) {
    switch (what) {
    case 10: pi(0, 1); callN(LCN_DISTANT_LIGHTS, 1); pp(0, "HeistIsland"); pi(1, 1); callN(LCN_MAPCULL, 2); break;   // leaving LS
    case 12: pi(0, 0); callN(LCN_DISTANT_LIGHTS, 1); pp(0, "HeistIsland"); pi(1, 0); callN(LCN_MAPCULL, 2); break;   // entering LS
    case 13: pi(0, 0); callN(LCN_PROLOGUE_NODES, 1); pi(0, 1); callN(LCN_PROLOGUE_NODES, 1);                          // entering LC: prologue road nodes
             pi(0, 0); callN(LCN_HEIST_NODES, 1);
             pi(0, 14); pi(1, 1); pi(2, -1); callN(LCN_MINIMAP_COMPONENT, 3); break;
    case 11: pi(0, 0); callN(LCN_PROLOGUE_NODES, 1); pi(0, 14); pi(1, 0); pi(2, -1); callN(LCN_MINIMAP_COMPONENT, 3); break;
    }
}
// returns 1 when the current step is finished
static int lc_run_step(int budget) {
    LcStep *s = &lc_plan[lc_step];
    if (s->kind == OP_ONCE) { lc_once(s->arg); return 1; }
    if (s->kind == OP_TRAIN) {
        const int *t = s->arg ? lc_lc_tracks : lc_ls_tracks; int n = s->arg ? 6 : 2;
        for (int i = 0; i < n; i++) {
            pi(0, t[i]); pi(1, s->flag); callN(LCN_TRAIN_SWITCH, 2);
            if (s->flag) { pi(0, t[i]); pi(1, 120000); callN(LCN_TRAIN_FREQ, 2); }
        }
        return 1;
    }
    LcList *L = s->list;
    for (int k = 0; k < budget && lc_item < L->n; k++, lc_item++) {
        const char *nm = lc_name(L, lc_item);
        switch (s->kind) {
        case OP_IPL_REMOVE:
            if (s->flag) { pp(0, nm); callN(LCN_IS_IPL_ACTIVE, 1); L->st[lc_item] = (unsigned char)(ri() & 1); }
            pp(0, nm); callN(N_REMOVE_IPL, 1); break;
        case OP_IPL_REQUEST:
            if (s->flag && !L->st[lc_item]) break;
            pp(0, nm); callN(N_REQUEST_IPL, 1); break;
        case OP_ZONE_SET: { pp(0, nm); callN(LCN_GET_ZONE_ID, 1); int id = ri(); pi(0, id); pi(1, s->flag); callN(LCN_SET_ZONE_ENABLED, 2); break; }
        case OP_AMB_SET:
            if (!(s->flag & 1)) {   // remove
                if (s->flag & 2) { pp(0, nm); callN(LCN_AMB_IS, 1); L->st[lc_item] = (unsigned char)(ri() & 1); }
                pp(0, nm); pi(1, 0); pi(2, 1); callN(LCN_AMB_SET, 3);
            } else {
                if ((s->flag & 4) && !L->st[lc_item]) break;
                pp(0, nm); pi(1, 1); pi(2, 1); callN(LCN_AMB_SET, 3);
            }
            break;
        case OP_PED_SUP: pi(0, lc_hash(nm)); pi(1, s->flag); callN(LCN_PED_SUPPRESS, 2); break;
        case OP_VEH_SUP: pi(0, lc_hash(nm)); pi(1, 1); callN(LCN_VEH_SUPPRESS, 2); break;
        case OP_RADIO_LOCK: pp(0, nm); pi(1, s->flag); callN(LCN_LOCK_RADIO, 2); break;
        }
    }
    return lc_item >= L->n;
}
static void lc_free_level(LcLevel *lv) { memset(lv, 0, sizeof *lv); }
static float lc_dx, lc_dy, lc_dz; static int lc_ent;
static int lc_soft;   // 1 = map swap while flying: no fade, no freeze, no teleport
static void lc_travel(int dest) {
    if (lc_stage || dest == lc_loc) return;
    lc_dest = dest; lc_soft = 0; lc_stage = 1;
}
static void lc_abort(const char *why) {
    snprintf(lc_msg, sizeof lc_msg, "%s", why); notify("%s", why);
    pi(0, 500); callN(LCN_FADE_IN, 1);
    if (lc_ent) { pi(0, lc_ent); pi(1, 0); callN(N_FREEZE_ENTITY_POSITION, 2); }
    lc_stage = 0;
}
static int lc_chk, lc_last, lc_wfirst;
static void lc_water(int lc) {   // water grid of the active city (libfuel applies it on the render thread)
    static void (*fn)(int); static int tried;
    if (!tried) { tried = 1; void *h = dlopen("libfuel.so", 2); if (h) fn = (void (*)(int))dlsym(h, "fuel_water_map"); if (!fn) LOGI("LC: fuel_water_map missing"); }
    if (fn) fn(lc);
}
static int lc_lodl_auto;   // LC distant-light IPLs requested for a session that started inside Liberty City (no travel)
static void lc_tick(int now) {
    if (!lc_stage && !lc_lodl_auto && now > 8000) {
        pi(0, player_ped()); pi(1, 1); callN(N_GET_ENTITY_COORDS, 2); V3 v = rv();
        if (v.x > 5000.0f && v.y < -300.0f && v.y > -6300.0f) {   // inside the Liberty City area
            lc_lodl_auto = 1;
            if (lc_lc.ok || lc_load_level(&lc_lc, "Liberty City")) {
                LcList *L = &lc_lc.l[LL_LODL];
                for (int i = 0; i < L->n; i++) { pp(0, lc_name(L, i)); callN(N_REQUEST_IPL, 1); }
                LOGI("LC: requested %d distant-light IPLs", L->n);
                lc_loc = 1;
                lc_water(1);   // the game starts with the Los Santos water grid
            }
        }
    }
    if (!lc_stage && now > 8000 && now - lc_chk > 1000) {   // fly out of one city into the other: swap the map (after the start check)
        lc_chk = now;
        pi(0, player_ped()); pi(1, 1); callN(N_GET_ENTITY_COORDS, 2); V3 p = rv();
        int want = -1;
        if (lc_loc == 1 && p.x < 3300.0f) want = 0;
        else if (lc_loc == 0 && p.x > 4300.0f && p.y < -300.0f && p.y > -6300.0f) want = 1;
        if (want >= 0 && now - lc_last > 15000) {
            LOGI("LC: auto map swap to %s at %.0f %.0f", want ? "Liberty City" : "Los Santos", p.x, p.y);
            lc_dest = want; lc_soft = 1; lc_stage = 1; lc_last = now;
        }
    }
    if (!lc_stage) return;
    switch (lc_stage) {
    case 1:
        snprintf(lc_msg, sizeof lc_msg, "Switching map...");
        if (lc_soft) { lc_t0 = now; lc_stage = 2; break; }
        pi(0, 800); callN(LCN_FADE_OUT, 1); lc_t0 = now; lc_stage = 2; break;
    case 2: {
        if (!lc_soft && now - lc_t0 < 900) break;
        if (!lc_ls.ok && !lc_load_level(&lc_ls, "Los Santos")) { lc_abort("Levels/Los Santos not found"); break; }
        if (!lc_lc.ok && !lc_load_level(&lc_lc, "Liberty City")) { lc_abort("Levels/Liberty City not found"); break; }
        int veh = player_veh(); lc_ent = veh ? veh : player_ped();
        if (!lc_soft) { pi(0, lc_ent); pi(1, 1); callN(N_FREEZE_ENTITY_POSITION, 2); }
        lc_plan_n = 0; lc_step = 0; lc_item = 0;
        if (lc_loc == 0) lc_plan_unload(&lc_ls, 1); else lc_plan_unload(&lc_lc, 0);
        if (lc_dest == 1) lc_plan_load(&lc_lc, 0); else lc_plan_load(&lc_ls, 1);
        lc_loc = -1; lc_stage = 3; break;
    }
    case 3:
        if (lc_step >= lc_plan_n) { lc_stage = 4; break; }
        if (lc_run_step(200)) { lc_step++; lc_item = 0; }
        snprintf(lc_msg, sizeof lc_msg, "Switching map... %d/%d", lc_step, lc_plan_n);
        break;
    case 4:
        lc_water(lc_dest == 1);
        if (lc_soft) { lc_t0 = now; lc_stage = 5; break; }
        if (lc_dest == 1) { lc_dx = 7552.72f; lc_dy = -2851.3f; lc_dz = 6.08f; pi(0, 3); pi(1, 0); pi(2, 0); callN(LCN_ADD_CLOCK, 3); }
        else { lc_dx = -1037.446f; lc_dy = -2737.821f; lc_dz = 20.168f; pi(0, -3); pi(1, 0); pi(2, 0); callN(LCN_ADD_CLOCK, 3); }
        lc_t0 = now; lc_stage = 5; break;
    case 5:
        if (!lc_soft) {
            teleport_to(lc_dx, lc_dy, lc_dz);          // keeps requesting collision around the destination
            if (now - lc_t0 < 4000) break;
            pi(0, lc_ent); pi(1, 0); callN(N_FREEZE_ENTITY_POSITION, 2);
            pi(0, 800); callN(LCN_FADE_IN, 1);
        }
        lc_loc = lc_dest; lc_stage = 0;
        snprintf(lc_msg, sizeof lc_msg, "%s", lc_loc == 1 ? "You are in Liberty City" : "You are in Los Santos");
        notify("%s", lc_msg);
        break;
    }
}
static void sub_lc(void) {
    m_title("Liberty City");
    if (!lc_msg[0]) snprintf(lc_msg, sizeof lc_msg, "%s", lc_loc == 1 ? "You are in Liberty City" : "You are in Los Santos");
    m_break(lc_msg);
    if (m_opt("Travel to Liberty City (airport)")) lc_travel(1);
    if (m_opt("Travel to Los Santos (airport)")) lc_travel(0);
    if (m_opt("Reload Levels files")) {
        if (!lc_stage) { lc_free_level(&lc_ls); lc_free_level(&lc_lc); notify("Levels will be re-read on next travel"); }
    }
    m_break("Levels folder: mods_manager/Levels");
}
