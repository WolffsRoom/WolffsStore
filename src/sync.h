#ifndef WS_SYNC_H
#define WS_SYNC_H

#include "catalog.h"

#define STORE_BASE "https://wolffsroom.github.io/WolffsRoomSite/"
#define STORE_JSON STORE_BASE "store-v134.json"
#define STORE_LEGACY_JSON STORE_BASE "store-v115.json"
#define STORE_CACHE_JSON WS_CACHE "/store-v134.json"
#define RELEASE_API "https://api.github.com/repos/WolffsRoom/WolffsStore/releases/latest"
#define RELEASE_ASSET "WolffsStore.vpk"

enum { SYNC_IDLE, SYNC_RUNNING, SYNC_READY, SYNC_OFFLINE, SYNC_FAIL };

/* Metadata only: missing artwork never blocks catalog availability. */
void sync_start(void);
/* Nonblocking, deduplicated request for visible artwork; cache persists. */
void sync_request_image(const char *rel);
int sync_state(void);
/* Metadata progress (0..1). */
float sync_progress(void);
/* Se terminou com dados novos, copia para dst (e app) e devolve o número de posts; senão -1. */
int sync_take(Post *dst, int max, AppRelease *app);
/* Lê o store.json do cache do cartão (abrir rápido / sem internet). */
int store_load_cache(Post *dst, int max, AppRelease *app);

#endif
