static void sub_stance(void);
// Vehicle section: spawner (game classes + add-ons), Menyoo Customs, vehicle options, saved vehicles (Menyoo XML).
// Included at the end of menyoo.c (same translation unit).
#include "vehlist.h"

// ------------------------------------------------------------------ settings
static int s_delete_old = 1, s_autosit = 1, s_upgraded = 0, s_invincible = 0, s_persistent = 1;
static int s_plate_type = -1;  // -1 = leave game default
static char s_plate_text[16] = "";

// ------------------------------------------------------------------ name tables
static const char *const k_class_names[23] = {
    "Compacts", "Sedans", "SUVs", "Coupes", "Muscle", "Sports Classics", "Sports", "Super", "Motorcycles", "Offroad",
    "Industrial", "Utility", "Vans", "Bicycles", "Boats", "Helicopters", "Planes", "Service", "Emergency", "Military",
    "Commercial", "Trains", "Open Wheel" };
static const char *const k_wheel_types[] = { "Sport", "Muscle", "Lowrider", "SUV", "Offroad", "Tuner", "Bike", "High End",
    "Benny's Original", "Benny's Bespoke", "Open Wheel", "Street", "Track" };
static const char *const k_tints[] = { "None", "Pure Black", "Dark Smoke", "Light Smoke", "Stock", "Limo", "Green" };
static const char *const k_plates[] = { "Blue on White 1", "Yellow on Black", "Yellow on Blue", "Blue on White 2", "Blue on White 3", "Yankton" };
static const char *const k_xenon[] = { "Default", "White", "Blue", "Electric Blue", "Mint Green", "Lime Green", "Yellow",
    "Golden Shower", "Orange", "Red", "Pony Pink", "Hot Pink", "Purple", "Blacklight" };
typedef struct { const char *n; u8 r, g, b; } NamedRGB;
static const NamedRGB k_neon[] = { {"White", 222, 222, 255}, {"Blue", 2, 21, 255}, {"Electric Blue", 3, 83, 255},
    {"Mint Green", 0, 255, 140}, {"Lime Green", 94, 255, 1}, {"Yellow", 255, 255, 0}, {"Golden Shower", 255, 150, 5},
    {"Orange", 255, 62, 0}, {"Red", 255, 1, 1}, {"Pony Pink", 255, 50, 100}, {"Hot Pink", 255, 5, 190},
    {"Purple", 35, 1, 255}, {"Blacklight", 15, 3, 255} };
typedef struct { const char *n; short v; } NamedPaint;
static const NamedPaint k_classic[] = { {"Black",0},{"Carbon Black",147},{"Graphite",1},{"Anthracite Black",11},{"Black Steel",2},
    {"Dark Steel",3},{"Silver",4},{"Bluish Silver",5},{"Rolled Steel",6},{"Shadow Silver",7},{"Stone Silver",8},{"Midnight Silver",9},
    {"Cast Iron Silver",10},{"Red",27},{"Torino Red",28},{"Formula Red",29},{"Lava Red",150},{"Blaze Red",30},{"Grace Red",31},
    {"Garnet Red",32},{"Sunset Red",33},{"Cabernet Red",34},{"Wine Red",143},{"Candy Red",35},{"Hot Pink",135},{"Pfister Pink",137},
    {"Salmon Pink",136},{"Sunrise Orange",36},{"Orange",38},{"Bright Orange",138},{"Gold",37},{"Bronze",90},{"Yellow",88},
    {"Race Yellow",89},{"Dew Yellow",91},{"Dark Green",49},{"Racing Green",50},{"Sea Green",51},{"Olive Green",52},
    {"Bright Green",53},{"Gasoline Green",54},{"Lime Green",92},{"Hunter Green",144},{"Pea Green",125},{"Green",139},
    {"Midnight Blue",141},{"Galaxy Blue",61},{"Dark Blue",62},{"Saxon Blue",63},{"Blue",64},{"Mariner Blue",65},
    {"Harbor Blue",66},{"Diamond Blue",67},{"Surf Blue",68},{"Nautical Blue",69},{"Racing Blue",73},{"Ultra Blue",70},
    {"Light Blue",74},{"Baby Blue",87},{"Slate Blue",81},{"Police Blue",127},{"Epsilon Blue",157},{"Flourescent Blue",140},
    {"Midnight Galaxy Blue",146},{"Chocolate Brown",96},{"Bison Brown",101},{"Creek Brown",95},{"Feltzer Brown",94},
    {"Maple Brown",97},{"Beechwood Brown",103},{"Sienna Brown",104},{"Saddle Brown",98},{"Moss Brown",100},
    {"Woodbeech Brown",102},{"Straw Brown",99},{"Sandy Brown",105},{"Bleached Brown",106},{"Dark Brown",115},
    {"Champagne",93},{"Schafter Purple",71},{"Spinnaker Purple",72},{"Midnight Purple",142},{"Bright Purple",145},
    {"Cream",107},{"Ice White",111},{"Frost White",112},{"Pure White",134} };
static const NamedPaint k_matte[] = { {"Black",12},{"Gray",13},{"Light Gray",14},{"Ice White",131},{"Blue",83},{"Dark Blue",82},
    {"Midnight Blue",84},{"Midnight Purple",149},{"Schafter Purple",148},{"Red",39},{"Dark Red",40},{"Orange",41},
    {"Yellow",42},{"Lime Green",55},{"Green",128},{"Forest Green",151},{"Foliage Green",155},{"Olive Drab",152},
    {"Dark Earth",153},{"Desert Tan",154},{"Brown",129} };
static const NamedPaint k_metals[] = { {"Brushed Steel",117},{"Brushed Black Steel",118},{"Brushed Aluminium",119},
    {"Pure Gold",158},{"Brushed Gold",159},{"Pearlescent Steel",18},{"Chrome",120},{"Default Alloy",156} };
static const NamedPaint k_util[] = { {"Black",15},{"Black Poly",16},{"Dark Silver",17},{"Gun Metal",19},{"Shadow Silver",20},
    {"Red",43},{"Bright Red",44},{"Garnet Red",45},{"Dark Green",56},{"Green",57},{"Dark Blue",75},{"Midnight Blue",76},
    {"Blue",77},{"Sea Foam Blue",78},{"Lightning Blue",79},{"Maui Blue Poly",80},{"Bright Blue",81},{"Brown",108},
    {"Medium Brown",109},{"Light Brown",110},{"Off White",122} };
static const NamedPaint k_worn[] = { {"Black",21},{"Graphite",22},{"Silver Grey",23},{"Silver",24},{"Bluish Silver",25},
    {"Shadow Silver",26},{"Red",46},{"Golden Red",47},{"Dark Red",48},{"Dark Green",58},{"Green",59},{"Sea Wash",60},
    {"Dark Blue",85},{"Blue",86},{"Baby Blue",87},{"Honey Beige",113},{"Brown",114},{"Dark Brown",115},{"Straw Beige",116},
    {"Off White",121},{"Orange",123},{"Light Orange",124},{"Taxi Yellow",126},{"Pale Orange",130},{"White",132},
    {"Army Olive Green",133} };
static const char *const k_slot_labels[49] = {
    "CMOD_MOD_SPO","CMOD_BUM_1","CMOD_BUM_4","CMOD_MOD_SKI","CMOD_MOD_MUF","CMOD_MOD_CHA","CMOD_MOD_GRL","CMOD_MOD_HOD",
    "CMOD_MOD_FEN","CMOD_MOD_FEN","CMOD_MOD_ROF","CMOD_MOD_ENG","CMOD_MOD_BRA","CMOD_MOD_TRN","CMOD_MOD_HRN","CMOD_MOD_SUS",
    "CMOD_MOD_ARM","","CMOD_MOD_TUR","","","","CMOD_MOD_LGT","CMOD_MOD_WHEM","CMOD_WHE0_1",
    "CMM_MOD_S0","CMM_MOD_S1","CMM_MOD_S2","CMM_MOD_S3","CMM_MOD_S4","CMM_MOD_S5","CMM_MOD_S6","CMM_MOD_S7","CMM_MOD_S8",
    "CMM_MOD_S9","CMM_MOD_S10","CMM_MOD_S11","CMM_MOD_S12","CMM_MOD_S13","CMM_MOD_S14","CMM_MOD_S15","CMM_MOD_S16",
    "CMM_MOD_S17","CMM_MOD_S18","CMM_MOD_S19","CMM_MOD_S20","CMM_MOD_S21","CMM_MOD_S22","CMM_MOD_S23" };
static const char *const k_slot_names[49] = { "Spoiler","Front Bumper","Rear Bumper","Side Skirt","Exhaust","Chassis","Grille",
    "Hood","Fender","Right Fender","Roof","Engine","Brakes","Transmission","Horns","Suspension","Armor","Unknown 17","Turbo",
    "Unknown 19","Tyre Smoke","Unknown 21","Xenon Lights","Front Wheels","Back Wheels","Plate Holder","Vanity Plates",
    "Trim Design","Ornaments","Dashboard","Dial Design","Door Speakers","Seats","Steering Wheel","Shift Lever","Plaques",
    "Speakers","Trunk","Hydraulics","Engine Block","Air Filter","Struts","Arch Cover","Aerials","Trim","Tank","Windows",
    "Unknown 47","Livery" };

