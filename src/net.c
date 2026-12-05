/* Rede: libcurl + OpenSSL sobre o SceNet, como no VitaSeed (src/http.c), que
 * explica por que o sceSsl nativo não serve para o GitHub. */
#include "net.h"

#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
#include <curl/curl.h>
#include <openssl/ssl.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NET_POOL (1024 * 1024)
#define UA "WolffsStore/" WS_VERSION_STR " (PS Vita)"

#ifndef WS_VERSION
#define WS_VERSION "0.2"
#endif
#define WS_VERSION_STR WS_VERSION

static int inited;
static char err[192];

const char *net_error(void) { return err; }

void net_init(void) {
    if (inited) return;
    sceSysmoduleLoadModule(SCE_SYSMODULE_NET);
    static char *pool;
    pool = malloc(NET_POOL);
    if (!pool) {
        snprintf(err, sizeof(err), "sem memória para a rede");
        return;
    }
    SceNetInitParam p;
    p.memory = pool;
    p.size = NET_POOL;
    p.flags = 0;
    sceNetInit(&p);
    sceNetCtlInit();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    inited = 1;
}

int net_online(int wait_ms) {
    if (!inited) return 0;
    for (int t = 0; t <= wait_ms; t += 100) {
        int st = 0;
        if (sceNetCtlInetGetState(&st) == 0 && st == SCE_NETCTL_STATE_CONNECTED) return 1;
        sceKernelDelayThread(100 * 1000);
    }
    return 0;
}

static void common(CURL *c, const char *url) {
    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 8L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
    /* No Vita, never leave an item frozen at zero bytes while an
     * unreachable CDN prevents the next mirror from being attempted. */
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 20L);
}

typedef struct { char *buf; size_t len, cap; } Mem;

static size_t mem_cb(void *d, size_t s, size_t n, void *u) {
    Mem *m = u;
    size_t t = s * n;
    if (m->len + t + 1 > m->cap) {
        size_t nc = m->cap;
        while (m->len + t + 1 > nc) nc *= 2;
        char *nb = realloc(m->buf, nc);
        if (!nb) return 0;
        m->buf = nb;
        m->cap = nc;
    }
    memcpy(m->buf + m->len, d, t);
    m->len += t;
    m->buf[m->len] = 0;
    return t;
}

char *net_fetch_timeout(const char *url, int *size, long seconds) {
    if (!inited) return NULL;
    CURL *c = curl_easy_init();
    if (!c) return NULL;
    Mem m = {malloc(65536), 0, 65536};
    if (!m.buf) {
        curl_easy_cleanup(c);
        return NULL;
    }
    m.buf[0] = 0;
    common(c, url);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(c, CURLOPT_TIMEOUT, seconds > 0 ? seconds : 60L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, mem_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &m);
    CURLcode r = curl_easy_perform(c);
    curl_easy_cleanup(c);
    if (r != CURLE_OK) {
        snprintf(err, sizeof(err), "%s", curl_easy_strerror(r));
        free(m.buf);
        return NULL;
    }
    if (size) *size = (int)m.len;
    return m.buf;
}

/* Resolve o botão do MediaFire sem depender de links temporários. */
int net_resolve_mediafire(const char *page_url, char *out, size_t cap) {
    int size = 0;
    /* The public MediaFire HTML can stall indefinitely on Vita TLS/CDN.
     * Give up after 15s so another mirror can be attempted. */
    char *html = net_fetch_timeout(page_url, &size, 15L);
    if (!html) return -1;
    char *btn = strstr(html, "id=\"downloadButton\"");
    char *href = NULL, *scan = html;
    while (btn && (scan = strstr(scan, "href=\"")) && scan < btn) {
        href = scan + 6;
        scan += 6;
    }
    int result = -1;
    if (href && !strncmp(href, "https://download", 16)) {
        const char *end = strchr(href, '"');
        if (end && end > href && (size_t)(end - href) < cap) {
            memcpy(out, href, (size_t)(end - href));
            out[end - href] = 0;
            if (strstr(out, ".mediafire.com/")) result = 0;
        }
    }
    free(html);
    return result;
}

char *net_fetch(const char *url, int *size) {
    return net_fetch_timeout(url, size, 60L);
}

/* VitaSDK libcurl 8.x can return 77 while importing Mozilla's entire
 * PEM bundle via CAINFO/CAINFO_BLOB, despite the Vita libc reading app0:.
 * Load the minimal trusted GTS CA roots with Vita libc and add them to the
 * OpenSSL X509_STORE in CURLOPT_SSL_CTX_FUNCTION instead.
 *
 * This NEVER disables libcurl's peer/hostname verification. */
