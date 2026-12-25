#include "sync.h"
#include "fsutil.h"
#include "net.h"
#include "json.h"
#include "image_queue.h"

#include <psp2/io/fcntl.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile int state = SYNC_IDLE;
static volatile float progress;
static Post staged[MAX_POSTS];
static int nstaged;
static AppRelease staged_app;
static AppRelease latest_release;
static double latest_release_at = -1000;

/* A partir da v0.42, a release do próprio repositório é a fonte primária da
 * atualização. O campo app do store.json continua como fallback para levar a
 * v0.41 até esta versão. */
static void fetch_latest_release(AppRelease *app) {
    double now = sceKernelGetProcessTimeWide() / 1000000.0;
    if (latest_release.url[0] && now - latest_release_at < 300) {
        *app = latest_release;
        return;
    }
    int size = 0;
    char *text = net_fetch_timeout(RELEASE_API, &size, 5);
    if (!text) {
        ws_log("update: falhou ao consultar release: %s", net_error());
        return;
    }
    JsonValue *root = json_parse(text);
    free(text);
    if (!root || json_type(root) != JSON_OBJECT) {
        if (root) json_free(root);
        ws_log("update: resposta de release inválida (%d bytes)", size);
        return;
    }
    const char *tag = json_string(json_object_get(root, "tag_name"), "");
    const char *body = json_string(json_object_get(root, "body"), "");
    const JsonValue *assets = json_object_get(root, "assets");
    const JsonValue *asset = NULL;
    for (int i = 0; i < json_array_count(assets); i++) {
        const JsonValue *candidate = json_array_get(assets, i);
        if (!strcmp(json_string(json_object_get(candidate, "name"), ""), RELEASE_ASSET)) {
            asset = candidate;
            break;
        }
    }
    const char *url = asset ? json_string(json_object_get(asset, "browser_download_url"), "") : "";
    if (tag[0] && url[0]) {
        snprintf(app->version, sizeof(app->version), "%s", tag[0] == 'v' || tag[0] == 'V' ? tag + 1 : tag);
        snprintf(app->url, sizeof(app->url), "%s", url);
        utf8_to_latin1(body, app->notes, sizeof(app->notes));
        app->size = (long long)json_number(json_object_get(asset, "size"), 0);
        latest_release = *app;
        latest_release_at = now;
    } else {
        ws_log("update: release sem o asset %s", RELEASE_ASSET);
    }
    json_free(root);
}

int sync_state(void) { return state; }
float sync_progress(void) { return progress; }

int store_load_cache(Post *dst, int max, AppRelease *app) {
    char *t = fs_read(STORE_CACHE_JSON, NULL);
    if (!t) t = fs_read(WS_CACHE "/store-v115.json", NULL);
    if (!t) return -1;
    int n = store_parse(t, dst, max, app);
    free(t);
    return n;
}

/* baixa a imagem se ainda não estiver no cache (o nome tem o hash, então nunca fica velha) */
static int fetch_image(const char *rel) {
    if (!rel || !rel[0]) return 0;
    char path[256];
    store_cache_path(rel, path, sizeof(path));
    if (fs_exists(path)) return 1;
    char dir[256];
    snprintf(dir, sizeof(dir), "%s", path);
    char *s = strrchr(dir, '/');
    if (s) *s = 0;
    fs_mkdir_p(dir);
    char url[512], tmp[272];
    snprintf(url, sizeof(url), STORE_BASE "%s", rel);
    snprintf(tmp, sizeof(tmp), "%s.part", path);
    if (net_download(url, tmp, NULL) == NET_OK && sceIoRename(tmp, path) >= 0) return 1;
    sceIoRemove(tmp);
    return 0;
}

static WsImageQueue image_queue;
static SceUID image_mutex = -1, image_sema = -1;
static int image_started;
static double image_time(void) { return sceKernelGetProcessTimeWide() / 1000000.0; }

