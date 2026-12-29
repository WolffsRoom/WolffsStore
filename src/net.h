#ifndef WS_NET_H
#define WS_NET_H

#include <stddef.h>

/* Rede via libcurl + OpenSSL (o SSL nativo do Vita não fecha TLS com o GitHub);
 * baseado no http.c do VitaSeed. */

typedef struct {
    volatile long long done, total;  /* bytes */
    volatile float speed;            /* bytes/s */
    volatile int cancel;             /* 1 = abortar */
} NetProgress;

enum { NET_OK = 0, NET_ERR = -1, NET_CANCELED = -2, NET_HTTP = -3, NET_DISK = -4, NET_OFFLINE = -5, NET_QUOTA = -6, NET_CERT_TIME = -7 };

void net_init(void);
int net_online(int wait_ms);                       /* 1 se conectado */
char *net_fetch(const char *url, int *size);      /* corpo inteiro (malloc, termina em \0) ou NULL */
char *net_fetch_timeout(const char *url, int *size, long seconds); /* resolução rápida de espelhos */
int net_resolve_mediafire(const char *page_url, char *out, size_t cap);
int net_download(const char *url, const char *path, NetProgress *pr); /* NET_* */
/* Polls only: verified HTTPS, unlike legacy compatibility downloads. */
int net_json_verified(const char *url, const char *post_json, char *reply, int reply_size);
#ifdef WS_BETA_TEST
int net_beta_download(const char*url,const char*path,NetProgress*pr,long long size,const char*hash,char transfer[33]);
int net_nothuman_download(const char*url,const char*path,NetProgress*pr,long long size,const char*hash);
void net_beta_complete(const char*url,const char*hash,const char*transfer);
#endif
const char *net_error(void);                      /* texto do último erro */

#endif