typedef struct { char *data; size_t size; } PollCa;
static int poll_ca_read(PollCa *ca) {
    memset(ca,0,sizeof(*ca));
    FILE *f=fopen("app0:data/certs/cacert.pem","rb");
    if(!f) {
        snprintf(err,sizeof(err),"HTTPS: CA bundle missing (app0)");
        return 0;
    }
    if(fseek(f,0,SEEK_END)!=0) { fclose(f); return 0; }
    long n=ftell(f);
    if(n<512 || n>64*1024 || fseek(f,0,SEEK_SET)!=0) {
        fclose(f);
        snprintf(err,sizeof(err),"HTTPS: invalid CA bundle");
        return 0;
    }
    ca->data=malloc((size_t)n+1);
    if(!ca->data) {
        fclose(f);
        snprintf(err,sizeof(err),"HTTPS: no memory for CA");
        return 0;
    }
    ca->size=fread(ca->data,1,(size_t)n,f);
    fclose(f);
    ca->data[ca->size]=0;
    if(ca->size!=(size_t)n) {
        free(ca->data);ca->data=NULL;
        snprintf(err,sizeof(err),"HTTPS: CA read failed");
        return 0;
    }
    return 1;
}
static CURLcode poll_ssl_ctx(CURL *handle,void *context,void *data) {
    (void)handle;
    const PollCa *ca=(const PollCa *)data;
    if(!ca || !ca->data || !context)return CURLE_SSL_CERTPROBLEM;
    BIO *bio=BIO_new_mem_buf(ca->data,(int)ca->size);
    if(!bio)return CURLE_OUT_OF_MEMORY;
    X509_STORE *store=SSL_CTX_get_cert_store((SSL_CTX *)context);
    if(!store) { BIO_free(bio);return CURLE_SSL_CERTPROBLEM; }
    int loaded=0;
    X509 *cert=NULL;
    while((cert=PEM_read_bio_X509(bio,NULL,NULL,NULL))!=NULL) {
        if(X509_STORE_add_cert(store,cert)==1)loaded++;
        X509_free(cert);
    }
    ERR_clear_error(); /* EOF from PEM parser is expected. */
    BIO_free(bio);
    if(loaded<1) {
        snprintf(err,sizeof(err),"HTTPS: no trusted roots added to SSL context");
        return CURLE_SSL_CACERT_BADFILE;
    }
    return CURLE_OK;
}

/* Ballot requests fail closed if certificate verification is unavailable. */
int net_json_verified(const char *url, const char *post_json, char *reply, int reply_size) {
    if (reply && reply_size > 0) reply[0] = 0;
    if (!inited || !url || strncmp(url, "https://", 8) != 0 || !reply || reply_size < 2)
        return -1;
    CURL *c = curl_easy_init();
    if (!c) return -1;
    Mem m = {malloc(8192), 0, 8192};
    if (!m.buf) { curl_easy_cleanup(c); return -1; }
    m.buf[0] = 0;
    common(c, url);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    /* Verified OpenSSL trust via X509_STORE, bypassing curl's broken CA
     * file/blob import on Vita. Never accept a certificate blindly. */
    PollCa trust={0};
    if(!poll_ca_read(&trust)) {free(m.buf);curl_easy_cleanup(c);return -1;}
    curl_easy_setopt(c,CURLOPT_CAINFO,(char *)NULL);
    curl_easy_setopt(c,CURLOPT_CAPATH,(char *)NULL);
    CURLcode cfg=curl_easy_setopt(c,CURLOPT_SSL_CTX_FUNCTION,poll_ssl_ctx);
    if(cfg==CURLE_OK)
        cfg=curl_easy_setopt(c,CURLOPT_SSL_CTX_DATA,&trust);
    if(cfg!=CURLE_OK) {
        snprintf(err,sizeof(err),"HTTPS: custom CA context unsupported (%d)",(int)cfg);
        free(trust.data);free(m.buf);curl_easy_cleanup(c);return -1;
    }
    char tls_error[CURL_ERROR_SIZE] = {0};
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, tls_error);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(c, CURLOPT_FAILONERROR, 0L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, mem_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &m);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    struct curl_slist *headers = NULL;
    if (post_json) {
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(c, CURLOPT_POST, 1L);
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, post_json);
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)strlen(post_json));
    }
    CURLcode result = curl_easy_perform(c);
    long http = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &http);
    if (headers) curl_slist_free_all(headers);
    curl_easy_cleanup(c);
    free(trust.data);
    if (result == CURLE_OK) snprintf(reply, reply_size, "%s", m.buf);
    else snprintf(err, sizeof(err), "HTTPS (%d): %.120s", (int)result,
                  tls_error[0] ? tls_error : curl_easy_strerror(result));
    free(m.buf);
    return result == CURLE_OK ? (int)http : -1;
}


