#include <assert.h>
#include <stdio.h>
#define SCR_H 544
enum { OP_TEX, OP_DECK_CARD, OP_STAGE };
typedef struct { int type, image_kind, image_index, scale; float y, h; double pop; } Op;
static Op ops[10];
static int nops, viewer = -1, first_sync, started = 1, feat = 7, g_nposts = 128;
static float cam;
static double now_s;
static int seen[128], shots[16], decoded, mosaics;
static int prepare_image(int kind, int index, int *budget) {
    if (kind == 2) ++shots[index]; else ++seen[index];
    if (*budget > 0) { --*budget; ++decoded; }
    return 0;
}
static void make_mosaic(void) { ++mosaics; }

static void vita2d_wait_rendering_done(void){}
static int art_rebind;
