// veh_persist.c - Fast proximity auto-spawn (guarded against hangs/crashes)
#define VP_MAX          32
#define VP_SPAWN_DIST   140.0f
#define VP_DESPAWN_DIST 230.0f

typedef struct {
    char name[48];
    u32 hash;
    float x, y, z, h;
    int active;
    int entity;
} VP_Entry;

static VP_Entry vp_list[VP_MAX];
static int vp_n = 0, vp_loaded = 0, vp_sel = 0;
static int vp_prox_on = 1;
static int vp_q[VP_MAX], vp_q_head = 0, vp_q_tail = 0;
static int vp_cur_slot = -1, vp_stream_t0 = 0, vp_boot_t = 0;
static int vp_tick_guard = 0;

static float vp_strtof(const char *s, char **endp) {
    while (*s == ' ' || *s == '\t') s++;
    int neg = 0;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') s++;
    double val = 0.0;
    const char *start = s;
    while (*s >= '0' && *s <= '9') { val = val * 10.0 + (*s - '0'); s++; }
    if (*s == '.') {
        s++;
        double frac = 0.1;
        while (*s >= '0' && *s <= '9') { val += (*s - '0') * frac; frac *= 0.1; s++; }
    }
    if (*s == 'e' || *s == 'E') {
        s++;
        int eneg = 0, expv = 0;
        if (*s == '-') { eneg = 1; s++; }
        else if (*s == '+') s++;
        while (*s >= '0' && *s <= '9') { expv = expv * 10 + (*s - '0'); s++; }
        double p = 1.0;
        for (int i = 0; i < expv; i++) p *= 10.0;
        val = eneg ? (val / p) : (val * p);
    }
    if (endp) *endp = (s == start) ? (char *)start : (char *)s;
    return (float)(neg ? -val : val);
}

static u32 vp_strtou32(const char *s) {
    while (*s == ' ' || *s == '\t') s++;
    u32 v = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10u + (u32)(*s - '0'); s++; }
    return v;
}

static int vp_icmp(const char *a, const char *b) {
    while (*a && *b) {
        char ca = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a;
        char cb = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (ca != cb) return (int)(u8)ca - (int)(u8)cb;
        a++; b++;
    }
    return (int)(u8)*a - (int)(u8)*b;
}

static float vp_d2(V3 a, float x, float y, float z) {
    float dx = a.x - x, dy = a.y - y, dz = a.z - z;
    return dx * dx + dy * dy + dz * dz;
}

static int vp_gar_dir(char *out, size_t n) {
    out[0] = 0;
    gar_dir(out, n);
    return out[0] != 0;
}

static void vp_idx_path(char *out, size_t n) {
    char d[400];
    if (!vp_gar_dir(d, sizeof d)) { out[0] = 0; return; }
    snprintf(out, n, "%s/persistent_index.txt", d);
}

static void vp_save_idx(void) {
    char d[400], p[600];
    if (!vp_gar_dir(d, sizeof d)) return;
    const char *md = mm_dir();
    if (md && *md) mkdir(md, 0777);
    if (g_dir && *g_dir) mkdir(g_dir, 0777);
    mkdir(d, 0777);
    vp_idx_path(p, sizeof p);
    if (!p[0]) return;
    FILE *f = fopen(p, "w");
    if (!f) return;
    for (int i = 0; i < vp_n; i++) {
        if (!vp_list[i].active) continue;
        fprintf(f, "%u|%.4f|%.4f|%.4f|%.4f|%s\n",
                vp_list[i].hash, vp_list[i].x, vp_list[i].y, vp_list[i].z, vp_list[i].h, vp_list[i].name);
    }
    fclose(f);
}

static void vp_load_idx(void) {
    if (vp_loaded) return;
    vp_loaded = 1; vp_n = 0;
    char p[600]; vp_idx_path(p, sizeof p);
    if (!p[0]) return;
    FILE *f = fopen(p, "r");
    if (!f) return;
    char line[320];
    while (vp_n < VP_MAX && fgets(line, sizeof line, f)) {
        char *nl = strchr(line, '\n'); if (nl) *nl = 0;
        char *p1 = strchr(line, '|'); if (!p1) continue; *p1++ = 0;
        VP_Entry e = {0};
        e.hash = vp_strtou32(line);
        if (!e.hash) continue;

        char *t = p1, *end;
        e.x = vp_strtof(t, &end); if (end == t || *end != '|') continue; t = end + 1;
        e.y = vp_strtof(t, &end); if (end == t || *end != '|') continue; t = end + 1;
        e.z = vp_strtof(t, &end); if (end == t || *end != '|') continue; t = end + 1;
        e.h = vp_strtof(t, &end); if (end == t || *end != '|') continue;

        const char *nm = end + 1;
        snprintf(e.name, sizeof e.name, "%s", *nm ? nm : "veh");
        e.active = 1;
        vp_list[vp_n++] = e;
    }
    fclose(f);
}

