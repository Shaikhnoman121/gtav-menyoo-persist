// ================================================================== BENNY'S stage 2: priced workshop menu
// Prices follow the PC script (MenuHelper.vb): cosmetic parts $200 x level, performance $2000 x level,
// turbo / xenon $1000, paint $2000, neon kits $1000-3000, colours $200, repair (1000 - health) x 10.
// Hovering an item previews it on the car; leaving the list without buying restores the original.
// Money comes from the story character's cash stat (SP0/SP1/SP2_TOTAL_CASH).

#define N_STAT_GET_INT_B 0x175e2c4
#define N_STAT_SET_INT_B 0x175e0c8


// ---- money
static u32 bn_cash_stat(void) {
    u32 m = (u32)N1(N_GET_ENTITY_MODEL, player_ped());
    if (m == joaat("player_zero")) return joaat("SP0_TOTAL_CASH");
    if (m == joaat("player_one")) return joaat("SP1_TOTAL_CASH");
    if (m == joaat("player_two")) return joaat("SP2_TOTAL_CASH");
    return 0;
}
static int bn_money(void) {
    u32 st = bn_cash_stat();
    if (!st) return -1;
    u64 v = 0; pi(0, (int)st); pp(1, &v); pi(2, -1); callN(N_STAT_GET_INT_B, 3);
    return (int)(u32)v;
}
static const char *bn_fmt(int v) {
    static char b[4][24]; static int k; k = (k + 1) & 3;
    char t[24]; snprintf(t, sizeof t, "%d", v < 0 ? -v : v);
    int n = (int)strlen(t), o = 0;
    b[k][o++] = '$';
    for (int i = 0; i < n; i++) { b[k][o++] = t[i]; if ((n - i - 1) % 3 == 0 && i < n - 1) b[k][o++] = ','; }
    b[k][o] = 0;
    return b[k];
}
static int bn_pay(int price) {
    if (bn_free || price <= 0) return 1;
    u32 st = bn_cash_stat();
    if (!st) return 1;                       // not a story character: no wallet, nothing to charge
    int m = bn_money();
    if (m < price) { sound("ERROR"); notify("~r~Fonduri insuficiente~s~ (%s)", bn_fmt(price)); return 0; }
    pi(0, (int)st); pi(1, m - price); pi(2, 1); callN(N_STAT_SET_INT_B, 3);
    sound("PURCHASE");
    return 1;
}
static const char *bn_price_label(int price) { return bn_free ? "" : bn_fmt(price); }

// ---- preview (hover = try on, leave = restore, buy = keep)
enum { PV_NONE, PV_MOD, PV_PAINT, PV_TINT, PV_PLATE, PV_RIM, PV_XENON };
static int pv_active, pv_kind, pv_a, pv_saved, pv_shown, pv_frame;
static void pv_apply(int kind, int a, int v) {
    int veh = bn_veh;
    switch (kind) {
    case PV_MOD: {
        int var = N2(N_GET_VEHICLE_MOD_VARIATION, veh, a);
        if (v < 0) { pi(0, veh); pi(1, a); callN(N_REMOVE_VEHICLE_MOD, 2); }
        else N4(N_SET_VEHICLE_MOD, veh, a, v, var);
        break;
    }
    case PV_PAINT: ms_veh = veh; paint_set(a, v); break;
    case PV_TINT: N2(N_SET_VEHICLE_WINDOW_TINT, veh, v); break;
    case PV_PLATE: N2(N_SET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, veh, v); break;
    case PV_RIM: {                            // v = type * 1000 + rim + 1
        int var = N2(N_GET_VEHICLE_MOD_VARIATION, veh, 23);
        N2(N_SET_VEHICLE_WHEEL_TYPE, veh, v / 1000);
        int r = v % 1000 - 1;
        if (r < 0) { pi(0, veh); pi(1, 23); callN(N_REMOVE_VEHICLE_MOD, 2); }
        else N4(N_SET_VEHICLE_MOD, veh, 23, r, var);
        break;
    }
    case PV_XENON: N2(N_SET_VEHICLE_XENON_LIGHT_COLOR_INDEX, veh, v); break;
    }
}
static void pv_restore(void) {
    if (!pv_active) return;
    if (pv_shown != pv_saved && bn_veh && N1(N_DOES_ENTITY_EXIST, bn_veh)) pv_apply(pv_kind, pv_a, pv_saved);
    pv_active = 0;
}
static void pv_begin(int kind, int a, int current) {
    if (pv_active && (pv_kind != kind || pv_a != a)) pv_restore();
    if (!pv_active) { pv_active = 1; pv_kind = kind; pv_a = a; pv_saved = pv_shown = current; }
    pv_frame = bn_frame;
}
static void pv_hover(int v) { if (v != pv_shown) { pv_apply(pv_kind, pv_a, v); pv_shown = v; } }
static void pv_commit(int v) { if (v != pv_shown) pv_apply(pv_kind, pv_a, v); pv_saved = pv_shown = v; }
static void pv_tick(void) { if (pv_active && pv_frame < bn_frame - 1) pv_restore(); }

