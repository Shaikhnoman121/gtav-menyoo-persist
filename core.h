// Shared plumbing for libmenyoo.so: native calls, libc declarations, small helpers.
#pragma once
typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
#ifndef HOST_TEST
typedef unsigned long size_t;
typedef __builtin_va_list va_list;
#endif

#ifndef HOST_TEST
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);
typedef struct FILE FILE;
extern FILE *fopen(const char *, const char *);
extern char *fgets(char *, int, FILE *);
extern int fputs(const char *, FILE *);
extern size_t fread(void *, size_t, size_t, FILE *);
extern int fclose(FILE *);
extern int fprintf(FILE *, const char *, ...);
extern int snprintf(char *, size_t, const char *, ...);
extern int vsnprintf(char *, size_t, const char *, va_list);
extern double strtod(const char *, char **);
extern long strtol(const char *, char **, int);
extern unsigned long strtoul(const char *, char **, int);
extern int strncmp(const char *, const char *, size_t);
extern int strcmp(const char *, const char *);
extern int strcasecmp(const char *, const char *);
extern int strncasecmp(const char *, const char *, size_t);
extern size_t strlen(const char *);
extern char *strstr(const char *, const char *);
extern char *strchr(const char *, int);
extern void *memset(void *, int, size_t);
extern void *memcpy(void *, const void *, size_t);
typedef struct DIR DIR;
struct dirent { u64 d_ino; long long d_off; u16 d_reclen; u8 d_type; char d_name[256]; };
extern DIR *opendir(const char *);
extern struct dirent *readdir(DIR *);
extern int closedir(DIR *);
extern int mkdir(const char *, unsigned int);
extern int remove(const char *);
extern void *dlopen(const char *, int);
extern void *dlsym(void *, const char *);
extern char *getcwd(char *, size_t);
extern int rename(const char *, const char *);
extern size_t fwrite(const void *, size_t, size_t, FILE *);
extern int pthread_create(u64 *, const void *, void *(*)(void *), void *);
extern int pthread_detach(u64);
#else
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdarg.h>
#define __android_log_print(p,t,...) (printf("[log] " __VA_ARGS__), printf("\n"))
#endif

#define LOGI(...) __android_log_print(4, "GTA5Menyoo", __VA_ARGS__)

#include "natives.h"
#include "natives2.h"
#define D_ARCH_POOL 0x3f991d0   // rage::fwArchetypeManager::ms_ArchetypePool (new build)
// extra natives (offsets from this libgtav build)
#define N_IS_VEHICLE_TYRE_BURST        0x17d3ae4
#define N_SET_VEHICLE_TYRE_BURST       0x17d46f8
#define N_GET_VEHICLE_ENGINE_HEALTH    0x17dbc90
#define N_GET_VEHICLE_DOOR_LOCK_STATUS 0x17d9a14
#define N_IS_VEHICLE_SIREN_ON          0x17d359c
#define N_GET_ENTITY_HEALTH            0x159ff70
#define N_GET_VEHICLE_MOD_COLOR_1_NAME 0x17e0ea8
#define N_GET_NUM_MOD_COLORS           0x17e08d0

struct Info { void *result; int count; int pad; u64 *params; char rest[0x200]; };
extern struct Info g_I;
extern u64 g_P[24];
extern u64 g_R[8];
extern u64 g_base;
typedef void (*native_fn)(struct Info *);

#ifdef HOST_TEST
void host_native(u64 off, int n);
static inline void callN(u64 off, int n) { g_R[0] = g_R[1] = g_R[2] = 0; host_native(off, n); }
#else
static inline void callN(u64 off, int n) {
    g_I.result = g_R; g_I.count = n; g_I.params = g_P;
    g_R[0] = g_R[1] = g_R[2] = 0;
    ((native_fn)(g_base + off))(&g_I);
}
#endif
static inline void pi(int i, int v) { g_P[i] = (u64)(u32)v; }
static inline void pf(int i, float v) { union { float f; u32 u; } c; c.f = v; g_P[i] = c.u; }
static inline void pp(int i, const void *p) { g_P[i] = (u64)p; }
static inline int ri(void) { return (int)(u32)g_R[0]; }
static inline float rf(int i) { union { float f; u32 u; } c; c.u = (u32)g_R[i]; return c.f; }
static inline const char *rs(void) { return (const char *)g_R[0]; }

// typed shortcuts
static inline int N0(u64 o) { callN(o, 0); return ri(); }
static inline int N1(u64 o, int a) { pi(0, a); callN(o, 1); return ri(); }
static inline int N2(u64 o, int a, int b) { pi(0, a); pi(1, b); callN(o, 2); return ri(); }
static inline int N3(u64 o, int a, int b, int c) { pi(0, a); pi(1, b); pi(2, c); callN(o, 3); return ri(); }
static inline int N4(u64 o, int a, int b, int c, int d) { pi(0, a); pi(1, b); pi(2, c); pi(3, d); callN(o, 4); return ri(); }
static inline float N1f(u64 o, int a) { pi(0, a); callN(o, 1); return rf(0); }
static inline void N1i1f(u64 o, int a, float f) { pi(0, a); pf(1, f); callN(o, 2); }
// out-param helpers: natives write 32-bit ints into 8-byte script slots
static inline void out2(u64 o, int a, int *x, int *y) {
    u64 s[2] = {0, 0}; pi(0, a); pp(1, &s[0]); pp(2, &s[1]); callN(o, 3); *x = (int)(u32)s[0]; *y = (int)(u32)s[1];
}
static inline void out3(u64 o, int a, int *x, int *y, int *z) {
    u64 s[3] = {0, 0, 0}; pi(0, a); pp(1, &s[0]); pp(2, &s[1]); pp(3, &s[2]); callN(o, 4);
    *x = (int)(u32)s[0]; *y = (int)(u32)s[1]; *z = (int)(u32)s[2];
}

typedef struct { float x, y, z; } V3;
static inline V3 rv(void) { V3 v = { rf(0), rf(1), rf(2) }; return v; }

static inline u32 joaat(const char *s) {
    u32 h = 0;
    for (; *s; s++) { char c = *s; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); h += (u8)c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

// game-side helpers (menyoo.c)
const char *label_text(const char *label);   // GET_LABEL_TEXT with fallback to NULL
void notify(const char *fmt, ...);
int player_ped(void);
int player_veh(void);                         // 0 when on foot
void kb_start(const char *title, const char *def, int maxlen, void (*done)(const char *));