static int image_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    for (;;) {
        sceKernelWaitSema(image_sema, 1, NULL);
        /* Let catalog metadata finish before consuming image bandwidth. */
        while (state == SYNC_RUNNING) sceKernelDelayThread(50000);
        sceKernelLockMutex(image_mutex, 1, NULL);
        int slot = ws_image_queue_take(&image_queue);
        char rel[WS_IMAGE_PATH_CAP] = "";
        if (slot >= 0) strcpy(rel, image_queue.entries[slot].path);
        sceKernelUnlockMutex(image_mutex, 1);
        if (slot < 0) continue;
        int ok = net_online(0) && fetch_image(rel);
        sceKernelLockMutex(image_mutex, 1, NULL);
        ws_image_queue_finish(&image_queue, slot, ok, image_time());
        sceKernelUnlockMutex(image_mutex, 1);
    }
    return 0;
}

void sync_request_image(const char *rel) {
    if (!rel || !*rel || strlen(rel) >= WS_IMAGE_PATH_CAP) return;
    char path[256];
    store_cache_path(rel, path, sizeof(path));
    if (fs_exists(path)) return;
    /* Called only by the UI thread. No network or decoder work happens here. */
    if (!image_started) {
        image_mutex = sceKernelCreateMutex("ws_images", 0, 0, NULL);
        image_sema = sceKernelCreateSema("ws_images", 0, 0, WS_IMAGE_QUEUE_CAP, NULL);
        SceUID th = sceKernelCreateThread("ws_images", image_thread, 0x10000100 + 30, 0x10000, 0, 0, NULL);
        if (image_mutex < 0 || image_sema < 0 || th < 0 || sceKernelStartThread(th, 0, NULL) < 0) {
            if (th >= 0) sceKernelDeleteThread(th);
            if (image_mutex >= 0) sceKernelDeleteMutex(image_mutex);
            if (image_sema >= 0) sceKernelDeleteSema(image_sema);
            return;
        }
        image_started = 1;
    }
    sceKernelLockMutex(image_mutex, 1, NULL);
    int added = ws_image_queue_add(&image_queue, rel, image_time());
    sceKernelUnlockMutex(image_mutex, 1);
    if (added) sceKernelSignalSema(image_sema, 1);
}

static int sync_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    net_init();
    if (!net_online(8000)) {
        state = SYNC_OFFLINE;
        return sceKernelExitDeleteThread(0);
    }
    int size = 0;
    double began = image_time();
    char *t = net_fetch_timeout(STORE_JSON, &size, 20);
    if (!t) t = net_fetch_timeout(STORE_LEGACY_JSON, &size, 15);
    if (!t) {
        ws_log("sync: falhou ao baixar %s: %s", STORE_JSON, net_error());
        state = SYNC_FAIL;
        return sceKernelExitDeleteThread(0);
    }
    int n = store_parse(t, staged, MAX_POSTS, &staged_app);
    if (n <= 0) {
        free(t);
        ws_log("sync: store.json inválido (%d bytes)", size);
        state = SYNC_FAIL;
        return sceKernelExitDeleteThread(0);
    }
    /* Preserve authoritative update checks; reuse one result for five minutes. */
    fetch_latest_release(&staged_app);
    fs_mkdir_p(WS_CACHE);
    fs_write(STORE_CACHE_JSON, t, size);
    free(t);
    nstaged = n;
    progress = 1;
    ws_log("sync: metadata ready (%d posts, %d bytes, %.2fs); artwork loads on demand", n, size, image_time() - began);
    state = SYNC_READY;
    return sceKernelExitDeleteThread(0);
}

void sync_start(void) {
    if (state == SYNC_RUNNING || state == SYNC_READY) return;
    state = SYNC_RUNNING;
    progress = 0;
    SceUID th = sceKernelCreateThread("ws_sync", sync_thread, 0x10000100 + 10, 0x10000, 0, 0, NULL);
    if (th < 0 || sceKernelStartThread(th, 0, NULL) < 0) state = SYNC_FAIL;
}

int sync_take(Post *dst, int max, AppRelease *app) {
    if (state != SYNC_READY) return -1;
    int n = nstaged < max ? nstaged : max;
    memcpy(dst, staged, sizeof(Post) * n);
    if (app) *app = staged_app;
    state = SYNC_IDLE;
    return n;
}