// one priced, previewed item; returns 1 when bought
static int bn_item(const char *name, int value, int price) {
    int owned = value == pv_saved;
    int r = m_price(name, owned ? "" : bn_price_label(price), owned);
    if (g_selected) pv_hover(value);
    if (r && !owned) {
        if (bn_pay(price)) { pv_commit(value); notify("Cumparat: ~b~%s~s~ %s", name, bn_free ? "" : bn_fmt(price)); return 1; }
    }
    return 0;
}

// ---- mod slot list
static int bs_slot;
static int bn_perf_slot(int s) { return s == 11 || s == 12 || s == 13 || s == 15 || s == 16; }
static void sub_bn_slot(void) {
    int veh = bn_veh; ms_veh = veh;
    m_title(slot_name(veh, bs_slot));
    pv_begin(PV_MOD, bs_slot, N2(N_GET_VEHICLE_MOD, veh, bs_slot));
    int n = num_mods(veh, bs_slot), unit = bn_perf_slot(bs_slot) ? 2000 : 200;
    bn_item(bs_slot == 16 ? "None" : "Stock", -1, 0);
    for (int i = 0; i < n; i++) {
        char nm[80]; snprintf(nm, sizeof nm, "%s", mod_name(veh, bs_slot, i));
        bn_item(nm, i, unit * (i + 1));
    }
}
static int bn_slot_entry(int s) {
    if (num_mods(bn_veh, s) <= 0) return 0;
    if (m_sub(slot_name(bn_veh, s), sub_bn_slot)) bs_slot = s;
    return 1;
}
static int bn_any(const int *s, int n) { for (int i = 0; i < n; i++) if (num_mods(bn_veh, s[i]) > 0) return 1; return 0; }
static const int k_bn_body[] = { 43, 44, 46, 42 }, k_bn_bump[] = { 1, 2, 3 }, k_bn_eng[] = { 11, 39, 40, 41 },
                 k_bn_int[] = { 27, 28, 29, 30, 31, 32, 33, 34 };
static const int *bg_list; static int bg_n; static const char *bg_title;
static void sub_bn_group(void) {
    m_title(bg_title);
    for (int i = 0; i < bg_n; i++) bn_slot_entry(bg_list[i]);
}
static void bn_group(const char *title, const int *l, int n) {
    if (!bn_any(l, n)) return;
    if (m_sub(title, sub_bn_group)) { bg_list = l; bg_n = n; bg_title = title; }
}

