#include "image_queue.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    WsImageQueue q = {0};
    assert(!ws_image_queue_add(&q, NULL, 0));
    assert(!ws_image_queue_add(&q, "", 0));
    char long_path[300]; memset(long_path, 'x', sizeof(long_path)); long_path[299] = 0;
    assert(!ws_image_queue_add(&q, long_path, 0));
    assert(ws_image_queue_add(&q, "store/a.webp", 0));
    assert(!ws_image_queue_add(&q, "store/a.webp", 0));
    assert(ws_image_queue_add(&q, "store/b.png", 0));
    int a = ws_image_queue_take(&q);
    assert(a >= 0 && !strcmp(q.entries[a].path, "store/a.webp"));
    assert(!ws_image_queue_add(&q, "store/a.webp", 10));
    int b = ws_image_queue_take(&q);
    assert(b >= 0 && !strcmp(q.entries[b].path, "store/b.png"));
    assert(ws_image_queue_take(&q) < 0);
    ws_image_queue_finish(&q, a, 0, 10);
    assert(!ws_image_queue_add(&q, "store/a.webp", 39));
    assert(ws_image_queue_add(&q, "store/a.webp", 40));
    assert(ws_image_queue_take(&q) == a);
    ws_image_queue_finish(&q, a, 1, 40);
    ws_image_queue_finish(&q, b, 1, 40);
    assert(!ws_image_queue_add(&q, "store/a.webp", 40));
    memset(&q, 0, sizeof(q));
    for (int i = 0; i < WS_IMAGE_QUEUE_CAP; ++i) {
        char path[32]; snprintf(path, sizeof(path), "store/%d.jpg", i);
        assert(ws_image_queue_add(&q, path, 0));
    }
    assert(!ws_image_queue_add(&q, "store/overflow.jpg", 0));
    int active = ws_image_queue_take(&q);
    assert(!strcmp(q.entries[active].path, "store/0.jpg"));
    assert(!ws_image_queue_add(&q, "store/overflow.jpg", 0));
    ws_image_queue_finish(&q, active, 0, 0);
    assert(!ws_image_queue_add(&q, "store/overflow.jpg", 29));
    assert(ws_image_queue_add(&q, "store/overflow.jpg", 30));
    WsImageQueue scrolled={0};
    assert(ws_image_queue_add(&scrolled,"old.webp",1));
    assert(ws_image_queue_add(&scrolled,"visible.webp",2));
    int top=ws_image_queue_take(&scrolled);
    assert(!strcmp(scrolled.entries[top].path,"visible.webp"));
    assert(ws_image_queue_take(&scrolled)>=0);
    puts("PASS image queue: deduplication, active requests, FIFO, bounded memory, failure cooldown and recovery");
}