/* ------------------------------------------------------------------ download para arquivo */

#define WBUF (512 * 1024) /* junta os pedaços antes de gravar no cartão */

typedef struct {
    SceUID fd;
    char *buf;
    int used, failed;
    NetProgress *pr;
    double t0, t_last;
    long long b_last;
} Dl;

static double now_s(void) { return sceKernelGetProcessTimeWide() / 1000000.0; }

static int flush(Dl *d) {
    if (d->used && sceIoWrite(d->fd, d->buf, d->used) != d->used) {
        d->failed = 1;
        return -1;
    }
    d->used = 0;
    return 0;
}

static size_t file_cb(void *data, size_t s, size_t n, void *u) {
    Dl *d = u;
    size_t t = s * n, off = 0;
    while (off < t) {
        size_t k = t - off;
        if (k > (size_t)(WBUF - d->used)) k = WBUF - d->used;
        memcpy(d->buf + d->used, (char *)data + off, k);
        d->used += (int)k;
        off += k;
        if (d->used == WBUF && flush(d) < 0) return 0;
    }
    return t;
}

static int prog_cb(void *u, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ut, curl_off_t un) {
    (void)ut;
    (void)un;
    Dl *d = u;
    NetProgress *p = d->pr;
    if (!p) return 0;
    if (dltotal > 0) p->total = dltotal;
    p->done = dlnow;
    double t = now_s();
    if (t - d->t_last >= .5) {
        float inst = (float)((dlnow - d->b_last) / (t - d->t_last));
        p->speed = p->speed <= 0 ? inst : p->speed * .6f + inst * .4f;
        d->t_last = t;
        d->b_last = dlnow;
    }
    return p->cancel ? 1 : 0;
}

int net_download(const char *url, const char *path, NetProgress *pr) {
    if (!inited) {
        snprintf(err, sizeof(err), "rede não iniciada");
        return NET_OFFLINE;
    }
    Dl d;
    memset(&d, 0, sizeof(d));
    d.pr = pr;
    d.buf = malloc(WBUF);
    if (!d.buf) return NET_ERR;
    d.fd = sceIoOpen(path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (d.fd < 0) {
        free(d.buf);
        snprintf(err, sizeof(err), "não deu para criar %s", path);
        return NET_DISK;
    }
    d.t0 = d.t_last = now_s();
    CURL *c = curl_easy_init();
    common(c, url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, file_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &d);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, prog_cb);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &d);
    curl_easy_setopt(c, CURLOPT_BUFFERSIZE, 256 * 1024L);
    CURLcode r = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    if (r == CURLE_OK) flush(&d);
    sceIoClose(d.fd);
    free(d.buf);
    if (r == CURLE_ABORTED_BY_CALLBACK) {
        sceIoRemove(path);
        return NET_CANCELED;
    }
    if (d.failed || r == CURLE_WRITE_ERROR) {
        sceIoRemove(path);
        snprintf(err, sizeof(err), "falha ao gravar no cartão (sem espaço?)");
        return NET_DISK;
    }
    if (r != CURLE_OK) {
        sceIoRemove(path);
        if (code >= 400) {
            snprintf(err, sizeof(err), "HTTP %ld", code);
            return NET_HTTP;
        }
        snprintf(err, sizeof(err), "%s", curl_easy_strerror(r));
        return NET_ERR;
    }
    /* Drive may send a quota HTML page with HTTP 200. */
    if (!strncmp(url, "https://drive.usercontent.google.com/", 37) ||
        !strncmp(url, "https://drive.google.com/", 25)) {
        char prefix[4097];
        SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
        int count = fd >= 0 ? sceIoRead(fd, prefix, sizeof(prefix) - 1) : -1;
        if (fd >= 0) sceIoClose(fd);
        if (count > 0) {
            prefix[count] = 0;
            if (prefix[0] == '<' && (strstr(prefix, "Quota exceeded") ||
                strstr(prefix, "Too many users have viewed or downloaded"))) {
                sceIoRemove(path);
                snprintf(err, sizeof(err), "Google Drive: download quota exceeded.");
                return NET_QUOTA;
            }
        }
    }
    if (pr) pr->done = pr->total > 0 ? pr->total : pr->done;
    return NET_OK;
}