// ---- respray
static int bp_target; static const NamedPaint *bp_list; static int bp_n; static const char *bp_title;
static void sub_bn_paint_list(void) {
    ms_veh = bn_veh;
    m_title(bp_title);
    pv_begin(PV_PAINT, bp_target, paint_get(bp_target));
    for (int i = 0; i < bp_n; i++) bn_item(bp_list[i].n, bp_list[i].v, 2000);
}
static void bn_paint_cat(const char *name, const NamedPaint *l, int n) {
    if (m_sub(name, sub_bn_paint_list)) { bp_list = l; bp_n = n; bp_title = name; }
}
#define BCAT(name, arr) bn_paint_cat(name, arr, (int)(sizeof arr / sizeof arr[0]))
static void sub_bn_paint_target(void) {
    static const char *const t[] = { "Primary Colour", "Secondary Colour", "Pearlescent", "Wheel Colour" };
    m_title(t[bp_target]);
    if (bp_target <= 1) { BCAT("Classic", k_classic); BCAT("Matte", k_matte); BCAT("Metals", k_metals); BCAT("Util", k_util); BCAT("Worn", k_worn); }
    else if (bp_target == 2) BCAT("Pearlescent", k_classic);
    else { BCAT("Classic", k_classic); BCAT("Matte", k_matte); BCAT("Metals", k_metals); }
}
static void sub_bn_respray(void) {
    m_title("Respray");
    static const char *const t[] = { "Primary Colour", "Secondary Colour", "Pearlescent", "Wheel Colour" };
    for (int i = 0; i < 4; i++) if (m_sub(t[i], sub_bn_paint_target)) bp_target = i;
}

// ---- wheels
static int bw_type;
static void sub_bn_rims(void) {
    int veh = bn_veh; ms_veh = veh;
    m_title(k_wheel_types[bw_type]);
    int ct = N1(N_GET_VEHICLE_WHEEL_TYPE, veh), cr = N2(N_GET_VEHICLE_MOD, veh, 23);
    if (!pv_active || pv_kind != PV_RIM || pv_a != bw_type) {
        pv_begin(PV_RIM, bw_type, ct * 1000 + cr + 1);
        pv_hover(bw_type * 1000);              // switch to this type so the rim count is right
    }
    pv_frame = bn_frame;
    int n = num_mods(veh, 23);
    bn_item("Stock", bw_type * 1000, 0);
    for (int i = 0; i < n; i++) {
        char nm[80]; snprintf(nm, sizeof nm, "%s", mod_name(veh, 23, i));
        bn_item(nm, bw_type * 1000 + i + 1, 200 * (i + 1));
    }
}
static void sub_bn_wheels(void) {
    int veh = bn_veh; ms_veh = veh;
    m_title("Wheels");
    if (N1(N_GET_VEHICLE_CLASS, veh) == 8) {
        if (num_mods(veh, 23) > 0 && m_sub("Front Wheel", sub_bn_slot)) bs_slot = 23;
        if (num_mods(veh, 24) > 0 && m_sub("Rear Wheel", sub_bn_slot)) bs_slot = 24;
    } else {
        m_break("Rims");
        static const int types[] = { 0, 1, 2, 3, 4, 5, 7, 8, 9, 11, 12 };
        for (unsigned i = 0; i < sizeof types / sizeof types[0]; i++)
            if (m_sub(k_wheel_types[types[i]], sub_bn_rims)) bw_type = types[i];
    }
    m_break("Tyres");
    int rim = N2(N_GET_VEHICLE_MOD, veh, 23), var = N2(N_GET_VEHICLE_MOD_VARIATION, veh, 23);
    if (rim >= 0) {
        if (m_price("Custom Tyres", var ? "" : bn_price_label(100), var)) {
            if (var) { N4(N_SET_VEHICLE_MOD, veh, 23, rim, 0); }
            else if (bn_pay(100)) N4(N_SET_VEHICLE_MOD, veh, 23, rim, 1);
        }
    }
    int ts = N2(N_IS_TOGGLE_MOD_ON, veh, 20);
    if (m_price("Tyre Smoke", ts ? "" : bn_price_label(100), ts)) {
        if (ts) N3(N_TOGGLE_VEHICLE_MOD, veh, 20, 0);
        else if (bn_pay(100)) N3(N_TOGGLE_VEHICLE_MOD, veh, 20, 1);
    }
    if (ts) {
        m_break("Tyre Smoke Colour");
        int r, g, b; out3(N_GET_VEHICLE_TYRE_SMOKE_COLOR, veh, &r, &g, &b);
        for (unsigned i = 0; i < sizeof k_neon / sizeof k_neon[0]; i++) {
            int own = r == k_neon[i].r && g == k_neon[i].g && b == k_neon[i].b;
            if (m_price(k_neon[i].n, own ? "" : bn_price_label(200), own) && !own && bn_pay(200))
                N4(N_SET_VEHICLE_TYRE_SMOKE_COLOR, veh, k_neon[i].r, k_neon[i].g, k_neon[i].b);
        }
    }
}