// ------------------------------------------------------------------ helpers
static void set_mission(int veh) { N3(N_SET_ENTITY_AS_MISSION_ENTITY, veh, 1, 1); }
static void delete_vehicle(int veh) {
    if (!veh || !N1(N_DOES_ENTITY_EXIST, veh)) return;
    set_mission(veh);
    u64 slot = (u32)veh; pp(0, &slot); callN(N_DELETE_VEHICLE, 1);
}
static V3 ent_coords(int e) { pi(0, e); pi(1, 1); callN(N_GET_ENTITY_COORDS, 2); return rv(); }
static float ent_heading(int e) { return N1f(N_GET_ENTITY_HEADING, e); }
static void fix_vehicle(int veh) {
    N1(N_SET_VEHICLE_FIXED, veh); N1(N_SET_VEHICLE_DEFORMATION_FIXED, veh);
    N1i1f(N_SET_VEHICLE_DIRT_LEVEL, veh, 0.0f);
    N1i1f(N_SET_VEHICLE_ENGINE_HEALTH, veh, 1000.0f); N1i1f(N_SET_VEHICLE_BODY_HEALTH, veh, 1000.0f);
    N1i1f(N_SET_VEHICLE_PETROL_TANK_HEALTH, veh, 1000.0f);
}
static void set_invincible(int veh, int on) {
    N2(N_SET_ENTITY_INVINCIBLE, veh, on);
    for (int i = 0; i < 9; i++) pi(i, i == 0 ? veh : on); callN(N_SET_ENTITY_PROOFS, 9);
    N2(N_SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED, veh, !on);
    N2(N_SET_VEHICLE_STRONG, veh, on);
    N2(N_SET_VEHICLE_TYRES_CAN_BURST, veh, !on);
}
static int num_mods(int veh, int slot) { return N2(N_GET_NUM_VEHICLE_MODS, veh, slot); }
static void max_upgrade(int veh) {
    N2(N_SET_VEHICLE_MOD_KIT, veh, 0);
    for (int s = 0; s < 49; s++) {
        if (s >= 17 && s <= 24) continue;     // toggles + wheels keep their look
        if (s == 14 || s == 48) continue;     // keep horn and livery
        int n = num_mods(veh, s);
        if (n > 0) N4(N_SET_VEHICLE_MOD, veh, s, n - 1, 0);
    }
    N3(N_TOGGLE_VEHICLE_MOD, veh, 18, 1);
    N3(N_TOGGLE_VEHICLE_MOD, veh, 22, 1);
    N2(N_SET_VEHICLE_TYRES_CAN_BURST, veh, 0);
    N2(N_SET_VEHICLE_WINDOW_TINT, veh, 1);
}
static const char *slot_name(int veh, int slot) {
    static char b[64];
    if (veh) {
        pi(0, veh); pi(1, slot); callN(N_GET_MOD_SLOT_NAME, 2);
        const char *s = rs();
        if (s && *s && strcmp(s, "NULL")) {
            const char *t = label_text(s);
            snprintf(b, sizeof b, "%s", t ? t : s);
            return b;
        }
    }
    const char *t = (slot >= 0 && slot < 49 && *k_slot_labels[slot]) ? label_text(k_slot_labels[slot]) : 0;
    snprintf(b, sizeof b, "%s", t ? t : (slot >= 0 && slot < 49 ? k_slot_names[slot] : "Mod"));
    return b;
}
static const char *mod_name(int veh, int slot, int i) {
    static char b[64];
    if (i < 0) return "Stock";
    pi(0, veh); pi(1, slot); pi(2, i); callN(N_GET_MOD_TEXT_LABEL, 3);
    const char *s = rs();
    const char *t = (s && *s) ? label_text(s) : 0;
    if (t) snprintf(b, sizeof b, "%s", t);
    else snprintf(b, sizeof b, "%s %d", slot < 49 ? k_slot_names[slot] : "Mod", i + 1);
    return b;
}
static void lowercase(char *s) { for (; *s; s++) if (*s >= 'A' && *s <= 'Z') *s = (char)(*s + 32); }

// ------------------------------------------------------------------ vehicle database
typedef struct { u32 hash; char model[24]; char name[32]; u8 cls; } VehEnt;
static VehEnt vdb[1100];
static int vdb_n, vdb_built, vdb_cnt[23];
#define ADDON_MAX 2000
#define REPL_MAX 512
static VehEnt addons[ADDON_MAX];
static int addons_n;
static int vdb_has(u32 h) { for (int i = 0; i < vdb_n; i++) if (vdb[i].hash == h) return 1; return 0; }
static void fill_entry(VehEnt *e, const char *model, u32 h) {
    snprintf(e->model, sizeof e->model, "%s", model);
    e->hash = h;
    e->cls = (u8)N1(N_GET_VEHICLE_CLASS_FROM_NAME, (int)h);
    pi(0, (int)h); callN(N_GET_DISPLAY_NAME_FROM_VEHICLE_MODEL, 1);
    const char *dn = rs();
    const char *t = (dn && *dn && strcmp(dn, "CARNOTFOUND")) ? label_text(dn) : 0;
    snprintf(e->name, sizeof e->name, "%s", t ? t : model);
}
// models that spawn without a shader effect (assets incomplete in this port): invisible, used to crash
static char broken_buf[400];
#define BROKEN_FILE mm_path(broken_buf, sizeof broken_buf, "menyooStuff/broken_models.txt")
static u32 broken_m[64]; static int broken_n, broken_loaded;
static volatile u32 *sp_vlg; static int sp_vlg_tried;
static void broken_load(void) {
    if (broken_loaded) return; broken_loaded = 1;
    FILE *f = fopen(BROKEN_FILE, "r"); if (!f) return;
    char l[64]; while (broken_n < 64 && fgets(l, sizeof l, f)) { u32 h = (u32)strtoul(l, 0, 16); if (h) broken_m[broken_n++] = h; }
    fclose(f);
}
static int model_broken(u32 h) { broken_load(); for (int i = 0; i < broken_n; i++) if (broken_m[i] == h) return 1; return 0; }
static void broken_add(u32 h, const char *name) {
    if (model_broken(h) || broken_n >= 64) return;
    broken_m[broken_n++] = h;
    FILE *f = fopen(BROKEN_FILE, "a"); if (f) { fprintf(f, "%08x %s\n", h, name); fclose(f); }
}
static u32 vlg_hits(void) {
#ifndef HOST_TEST
    if (!sp_vlg_tried) { sp_vlg_tried = 1; void *h = dlopen("libfuel.so", 2); if (h) sp_vlg = (volatile u32 *)dlsym(h, "fuel_vlights_guard"); }
#endif
    return sp_vlg ? sp_vlg[0] : 0;
}
static int chk_veh, chk_t0, chk_stage, chk_bg; static u32 chk_hits, chk_hash; static char chk_name[40];
// the lights guard counts hits for EVERY vehicle without a shader effect. Remember when it last fired so a spawn
// next to another invisible vehicle is not blamed for it (that used to mark healthy models as unavailable).
static u32 bg_hits; static int bg_t;
static int bg_recent(int now) { return bg_t && now - bg_t < 4000; }
static void bg_update(int now) { u32 h = vlg_hits(); if (h != bg_hits) { bg_hits = h; bg_t = now; } }
static void noload_n_reset(void);
static void broken_clear(void) { broken_n = 0; broken_loaded = 1; remove(BROKEN_FILE); noload_n_reset(); }
static void spawn_check_tick(int now) {
    if (!chk_veh) { bg_update(now); return; }
    if (!N1(N_DOES_ENTITY_EXIST, chk_veh)) { chk_veh = 0; return; }
    if (now - chk_t0 < 1500) return;
    u32 d = vlg_hits() - chk_hits;
    LOGI("spawn check: %s lights-guard hits in 1.5 s = %u%s", chk_name, d, chk_bg ? " (other vehicle was already hitting: not conclusive)" : "");
    if (d > 15 && chk_bg) {
        notify("~y~%s~s~: cannot tell if it is complete (another vehicle without effects nearby). Not marked.", chk_name);
    } else if (d > 15) {
        broken_add(chk_hash, chk_name);
        delete_vehicle(chk_veh);
        notify("~r~%s~s~ is missing files in this port (invisible). Deleted and marked unavailable.", chk_name);
    }
    chk_veh = 0;
}

// vehicles whose model file is only a placeholder: mods_manager/empty_models.txt, written by Mods > Find empty vehicles
static u32 empty_m[1024]; static int empty_n, empty_loaded;
static void empty_load(void) {
    if (empty_loaded) return; empty_loaded = 1;
    char p[400]; FILE *f = fopen(mm_path(p, sizeof p, "empty_models.txt"), "r"); if (!f) return;
    char l[160];
    while (empty_n < 1024 && fgets(l, sizeof l, f)) {
        if (l[0] == '#' || l[0] == '\n' || l[0] == '\r') continue;
        char m[48]; int n = 0; while (l[n] && l[n] != ' ' && l[n] != '\n' && l[n] != '\r' && n < 47) { m[n] = l[n]; n++; } m[n] = 0;
        lowercase(m); if (n) empty_m[empty_n++] = joaat(m);
    }
    fclose(f);
    LOGI("empty models: %d placeholder vehicle(s) hidden", empty_n);
}
static int model_empty(u32 h) { empty_load(); for (int i = 0; i < empty_n; i++) if (empty_m[i] == h) return 1; return 0; }
static int model_ok(u32 h) { return N1(N_IS_MODEL_IN_CDIMAGE, (int)h) && N1(N_IS_MODEL_A_VEHICLE, (int)h); }
static void addon_add(const char *m) {
    char model[24]; int n = 0;
    while (*m == ' ' || *m == '\t') m++;
    while (*m && *m != '\r' && *m != '\n' && *m != ',' && *m != ';' && *m != '|' && *m != ' ' && n < 23) model[n++] = *m++;
    model[n] = 0;
    if (!n || addons_n >= ADDON_MAX) return;
    lowercase(model);
    u32 h = joaat(model);
    for (int i = 0; i < addons_n; i++) if (addons[i].hash == h) return;
    if (!model_ok(h)) { LOGI("addon %s not in cdimage", model); return; }
    if (model_empty(h)) { LOGI("addon %s hidden (placeholder files)", model); return; }
    fill_entry(&addons[addons_n++], model, h);
}
// "replace" mods from the launcher (game/mods_manager/replace/*.txt): vanilla models with modded files
typedef struct { VehEnt e; char title[40]; } ReplEnt;
static ReplEnt repl[REPL_MAX];
static int repl_n, repl_loaded;
static void repl_load(void) {
    if (repl_loaded) return;
    repl_loaded = 1;
    char dir[600], cwd[512];
    if (!getcwd(cwd, sizeof cwd)) return;
    snprintf(dir, sizeof dir, "%s/mods_manager/replace", cwd);
    DIR *d = opendir(dir);
    if (!d) { LOGI("replace mods: no folder %s", dir); return; }
    struct dirent *de;
    while ((de = readdir(d)) && repl_n < REPL_MAX) {
        size_t L = strlen(de->d_name);
        if (L < 5 || strcmp(de->d_name + L - 4, ".txt")) continue;
        char path[900]; snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
        FILE *f = fopen(path, "r"); if (!f) continue;
        char line[512], title[40] = "", models[8][24]; int nm = 0, enabled = 0;
        while (fgets(line, sizeof line, f)) {
            char *nl = strchr(line, '\n'); if (nl) *nl = 0;
            nl = strchr(line, '\r'); if (nl) *nl = 0;
            if (!strncmp(line, "title=", 6)) snprintf(title, sizeof title, "%s", line + 6);
            else if (!strncmp(line, "enabled=", 8)) enabled = line[8] == '1';
            else if (!strncmp(line, "file=", 5) && nm < 8) {
                char *m = line + 5; size_t ml = strlen(m);
                if (ml < 5 || strcasecmp(m + ml - 4, ".yft")) continue;
                m[ml - 4] = 0; ml -= 4;
                if (ml > 3 && !strcasecmp(m + ml - 3, "_hi")) continue;
                lowercase(m);
                int dup = 0; for (int k = 0; k < nm; k++) if (!strcmp(models[k], m)) dup = 1;
                if (!dup) snprintf(models[nm++], 24, "%s", m);
            }
        }
        fclose(f);
        if (!enabled) continue;
        for (int k = 0; k < nm && repl_n < REPL_MAX; k++) {
            u32 h = joaat(models[k]);
            if (!model_ok(h)) { LOGI("replace mod %s: %s is not a vehicle model", title, models[k]); continue; }
            int dup = 0; for (int i = 0; i < repl_n; i++) if (repl[i].e.hash == h) dup = 1;
            if (dup) continue;
            fill_entry(&repl[repl_n].e, models[k], h);
            snprintf(repl[repl_n].title, sizeof repl[repl_n].title, "%s", title[0] ? title : de->d_name);
            repl_n++;
        }
    }
    closedir(d);
    LOGI("replace mods: %d replaced vehicle model(s)", repl_n);
}

