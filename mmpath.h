// Shared by libfuel.so and libmenyoo.so: every file the game / mods use lives in <game>/mods_manager.
// <game> is the game's working directory (it has an "update" folder). Files from the old location
// (Android/data/com.stefant.sttv/files) are moved there the first time (rename, or copy if rename fails).
#pragma once
#ifndef MMP_OLD
#define MMP_OLD "/storage/emulated/0/Android/data/com.stefant.sttv/files"
#endif
typedef struct mmp_DIR mmp_DIR;
struct mmp_dirent { unsigned long long d_ino; long long d_off; unsigned short d_reclen; unsigned char d_type; char d_name[256]; };
extern char *mmp_getcwd(char *, unsigned long) __asm__("getcwd");
extern int mmp_access(const char *, int) __asm__("access");
extern int mmp_mkdir(const char *, unsigned) __asm__("mkdir");
extern int mmp_rename(const char *, const char *) __asm__("rename");
extern int mmp_snprintf(char *, unsigned long, const char *, ...) __asm__("snprintf");
extern int mmp_open(const char *, int, ...) __asm__("open");
extern long mmp_read(int, void *, unsigned long) __asm__("read");
extern long mmp_write(int, const void *, unsigned long) __asm__("write");
extern int mmp_close(int) __asm__("close");
extern mmp_DIR *mmp_opendir(const char *) __asm__("opendir");
extern struct mmp_dirent *mmp_readdir(mmp_DIR *) __asm__("readdir");
extern int mmp_closedir(mmp_DIR *) __asm__("closedir");
extern int mmp_alog(int, const char *, const char *, ...) __asm__("__android_log_print");

static char mmp_base[320];

static int mmp_copy_tree(const char *src, const char *dst, int depth) {
    if (depth > 12) return -1;
    mmp_DIR *d = mmp_opendir(src);
    if (d) {
        mmp_mkdir(dst, 0777);
        struct mmp_dirent *e; int bad = 0;
        while ((e = mmp_readdir(d))) {
            if (e->d_name[0] == '.' && (!e->d_name[1] || (e->d_name[1] == '.' && !e->d_name[2]))) continue;
            char s[700], t[700];
            mmp_snprintf(s, sizeof s, "%s/%s", src, e->d_name);
            mmp_snprintf(t, sizeof t, "%s/%s", dst, e->d_name);
            if (mmp_copy_tree(s, t, depth + 1)) bad = 1;
        }
        mmp_closedir(d);
        return bad ? -1 : 0;
    }
    int in = mmp_open(src, 0 /*O_RDONLY*/);
    if (in < 0) return -1;
    int out = mmp_open(dst, 01 | 0100 | 01000 /*O_WRONLY|O_CREAT|O_TRUNC*/, 0666);
    if (out < 0) { mmp_close(in); return -1; }
    static char buf[65536]; long n; int bad = 0;
    while ((n = mmp_read(in, buf, sizeof buf)) > 0) if (mmp_write(out, buf, n) != n) { bad = 1; break; }
    if (n < 0) bad = 1;
    mmp_close(in); mmp_close(out);
    return bad ? -1 : 0;
}

static void mmp_migrate(void) {
    static const char *names[] = { "fuel.ini", "mods_state.txt", "bennys.ini", "menu_off.txt",
                                   "menyooStuff", "mods", "mods_backup",
                                   "vehicle_hud.ini", "graphics.ini", "stance.ini", 0 };
    for (int i = 0; names[i]; i++) {
        char o[400], n[400];
        mmp_snprintf(o, sizeof o, "%s/%s", MMP_OLD, names[i]);
        mmp_snprintf(n, sizeof n, "%s/%s", mmp_base, names[i]);
        if (mmp_access(o, 0) || !mmp_access(n, 0)) continue;   // nothing to move / already there
        int r = mmp_rename(o, n);
        if (r) r = mmp_copy_tree(o, n, 0);
        mmp_alog(4, "GTA5Fuel", "mods_manager: %s %s", names[i], r ? "copy FAILED" : "moved");
    }
}

/** <game>/mods_manager, or the old folder while the game folder is not known yet. */
static const char *mm_dir(void) {
    if (mmp_base[0]) return mmp_base;
    char c[256], u[300];
    if (mmp_getcwd(c, sizeof c) && c[1]) {
        mmp_snprintf(u, sizeof u, "%s/update", c);
        if (!mmp_access(u, 0)) {
            mmp_snprintf(mmp_base, sizeof mmp_base, "%s/mods_manager", c);
            mmp_mkdir(mmp_base, 0777);
            mmp_migrate();
            return mmp_base;
        }
    }
    return MMP_OLD;
}

/** Full path of a file/folder in mods_manager (written into out). */
static const char *mm_path(char *out, unsigned long n, const char *name) {
    mmp_snprintf(out, n, "%s/%s", mm_dir(), name);
    return out;
}