// ---- lights
static void sub_bn_xenon_colour(void) {
    m_title("Headlight Colour");
    int c = N1(N_GET_VEHICLE_XENON_LIGHT_COLOR_INDEX, bn_veh);
    pv_begin(PV_XENON, 0, c);
    bn_item("Default", 255, 0);
    for (int i = 1; i < 14; i++) bn_item(k_xenon[i], i - 1, 200);
}
static void sub_bn_lights(void) {
    int veh = bn_veh;
    m_title("Lights");
    int x = N2(N_IS_TOGGLE_MOD_ON, veh, 22);
    if (m_price("Xenon Headlights", x ? "" : bn_price_label(1000), x)) {
        if (x) N3(N_TOGGLE_VEHICLE_MOD, veh, 22, 0);
        else if (bn_pay(1000)) N3(N_TOGGLE_VEHICLE_MOD, veh, 22, 1);
    }
    if (x) m_sub("Headlight Colour", sub_bn_xenon_colour);
    m_break("Neon Kits");
    int l = N2(N_GET_VEHICLE_NEON_ENABLED, veh, 0), rr = N2(N_GET_VEHICLE_NEON_ENABLED, veh, 1);
    int f = N2(N_GET_VEHICLE_NEON_ENABLED, veh, 2), bk = N2(N_GET_VEHICLE_NEON_ENABLED, veh, 3);
    int sides = l && rr;
    static const char *const nn[] = { "None", "Front", "Back", "Sides", "Front and Back", "Front and Sides", "Back and Sides", "Front, Back and Sides" };
    static const int np[] = { 0, 1000, 1000, 1250, 1800, 2000, 2000, 3000 };
    static const u8 nf[] = { 0, 1, 0, 0, 1, 1, 0, 1 }, nb[] = { 0, 0, 1, 0, 1, 0, 1, 1 }, ns[] = { 0, 0, 0, 1, 0, 1, 1, 1 };
    for (int i = 0; i < 8; i++) {
        int own = f == nf[i] && bk == nb[i] && sides == ns[i] && l == rr;
        if (m_price(nn[i], own ? "" : bn_price_label(np[i]), own) && !own && bn_pay(np[i])) {
            N3(N_SET_VEHICLE_NEON_ENABLED, veh, 0, ns[i]); N3(N_SET_VEHICLE_NEON_ENABLED, veh, 1, ns[i]);
            N3(N_SET_VEHICLE_NEON_ENABLED, veh, 2, nf[i]); N3(N_SET_VEHICLE_NEON_ENABLED, veh, 3, nb[i]);
        }
    }
    if (l || rr || f || bk) {
        m_break("Neon Colour");
        int r, g, b; out3(N_GET_VEHICLE_NEON_COLOUR, veh, &r, &g, &b);
        for (unsigned i = 0; i < sizeof k_neon / sizeof k_neon[0]; i++) {
            int own = r == k_neon[i].r && g == k_neon[i].g && b == k_neon[i].b;
            if (m_price(k_neon[i].n, own ? "" : bn_price_label(200), own) && !own && bn_pay(200))
                N4(N_SET_VEHICLE_NEON_COLOUR, veh, k_neon[i].r, k_neon[i].g, k_neon[i].b);
        }
    }
}