static void build_vdb(void) {
    if (vdb_built) return;
    vdb_built = 1;
    for (int i = 0; i < K_VEHICLES && vdb_n < 1100; i++) {
        u32 h = joaat(k_vehicles[i]);
        if (vdb_has(h) || !model_ok(h) || model_empty(h)) continue;
        fill_entry(&vdb[vdb_n], k_vehicles[i], h);
        if (vdb[vdb_n].cls < 23) vdb_cnt[vdb[vdb_n].cls]++;
        vdb_n++;
    }
    // add-ons: launcher registry (DLCPACK|pack|model[,model...]) and menyooStuff/addons.txt (one model per line)
    char reg1[400], reg2[400];
    const char *regs[] = { mm_path(reg1, sizeof reg1, "mods_backup/mods_registry.txt"),
                           mm_path(reg2, sizeof reg2, "menyooStuff/addons.txt"), 0 };
    for (int k = 0; regs[k]; k++) {
        FILE *f = fopen(regs[k], "r");
        if (!f) continue;
        char line[512];
        while (fgets(line, sizeof line, f)) {
            if (line[0] == '#') continue;
            if (!strncmp(line, "DLCPACK|", 8)) {
                char *p = strchr(line + 8, '|');
                if (!p) continue;
                p++;
                while (*p && *p != '\n') {
                    addon_add(p);
                    while (*p && *p != ',' && *p != ';' && *p != '|' && *p != '\n') p++;
                    if (*p == ',' || *p == ';' || *p == '|') p++;
                }
            } else if (k == 1) addon_add(line);
        }
        fclose(f);
    }
    // sort names in each class (simple insertion sort by display name)
    for (int i = 1; i < vdb_n; i++) {
        VehEnt t = vdb[i]; int j = i - 1;
        while (j >= 0 && strcasecmp(vdb[j].name, t.name) > 0) { vdb[j + 1] = vdb[j]; j--; }
        vdb[j + 1] = t;
    }
    LOGI("vehicle db: %d vanilla models, %d add-ons", vdb_n, addons_n);
    repl_load();
}

// ------------------------------------------------------------------ spawning (state machine across frames)
static u32 sp_hash; static int sp_state, sp_t0, sp_now; static char sp_name[40];
static char *sp_xml;      // malloc-free: points into xml_buf when spawning a saved vehicle
static char xml_buf[262144];
static void apply_xml(int veh, const char *doc);
// models that did not stream in within 10 s: asking again only jams the streamer (session only)
static u32 noload_m[32]; static int noload_n;
static void noload_n_reset(void) { noload_n = 0; }
static int model_noload(u32 h) { for (int i = 0; i < noload_n; i++) if (noload_m[i] == h) return 1; return 0; }
static void spawn_request(u32 hash, const char *name, char *xml) {
    if (sp_state && sp_hash != hash) N1(N_SET_MODEL_AS_NO_LONGER_NEEDED, (int)sp_hash);   // drop the unfinished request
    if (model_noload(hash)) { notify("~r~%s~s~ does not load in this port (missing files). Restart the game to try again.", name); return; }
    if (!model_ok(hash)) { notify("~r~Model invalid:~s~ %s", name); return; }
    if (model_empty(hash)) { notify("~r~%s~s~ has only placeholder files in this port (no model).", name); return; }
    if (model_broken(hash)) { notify("~r~%s~s~ is marked unavailable (incomplete files in this port). Remove it from menyooStuff/broken_models.txt to try again.", name); return; }
    sp_hash = hash; sp_state = 1; sp_t0 = -1; sp_xml = xml;
    snprintf(sp_name, sizeof sp_name, "%s", name);
}
static void do_spawn(void) {
    int ped = player_ped();
    int old = player_veh();
    float speed = old ? N1f(N_GET_ENTITY_SPEED, old) : 0.0f;
    V3 pos; float hdg;
    if (old) { pos = ent_coords(old); hdg = ent_heading(old); }
    else if (s_autosit) { pos = ent_coords(ped); hdg = ent_heading(ped); }
    else { pi(0, ped); pf(1, 0); pf(2, 5.0f); pf(3, 0); callN(N_GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, 4); pos = rv(); hdg = ent_heading(ped) + 90.0f; }
    if (old && s_delete_old && N3(N_GET_PED_IN_VEHICLE_SEAT, old, -1, 0) == ped) delete_vehicle(old);
    pi(0, (int)sp_hash); pf(1, pos.x); pf(2, pos.y); pf(3, pos.z); pf(4, hdg); pi(5, 0); pi(6, 1); pi(7, 0);
    callN(N_CREATE_VEHICLE, 8);
    int veh = ri();
    LOGI("CREATE_VEHICLE %s hash=%08x -> %d", sp_name, sp_hash, veh);
    if (!veh || !N1(N_DOES_ENTITY_EXIST, veh)) { notify("~r~Spawn failed:~s~ %s", sp_name); return; }
    N1i1f(N_SET_VEHICLE_ON_GROUND_PROPERLY, veh, 5.0f);
    N1i1f(N_SET_ENTITY_HEADING, veh, hdg);
    N2(N_SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER, veh, 1);
    N2(N_SET_VEHICLE_IS_STOLEN, veh, 0);
    N2(N_SET_VEHICLE_NEEDS_TO_BE_HOTWIRED, veh, 0);
    N2(N_SET_VEHICLE_MOD_KIT, veh, 0);
    if (s_persistent) set_mission(veh);
    if (s_autosit || old) {
        N3(N_SET_PED_INTO_VEHICLE, ped, veh, -1);
        N4(N_SET_VEHICLE_ENGINE_ON, veh, 1, 1, 0);
        if (speed > 1.0f) N1i1f(N_SET_VEHICLE_FORWARD_SPEED, veh, speed);
    }
    if (s_upgraded) max_upgrade(veh);
    if (s_invincible) set_invincible(veh, 1);
    if (s_plate_type >= 0) N2(N_SET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, veh, s_plate_type);
    if (s_plate_text[0]) { pi(0, veh); pp(1, s_plate_text); callN(N_SET_VEHICLE_NUMBER_PLATE_TEXT, 2); }
    if (sp_xml) apply_xml(veh, sp_xml);
    N1(N_SET_MODEL_AS_NO_LONGER_NEEDED, (int)sp_hash);
    notify("Spawned ~b~%s", sp_name);
    chk_veh = veh; chk_t0 = sp_now; chk_hits = vlg_hits(); chk_hash = sp_hash; chk_bg = bg_recent(sp_now);
    snprintf(chk_name, sizeof chk_name, "%s", sp_name);
}
static void spawn_tick(int now) {
    sp_now = now;
    spawn_check_tick(now);
    if (!sp_state) return;
    if (sp_t0 < 0) sp_t0 = now;
    N1(N_REQUEST_MODEL, (int)sp_hash);
    if (N1(N_HAS_MODEL_LOADED, (int)sp_hash)) { sp_state = 0; do_spawn(); sp_xml = 0; return; }
    if (now - sp_t0 > 10000) {
        sp_state = 0; sp_xml = 0;
        N1(N_SET_MODEL_AS_NO_LONGER_NEEDED, (int)sp_hash);     // release the stuck request, otherwise later models queue behind it
        if (noload_n < 32) noload_m[noload_n++] = sp_hash; LOGI("spawn: model %08x not loaded after 10 s (IS_MODEL_VALID=%d IS_MODEL_A_VEHICLE=%d)", sp_hash, N1(N_IS_MODEL_VALID, (int)sp_hash), N1(N_IS_MODEL_A_VEHICLE, (int)sp_hash)); notify("~r~Model did not load:~s~ %s", sp_name); }
}

// ------------------------------------------------------------------ spawner menus
static int cat_cls;
static void sub_category(void) {
    m_title(k_class_names[cat_cls]);
    for (int i = 0; i < vdb_n; i++)
        if (vdb[i].cls == cat_cls && m_opt(vdb[i].name)) spawn_request(vdb[i].hash, vdb[i].name, 0);
}

