#ifndef WS_BACKGROUND_CHECK_H
#define WS_BACKGROUND_CHECK_H
#include "catalog.h"
#include <string.h>
#include <stdio.h>
#define WS_CHECK_SLUG "background-download-test"
#define WS_CHECK_ROOT "WolffsStoreDownloadTest"
#define WS_CHECK_URL "https://github.com/WolffsRoom/WolffsStore/releases/download/v1.3.27/background-download-test.zip"
#define WS_CHECK_FILE "background-download-test.zip"
#define WS_CHECK_HASH "9ea2e50a44c38a95c0a8c29d63b62078f7683c7da04cf3c6608cf39b8a7250f0"
#define WS_CHECK_SIZE 8388770LL
/* Use the ordinary ZIP-data route, not the isolated beta-only diagnostic. */
static inline void ws_background_check(Post *p,const char *title,const char *owner){
 memset(p,0,sizeof(*p));snprintf(p->slug,sizeof(p->slug),"%s",WS_CHECK_SLUG);
 snprintf(p->notification_titleid,sizeof(p->notification_titleid),"%s",owner);
 p->ndls=1;Download*d=&p->dls[0];d->type=DL_DATA;d->name=(char*)title;
 d->url=WS_CHECK_URL;d->version="";d->file=WS_CHECK_FILE;d->password="";d->size=WS_CHECK_SIZE;
 snprintf(d->data_root,sizeof(d->data_root),"%s",WS_CHECK_ROOT);
 snprintf(d->data_sha256,sizeof(d->data_sha256),"%s",WS_CHECK_HASH);
}
#endif