// ---- windows / plates
static void sub_bn_tint(void) {
    m_title("Windows");
    pv_begin(PV_TINT, 0, N1(N_GET_VEHICLE_WINDOW_TINT, bn_veh));
    for (int i = 0; i < 7; i++) bn_item(k_tints[i], i, i == 0 ? 0 : 500);
}
static void sub_bn_platetype(void) {
    m_title("Plate Type");
    pv_begin(PV_PLATE, 0, N1(N_GET_VEHICLE_NUMBER_PLATE_TEXT_INDEX, bn_veh));
    for (int i = 0; i < 6; i++) bn_item(k_plates[i], i, 200);
}
static void sub_bn_plates(void) {
    m_title("Plates");
    m_sub("Plate Type", sub_bn_platetype);
    bn_slot_entry(25); bn_slot_entry(26);
}

// ---- main
static int bn_repair_price(void) {
    int h = N1(N_GET_ENTITY_HEALTH, bn_veh);
    float e = N1f(N_GET_VEHICLE_ENGINE_HEALTH, bn_veh);
    int d = 1000 - h, de = (int)(1000.0f - e);
    if (de > d) d = de;
    if (d <= 0) return 0;
    return d * 10;
}
static void sub_bennys_shop(void) {
    m_title("Benny's Original Motor Works");
    if (bn_state != BN_SHOP) { m_break("~c~Not in the workshop"); return; }
    int veh = bn_veh; ms_veh = veh;
    int money = bn_money();
    char mb[64];
    if (bn_free) snprintf(mb, sizeof mb, "Free upgrades");
    else if (money >= 0) snprintf(mb, sizeof mb, "Cash: %s", bn_fmt(money));
    else snprintf(mb, sizeof mb, "No wallet (not a story character)");
    m_break(mb);
    int rp = bn_repair_price();
    if (rp > 0 && m_price("Repair", bn_price_label(rp), 0) && bn_pay(rp)) {
        N1(N_SET_VEHICLE_FIXED, veh); N1i1f(N_SET_VEHICLE_DIRT_LEVEL, veh, 0.0f);
        bn_speech("SHOP_SELL_REPAIR"); notify("Vehicle repaired");
    }
    bn_slot_entry(16);                      // armour
    bn_group("Bodywork", k_bn_body, 4);
    bn_slot_entry(12);                      // brakes
    bn_group("Bumpers", k_bn_bump, 3);
    bn_group("Engine", k_bn_eng, 4);
    static const int direct[] = { 4, 8, 9, 5, 6, 7, 14, 38 };
    for (unsigned i = 0; i < sizeof direct / sizeof direct[0]; i++) bn_slot_entry(direct[i]);
    bn_group("Interior", k_bn_int, 8);
    m_sub("Lights", sub_bn_lights);
    bn_slot_entry(48); bn_slot_entry(35);   // livery, plaques
    m_sub("Plates", sub_bn_plates);
    m_sub("Respray", sub_bn_respray);
    static const int direct2[] = { 10, 36, 0, 15, 45, 13, 37 };
    for (unsigned i = 0; i < sizeof direct2 / sizeof direct2[0]; i++) bn_slot_entry(direct2[i]);
    int tb = N2(N_IS_TOGGLE_MOD_ON, veh, 18);
    if (m_price("Turbo Tuning", tb ? "" : bn_price_label(1000), tb)) {
        if (tb) N3(N_TOGGLE_VEHICLE_MOD, veh, 18, 0);
        else if (bn_pay(1000)) N3(N_TOGGLE_VEHICLE_MOD, veh, 18, 1);
    }
    m_sub("Wheels", sub_bn_wheels);
    m_sub("Windows", sub_bn_tint);
    m_break("Camera");
    int cp = bn_campos;
    m_list("View", &cp, 5, bn_campos_name, bn_campos_apply);
    m_float("Zoom", &bn_zoom, 3.0f, 9.0f, 0.25f, 2);
    if (m_opt("Leave Benny's")) { sound("BACK"); bn_exit_begin(); }
}