// ---- automatic add-on detection: walk the game's archetype pool (every model the game registered,
// including mounted DLC packs) and keep vehicles that are not in the vanilla list.
#ifdef D_ARCH_POOL
static int arch_scan_i = -1, arch_scan_done, arch_found;
static int (*fz_tracking)(void); static int (*fz_is_addon)(u32); static int fz_tried;
static int addon_filter_out(u32 h) {    // 1 = vehicle is known vanilla (libfuel saw it come from a vanilla vehicles.meta)
    if (!fz_tried) {
        fz_tried = 1;
#ifndef HOST_TEST
        void *lib = dlopen("libfuel.so", 2);
        if (lib) { fz_tracking = dlsym(lib, "mods_addon_tracking"); fz_is_addon = dlsym(lib, "mods_is_addon_vehicle"); }
#endif
    }
    return fz_tracking && fz_is_addon && fz_tracking() && !fz_is_addon(h);
}
static void arch_scan_start(void) { if (arch_scan_i < 0 && !arch_scan_done) arch_scan_i = 0; }
static void arch_scan_tick(void) {
    if (arch_scan_i < 0 || arch_scan_done) return;
    build_vdb();
    u64 arr = *(volatile u64 *)(g_base + D_ARCH_POOL);
    int count = *(volatile int *)(g_base + D_ARCH_POOL + 8);
    u64 stride = *(volatile u64 *)(g_base + D_ARCH_POOL + 0x18);
    u64 mask = *(volatile u64 *)(g_base + D_ARCH_POOL + 0x30);
    if (!arr || !mask || count <= 0 || count > 1000000 || stride == 0 || stride > 64) { arch_scan_done = 1; LOGI("arch scan: pool not ready"); return; }
    int end = arch_scan_i + 2000; if (end > count) end = count;
    for (int i = arch_scan_i; i < end; i++) {
        if (!((((volatile u32 *)mask)[i >> 5] >> (i & 31)) & 1)) continue;
        u64 a = *(volatile u64 *)(arr + stride * (u64)i);
        if (!a) continue;
        u32 h = *(volatile u32 *)(a + 0x18);
        if (!h || !N1(N_IS_MODEL_A_VEHICLE, (int)h) || vdb_has(h)) continue;
        if (addon_filter_out(h)) {      // newer vanilla DLC vehicle missing from our list: put it in its class
            if (vdb_n < 1100) {
                pi(0, (int)h); callN(N_GET_DISPLAY_NAME_FROM_VEHICLE_MODEL, 1);
                const char *dn = rs();
                char model[24]; snprintf(model, sizeof model, "%s", (dn && *dn && strcmp(dn, "CARNOTFOUND")) ? dn : "vehicle");
                lowercase(model);
                fill_entry(&vdb[vdb_n], model, h);
                if (vdb[vdb_n].cls < 23) vdb_cnt[vdb[vdb_n].cls]++;
                vdb_n++;
            }
            continue;
        }
        int dup = 0;
        for (int k = 0; k < addons_n; k++) if (addons[k].hash == h) { dup = 1; break; }
        if (dup || addons_n >= ADDON_MAX) continue;
        pi(0, (int)h); callN(N_GET_DISPLAY_NAME_FROM_VEHICLE_MODEL, 1);
        const char *dn = rs();
        char model[24]; snprintf(model, sizeof model, "%s", (dn && *dn && strcmp(dn, "CARNOTFOUND")) ? dn : "addon");
        lowercase(model);
        fill_entry(&addons[addons_n++], model, h);
        arch_found++;
    }
    arch_scan_i = end;
    if (end >= count) { arch_scan_done = 1; LOGI("arch scan: %d archetypes, %d new add-on vehicles", count, arch_found); }
}
static int arch_scan_busy(void) { return arch_scan_i >= 0 && !arch_scan_done; }
#else
static void arch_scan_start(void) {}
static void arch_scan_tick(void) {}
static int arch_scan_busy(void) { return 0; }
#endif
static void sub_addons(void) {
    m_title("Add-on Vehicles");
    arch_scan_start();
    if (arch_scan_busy()) m_break("~y~Searching for add-ons...");
    if (!addons_n && !repl_n) { m_opt(arch_scan_busy() ? "..." : "(none found)"); return; }
    for (int i = 0; i < addons_n; i++) {
        char b[64]; snprintf(b, sizeof b, "%s ~c~(%s)", addons[i].name, addons[i].model);
        if (m_opt(b)) spawn_request(addons[i].hash, addons[i].name, 0);
    }
    if (repl_n) {
        m_break("Replaced vehicles");
        for (int i = 0; i < repl_n; i++) {
            char b[96]; snprintf(b, sizeof b, "%s ~c~(%s)", repl[i].title, repl[i].e.model);
            if (m_opt(b)) spawn_request(repl[i].e.hash, repl[i].title, 0);
        }
    }
}
static void kb_plate(const char *s) { snprintf(s_plate_text, 9, "%s", s); }
static void kb_model(const char *s) {
    char m[32]; snprintf(m, sizeof m, "%s", s); lowercase(m);
    u32 h = (m[0] == '0' && m[1] == 'x') ? (u32)strtoul(m, 0, 16) : joaat(m);
    spawn_request(h, m, 0);
}
static const char *get_plate_type(int i) { return i == 0 ? "Default" : k_plates[i - 1]; }
static int s_plate_pt;
static void apply_plate_pt(int i) { s_plate_type = i - 1; }
static void sub_spawn_settings(void) {
    m_title("Spawn Settings");
    if (m_opt("Reset unavailable vehicles")) { broken_clear(); notify("Unavailable list cleared"); }
    if (m_toggle("Delete Old Vehicle", s_delete_old)) s_delete_old ^= 1;
    if (m_toggle("Auto-Sit In Vehicle", s_autosit)) s_autosit ^= 1;
    if (m_toggle("Spawn Pre-Upgraded", s_upgraded)) s_upgraded ^= 1;
    if (m_toggle("Spawn Invincible", s_invincible)) s_invincible ^= 1;
    if (m_toggle("Spawn Persistent", s_persistent)) s_persistent ^= 1;
    m_break("---Plate---");
    s_plate_pt = s_plate_type + 1;
    m_list("Type", &s_plate_pt, 7, get_plate_type, apply_plate_pt);
    char b[48]; snprintf(b, sizeof b, "Text: %s", s_plate_text[0] ? s_plate_text : "(default)");
    if (m_opt(b)) kb_start("Plate", s_plate_text, 8, kb_plate);
}
static void sub_garage(void);
static void sub_spawner(void) {
    build_vdb(); arch_scan_start();
    m_title("Vehicles");
    m_sub("Spawn Settings", sub_spawn_settings);
    m_sub("Saved Vehicles", sub_garage);
    char b[48]; snprintf(b, sizeof b, "Add-on Vehicles (%d)", addons_n + repl_n);
    m_sub(b, sub_addons);
    static const int cars[] = { 7, 6, 5, 3, 4, 9, 2, 1, 0, 22 }, ind[] = { 12, 20, 10, 11, 17, 21 }, oth[] = { 18, 19, 8, 13, 16, 15, 14 };
    m_break("---Cars---");
    for (unsigned i = 0; i < sizeof cars / sizeof cars[0]; i++)
        if (vdb_cnt[cars[i]] && m_sub(k_class_names[cars[i]], sub_category)) cat_cls = cars[i];
    m_break("---Industrial---");
    for (unsigned i = 0; i < sizeof ind / sizeof ind[0]; i++)
        if (vdb_cnt[ind[i]] && m_sub(k_class_names[ind[i]], sub_category)) cat_cls = ind[i];
    m_break("---Others---");
    for (unsigned i = 0; i < sizeof oth / sizeof oth[0]; i++)
        if (vdb_cnt[oth[i]] && m_sub(k_class_names[oth[i]], sub_category)) cat_cls = oth[i];
    if (m_opt("Random Vehicle") && vdb_n) {
        int i = (N0(N_GET_GAME_TIMER) * 7919u) % (u32)vdb_n;
        spawn_request(vdb[i].hash, vdb[i].name, 0);
    }
    if (m_opt("~b~Input~s~ Model")) kb_start("Model", "", 30, kb_model);
}

// ------------------------------------------------------------------ Menyoo Customs
static int ms_veh, ms_slot;
static int need_veh(void) {
    ms_veh = player_veh();
    if (!ms_veh) { m_opt("~c~Get in a vehicle first"); return 0; }
    N2(N_SET_VEHICLE_MOD_KIT, ms_veh, 0);
    return 1;
}
static void sub_modslot(void) {
    if (!need_veh()) return;
    m_title(slot_name(ms_veh, ms_slot));
    int curm = N2(N_GET_VEHICLE_MOD, ms_veh, ms_slot);
    int var = N2(N_GET_VEHICLE_MOD_VARIATION, ms_veh, ms_slot);
    int n = num_mods(ms_veh, ms_slot);
    if (m_tick("Stock", curm < 0)) pi(0, ms_veh), pi(1, ms_slot), callN(N_REMOVE_VEHICLE_MOD, 2);
    for (int i = 0; i < n; i++)
        if (m_tick(mod_name(ms_veh, ms_slot, i), curm == i)) N4(N_SET_VEHICLE_MOD, ms_veh, ms_slot, i, var);
}
static void mod_slot_entries(int from, int to) {
    for (int s = from; s <= to; s++) {
        if (s >= 17 && s <= 22) continue;
        if (s == 23 || s == 24) continue;
        if (num_mods(ms_veh, s) <= 0) continue;
        if (m_sub(slot_name(ms_veh, s), sub_modslot)) ms_slot = s;
    }
}
static void sub_bennys(void) {
    if (!need_veh()) return;
    m_title("Benny's");
    mod_slot_entries(25, 48);
}
static int wt_idx;
static const char *get_wheel_type(int i) { return k_wheel_types[i]; }
static void apply_wheel_type(int i) { N2(N_SET_VEHICLE_WHEEL_TYPE, ms_veh, i); }
static int smoke_idx;
static const char *get_neon_name(int i) { return k_neon[i].n; }
static void apply_smoke(int i) { N3(N_TOGGLE_VEHICLE_MOD, ms_veh, 20, 1); N4(N_SET_VEHICLE_TYRE_SMOKE_COLOR, ms_veh, k_neon[i].r, k_neon[i].g, k_neon[i].b); }
static void sub_wheels(void) {
    if (!need_veh()) return;
    m_title("Wheels");
    wt_idx = N1(N_GET_VEHICLE_WHEEL_TYPE, ms_veh);
    if (wt_idx < 0 || wt_idx > 12) wt_idx = 0;
    m_list("Wheel Type", &wt_idx, 13, get_wheel_type, apply_wheel_type);
    if (num_mods(ms_veh, 23) > 0 && m_sub("Front Wheels", sub_modslot)) ms_slot = 23;
    if (N1(N_GET_VEHICLE_CLASS, ms_veh) == 8 && num_mods(ms_veh, 24) > 0 && m_sub("Back Wheels", sub_modslot)) ms_slot = 24;
    int fw = N2(N_GET_VEHICLE_MOD, ms_veh, 23), var = N2(N_GET_VEHICLE_MOD_VARIATION, ms_veh, 23);
    if (m_toggle("Custom Tyres", var)) { N4(N_SET_VEHICLE_MOD, ms_veh, 23, fw, !var); if (N1(N_GET_VEHICLE_CLASS, ms_veh) == 8) N4(N_SET_VEHICLE_MOD, ms_veh, 24, N2(N_GET_VEHICLE_MOD, ms_veh, 24), !var); }
    int bp = !N1(N_GET_VEHICLE_TYRES_CAN_BURST, ms_veh);
    if (m_toggle("Bulletproof Tyres", bp)) N2(N_SET_VEHICLE_TYRES_CAN_BURST, ms_veh, bp);
    int dr = N1(N_GET_DRIFT_TYRES_SET, ms_veh);
    if (m_toggle("Low Grip (Drift) Tyres", dr)) N2(N_SET_DRIFT_TYRES, ms_veh, !dr);
    int ts = N2(N_IS_TOGGLE_MOD_ON, ms_veh, 20);
    if (m_toggle("Tyre Smoke", ts)) N3(N_TOGGLE_VEHICLE_MOD, ms_veh, 20, !ts);
    m_list("Tyre Smoke Colour", &smoke_idx, (int)(sizeof k_neon / sizeof k_neon[0]), get_neon_name, apply_smoke);
}

