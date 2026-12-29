#ifndef WS_IMAGE_QUEUE_H
#define WS_IMAGE_QUEUE_H

#define WS_IMAGE_QUEUE_CAP 64
#define WS_IMAGE_PATH_CAP 256
typedef struct {
    char path[WS_IMAGE_PATH_CAP];
    unsigned order;
    int state; /* 0 unused, 1 pending, 2 active, 3 completed */
    double retry_at,wanted_at;
} WsImageRequest;
typedef struct {
    WsImageRequest entries[WS_IMAGE_QUEUE_CAP];
    unsigned serial;
} WsImageQueue;

/* Caller holds its queue lock. Duplicate active requests never get queued. */
int ws_image_queue_add(WsImageQueue *q, const char *path, double now);
int ws_image_queue_take(WsImageQueue *q);
void ws_image_queue_finish(WsImageQueue *q, int slot, int ok, double now);
#endif
