/* Rede: libcurl + OpenSSL sobre o SceNet, como no VitaSeed (src/http.c), que
 * explica por que o sceSsl nativo não serve para o GitHub. */
#include "net.h"
#ifdef WS_BETA_TEST
#include "beta.h"
#endif
#include "fsutil.h"
#include <psp2/io/stat.h>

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
#include <openssl/rand.h>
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
static int poll_ca_read(PollCa *ca,const char *path) {
    memset(ca,0,sizeof(*ca));
    FILE *f=fopen(path,"rb");
    if(!f) {
        snprintf(err,sizeof(err),"HTTPS: CA bundle missing (app0)");
        return 0;
    }
    if(fseek(f,0,SEEK_END)!=0) { fclose(f); return 0; }
    long n=ftell(f);
    if(n<512 || n>512*1024 || fseek(f,0,SEEK_SET)!=0) {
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
    const char *ca_path="app0:data/certs/cacert.pem";
#ifdef WS_BETA_TEST
    if(!strncmp(url,"https://wolffs-store-beta.gabrielfwchaves.workers.dev/",sizeof("https://wolffs-store-beta.gabrielfwchaves.workers.dev/")-1)||
       !strncmp(url,"https://downloads.wolffsroom.store/",sizeof("https://downloads.wolffsroom.store/")-1))
        ca_path="app0:data/certs/r2-ca.pem";
#endif
    if(!poll_ca_read(&trust,ca_path)) {free(m.buf);curl_easy_cleanup(c);return -1;}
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
    long timeout=20L;
#ifdef WS_BETA_TEST
    if(!strcmp(url,"https://wolffs-store-beta.gabrielfwchaves.workers.dev/v1/report"))timeout=90L;
#endif
    curl_easy_setopt(c, CURLOPT_TIMEOUT, timeout);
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
    long verify_result = 0;
    if (result == CURLE_PEER_FAILED_VERIFICATION)
        curl_easy_getinfo(c, CURLINFO_SSL_VERIFYRESULT, &verify_result);
    if (headers) curl_slist_free_all(headers);
    curl_easy_cleanup(c);
    free(trust.data);
    if (result == CURLE_OK && m.len >= (size_t)reply_size) result=CURLE_WRITE_ERROR;
    if (result == CURLE_OK) snprintf(reply, reply_size, "%s", m.buf);
    else snprintf(err, sizeof(err), "HTTPS (%d): %.120s", (int)result,
                  tls_error[0] ? tls_error : curl_easy_strerror(result));
    free(m.buf);
    if (verify_result == X509_V_ERR_CERT_NOT_YET_VALID || verify_result == X509_V_ERR_CERT_HAS_EXPIRED) {
        snprintf(err,sizeof(err),"Check the PS Vita date and time. Certificate dates could not be verified.");
        return NET_CERT_TIME;
    }
    return result == CURLE_OK ? (int)http : -1;
}


/* ------------------------------------------------------------------ download para arquivo */

#define WBUF (512 * 1024) /* junta os pedaços antes de gravar no cartão */

typedef struct {
    SceUID fd;
    char *buf;
    int used, failed;
    NetProgress *pr;
    long long offset;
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
    if (dltotal > 0) p->total = d->offset + dltotal;
    p->done = d->offset + dlnow;
    double t = now_s();
    if (t - d->t_last >= .5) {
        float inst = (float)((dlnow - d->b_last) / (t - d->t_last));
        p->speed = p->speed <= 0 ? inst : p->speed * .6f + inst * .4f;
        d->t_last = t;
        d->b_last = dlnow;
    }
    return p->cancel ? 1 : 0;
}

#ifdef WS_R2_TEST
#define R2_URL "https://downloads.wolffsroom.store/v1/download/re4gc.zip"
#define R2_SIZE 2511645092LL
static size_t r2_header(char *data,size_t size,size_t n,void *u) {
    size_t len=size*n;
    if(len>8 && len<150 && !strncasecmp(data,"etag:",5)) {
        size_t a=5,b=len;
        while(a<b&&(data[a]==' '||data[a]=='\t')) a++;
        while(b>a&&(data[b-1]=='\r'||data[b-1]=='\n'||data[b-1]==' ')) b--;
        if(b>a+2&&data[a]=='"'&&data[b-1]=='"') {
            memcpy(u,data+a,b-a); ((char*)u)[b-a]=0;
        }
    }
    return len;
}
static int r2_ca_read(PollCa *ca) {
    memset(ca,0,sizeof(*ca));
    FILE *f=fopen("app0:data/certs/r2-ca.pem","rb");
    if(!f) {
        snprintf(err,sizeof(err),"HTTPS: CA bundle missing (app0)");
        return 0;
    }
    if(fseek(f,0,SEEK_END)!=0) { fclose(f); return 0; }
    long n=ftell(f);
    if(n<512 || n>512*1024 || fseek(f,0,SEEK_SET)!=0) {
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
static int r2_common(CURL *c,const char *url,struct curl_slist *h,PollCa *trust) {
    common(c,url);
    curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L);
    curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(c,CURLOPT_CAINFO,(char*)NULL);
    curl_easy_setopt(c,CURLOPT_CAPATH,(char*)NULL);
    if(curl_easy_setopt(c,CURLOPT_SSL_CTX_FUNCTION,poll_ssl_ctx)!=CURLE_OK ||
       curl_easy_setopt(c,CURLOPT_SSL_CTX_DATA,trust)!=CURLE_OK) return 0;
    curl_easy_setopt(c,CURLOPT_HTTPHEADER,h);
    return 1;
}
static int r2_verify(const char *path,NetProgress *pr,const char *expected) {
    unsigned char *buf=malloc(512*1024), digest[32]; unsigned int n=0;
    if(!buf) return 0;
    SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);
    EVP_MD_CTX *ctx=EVP_MD_CTX_create();
    int ok=fd>=0&&ctx&&EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1;
    while(ok) {
        if(pr&&pr->cancel) {ok=0;break;}
        int got=sceIoRead(fd,buf,512*1024);
        if(got<0) {ok=0;break;} if(!got) break;
        ok=EVP_DigestUpdate(ctx,buf,got)==1;
    }
    if(ok) ok=EVP_DigestFinal_ex(ctx,digest,&n)==1&&n==32;
    if(ctx) EVP_MD_CTX_destroy(ctx);
    if(fd>=0) sceIoClose(fd);
    free(buf);
    if(!ok) return 0;
    char hex[65]; for(int i=0;i<32;i++) snprintf(hex+2*i,3,"%02x",digest[i]);
    return !strcmp(hex,expected);
}
static int authorized_download(const char *url,const char *path,NetProgress *pr,
                               struct curl_slist *h,long long expected_size,const char*expected_hash) {
    int result=NET_ERR;
    err[0]=0;
    char etag[160]="";
    PollCa trust={0};
    if(!r2_ca_read(&trust)) goto done;
    CURL *head=curl_easy_init();
    if(!head) goto done;
    if(!r2_common(head,url,h,&trust)) {curl_easy_cleanup(head); goto done;}
    curl_easy_setopt(head,CURLOPT_NOBODY,1L);
    curl_easy_setopt(head,CURLOPT_TIMEOUT,45L);
    curl_easy_setopt(head,CURLOPT_HEADERFUNCTION,r2_header);
    curl_easy_setopt(head,CURLOPT_HEADERDATA,etag);
    CURLcode hr=curl_easy_perform(head); long hc=0; curl_off_t length=-1;
    curl_easy_getinfo(head,CURLINFO_RESPONSE_CODE,&hc);
    curl_easy_getinfo(head,CURLINFO_CONTENT_LENGTH_DOWNLOAD_T,&length);
    curl_easy_cleanup(head);
    if(hr!=CURLE_OK||hc!=200||length!=expected_size||!etag[0]) {
        snprintf(err,sizeof(err),"R2 HEAD: HTTP %ld (%s)",hc,curl_easy_strerror(hr)); goto done;
    }
    char match[192]; snprintf(match,sizeof(match),"If-Match: %s",etag);
    struct curl_slist *hh=curl_slist_append(h,match);
    if(!hh) goto done;
    h=hh;
    sceIoRemove(path);
    for(int attempt=0;attempt<3;attempt++) {
        if(pr&&pr->cancel) {result=NET_CANCELED; break;}
        SceIoStat st; memset(&st,0,sizeof(st));
        long long offset=sceIoGetstat(path,&st)>=0?(long long)st.st_size:0;
        if(offset<0||offset>=expected_size) {sceIoRemove(path); offset=0;}
        Dl d; memset(&d,0,sizeof(d)); d.offset=offset; d.pr=pr; d.buf=malloc(WBUF);
        if(!d.buf) break;
        d.fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|(offset?SCE_O_APPEND:SCE_O_TRUNC),0777);
        if(d.fd<0) {snprintf(err,sizeof(err),"Cannot create download file (0x%08x): %s",(unsigned)d.fd,path);free(d.buf); result=NET_DISK; break;}
        d.t0=d.t_last=now_s();
        if(pr) {pr->done=offset; pr->total=expected_size; pr->speed=0;}
        CURL *c=curl_easy_init();
        if(!c) {sceIoClose(d.fd); free(d.buf); break;}
        if(!r2_common(c,url,h,&trust)) {curl_easy_cleanup(c); sceIoClose(d.fd); free(d.buf); break;}
        if(offset) curl_easy_setopt(c,CURLOPT_RESUME_FROM_LARGE,(curl_off_t)offset);
        curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,file_cb);
        curl_easy_setopt(c,CURLOPT_WRITEDATA,&d);
        curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
        curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,prog_cb);
        curl_easy_setopt(c,CURLOPT_XFERINFODATA,&d);
        curl_easy_setopt(c,CURLOPT_BUFFERSIZE,256*1024L);
        CURLcode r=curl_easy_perform(c); long code=0;
        curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
        curl_easy_cleanup(c);
        if(code==(offset?206:200)) flush(&d);
        sceIoClose(d.fd); free(d.buf);
        if(r==CURLE_ABORTED_BY_CALLBACK) {result=NET_CANCELED; break;}
        if(d.failed||r==CURLE_WRITE_ERROR) {result=NET_DISK; break;}
        if(code>=400||(code!=0&&code!=(offset?206:200))) {
            snprintf(err,sizeof(err),"R2: HTTP %ld",code); result=NET_HTTP; break;
        }
        memset(&st,0,sizeof(st));
        if(r==CURLE_OK&&sceIoGetstat(path,&st)>=0&&(long long)st.st_size==expected_size) {
            if(pr) pr->done=pr->total=expected_size;
            if(r2_verify(path,pr,expected_hash)) result=NET_OK;
            else {result=pr&&pr->cancel?NET_CANCELED:NET_ERR; snprintf(err,sizeof(err),"R2: SHA-256 verification failed");}
            break;
        }
        snprintf(err,sizeof(err),"R2: %s (retry %d)",curl_easy_strerror(r),attempt+1);
        if(r==CURLE_OK) sceIoRemove(path);
    }
