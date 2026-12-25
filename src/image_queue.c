#include "image_queue.h"
#include <string.h>

int ws_image_queue_add(WsImageQueue *q, const char *path, double now) {
    if (!path || !*path || strlen(path) >= WS_IMAGE_PATH_CAP) return 0;
    int slot = -1;
    for (int i = 0; i < WS_IMAGE_QUEUE_CAP; ++i) {
        WsImageRequest *e = &q->entries[i];
        if (e->state && !strcmp(e->path, path)) {
            if (e->state != 3 || now < e->retry_at) return 0;
            slot = i;
            break;
        }
        if (!e->state || (e->state == 3 && now >= e->retry_at)) slot = i;
    }
    if (slot < 0) return 0;
    WsImageRequest *e = &q->entries[slot];
    strcpy(e->path, path);
    e->state = 1;
    e->order = ++q->serial;
    return 1;
}

int ws_image_queue_take(WsImageQueue *q) {
    int slot = -1;
    for (int i = 0; i < WS_IMAGE_QUEUE_CAP; ++i)
        if (q->entries[i].state == 1 &&
            (slot < 0 || q->entries[i].order < q->entries[slot].order)) slot = i;
    if (slot >= 0) q->entries[slot].state = 2;
    return slot;
}

void ws_image_queue_finish(WsImageQueue *q, int slot, int ok, double now) {
    if (slot < 0 || slot >= WS_IMAGE_QUEUE_CAP || q->entries[slot].state != 2) return;
    q->entries[slot].state = 3;
    /* Success is also cached on disk; a missing file may be requested again. */
    q->entries[slot].retry_at = now + (ok ? 1.0 : 30.0);
}
