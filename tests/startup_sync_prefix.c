#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "catalog.h"
#include "fsutil.h"
#include "sync.h"
#include "net.h"

typedef unsigned SceSize;
typedef int SceUID;
static unsigned long long clock_us;
static int online = 1, valid_catalog = 1, metadata_calls, release_calls, image_calls, writes, threads;
unsigned long long sceKernelGetProcessTimeWide(void) { return clock_us; }
int sceKernelExitDeleteThread(int v) { return v; }
int sceKernelCreateMutex(const char *n, int a, int b, void *p) { return 1; }
int sceKernelCreateSema(const char *n, int a, int b, int c, void *p) { return 2; }
int sceKernelCreateThread(const char *n, int (*f)(SceSize, void *), int a, int b, int c, int d, void *p) { ++threads; return 3; }
int sceKernelStartThread(int t, int a, void *p) { return 0; }
int sceKernelDeleteThread(int t) { return 0; }
int sceKernelDeleteMutex(int t) { return 0; }
int sceKernelDeleteSema(int t) { return 0; }
int sceKernelLockMutex(int t, int a, void *p) { return 0; }
int sceKernelUnlockMutex(int t, int a) { return 0; }
int sceKernelWaitSema(int t, int a, void *p) { return 0; }
int sceKernelSignalSema(int t, int a) { return 0; }
int sceKernelDelayThread(int t) { return 0; }
int sceIoRename(const char *a, const char *b) { return 0; }
int sceIoRemove(const char *a) { return 0; }
void net_init(void) {}
int net_online(int ms) { return online; }
const char *net_error(void) { return "test failure"; }
char *net_fetch_timeout(const char *url, int *size, long timeout) {
    const char *body = "{}";
    if (!strcmp(url, RELEASE_API)) {
        ++release_calls;
        assert(timeout <= 5);
        body = "{\"tag_name\":\"v1.3.34\",\"assets\":[{\"name\":\"WolffsStore.vpk\",\"browser_download_url\":\"https://example.org/Store.vpk\",\"size\":123}]}";
    } else { ++metadata_calls; }
    *size = strlen(body);
    return strdup(body);
}
int net_download(const char *url, const char *path, NetProgress *progress) { ++image_calls; return 0; }
void ws_log(const char *fmt, ...) {}
int fs_exists(const char *path) { return 0; }
char *fs_read(const char *path, int *n) { return NULL; }
void fs_mkdir_p(const char *path) {}
int fs_write(const char *path, const void *data, int n) { assert(!strcmp(path, STORE_CACHE_JSON)); ++writes; return 0; }
void store_cache_path(const char *rel, char *out, int n) { snprintf(out, n, "cache/%s", rel); }
void utf8_to_latin1(const char *s, char *d, int n) { snprintf(d, n, "%s", s); }
int store_parse(const char *s, Post *dst, int max, AppRelease *app) {
    if (!valid_catalog) return -1;
    memset(app, 0, sizeof(*app));
    memset(dst, 0, sizeof(*dst) * max);
    for (int i = 0; i < max; ++i) {
        dst[i].cover = 1; dst[i].cover_url = "store/cover.webp";
        dst[i].shots = MAX_SHOTS;
        for (int k = 0; k < MAX_SHOTS; ++k) dst[i].shot_url[k] = "store/shot.webp";
    }
    return max;
}