// paints
static int pt_target;      // 0 primary 1 secondary 2 pearl 3 wheels 4 interior 5 dashboard
static const NamedPaint *pt_list; static int pt_n; static const char *pt_title;
static int paint_get(int t) {
    int a, b;
    if (t <= 1) { out2(N_GET_VEHICLE_COLOURS, ms_veh, &a, &b); return t == 0 ? a : b; }
    if (t <= 3) { out2(N_GET_VEHICLE_EXTRA_COLOURS, ms_veh, &a, &b); return t == 2 ? a : b; }
    u64 s = 0; pi(0, ms_veh); pp(1, &s); callN(t == 4 ? N_GET_VEHICLE_EXTRA_COLOUR_5 : N_GET_VEHICLE_EXTRA_COLOUR_6, 2);
    return (int)(u32)s;
}
static void paint_set(int t, int v) {
    int a, b;
    if (t <= 1) {
        N1(t == 0 ? N_CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR : N_CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR, ms_veh);
        out2(N_GET_VEHICLE_COLOURS, ms_veh, &a, &b);
        if (t == 0) a = v; else b = v;
        N3(N_SET_VEHICLE_COLOURS, ms_veh, a, b);
    } else if (t <= 3) {
        out2(N_GET_VEHICLE_EXTRA_COLOURS, ms_veh, &a, &b);
        if (t == 2) a = v; else b = v;
        N3(N_SET_VEHICLE_EXTRA_COLOURS, ms_veh, a, b);
    } else N2(t == 4 ? N_SET_VEHICLE_EXTRA_COLOUR_5 : N_SET_VEHICLE_EXTRA_COLOUR_6, ms_veh, v);
}
static void sub_paint_list(void) {
    if (!need_veh()) return;
    m_title(pt_title);
    int c = paint_get(pt_target);
    for (int i = 0; i < pt_n; i++)
        if (m_tick(pt_list[i].n, c == pt_list[i].v)) paint_set(pt_target, pt_list[i].v);
}
static void paint_cat(const char *name, const NamedPaint *l, int n) {
    if (m_sub(name, sub_paint_list)) { pt_list = l; pt_n = n; pt_title = name; }
}
#define CAT(name, arr) paint_cat(name, arr, (int)(sizeof arr / sizeof arr[0]))
static int rgb_target;  // 0 primary 1 secondary 2 neon 3 tyre smoke
static void sub_rgb(void) {
    if (!need_veh()) return;
    static const char *const t[] = { "Custom Primary", "Custom Secondary", "Neon Colour", "Tyre Smoke Colour" };
    m_title(t[rgb_target]);
    int r, g, b;
    u64 o[] = { N_GET_VEHICLE_CUSTOM_PRIMARY_COLOUR, N_GET_VEHICLE_CUSTOM_SECONDARY_COLOUR, N_GET_VEHICLE_NEON_COLOUR, N_GET_VEHICLE_TYRE_SMOKE_COLOR };
    u64 so[] = { N_SET_VEHICLE_CUSTOM_PRIMARY_COLOUR, N_SET_VEHICLE_CUSTOM_SECONDARY_COLOUR, N_SET_VEHICLE_NEON_COLOUR, N_SET_VEHICLE_TYRE_SMOKE_COLOR };
    out3(o[rgb_target], ms_veh, &r, &g, &b);
    int ch = 0;
    ch |= m_int("Red", &r, 0, 255, 5);
    ch |= m_int("Green", &g, 0, 255, 5);
    ch |= m_int("Blue", &b, 0, 255, 5);
    m_break("---Presets---");
    for (unsigned i = 0; i < sizeof k_neon / sizeof k_neon[0]; i++)
        if (m_tick(k_neon[i].n, r == k_neon[i].r && g == k_neon[i].g && b == k_neon[i].b)) { r = k_neon[i].r; g = k_neon[i].g; b = k_neon[i].b; ch = 1; }
    if (ch) { if (rgb_target == 3) N3(N_TOGGLE_VEHICLE_MOD, ms_veh, 20, 1); N4(so[rgb_target], ms_veh, r, g, b); }
}
static void sub_paint_target(void) {
    if (!need_veh()) return;
    static const char *const t[] = { "Primary", "Secondary", "Pearlescent", "Wheels", "Interior", "Dashboard" };
    m_title(t[pt_target]);
    if (pt_target <= 1) {
        CAT("Classic / Metallic", k_classic); CAT("Matte", k_matte); CAT("Metals", k_metals);
        CAT("Util", k_util); CAT("Worn", k_worn);
        if (m_sub("Custom RGB", sub_rgb)) rgb_target = pt_target;
    } else if (pt_target == 2) { CAT("Pearlescent", k_classic); }
    else { CAT("Classic / Metallic", k_classic); CAT("Matte", k_matte); CAT("Metals", k_metals); }
}
static void sub_paints(void) {
    if (!need_veh()) return;
    m_title("Paints");
    static const char *const t[] = { "Primary", "Secondary", "Pearlescent", "Wheels", "Interior", "Dashboard" };
    for (int i = 0; i < 6; i++) if (m_sub(t[i], sub_paint_target)) pt_target = i;
}
static void sub_neons(void) {
    if (!need_veh()) return;
    m_title("Neon Lights");
    static const char *const side[] = { "Left", "Right", "Front", "Back" };
    int all = 1;
    for (int i = 0; i < 4; i++) {
        int on = N2(N_GET_VEHICLE_NEON_ENABLED, ms_veh, i);
        all &= on;
        if (m_toggle(side[i], on)) N3(N_SET_VEHICLE_NEON_ENABLED, ms_veh, i, !on);
    }
    if (m_toggle("All", all)) for (int i = 0; i < 4; i++) N3(N_SET_VEHICLE_NEON_ENABLED, ms_veh, i, !all);
    if (m_sub("Colour", sub_rgb)) rgb_target = 2;
}
static void sub_extras(void) {
    if (!need_veh()) return;
    m_title("Extras");
    int any = 0;
    for (int i = 0; i <= 20; i++) {
        if (!N2(N_DOES_EXTRA_EXIST, ms_veh, i)) continue;
        any = 1;
        char b[24]; snprintf(b, sizeof b, "Extra %d", i);
        int on = N2(N_IS_VEHICLE_EXTRA_TURNED_ON, ms_veh, i);
        if (m_toggle(b, on)) N3(N_SET_VEHICLE_EXTRA, ms_veh, i, on);   // 3rd param = disable
    }
    if (!any) m_opt("~c~No extras on this vehicle");
}
static int xenon_idx, tint_idx, plate_idx, liv_idx, liv2_idx;
static const char *get_xenon(int i) { return k_xenon[i]; }
static void apply_xenon(int i) { N3(N_TOGGLE_VEHICLE_MOD, ms_veh, 22, 1); N2(N_SET_VEHICLE_XENON_LIGHT_COLOR_INDEX, ms_veh, i == 0 ? 255 : i - 1); }
static const char *get_tint(int i) { return k_tints[i]; }
static void apply_tint(int i) { N2(N_SET_VEHICLE_WINDOW_TINT, ms_veh, i); }
static const char *get_plate(int i) { return k_plates[i]; }
static void apply_plate(int i) { N2(N_SET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, ms_veh, i); }
static const char *get_num(int i) { static char b[16]; snprintf(b, sizeof b, "%d", i + 1); return b; }
static void apply_livery(int i) { N2(N_SET_VEHICLE_LIVERY, ms_veh, i); }
static void apply_livery2(int i) { N2(N_SET_VEHICLE_LIVERY2, ms_veh, i); }
static void kb_vplate(const char *s) { int v = player_veh(); if (v) { pi(0, v); pp(1, s); callN(N_SET_VEHICLE_NUMBER_PLATE_TEXT, 2); } }
static float pw_mult = 1.0f; static int pw_veh;
static float ts_mult = 0.0f;
static void sub_customs(void) {
    if (!need_veh()) return;
    m_title("Menyoo Customs");
    if (m_opt("Max Upgrade")) { max_upgrade(ms_veh); notify("Vehicle maxed out"); }
    if (m_opt("Fix & Wash")) fix_vehicle(ms_veh);
    m_sub("Benny's Lowrider Mods", sub_bennys);
    m_sub("Wheels", sub_wheels);
    mod_slot_entries(0, 16);
    m_sub("Paints", sub_paints);
    m_sub("Neon Lights", sub_neons);
    m_sub("Extras", sub_extras);
    int lc = N1(N_GET_VEHICLE_LIVERY_COUNT, ms_veh);
    if (lc > 0) { liv_idx = N1(N_GET_VEHICLE_LIVERY, ms_veh); m_list("Livery", &liv_idx, lc, get_num, apply_livery); }
    int lc2 = N1(N_GET_VEHICLE_LIVERY2_COUNT, ms_veh);
    if (lc2 > 0) { liv2_idx = N1(N_GET_VEHICLE_LIVERY2, ms_veh); m_list("Roof Livery", &liv2_idx, lc2, get_num, apply_livery2); }
    int turbo = N2(N_IS_TOGGLE_MOD_ON, ms_veh, 18);
    if (m_toggle("Turbo", turbo)) N3(N_TOGGLE_VEHICLE_MOD, ms_veh, 18, !turbo);
    int xen = N2(N_IS_TOGGLE_MOD_ON, ms_veh, 22);
    if (m_toggle("Xenon Lights", xen)) N3(N_TOGGLE_VEHICLE_MOD, ms_veh, 22, !xen);
    int xc = N1(N_GET_VEHICLE_XENON_LIGHT_COLOR_INDEX, ms_veh);
    xenon_idx = (xc < 0 || xc > 12) ? 0 : xc + 1;
    m_list("Xenon Colour", &xenon_idx, 14, get_xenon, apply_xenon);
    tint_idx = N1(N_GET_VEHICLE_WINDOW_TINT, ms_veh); if (tint_idx < 0 || tint_idx > 6) tint_idx = 0;
    m_list("Window Tint", &tint_idx, 7, get_tint, apply_tint);
    plate_idx = N1(N_GET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, ms_veh); if (plate_idx < 0 || plate_idx > 5) plate_idx = 0;
    m_list("Plate Type", &plate_idx, 6, get_plate, apply_plate);
    pi(0, ms_veh); callN(N_GET_VEHICLE_NUMBER_PLATE_TEXT, 1);
    char pb[48]; snprintf(pb, sizeof pb, "Plate Text: %s", rs() ? rs() : "");
    if (m_opt(pb)) kb_start("Plate", "", 8, kb_vplate);
    if (pw_veh != ms_veh) { pw_veh = ms_veh; pw_mult = 1.0f; ts_mult = 0.0f; }
    m_float("Horse Power Multiplier", &pw_mult, 1.0f, 50.0f, 0.5f, 1);
    if (m_float("Top Speed Boost (%)", &ts_mult, 0.0f, 500.0f, 10.0f, 0)) N1i1f(N_MODIFY_VEHICLE_TOP_SPEED, ms_veh, ts_mult);
}