static void vp_clean_name(const char *src, char *dst, size_t n) {
    size_t k = 0;
    for (; src && *src && k + 1 < n; src++) {
        char c = *src;
        if (c == '/' || c == '\\' || c == '|' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>') c = '_';
        dst[k++] = c;
    }
    dst[k] = 0;
    if (!k) snprintf(dst, n, "veh_%d", vp_n + 1);
}

static int vp_find(const char *name) {
    for (int i = 0; i < vp_n; i++)
        if (vp_list[i].active && !vp_icmp(vp_list[i].name, name)) return i;
    return -1;
}

static int vp_in_queue(int idx) {
    for (int i = vp_q_head; i < vp_q_tail; i++)
        if (vp_q[i] == idx) return 1;
    return vp_cur_slot == idx;
}

static void vp_enqueue(int idx) {
    if (idx < 0 || idx >= vp_n || vp_in_queue(idx)) return;
    if (vp_q_tail >= VP_MAX) {
        int cnt = vp_q_tail - vp_q_head;
        for (int i = 0; i < cnt; i++) vp_q[i] = vp_q[vp_q_head + i];
        vp_q_head = 0; vp_q_tail = cnt;
        if (vp_q_tail >= VP_MAX) return;
    }
    vp_q[vp_q_tail++] = idx;
}

static void vp_save_veh(int veh, const char *raw_name) {
    if (!veh || !N1(N_DOES_ENTITY_EXIST, veh)) { notify("~r~Get in a vehicle first"); return; }
    char clean[48], tag[64];
    vp_clean_name(raw_name, clean, sizeof clean);
    snprintf(tag, sizeof tag, "vp_%s", clean);
    if (!save_xml(veh, tag)) return;

    V3 pos = ent_coords(veh);
    float hdg = ent_heading(veh);
    int idx = vp_find(clean);
    if (idx < 0) {
        if (vp_n >= VP_MAX) { notify("~r~Max %d saved", VP_MAX); return; }
        idx = vp_n++;
    }
    snprintf(vp_list[idx].name, sizeof vp_list[idx].name, "%s", clean);
    vp_list[idx].hash = (u32)N1(N_GET_ENTITY_MODEL, veh);
    vp_list[idx].x = pos.x; vp_list[idx].y = pos.y; vp_list[idx].z = pos.z; vp_list[idx].h = hdg;
    vp_list[idx].active = 1;
    vp_list[idx].entity = veh;
    set_mission(veh);
    vp_save_idx();
    notify("Saved: ~b~%s", clean);
}

static void vp_kb_save(const char *s) { vp_save_veh(player_veh(), s); }
static void vp_kb_rename(const char *s) {
    if (vp_sel < 0 || vp_sel >= vp_n || !vp_list[vp_sel].active) return;
    char clean[48], d[400], op[600], np[600];
    vp_clean_name(s, clean, sizeof clean);
    if (!vp_gar_dir(d, sizeof d)) return;
    snprintf(op, sizeof op, "%s/vp_%s.xml", d, vp_list[vp_sel].name);
    snprintf(np, sizeof np, "%s/vp_%s.xml", d, clean);
    rename(op, np);
    snprintf(vp_list[vp_sel].name, sizeof vp_list[vp_sel].name, "%s", clean);
    vp_save_idx();
    notify("Renamed: ~b~%s", clean);
}

static void vp_unsave(int idx) {
    if (idx < 0 || idx >= vp_n || !vp_list[idx].active) return;
    if (vp_list[idx].entity && N1(N_DOES_ENTITY_EXIST, vp_list[idx].entity)) delete_vehicle(vp_list[idx].entity);
    char d[400], p[600];
    if (vp_gar_dir(d, sizeof d)) {
        snprintf(p, sizeof p, "%s/vp_%s.xml", d, vp_list[idx].name);
        remove(p);
    }
    vp_list[idx].entity = 0;
    vp_list[idx].active = 0;
    vp_save_idx();
    notify("Unsaved ~b~%s", vp_list[idx].name);
}

static void vp_spawn_now(int idx) {
    if (idx < 0 || idx >= vp_n) return;
    VP_Entry *e = &vp_list[idx];
    if (!e->active || !e->hash) return;

    pi(0, (int)e->hash); pf(1, e->x); pf(2, e->y); pf(3, e->z); pf(4, e->h); pi(5, 0); pi(6, 1); pi(7, 0);
    callN(N_CREATE_VEHICLE, 8);
    int veh = ri();
    if (!veh || !N1(N_DOES_ENTITY_EXIST, veh)) return;

#ifdef N_SET_ENTITY_COORDS
    pi(0, veh); pf(1, e->x); pf(2, e->y); pf(3, e->z); pi(4, 0); pi(5, 0); pi(6, 0); pi(7, 1);
    callN(N_SET_ENTITY_COORDS, 8);
#endif
    N1i1f(N_SET_ENTITY_HEADING, veh, e->h);
    N1i1f(N_SET_VEHICLE_ON_GROUND_PROPERLY, veh, 5.0f);
    set_mission(veh);
    N2(N_SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER, veh, 1);
    N2(N_SET_VEHICLE_IS_STOLEN, veh, 0);
    N2(N_SET_VEHICLE_NEEDS_TO_BE_HOTWIRED, veh, 0);

    char d[400], path[600];
    if (vp_gar_dir(d, sizeof d)) {
        snprintf(path, sizeof path, "%s/vp_%s.xml", d, e->name);
        if (load_file(path) && xml_buf[0]) apply_xml(veh, xml_buf);
    }
    fix_vehicle(veh);
    N1(N_SET_MODEL_AS_NO_LONGER_NEEDED, (int)e->hash);
    e->entity = veh;
}

static void vp_despawn_all(void) {
    for (int i = 0; i < vp_n; i++) {
        if (vp_list[i].entity && N1(N_DOES_ENTITY_EXIST, vp_list[i].entity)) delete_vehicle(vp_list[i].entity);
        vp_list[i].entity = 0;
    }
    vp_q_head = vp_q_tail = 0;
    vp_cur_slot = -1;
}

static void sub_vp_entry(void) {
    vp_load_idx();
    if (vp_sel < 0 || vp_sel >= vp_n || !vp_list[vp_sel].active) { m_opt("~c~Empty"); return; }
    VP_Entry *e = &vp_list[vp_sel];
    m_title(e->name);
    if (m_opt("Update Spot & Tuning Here")) vp_save_veh(player_veh(), e->name);
    if (m_opt("Set / Rename Name")) kb_start("Name", e->name, 40, vp_kb_rename);
    if (m_opt("~r~Unsave Vehicle")) { vp_unsave(vp_sel); m_pop(); }
}

static void sub_vp_main(void) {
    vp_load_idx();
    m_title("Vehicle Persistence");
    if (m_toggle("Auto Proximity Spawn/Despawn", vp_prox_on)) {
        vp_prox_on ^= 1;
        if (!vp_prox_on) vp_despawn_all();
    }
    if (m_opt("Save Current Vehicle (Set Name)")) {
        if (!player_veh()) notify("~r~Get in a vehicle first");
        else kb_start("Vehicle Name", "", 40, vp_kb_save);
    }
    m_break("---Saved Vehicles---");
    int cnt = 0;
    for (int i = 0; i < vp_n; i++) {
        if (!vp_list[i].active) continue;
        cnt++;
        int live = vp_list[i].entity && N1(N_DOES_ENTITY_EXIST, vp_list[i].entity);
        char lbl[80];
        snprintf(lbl, sizeof lbl, "%s %s", vp_list[i].name, live ? "~g~[Active]" : "~c~[Far]");
        if (m_sub(lbl, sub_vp_entry)) vp_sel = i;
    }
    if (!cnt) m_opt("~c~(none saved)");
}

void vp_root_entry(void) { m_sub("Vehicle Persistence", sub_vp_main); }

void veh_persist_tick(int now) {
    if (vp_tick_guard) return;
    vp_tick_guard = 1;

    if (!vp_boot_t) vp_boot_t = now;
    if (now - vp_boot_t < 12000 || !vp_prox_on) { vp_tick_guard = 0; return; }

    vp_load_idx();
    if (vp_n <= 0) { vp_tick_guard = 0; return; }

    int ped = player_ped();
    if (!ped || !N1(N_DOES_ENTITY_EXIST, ped)) { vp_tick_guard = 0; return; }
    int cur_veh = player_veh();
    V3 ppos = ent_coords(ped);

    for (int i = 0; i < vp_n; i++) {
        VP_Entry *e = &vp_list[i];
        if (!e->active || !e->hash) continue;
        if (e->entity && !N1(N_DOES_ENTITY_EXIST, e->entity)) e->entity = 0;

        float d2 = vp_d2(ppos, e->x, e->y, e->z);
        if (!e->entity && d2 <= VP_SPAWN_DIST * VP_SPAWN_DIST && model_ok(e->hash)) {
            vp_enqueue(i);
        } else if (e->entity && d2 >= VP_DESPAWN_DIST * VP_DESPAWN_DIST && cur_veh != e->entity) {
            delete_vehicle(e->entity);
            e->entity = 0;
        }
    }

    if (vp_cur_slot >= 0 && vp_cur_slot < vp_n) {
        VP_Entry *se = &vp_list[vp_cur_slot];
        if (!se->active || se->entity) {
            vp_cur_slot = -1;
        } else if (N1(N_HAS_MODEL_LOADED, (int)se->hash)) {
            vp_spawn_now(vp_cur_slot);
            vp_cur_slot = -1;
        } else if (now - vp_stream_t0 > 8000) {
            N1(N_SET_MODEL_AS_NO_LONGER_NEEDED, (int)se->hash);
            vp_cur_slot = -1;
        }
    }

    if (vp_cur_slot < 0 && vp_q_head < vp_q_tail) {
        int next = vp_q[vp_q_head++];
        if (next >= 0 && next < vp_n && vp_list[next].active && !vp_list[next].entity) {
            vp_cur_slot = next;
            vp_stream_t0 = now;
            N1(N_REQUEST_MODEL, (int)vp_list[next].hash);
        }
    }

    vp_tick_guard = 0;
}