done:
    free(trust.data);
    curl_slist_free_all(h);
    if(result!=NET_OK&&!err[0]){
        if(result==NET_DISK)snprintf(err,sizeof(err),"Could not write the download. Check free space and storage access.");
        else snprintf(err,sizeof(err),"Download failed (code %d).",result);
    }
    if(result!=NET_OK) sceIoRemove(path);
    return result;
}

static int private_download(const char *url,const char *path,NetProgress *pr) {
    int size=0;char *token=fs_read(WS_DATA "/r2-token.txt",&size);
    if(!token){snprintf(err,sizeof(err),"R2: missing r2-token.txt");return NET_ERR;}
    while(size>0&&(token[size-1]=='\r'||token[size-1]=='\n'))token[--size]=0;
    if(size!=64||strspn(token,"0123456789abcdef")!=64){memset(token,0,size);free(token);return NET_ERR;}
    char auth[96];snprintf(auth,sizeof(auth),"Authorization: Bearer %s",token);memset(token,0,size);free(token);
    struct curl_slist*h=curl_slist_append(NULL,auth);memset(auth,0,sizeof(auth));if(!h)return NET_ERR;
    return authorized_download(url,path,pr,h,R2_SIZE,"34c9aba3ee2bdb42580a659cdaa53c07d3dc08381e3d7787497203f6cab820ff");
}
#ifdef WS_BETA_TEST
int net_nothuman_download(const char*url,const char*path,NetProgress*pr,long long size,const char*hash){
 static const char prefix[]="https://downloads.wolffsroom.store/v1/download/nothuman/";
 if(!url||strncmp(url,prefix,sizeof(prefix)-1)||strchr(url,'?')||strchr(url,'#')||strstr(url,"..")||size<=0||size>17179869184LL||!hash||strlen(hash)!=64||strspn(hash,"0123456789abcdef")!=64)return NET_ERR;
 return authorized_download(url,path,pr,NULL,size,hash);
}
int net_beta_download(const char*url,const char*path,NetProgress*pr,long long size,const char*hash,char transfer[33]){
    transfer[0]=0;
    static const char prefix[]=BETA_API "/v1/download/";
    if(strncmp(url,prefix,sizeof(prefix)-1)||size<=0||size>17179869184LL||strlen(hash)!=64||strspn(hash,"0123456789abcdef")!=64)return NET_ERR;
    const char *a=url+sizeof(prefix)-1;
    if(!a[0]||strspn(a,"abcdefghijklmnopqrstuvwxyz0123456789-/")!=strlen(a))return NET_ERR;
    char device[65]={0},credential[65]={0},auth[96],dev[96];
    if(!beta_credentials(device,credential)){snprintf(err,sizeof(err),"Beta access required");return NET_ERR;}
    snprintf(auth,sizeof(auth),"Authorization: Bearer %s",credential);snprintf(dev,sizeof(dev),"X-Wolffs-Device: %s",device);
    memset(credential,0,sizeof(credential));memset(device,0,sizeof(device));
    struct curl_slist *h=curl_slist_append(NULL,auth);memset(auth,0,sizeof(auth));if(!h)return NET_ERR;
    struct curl_slist *hh=curl_slist_append(h,dev);memset(dev,0,sizeof(dev));if(!hh){curl_slist_free_all(h);return NET_ERR;}
    unsigned char rnd[16];
    if(RAND_bytes(rnd,sizeof(rnd))==1){
        for(int i=0;i<16;i++)snprintf(transfer+i*2,3,"%02x",rnd[i]);
        char header[64];snprintf(header,sizeof(header),"X-Wolffs-Transfer: %s",transfer);
        struct curl_slist *tracked=curl_slist_append(hh,header);
        if(tracked)hh=tracked;else transfer[0]=0;
    }
    return authorized_download(url,path,pr,hh,size,hash);
}
void net_beta_complete(const char*url,const char*hash,const char*transfer){
    static const char prefix[]=BETA_API "/v1/download/";
    if(strncmp(url,prefix,sizeof(prefix)-1)||strlen(transfer)!=32||strspn(transfer,"0123456789abcdef")!=32||strlen(hash)!=64||strspn(hash,"0123456789abcdef")!=64)return;
    const char *a=url+sizeof(prefix)-1,*slash=strchr(a,'/');
    if(!slash||slash==a||slash-a>63||!slash[1]||strlen(slash+1)>63||strchr(slash+1,'/')||strspn(a,"abcdefghijklmnopqrstuvwxyz0123456789-/")!=strlen(a))return;
    char project[64];snprintf(project,sizeof(project),"%.*s",(int)(slash-a),a);
    char device[65]={0},credential[65]={0},payload[512]={0},reply[512]={0};
    if(!beta_credentials(device,credential))return;
    snprintf(payload,sizeof(payload),"{\"device\":\"%s\",\"credential\":\"%s\",\"project\":\"%s\",\"asset\":\"%s\",\"hash\":\"%s\",\"transfer\":\"%s\"}",device,credential,project,slash+1,hash,transfer);
    int http=net_json_verified(BETA_API "/v1/download-complete",payload,reply,sizeof(reply));
    if(http!=200&&(http<0||http>=500))http=net_json_verified(BETA_API "/v1/download-complete",payload,reply,sizeof(reply));
    memset(payload,0,sizeof(payload));memset(credential,0,sizeof(credential));memset(reply,0,sizeof(reply));
    if(http!=200)ws_log("Beta download confirmation unavailable (HTTP %d)",http);
}
#endif
#endif

int net_download(const char *url, const char *path, NetProgress *pr) {
    if (!inited) {
        snprintf(err, sizeof(err), "rede não iniciada");
        return NET_OFFLINE;
    }
#ifdef WS_R2_TEST
    if (!strcmp(url,R2_URL)) return private_download(url,path,pr);
#endif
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