// ------------------------------------------------------------------ vehicle options
static int o_invinc, o_autofix, o_autoflip, o_seatbelt, o_hornboost, o_slidy, o_invis, o_nograv;
static int last_invinc_veh;
static void sub_doors(void) {
    if (!need_veh()) return;
    m_title("Doors");
    static const char *const d[] = { "Front Left", "Front Right", "Back Left", "Back Right", "Hood", "Trunk" };
    for (int i = 0; i < 6; i++) {
        pi(0, ms_veh); pi(1, i); callN(N_GET_VEHICLE_DOOR_ANGLE_RATIO, 2);
        int open = rf(0) > 0.05f;
        if (m_toggle(d[i], open)) { if (open) N3(N_SET_VEHICLE_DOOR_SHUT, ms_veh, i, 0); else N4(N_SET_VEHICLE_DOOR_OPEN, ms_veh, i, 0, 0); }
    }
    if (m_opt("Open All")) for (int i = 0; i < 6; i++) N4(N_SET_VEHICLE_DOOR_OPEN, ms_veh, i, 0, 0);
    if (m_opt("Close All")) N2(N_SET_VEHICLE_DOORS_SHUT, ms_veh, 0);
    int lock = N1(N_GET_VEHICLE_DOOR_LOCK_STATUS, ms_veh) >= 2;
    if (m_toggle("Locked", lock)) N2(N_SET_VEHICLE_DOORS_LOCKED, ms_veh, lock ? 1 : 2);
}
static void sub_vehopts(void) {
    m_title("Vehicle Options");
    ms_veh = player_veh();
    if (m_opt("Fix & Wash") && ms_veh) fix_vehicle(ms_veh);
    m_sub("Vehicle Spawner", sub_spawner);
    m_sub("Menyoo Customs", sub_customs);
    m_sub("Stance", sub_stance);
    m_sub("Doors", sub_doors);
    if (m_toggle("Invincibility (Looped)", o_invinc)) { o_invinc ^= 1; if (!o_invinc && ms_veh) set_invincible(ms_veh, 0); }
    if (m_toggle("Invisibility", o_invis)) { o_invis ^= 1; if (ms_veh) N3(N_SET_ENTITY_VISIBLE, ms_veh, !o_invis, 0); }
    if (m_toggle("Auto-Repair", o_autofix)) o_autofix ^= 1;
    if (m_toggle("Auto-Flip", o_autoflip)) o_autoflip ^= 1;
    if (m_toggle("Seatbelt", o_seatbelt)) {
        o_seatbelt ^= 1;
        if (!o_seatbelt) { int p = player_ped(); N3(N_SET_PED_CONFIG_FLAG, p, 32, 1); N2(N_SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, p, 0); }
    }
    if (m_toggle("Race Boost On Horn", o_hornboost)) o_hornboost ^= 1;
    if (m_toggle("Slidy Tyres", o_slidy)) { o_slidy ^= 1; if (ms_veh) N2(N_SET_VEHICLE_REDUCE_GRIP, ms_veh, o_slidy); }
    if (m_toggle("No Gravity", o_nograv)) { o_nograv ^= 1; if (ms_veh) N2(N_SET_VEHICLE_GRAVITY, ms_veh, !o_nograv); }
    int eng = ms_veh ? N1(N_GET_IS_VEHICLE_ENGINE_RUNNING, ms_veh) : 0;
    if (m_toggle("Engine", eng) && ms_veh) N4(N_SET_VEHICLE_ENGINE_ON, ms_veh, !eng, 1, 1);
    if (m_opt("Flip Upright") && ms_veh) {
        V3 r; pi(0, ms_veh); pi(1, 2); callN(N_GET_ENTITY_ROTATION, 2); r = rv();
        pi(0, ms_veh); pf(1, 0); pf(2, 0); pf(3, r.z); pi(4, 2); pi(5, 1); callN(N_SET_ENTITY_ROTATION, 6);
        N1i1f(N_SET_VEHICLE_ON_GROUND_PROPERLY, ms_veh, 5.0f);
    }
    if (m_opt("Delete Vehicle") && ms_veh) delete_vehicle(ms_veh);
}

// ------------------------------------------------------------------ saved vehicles (Menyoo XML)
static char gar_files[200][64];
static int gar_n, gar_sel, gar_t;
static char gar_path[160];
static void gar_dir(char *out, size_t n) { snprintf(out, n, "%s/Vehicle", g_dir); }
static void gar_refresh(void) {
    char d[400]; gar_dir(d, sizeof d);
    mkdir(mm_dir(), 0777);
    mkdir(g_dir, 0777); mkdir(d, 0777);
    gar_n = 0;
    DIR *dir = opendir(d);
    if (!dir) return;
    struct dirent *e;
    while ((e = readdir(dir)) && gar_n < 200) {
        size_t l = strlen(e->d_name);
        if (l < 5 || l > 63 || strcasecmp(e->d_name + l - 4, ".xml")) continue;
        memcpy(gar_files[gar_n], e->d_name, l - 4); gar_files[gar_n][l - 4] = 0; gar_n++;
    }
    closedir(dir);
    for (int i = 1; i < gar_n; i++) {   // sort
        char t[64]; memcpy(t, gar_files[i], 64); int j = i - 1;
        while (j >= 0 && strcasecmp(gar_files[j], t) > 0) { memcpy(gar_files[j + 1], gar_files[j], 64); j--; }
        memcpy(gar_files[j + 1], t, 64);
    }
}
static const char *xml_bool(int b) { return b ? "true" : "false"; }
static int save_xml(int veh, const char *name) {
    char d[400], path[600]; gar_dir(d, sizeof d);
    gar_refresh();
    snprintf(path, sizeof path, "%s/%s.xml", d, name);
    FILE *f = fopen(path, "w");
    if (!f) { notify("~r~Cannot write~s~ %s", path); return 0; }
    int a, b, c;
    fprintf(f, "<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?>\n<Vehicle menyoo_ver=\"0.9998b\">\n");
    fprintf(f, "\t<ModelHash>0x%x</ModelHash>\n\t<InitialHandle>%d</InitialHandle>\n\t<VehicleProperties>\n\t\t<Colours>\n",
            (u32)N1(N_GET_ENTITY_MODEL, veh), veh);
    out2(N_GET_VEHICLE_COLOURS, veh, &a, &b);
    fprintf(f, "\t\t\t<Primary>%d</Primary>\n\t\t\t<Secondary>%d</Secondary>\n", a, b);
    out2(N_GET_VEHICLE_EXTRA_COLOURS, veh, &a, &b);
    fprintf(f, "\t\t\t<Pearl>%d</Pearl>\n\t\t\t<Rim>%d</Rim>\n", a, b);
    out3(N_GET_VEHICLE_MOD_COLOR_1, veh, &a, &b, &c);
    fprintf(f, "\t\t\t<Mod1_a>%d</Mod1_a>\n\t\t\t<Mod1_b>%d</Mod1_b>\n\t\t\t<Mod1_c>%d</Mod1_c>\n", a, b, c);
    out2(N_GET_VEHICLE_MOD_COLOR_2, veh, &a, &b);
    fprintf(f, "\t\t\t<Mod2_a>%d</Mod2_a>\n\t\t\t<Mod2_b>%d</Mod2_b>\n", a, b);
    int c1 = N1(N_GET_IS_VEHICLE_PRIMARY_COLOUR_CUSTOM, veh), c2 = N1(N_GET_IS_VEHICLE_SECONDARY_COLOUR_CUSTOM, veh);
    fprintf(f, "\t\t\t<IsPrimaryColourCustom>%s</IsPrimaryColourCustom>\n", xml_bool(c1));
    if (c1) { out3(N_GET_VEHICLE_CUSTOM_PRIMARY_COLOUR, veh, &a, &b, &c); fprintf(f, "\t\t\t<Cust1_R>%d</Cust1_R>\n\t\t\t<Cust1_G>%d</Cust1_G>\n\t\t\t<Cust1_B>%d</Cust1_B>\n", a, b, c); }
    fprintf(f, "\t\t\t<IsSecondaryColourCustom>%s</IsSecondaryColourCustom>\n", xml_bool(c2));
    if (c2) { out3(N_GET_VEHICLE_CUSTOM_SECONDARY_COLOUR, veh, &a, &b, &c); fprintf(f, "\t\t\t<Cust2_R>%d</Cust2_R>\n\t\t\t<Cust2_G>%d</Cust2_G>\n\t\t\t<Cust2_B>%d</Cust2_B>\n", a, b, c); }
    out3(N_GET_VEHICLE_TYRE_SMOKE_COLOR, veh, &a, &b, &c);
    fprintf(f, "\t\t\t<tyreSmoke_R>%d</tyreSmoke_R>\n\t\t\t<tyreSmoke_G>%d</tyreSmoke_G>\n\t\t\t<tyreSmoke_B>%d</tyreSmoke_B>\n", a, b, c);
    ms_veh = veh;
    fprintf(f, "\t\t\t<LrInterior>%d</LrInterior>\n\t\t\t<LrDashboard>%d</LrDashboard>\n", paint_get(4), paint_get(5));
    fprintf(f, "\t\t\t<LrXenonHeadlights>%d</LrXenonHeadlights>\n\t\t</Colours>\n", N1(N_GET_VEHICLE_XENON_LIGHT_COLOR_INDEX, veh));
    fprintf(f, "\t\t<Livery>%d</Livery>\n", N1(N_GET_VEHICLE_LIVERY, veh));
    pi(0, veh); callN(N_GET_VEHICLE_NUMBER_PLATE_TEXT, 1);
    char plate[16]; snprintf(plate, sizeof plate, "%s", rs() ? rs() : "");
    for (char *p = plate; *p; p++) if (*p == '<' || *p == '>' || *p == '&') *p = ' ';
    fprintf(f, "\t\t<NumberPlateText>%s</NumberPlateText>\n\t\t<NumberPlateIndex>%d</NumberPlateIndex>\n", plate, N1(N_GET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, veh));
    fprintf(f, "\t\t<WheelType>%d</WheelType>\n\t\t<WheelsInvisible>false</WheelsInvisible>\n", N1(N_GET_VEHICLE_WHEEL_TYPE, veh));
    fprintf(f, "\t\t<WindowTint>%d</WindowTint>\n\t\t<BulletProofTyres>%s</BulletProofTyres>\n", N1(N_GET_VEHICLE_WINDOW_TINT, veh), xml_bool(!N1(N_GET_VEHICLE_TYRES_CAN_BURST, veh)));
    fprintf(f, "\t\t<DirtLevel>%g</DirtLevel>\n\t\t<PaintFade>0</PaintFade>\n\t\t<RoofState>0</RoofState>\n", N1f(N_GET_VEHICLE_DIRT_LEVEL, veh));
    fprintf(f, "\t\t<SirenActive>%s</SirenActive>\n\t\t<EngineOn>%s</EngineOn>\n", xml_bool(N1(N_IS_VEHICLE_SIREN_ON, veh)), xml_bool(N1(N_GET_IS_VEHICLE_ENGINE_RUNNING, veh)));
    fprintf(f, "\t\t<EngineHealth>%d</EngineHealth>\n\t\t<LightsOn>true</LightsOn>\n\t\t<IsRadioLoud>0</IsRadioLoud>\n", (int)N1f(N_GET_VEHICLE_ENGINE_HEALTH, veh));
    fprintf(f, "\t\t<LockStatus>%d</LockStatus>\n\t\t<Neons>\n", N1(N_GET_VEHICLE_DOOR_LOCK_STATUS, veh));
    static const char *const ns[] = { "Left", "Right", "Front", "Back" };
    for (int i = 0; i < 4; i++) fprintf(f, "\t\t\t<%s>%s</%s>\n", ns[i], xml_bool(N2(N_GET_VEHICLE_NEON_ENABLED, veh, i)), ns[i]);
    out3(N_GET_VEHICLE_NEON_COLOUR, veh, &a, &b, &c);
    fprintf(f, "\t\t\t<R>%d</R>\n\t\t\t<G>%d</G>\n\t\t\t<B>%d</B>\n\t\t</Neons>\n\t\t<ModExtras>\n", a, b, c);
    for (int i = 0; i < 60; i++) if (N2(N_DOES_EXTRA_EXIST, veh, i)) fprintf(f, "\t\t\t<_%d>%s</_%d>\n", i, xml_bool(N2(N_IS_VEHICLE_EXTRA_TURNED_ON, veh, i)), i);
    fprintf(f, "\t\t</ModExtras>\n\t\t<Mods>\n");
    for (int i = 0; i < 49; i++) {
        if (i >= 17 && i <= 22) fprintf(f, "\t\t\t<_%d>%s</_%d>\n", i, xml_bool(N2(N_IS_TOGGLE_MOD_ON, veh, i)), i);
        else fprintf(f, "\t\t\t<_%d>%d,%d</_%d>\n", i, N2(N_GET_VEHICLE_MOD, veh, i), N2(N_GET_VEHICLE_MOD_VARIATION, veh, i), i);
    }
    fprintf(f, "\t\t</Mods>\n\t\t<DoorsOpen>\n");
    static const char *const dn[] = { "FrontLeftDoor", "FrontRightDoor", "BackLeftDoor", "BackRightDoor", "Hood", "Trunk", "Trunk2" };
    for (int i = 0; i < 7; i++) { pi(0, veh); pi(1, i); callN(N_GET_VEHICLE_DOOR_ANGLE_RATIO, 2); fprintf(f, "\t\t\t<%s>%s</%s>\n", dn[i], xml_bool(rf(0) > 0.05f), dn[i]); }
    fprintf(f, "\t\t</DoorsOpen>\n\t\t<TyresBursted>\n");
    static const char *const tn[] = { "FrontLeft", "FrontRight", "_2", "_3", "BackLeft", "BackRight", "_6", "_7", "_8" };
    for (int i = 0; i < 9; i++) fprintf(f, "\t\t\t<%s>%s</%s>\n", tn[i], xml_bool(N3(N_IS_VEHICLE_TYRE_BURST, veh, i, 0)), tn[i]);
    fprintf(f, "\t\t</TyresBursted>\n");
    if (pw_veh == veh && pw_mult != 1.0f) fprintf(f, "\t\t<RpmMultiplier>%g</RpmMultiplier>\n", pw_mult);
    fprintf(f, "\t</VehicleProperties>\n\t<IsVisible>true</IsVisible>\n\t<IsInvincible>%s</IsInvincible>\n</Vehicle>\n", xml_bool(o_invinc));
    fclose(f);
    notify("Saved ~b~%s", name);
    gar_refresh();
    return 1;
}
// --- tiny XML readers (Menyoo files are flat, one value per tag)
static const char *xfind(const char *b, const char *e, const char *tag) {
    char open[48]; snprintf(open, sizeof open, "<%s>", tag);
    size_t n = strlen(open);
    for (const char *p = b; p && p + n <= e; p++) {
        p = strstr(p, open);
        if (!p || p + n > e) return 0;
        return p + n;
    }
    return 0;
}
static int xblock(const char *b, const char *e, const char *tag, const char **ob, const char **oe) {
    const char *s = xfind(b, e, tag);
    if (!s) return 0;
    char close[48]; snprintf(close, sizeof close, "</%s>", tag);
    const char *t = strstr(s, close);
    if (!t || t > e) return 0;
    *ob = s; *oe = t; return 1;
}
static int xint(const char *b, const char *e, const char *tag, int def) {
    const char *s = xfind(b, e, tag);
    if (!s) return def;
    if (!strncmp(s, "true", 4)) return 1;
    if (!strncmp(s, "false", 5)) return 0;
    return (int)strtol(s, 0, 0);
}
static float xflt(const char *b, const char *e, const char *tag, float def) {
    const char *s = xfind(b, e, tag);
    return s ? (float)strtod(s, 0) : def;
}
static void apply_xml(int veh, const char *doc) {
    const char *de = doc + strlen(doc);
    const char *pb, *pe;
    if (!xblock(doc, de, "VehicleProperties", &pb, &pe)) return;
    N2(N_SET_VEHICLE_MOD_KIT, veh, 0);
    int liv = xint(pb, pe, "Livery", -1);
    if (liv >= 0) N2(N_SET_VEHICLE_LIVERY, veh, liv);
    const char *cb, *ce;
    if (xblock(pb, pe, "Colours", &cb, &ce)) {
        pi(0, veh); pi(1, xint(cb, ce, "Mod1_a", 0)); pi(2, xint(cb, ce, "Mod1_b", 0)); pi(3, xint(cb, ce, "Mod1_c", 0)); callN(N_SET_VEHICLE_MOD_COLOR_1, 4);
        N3(N_SET_VEHICLE_MOD_COLOR_2, veh, xint(cb, ce, "Mod2_a", 0), xint(cb, ce, "Mod2_b", 0));
        N3(N_SET_VEHICLE_COLOURS, veh, xint(cb, ce, "Primary", 0), xint(cb, ce, "Secondary", 0));
        N3(N_SET_VEHICLE_EXTRA_COLOURS, veh, xint(cb, ce, "Pearl", 0), xint(cb, ce, "Rim", 0));
        if (xint(cb, ce, "IsPrimaryColourCustom", 0)) N4(N_SET_VEHICLE_CUSTOM_PRIMARY_COLOUR, veh, xint(cb, ce, "Cust1_R", 0), xint(cb, ce, "Cust1_G", 0), xint(cb, ce, "Cust1_B", 0));
        if (xint(cb, ce, "IsSecondaryColourCustom", 0)) N4(N_SET_VEHICLE_CUSTOM_SECONDARY_COLOUR, veh, xint(cb, ce, "Cust2_R", 0), xint(cb, ce, "Cust2_G", 0), xint(cb, ce, "Cust2_B", 0));
        N4(N_SET_VEHICLE_TYRE_SMOKE_COLOR, veh, xint(cb, ce, "tyreSmoke_R", 255), xint(cb, ce, "tyreSmoke_G", 255), xint(cb, ce, "tyreSmoke_B", 255));
        N2(N_SET_VEHICLE_EXTRA_COLOUR_5, veh, xint(cb, ce, "LrInterior", 0));
        N2(N_SET_VEHICLE_EXTRA_COLOUR_6, veh, xint(cb, ce, "LrDashboard", 0));
        int xc = xint(cb, ce, "LrXenonHeadlights", 255);
        N2(N_SET_VEHICLE_XENON_LIGHT_COLOR_INDEX, veh, xc);
    }
    const char *pt = xfind(pb, pe, "NumberPlateText");
    if (pt) {
        char plate[16]; int n = 0;
        while (pt[n] && pt[n] != '<' && n < 8) { plate[n] = pt[n]; n++; }
        plate[n] = 0;
        pi(0, veh); pp(1, plate); callN(N_SET_VEHICLE_NUMBER_PLATE_TEXT, 2);
    }
    N2(N_SET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, veh, xint(pb, pe, "NumberPlateIndex", 0));
    N2(N_SET_VEHICLE_WHEEL_TYPE, veh, xint(pb, pe, "WheelType", 0));
    N2(N_SET_VEHICLE_WINDOW_TINT, veh, xint(pb, pe, "WindowTint", 0));
    N2(N_SET_VEHICLE_TYRES_CAN_BURST, veh, !xint(pb, pe, "BulletProofTyres", 0));
    N1i1f(N_SET_VEHICLE_DIRT_LEVEL, veh, xflt(pb, pe, "DirtLevel", 0.0f));
    if (xint(pb, pe, "SirenActive", 0)) N2(N_SET_VEHICLE_SIREN, veh, 1);
    if (xint(pb, pe, "LockStatus", 0) >= 2) N2(N_SET_VEHICLE_DOORS_LOCKED, veh, xint(pb, pe, "LockStatus", 0));
    const char *nb, *ne;
    if (xblock(pb, pe, "Neons", &nb, &ne)) {
        static const char *const ns[] = { "Left", "Right", "Front", "Back" };
        for (int i = 0; i < 4; i++) N3(N_SET_VEHICLE_NEON_ENABLED, veh, i, xint(nb, ne, ns[i], 0));
        N4(N_SET_VEHICLE_NEON_COLOUR, veh, xint(nb, ne, "R", 255), xint(nb, ne, "G", 0), xint(nb, ne, "B", 255));
    }
    const char *eb, *ee;
    if (xblock(pb, pe, "ModExtras", &eb, &ee))
        for (int i = 0; i < 60; i++) {
            char t[8]; snprintf(t, sizeof t, "_%d", i);
            const char *s = xfind(eb, ee, t);
            if (s) N3(N_SET_VEHICLE_EXTRA, veh, i, strncmp(s, "true", 4) != 0);
        }
    const char *mb, *me;
    if (xblock(pb, pe, "Mods", &mb, &me))
        for (int i = 0; i < 49; i++) {
            char t[8]; snprintf(t, sizeof t, "_%d", i);
            const char *s = xfind(mb, me, t);
            if (!s) continue;
            const char *comma = strchr(s, ',');
            const char *lt = strchr(s, '<');
            if (comma && (!lt || comma < lt)) {
                int idx = (int)strtol(s, 0, 10), var = (int)strtol(comma + 1, 0, 10);
                if (idx < 0) { pi(0, veh); pi(1, i); callN(N_REMOVE_VEHICLE_MOD, 2); }
                else N4(N_SET_VEHICLE_MOD, veh, i, idx, var);
            } else N3(N_TOGGLE_VEHICLE_MOD, veh, i, !strncmp(s, "true", 4));
        }
    const char *ob, *oe;
    if (xblock(pb, pe, "DoorsOpen", &ob, &oe)) {
        static const char *const dn[] = { "FrontLeftDoor", "FrontRightDoor", "BackLeftDoor", "BackRightDoor", "Hood", "Trunk", "Trunk2" };
        for (int i = 0; i < 7; i++) if (xint(ob, oe, dn[i], 0)) N4(N_SET_VEHICLE_DOOR_OPEN, veh, i, 0, 1);
    }
    const char *tb, *te;
    if (xblock(pb, pe, "TyresBursted", &tb, &te)) {
        static const char *const tn[] = { "FrontLeft", "FrontRight", "_2", "_3", "BackLeft", "BackRight", "_6", "_7", "_8" };
        for (int i = 0; i < 9; i++) if (xint(tb, te, tn[i], 0)) N4(N_SET_VEHICLE_TYRE_BURST, veh, i, 1, 1000);
    }
    float rpm = xflt(pb, pe, "RpmMultiplier", 1.0f);
    if (rpm > 1.0f) { pw_veh = veh; pw_mult = rpm; }
    if (xint(doc, de, "IsInvincible", 0)) set_invincible(veh, 1);
    if (!xint(pb, pe, "EngineOn", 1)) N4(N_SET_VEHICLE_ENGINE_ON, veh, 0, 1, 1);
}
static int load_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(xml_buf, 1, sizeof xml_buf - 1, f);
    fclose(f);
    xml_buf[n] = 0;
    return n > 0;
}
static void spawn_saved(const char *name) {
    char d[400], path[600]; gar_dir(d, sizeof d);
    snprintf(path, sizeof path, "%s/%s.xml", d, name);
    if (!load_file(path)) { notify("~r~Cannot read~s~ %s", name); return; }
    const char *de = xml_buf + strlen(xml_buf);
    const char *mh = xfind(xml_buf, de, "ModelHash");
    if (!mh) { notify("~r~No ModelHash in~s~ %s", name); return; }
    u32 h = (u32)strtoul(mh, 0, 0);
    if (mh[0] == '-') h = (u32)strtol(mh, 0, 10);
    spawn_request(h, name, xml_buf);
}
static void kb_save(const char *s) {
    char n[64]; int k = 0;
    for (; *s && k < 60; s++) if (*s != '/' && *s != '\\' && *s != ':' && *s != '*' && *s != '?' && *s != '"' && *s != '<' && *s != '>' && *s != '|') n[k++] = *s;
    n[k] = 0;
    int v = player_veh();
    if (!k || !v) { notify("~r~Nothing saved"); return; }
    save_xml(v, n);
}
static void sub_garage_file(void) {
    m_title(gar_files[gar_sel]);
    if (m_opt("Spawn")) spawn_saved(gar_files[gar_sel]);
    int v = player_veh();
    if (v && m_opt("Overwrite File")) save_xml(v, gar_files[gar_sel]);
    if (m_opt("Delete File")) {
        char d[400], path[600]; gar_dir(d, sizeof d);
        snprintf(path, sizeof path, "%s/%s.xml", d, gar_files[gar_sel]);
        remove(path); notify("Deleted ~b~%s", gar_files[gar_sel]);
        gar_refresh(); m_pop();
    }
}
static void sub_garage(void) {
    int now = N0(N_GET_GAME_TIMER);
    if (now - gar_t > 3000 || now < gar_t) { gar_t = now; gar_refresh(); }
    m_title("Saved Vehicles");
    if (m_opt("Save Current Vehicle")) {
        if (!player_veh()) notify("~r~Get in a vehicle first");
        else kb_start("Name", "", 40, kb_save);
    }
    m_break("---Found Files---");
    if (!gar_n) m_opt("~c~(empty)");
    for (int i = 0; i < gar_n; i++) if (m_sub(gar_files[i], sub_garage_file)) gar_sel = i;
    (void)gar_path;
}

// ------------------------------------------------------------------ hooks into the engine
void veh_root_entries(void) {
    m_sub("Vehicle Options", sub_vehopts);
}
static int flip_t, fix_t;
void veh_tick(int now) {
    spawn_tick(now);
    arch_scan_tick();
    int veh = player_veh();
    int ped = player_ped();
    if (o_seatbelt) { N3(N_SET_PED_CONFIG_FLAG, ped, 32, 0); N2(N_SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, ped, 1); }
    if (!veh) return;
    if (o_invinc) { set_invincible(veh, 1); last_invinc_veh = veh; }
    if (o_autofix && now - fix_t > 500) {
        fix_t = now;
        if (N1(N_GET_ENTITY_HEALTH, veh) < 1000 || N1f(N_GET_VEHICLE_ENGINE_HEALTH, veh) < 1000.0f) fix_vehicle(veh);
    }
    if (o_autoflip && now - flip_t > 1000) {
        flip_t = now;
        pi(0, veh); pi(1, 2); callN(N_GET_ENTITY_ROTATION, 2); V3 r = rv();
        float roll = r.y < 0 ? -r.y : r.y;
        if (roll > 90.0f && N1f(N_GET_ENTITY_SPEED, veh) < 2.0f) {
            pi(0, veh); pf(1, 0); pf(2, 0); pf(3, r.z); pi(4, 2); pi(5, 1); callN(N_SET_ENTITY_ROTATION, 6);
            N1i1f(N_SET_VEHICLE_ON_GROUND_PROPERLY, veh, 5.0f);
        }
    }
    if (o_hornboost && N2(N_IS_CONTROL_PRESSED, 0, 86)) {
        float sp = N1f(N_GET_ENTITY_SPEED, veh);
        N1i1f(N_SET_VEHICLE_FORWARD_SPEED, veh, sp < 3.0f ? 10.0f : sp * 1.03f + 0.5f);
    }
    if (pw_veh == veh && pw_mult > 1.0f) N1i1f(N_SET_VEHICLE_CHEAT_POWER_INCREASE, veh, pw_mult);
}
