#ifdef WS_BETA_TEST
#include "beta.h"
#include "media_install.h"
#include "nothuman_public.h"
#endif
#include "jobs.h"
#include "background_data.h"
#include "vendor/liveareaplus/beta_transfer.h"
#include "fsutil.h"
#include "install.h"
#include "touch_plugin.h"
#include "re4_install.h"

#include <psp2/io/fcntl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/shellutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Job jobs[MAX_JOBS]; /* posições fixas: o trabalhador guarda ponteiros para elas */
static int next_id = 1;
static volatile unsigned version;
static int background_resume_needed;
static SceUID mtx = -1;

static void lock(void) { sceKernelLockMutex(mtx, 1, NULL); }
static void unlock(void) { sceKernelUnlockMutex(mtx, 1); }
static void set_state(Job *j, int s) {
    j->state = s;
    version++;
}

unsigned jobs_version(void) { return version; }

int jobs_count(void) {
    int n = 0;
    for (int i = 0; i < MAX_JOBS; i++) n += jobs[i].used;
    return n;
}

/* i-ésimo trabalho por ordem de criação */
Job *jobs_get(int i) {
    int last = 0;
    for (int k = 0; k <= i; k++) {
        Job *best = NULL;
        for (int s = 0; s < MAX_JOBS; s++)
            if (jobs[s].used && jobs[s].id > last && (!best || jobs[s].id < best->id)) best = &jobs[s];
        if (!best) return NULL;
        if (k == i) return best;
        last = best->id;
    }
    return NULL;
}

Job *jobs_find(const char *slug, int dl) {
    Job *best = NULL;
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].used && jobs[i].kind != JK_SELF && jobs[i].dl == dl && !strcmp(jobs[i].slug, slug) &&
            (!best || jobs[i].id > best->id))
            best = &jobs[i];
    return best;
}

int jobs_active(void) {
    int n = 0;
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].used && jobs[i].state < J_DONE) n++;
    return n;
}

int jobs_toggle_pause(int id){
 for(int i=0;i<MAX_JOBS;i++){
  Job*j=&jobs[i];if(!j->used||j->id!=id)continue;
  if(!j->background||!j->background_token||j->state>=J_DONE)return LP_DATA_PAUSE_STAGE;
  if(j->paused==2)return LP_DATA_PAUSE_PENDING_ERROR;
  int r=ws_bg_pause(j->background_token,!j->paused);
  if(r>=0){j->paused=2;j->pr.speed=0;j->sample_time=0;version++;}else ws_log("pause: action failed %08X",(unsigned)r);return r;
 }return LP_DATA_PAUSE_STAGE;
}
void jobs_cancel(int id) {
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].used && jobs[i].id == id && jobs[i].state < J_DONE) {
            jobs[i].pr.cancel = 1;
            if(jobs[i].background && jobs[i].background_token)ws_bg_cancel(jobs[i].background_token);
            if (jobs[i].state == J_QUEUED) set_state(&jobs[i], J_CANCELED);
        }
}

void jobs_clear_finished(void) {
    lock();
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].used && jobs[i].state >= J_DONE && !jobs[i].bg_install_queued) {if(jobs[i].background&&jobs[i].background_token)ws_bg_forget(jobs[i].background_token);jobs[i].used = 0;}
    version++;
    unlock();
}

/* posição livre; se não houver, reaproveita o concluído mais antigo */
static Job *slot(void) {
    Job *j = NULL;
    for (int i = 0; i < MAX_JOBS && !j; i++)
        if (!jobs[i].used) j = &jobs[i];
    if (!j)
        for (int i = 0; i < MAX_JOBS; i++)
            if (jobs[i].state >= J_DONE && !jobs_install_ready(&jobs[i])&&!jobs[i].bg_install_queued && (!j || jobs[i].id < j->id)) j = &jobs[i];
    if (!j) return NULL;
    memset(j, 0, sizeof(*j));
    j->used = 1;
    j->id = next_id++;
    return j;
}

static int jobs_add_mode(const Post *p, int dl, const char *title, int confirm_replace,int background) {
    if (dl < 0 || dl >= p->ndls) return -1;
    const Download *d = &p->dls[dl];
    if(background && !ws_bg_supported(d))return -1;
    Job *old = jobs_find(p->slug, dl);
    if (old && old->state < J_DONE) return old->id; /* já está na fila */
    lock();
    Job *j = slot();
    if (!j) {
        unlock();
        return -1;
    }
    if(d->type==DL_TAI_PLUGIN &&
       (strcmp(p->slug,"dd-touchonvita") || strcmp(d->file,"DDTouchUI-v0.59.zip"))) {
        unlock();return -1;
    }
    j->kind = d->type == DL_TAI_PLUGIN ? JK_TAI_PLUGIN : d->type == DL_TRANS ? JK_TRANS : d->type == DL_APP_FILES ? JK_APP_FILES : d->type == DL_PLUGIN ? JK_PLUGIN : d->type == DL_FILE ? JK_FILE : d->type == DL_DATA ? JK_DATA : JK_VPK;
    snprintf(j->name, sizeof(j->name), "%s", title);
    snprintf(j->url, sizeof(j->url), "%s", background?ws_bg_url(d):d->url);
    j->background=background;
    if(lp_data_icon_title_valid(p->notification_titleid))
        snprintf(j->notification_titleid,sizeof(j->notification_titleid),"%s",p->notification_titleid);
    else if(!strcmp(p->slug,"resident-evil-4-livearea-manual"))
        snprintf(j->notification_titleid,sizeof(j->notification_titleid),"RE4GC0001");
    else for(int k=0;k<p->ndls;k++)if(p->dls[k].type==DL_VPK&&p->dls[k].ntids&&lp_data_icon_title_valid(p->dls[k].tids[0])){
        snprintf(j->notification_titleid,sizeof(j->notification_titleid),"%s",p->dls[k].tids[0]);break;
    }

    snprintf(j->background_root,sizeof(j->background_root),"%s",d->data_root);
    snprintf(j->background_sha256,sizeof(j->background_sha256),"%s",d->data_sha256);
    j->nmirrors = d->nmirrors;
    for (int k = 0; k < j->nmirrors; k++)
        snprintf(j->mirrors[k], sizeof(j->mirrors[k]), "%s", d->mirrors[k]);
    /* All Wolff's Room protected translation archives use one password.
     * Never rely on the downloaded catalog to provide it correctly. */
    const char *ext = strrchr(d->file, '.');
    int protected_translation = d->type == DL_TRANS || d->type == DL_APP_FILES ||
        (d->type == DL_VPK && ext &&
         (!strcasecmp(ext, ".zip") || !strcasecmp(ext, ".rar")));
    snprintf(j->password, sizeof(j->password), "%s",
             protected_translation ? "wolffsroom" : (d->password ? d->password : ""));
    j->confirm_replace = confirm_replace && (d->type == DL_TRANS || d->type == DL_APP_FILES);
    snprintf(j->file, sizeof(j->file), "%s", d->file[0] ? d->file : d->type==DL_VPK ? "download.vpk" : "download.bin");
    snprintf(j->version, sizeof(j->version), "%s", d->version);
    snprintf(j->slug, sizeof(j->slug), "%s", p->slug);
    j->dl = dl;
    for (int i = 0; i < d->ntids; i++) snprintf(j->tids[i], 10, "%s", d->tids[i]);
    j->ntids = d->ntids;
    j->re4_mode = d->re4_mode;
    snprintf(j->re4_hash, sizeof(j->re4_hash), "%s", d->re4_hash);
    j->size_hint = d->size;
    j->pr.total = d->size;
    set_state(j, J_QUEUED);
    unlock();
    return j->id;
}

int jobs_add(const Post*p,int dl,const char*title,int replace){return jobs_add_mode(p,dl,title,replace,0);}
int jobs_add_background(const Post*p,int dl,const char*title){return jobs_add_mode(p,dl,title,0,1);}

int jobs_install_ready(const Job*j){return j&&(j->background||j->kind==JK_BETA_FILE)&&
 (j->bg_fileonly==LP_DATA_VPK_FILE||(j->bg_fileonly==LP_DATA_BETA_ZIP&&!strcmp(j->slug,"no-im-not-a-human")))&&j->state==J_DONE&&!j->bg_install_queued&&!j->bg_installed;}
int jobs_install_downloaded(int id){
 lock();Job*source=NULL;for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].id==id){source=&jobs[i];break;}
 if(!jobs_install_ready(source)){unlock();return -1;}
 // Explicit user action only; never treat a completed transfer as an installation.
 const char *prefix=source->background?"ux0:Downloads/":"ux0:Downloads/Beta/";
 const char *leaf=source->msg+strlen(prefix);
 if(strncmp(source->msg,prefix,strlen(prefix))||
   !(source->bg_fileonly==LP_DATA_BETA_ZIP?lp_zip_name_valid(leaf):lp_vpk_name_valid(leaf))){unlock();return -1;}
 Job copy=*source;Job*j=slot();if(!j){unlock();return -1;}int new_id=j->id;
 *j=copy;j->id=new_id;j->background=0;j->background_token=0;j->bg_install_queued=j->bg_installed=0;j->downloaded_from_token=copy.background_token;
 j->source_id=copy.id;j->bg_beta_report=0;j->kind=copy.bg_fileonly==LP_DATA_BETA_ZIP?JK_DATA:JK_VPK;
 snprintf(j->local_vpk,sizeof(j->local_vpk),"%s",copy.msg);j->msg[0]=0;j->seen=0;j->phase=0;memset(&j->pr,0,sizeof(j->pr));j->state=J_QUEUED;
 source->bg_install_queued=1;
 version++;unlock();return new_id;
}


#ifdef WS_BETA_TEST
int jobs_add_beta_mode(const char*slug,int asset_index,int background){
    BetaProject p;if(!beta_project(slug,&p)||asset_index<0||asset_index>=p.count)return -1;
    if(background&&(strlen(p.slug)>=sizeof(jobs[0].slug)||strlen(p.version)>=sizeof(jobs[0].version)))return -1;
    const BetaAsset*a=&p.assets[asset_index];
    if(strcmp(a->type,"vpk")&&strcmp(a->type,"data"))return -1;
    char url[512];snprintf(url,sizeof(url),BETA_API "/v1/download/%s/%s",p.slug,a->id);
    lock();
    for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].state<J_DONE&&(jobs[i].kind==JK_BETA_FILE||(jobs[i].background&&lp_beta_url(jobs[i].url)))&&!strcmp(jobs[i].url,url)){int id=jobs[i].id;unlock();return id;}
    Job*j=slot();if(!j){unlock();return -1;}
    j->kind=JK_BETA_FILE;j->dl=!strcmp(a->type,"data")?1:0;j->background=background;
    snprintf(j->slug,sizeof(j->slug),"%s",p.slug);snprintf(j->version,sizeof(j->version),"%s",p.version);
    if(background){
     snprintf(j->notification_titleid,sizeof(j->notification_titleid),"%s",WS_BG_OWNER);
     snprintf(j->notification_icon,sizeof(j->notification_icon),"app0:sce_sys/icon0.png");
     for(int i=0;i<g_nposts;i++)if(!strcmp(g_posts[i].slug,p.slug)){
      const Post*post=&g_posts[i];char icon[256];
      if(post->download_icon_url){store_cache_path(post->download_icon_url,icon,sizeof(icon));if(fs_exists(icon))snprintf(j->notification_icon,sizeof(j->notification_icon),"%s",icon);}
      if(!strcmp(j->notification_icon,"app0:sce_sys/icon0.png")){snprintf(icon,sizeof(icon),"app0:data/download-icons/%s.png",post->slug);if(fs_exists(icon))snprintf(j->notification_icon,sizeof(j->notification_icon),"%s",icon);}
      if(!strcmp(j->notification_icon,"app0:sce_sys/icon0.png")&&lp_data_icon_title_valid(post->notification_titleid)){
       snprintf(icon,sizeof(icon),"ux0:app/%s/sce_sys/icon0.png",post->notification_titleid);if(fs_exists(icon))snprintf(j->notification_icon,sizeof(j->notification_icon),"%s",icon);
      }break;
     }
    }
    snprintf(j->name,sizeof(j->name),"Beta: %s",a->name);
    snprintf(j->url,sizeof(j->url),"%s",url);
    snprintf(j->file,sizeof(j->file),"%.40s-%.40s-%.12s.%s",p.slug,a->id,a->sha256,!strcmp(a->type,"vpk")?"vpk":"zip");
    snprintf(j->background_sha256,sizeof(j->background_sha256),"%s",a->sha256);
    j->size_hint=j->pr.total=a->size;
    set_state(j,J_QUEUED);unlock();return j->id;
}
int jobs_add_beta(const char*s,int a){return jobs_add_beta_mode(s,a,0);}
int jobs_add_nothuman_public(int kind){return jobs_add_nothuman_mode(kind,0);}
int jobs_add_nothuman_mode(int kind,int background){
 if(kind<0||kind>2)return -1;
 lock();
 for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].state<J_DONE&&jobs[i].kind==JK_NH_PUBLIC&&!strcmp(jobs[i].slug,"no-im-not-a-human")&&jobs[i].dl==kind){int id=jobs[i].id;unlock();return id;}
 Job*j=slot();if(!j){unlock();return -1;}
 j->kind=JK_NH_PUBLIC;j->dl=kind;j->background=background;snprintf(j->slug,sizeof(j->slug),"no-im-not-a-human");
 snprintf(j->name,sizeof(j->name),"NotHuman: %s",kind==1?"Game data":kind==2?"Install / Update":"VPK");snprintf(j->file,sizeof(j->file),"%s",kind==1?"NotHuman_Data.zip":"NotHuman.vpk");
 set_state(j,J_QUEUED);unlock();return j->id;
}
#endif
int jobs_add_self(const AppRelease *app) {
    lock();
    Job *j = slot();
    if (!j) {
        unlock();
        return -1;
    }
    j->kind = JK_SELF;
    snprintf(j->name, sizeof(j->name), "Wolff's Store v%s", app->version);
    snprintf(j->url, sizeof(j->url), "%s", app->url);
    snprintf(j->file, sizeof(j->file), "WolffsStore-update.vpk");
    snprintf(j->version, sizeof(j->version), "%s", app->version);
    j->size_hint = j->pr.total = app->size;
    j->dl = -1;
    set_state(j, J_QUEUED);
    unlock();
    return j->id;
}

/* ------------------------------------------------------------------ trabalhador */

static void fail(Job *j, const char *why) {
    if (!j->pr.cancel) ws_log("download/instalação falhou: %s [%s] %s", j->name, j->url, why);
    utf8_to_latin1(why, j->msg, sizeof(j->msg));
    set_state(j, j->pr.cancel ? J_CANCELED : J_ERROR);
}

static int check_space(Job *j, double factor) {
    long long free_b = fs_free_space("ux0:");
    if (j->size_hint <= 0 || free_b < 0) return 1;
    long long need = (long long)(j->size_hint * factor) + 16 * 1024 * 1024;
    if (free_b >= need) return 1;
    char m[160];
    snprintf(m, sizeof(m), "Espaço insuficiente: precisa de %lld MB livres em ux0: (há %lld MB).",
             need / (1024 * 1024), free_b / (1024 * 1024));
    fail(j, m);
    return 0;
}

static int download(Job *j, const char *dst) {
    set_state(j, J_RESOLVE);
    char part[300];
    snprintf(part, sizeof(part), "%s.part", dst);
    char original[512];
    snprintf(original, sizeof(original), "%s", j->url);
    char error[192] = "";
    for (int attempt = 0; attempt <= j->nmirrors; attempt++) {
        if (j->pr.cancel) { fail(j, "Cancelado."); return -1; }
        const char *candidate = attempt ? j->mirrors[attempt - 1] : original;
        if (!candidate[0]) continue;
        char resolved[640];
        snprintf(resolved, sizeof(resolved), "%s", candidate);
        if (strstr(candidate, "mega.nz/file/")) {
            /* Mega usa chave de criptografia e API própria: não é URL de arquivo direto. */
            ws_log("download: espelho MEGA não suporta acesso direto no Vita: %s", candidate);
            snprintf(error, sizeof(error), "MEGA requer download manual no navegador.");
            continue;
        }
        if (strstr(candidate, "mediafire.com/file/")) {
            set_state(j, J_RESOLVE);
            if (net_resolve_mediafire(candidate, resolved, sizeof(resolved)) < 0) {
                ws_log("download: MediaFire não forneceu URL direta");
                snprintf(error, sizeof(error), "Não foi possível resolver o link MediaFire.");
                continue;
            }
        }
        ws_log("download: attempting mirror %d/%d [%s]", attempt + 1,
               j->nmirrors + 1, strstr(candidate, "drive.usercontent.google.com")
               ? "Google Drive" : strstr(candidate, "mediafire.com") ? "MediaFire" : "external");
        set_state(j, J_DOWNLOAD);
        j->pr.done = 0;
        j->pr.total = j->size_hint;
        j->pr.speed = 0;
        sceIoRemove(part);
        int r = net_download(resolved, part, &j->pr);
        if (r != NET_OK) {
            snprintf(error, sizeof(error), "%s", r == NET_CANCELED ? "Cancelado." : net_error());
            ws_log("download: espelho %d falhou: %s", attempt + 1, error);
            set_state(j, J_RESOLVE);
            sceIoRemove(part);
            if (r == NET_CANCELED || j->pr.cancel) { fail(j, "Cancelado."); return -1; }
            continue;
        }
        if (j->kind == JK_VPK || j->kind == JK_SELF || j->kind == JK_TRANS ||
            j->kind == JK_DATA || j->kind == JK_APP_FILES) {
            unsigned char magic[8] = {0};
            SceUID fd = sceIoOpen(part, SCE_O_RDONLY, 0);
            if (fd >= 0) { sceIoRead(fd, magic, sizeof(magic)); sceIoClose(fd); }
            int is_zip = magic[0] == 'P' && magic[1] == 'K';
            int is_rar = !memcmp(magic, "Rar!\x1A\x07", 6);
            if (!is_zip && !((j->kind == JK_APP_FILES || j->kind == JK_TRANS) && is_rar)) {
                snprintf(error, sizeof(error), "O espelho não retornou um ZIP/VPK ou RAR válido.");
                ws_log("download: espelho %d retornou dados inválidos", attempt + 1);
                sceIoRemove(part);
                continue;
            }
        }
        sceIoRemove(dst);
        if (sceIoRename(part, dst) < 0) {
            fail(j, "Não foi possível gravar o download.");
            return -1;
        }
        return 0;
    }
    fail(j, error[0] ? error : "Nenhum espelho disponível.");
    return -1;
}

/* Busca um VPK dentro do ZIP: até 4 níveis, sem instalar arquivos estranhos. */
static int find_nested_vpk(const char *dir, char *out, size_t cap, int depth) {
    if (depth > 4) return 0;
    SceUID d = sceIoDopen(dir);
    if (d < 0) return 0;
    int found = 0;
    SceIoDirent e;
    while (!found) {
        memset(&e, 0, sizeof(e));
        if (sceIoDread(d, &e) <= 0) break;
        if (!strcmp(e.d_name, ".") || !strcmp(e.d_name, "..")) continue;
        char path[512];
        if (snprintf(path, sizeof(path), "%s/%s", dir, e.d_name) >= (int)sizeof(path)) continue;
        if (SCE_S_ISDIR(e.d_stat.st_mode)) {
            found = find_nested_vpk(path, out, cap, depth + 1);
        } else if (SCE_S_ISREG(e.d_stat.st_mode)) {
            const char *ext = strrchr(e.d_name, '.');
            if (ext && !strcasecmp(ext, ".vpk") && strlen(path) < cap) {
                snprintf(out, cap, "%s", path);
                found = 1;
            }
        }
    }
    sceIoDclose(d);
    return found;
}

/* Arquivos de transporte não pertencem à pasta ux0:app do jogo. */
static int app_skip_aux(const char *name) {
    const char *ext = strrchr(name, '.');
    return !strcasecmp(name, ".DS_Store") ||
           (ext && (!strcasecmp(ext, ".torrent") ||
                    !strcasecmp(ext, ".url") || !strcasecmp(ext, ".nfo") ||
                    !strcasecmp(ext, ".md") || !strcasecmp(ext, ".txt")));
}

/* Pré-valida a pasta PCSF00007 antes de tocar no jogo instalado.
 * Um RAR que só contém um .torrent não é um pacote instalável. */
static int app_payload_valid(const char *dir, int depth, int *files) {
    if (depth > 12) return -1;
    SceUID d = sceIoDopen(dir);
    if (d < 0) return -1;
    SceIoDirent e;
    int result = 0;
    for (;;) {
        memset(&e, 0, sizeof(e));
        if (sceIoDread(d, &e) <= 0) break;
        if (!strcmp(e.d_name, ".") || !strcmp(e.d_name, "..")) continue;
        char path[512];
        if (snprintf(path, sizeof(path), "%s/%s", dir, e.d_name) >= (int)sizeof(path)) { result = -1; break; }
        if (SCE_S_ISDIR(e.d_stat.st_mode)) {
            if (app_payload_valid(path, depth + 1, files) < 0) { result = -1; break; }
        } else if (SCE_S_ISREG(e.d_stat.st_mode)) {
            if (app_skip_aux(e.d_name)) continue;
            if (e.d_stat.st_size > 0) (*files)++;
        }
    }
    sceIoDclose(d);
    return result;
}

/* Primeira passagem: identifica conflitos com backups já existentes antes de copiar. */
static int app_preflight(const char *src, const char *dst, const char *bak, int depth) {
    if (depth > 12) return -1;
    SceUID d = sceIoDopen(src);
    if (d < 0) return -1;
    SceIoDirent e;
    int result = 0;
    for (;;) {
        memset(&e, 0, sizeof(e));
        if (sceIoDread(d, &e) <= 0) break;
        if (!strcmp(e.d_name, ".") || !strcmp(e.d_name, "..")) continue;
        char a[512], b[512], c[512];
        if (snprintf(a, sizeof(a), "%s/%s", src, e.d_name) >= (int)sizeof(a) ||
            snprintf(b, sizeof(b), "%s/%s", dst, e.d_name) >= (int)sizeof(b) ||
            snprintf(c, sizeof(c), "%s/%s", bak, e.d_name) >= (int)sizeof(c)) { result = -1; break; }
        if (app_skip_aux(e.d_name) && SCE_S_ISREG(e.d_stat.st_mode)) continue;
        if (SCE_S_ISDIR(e.d_stat.st_mode)) {
            if (fs_exists(b) && !fs_is_dir(b)) { result = -1; break; }
            if (app_preflight(a, b, c, depth + 1) < 0) { result = -1; break; }
        } else if (SCE_S_ISREG(e.d_stat.st_mode)) {
            if (fs_is_dir(b) || (fs_exists(b) && fs_exists(c))) { result = -1; break; }
        } else { result = -1; break; }
    }
    sceIoDclose(d);
    return result;
}

/* Mescla arquivos com cópia de segurança dos originais.
 * Cada arquivo novo é gravado antes em .wsnew, nunca truncando o original. */
static int app_apply_files(const char *src, const char *dst, const char *bak,
                           int depth, volatile int *cancel) {
    if (depth > 12) return -1;
    SceUID d = sceIoDopen(src);
    if (d < 0) return -1;
    SceIoDirent e;
    int result = 0;
    for (;;) {
        memset(&e, 0, sizeof(e));
        if (sceIoDread(d, &e) <= 0) break;
        if (cancel && *cancel) { result = -2; break; }
        if (!strcmp(e.d_name, ".") || !strcmp(e.d_name, "..")) continue;
        char a[512], b[512], c[512], temp[512];
        if (snprintf(a, sizeof(a), "%s/%s", src, e.d_name) >= (int)sizeof(a) ||
            snprintf(b, sizeof(b), "%s/%s", dst, e.d_name) >= (int)sizeof(b) ||
            snprintf(c, sizeof(c), "%s/%s", bak, e.d_name) >= (int)sizeof(c) ||
            snprintf(temp, sizeof(temp), "%s.wsnew", b) >= (int)sizeof(temp)) { result = -1; break; }
        if (app_skip_aux(e.d_name) && SCE_S_ISREG(e.d_stat.st_mode)) continue;
        if (SCE_S_ISDIR(e.d_stat.st_mode)) {
            fs_mkdir_p(b);
            if (app_apply_files(a, b, c, depth + 1, cancel) < 0) { result = -1; break; }
        } else if (SCE_S_ISREG(e.d_stat.st_mode)) {
            if (fs_exists(temp)) { result = -1; break; }
            if (fs_copy(a, temp) < 0) { sceIoRemove(temp); result = -1; break; }
            int existed = fs_exists(b);
            if (existed) {
                fs_mkdir_p(bak);
                if (fs_copy(b, c) < 0 || sceIoRemove(b) < 0) {
                    sceIoRemove(temp);
                    result = -1;
                    break;
                }
            }
            if (sceIoRename(temp, b) < 0) {
                if (existed && fs_copy(c, b) < 0)
                    ws_log("WipeOut: falha ao restaurar %s de %s", b, c);
                sceIoRemove(temp);
                result = -1;
                break;
            }
        } else { result = -1; break; }
    }
    sceIoDclose(d);
    return result;
}

#ifdef WS_BETA_TEST
static void background_submit(Job*j);
static void submit_nh_file(Job*j,const BetaAsset*a,const char*url,int index){
 j->dl=index;j->size_hint=j->pr.total=a->size;
 if(url)snprintf(j->url,sizeof(j->url),"%s",url);
 else snprintf(j->url,sizeof(j->url),BETA_API "/v1/download/%s/%s",j->slug,a->id);
 snprintf(j->background_sha256,sizeof(j->background_sha256),"%s",a->sha256);
 snprintf(j->file,sizeof(j->file),"%s",index==1?"NotHuman_Data.zip":"NotHuman.vpk");
 snprintf(j->name,sizeof(j->name),"NotHuman: %s",index==1?"Game data":"VPK");
 background_submit(j);
}
/* Both transfers are handed off before telling the user it is safe to exit. */
static void queue_nh_files(Job*j,const BetaAsset*selected,const BetaAsset*data,char urls[][512]){
 int want_vpk=!strcmp(selected->type,"vpk"),combined=want_vpk&&(!urls||j->dl==2);
 if(!want_vpk||combined){
  if(!ws_media_ready("ux0:data/NotHuman",data->sha256)){
   if(!want_vpk){submit_nh_file(j,data,urls?urls[1]:NULL,1);return;}
   Job *dep=NULL;
   lock();
   for(int i=0;i<MAX_JOBS;i++){
    Job *other=&jobs[i];
    if(other!=j&&other->used&&other->background&&other->background_token&&other->state<=J_DONE&&
      other->bg_fileonly==LP_DATA_BETA_ZIP&&!strcmp(other->slug,j->slug)&&!strcmp(other->background_sha256,data->sha256)&&
      (other->state<J_DONE||fs_exists(other->msg))){dep=other;break;}
   }
   if(!dep){
    dep=slot();
    if(dep){int id=dep->id;*dep=*j;dep->id=id;dep->state=J_RESOLVE;}
   }
   unlock();
   if(!dep){fail(j,"No room for the game data in Downloads.");return;}
   if(!dep->background_token)submit_nh_file(dep,data,urls?urls[1]:NULL,1);
   if(!dep->background_token||dep->state>J_DONE){fail(j,"Could not queue game data.");return;}
  }else if(!want_vpk){
   j->background=0;j->kind=JK_DATA;j->dl=1;snprintf(j->msg,sizeof(j->msg),"ux0:data/NotHuman");set_state(j,J_DONE);return;
  }
 }
 if(!j->pr.cancel)submit_nh_file(j,selected,urls?urls[0]:NULL,combined?2:0);
 else set_state(j,J_CANCELED);
}
static Job *media_job;
static void media_progress(const char *label,unsigned done,unsigned total){
 if(media_job){media_job->pr.done=done;media_job->pr.total=total;snprintf(media_job->msg,sizeof(media_job->msg),"%s",label);}
}
static int private_asset(Job*j,const BetaAsset*a,const char*path,const char*public_url){
 char url[512],transfer[33]={0};
 snprintf(url,sizeof(url),BETA_API "/v1/download/%s/%s",j->slug,a->id);
 snprintf(j->name,sizeof(j->name),"NotHuman: %s",!strcmp(a->type,"vpk")?"VPK":"Game data");
 snprintf(j->file,sizeof(j->file),"%s",a->name);
 if(public_url)snprintf(j->url,sizeof(j->url),"%s",public_url);
 fs_mkdir_p(WS_DL); /* VPK-only requests do not pass through data preparation. */
 set_state(j,J_DOWNLOAD);j->pr.done=0;j->pr.total=a->size;j->pr.speed=0;
 int r=public_url?net_nothuman_download(public_url,path,&j->pr,a->size,a->sha256):net_beta_download(url,path,&j->pr,a->size,a->sha256,transfer);
 if(r!=NET_OK||j->pr.cancel){sceIoRemove(path);fail(j,j->pr.cancel?"Canceled":net_error());return -1;}
 if(transfer[0])net_beta_complete(url,a->sha256,transfer);
 return 0;
}
static int install_nh_archive(Job*j,const char *data_zip,const char *archive_hash,int temporary){
 const char *root="ux0:data/NotHuman",*stage=WS_DL "/nothuman-stage";
 long long free_b;
 fs_mkdir_p(WS_DL);
  long long unpacked=inst_archive_bytes(data_zip);free_b=fs_free_space("ux0:");
  if(unpacked<0||(free_b>=0&&(unpacked>INT64_MAX-16*1024*1024||free_b<unpacked+16*1024*1024))){if(temporary)sceIoRemove(data_zip);fail(j,unpacked<0?"Invalid data archive.":"Not enough free space to extract game data.");return -1;}
  set_state(j,J_EXTRACT);snprintf(j->msg,sizeof(j->msg),"Preparing game data");
  fs_rm_rf(stage);fs_mkdir_p(stage);
  int result=inst_extract(data_zip,stage,NULL,0,&j->pr);if(temporary)sceIoRemove(data_zip);
  char error[512]="";free_b=fs_free_space("ux0:");
  if(result==0&&!j->pr.cancel){
   media_job=j;result=ws_media_install(WS_DL "/nothuman-stage/NotHuman",root,free_b<0?UINT64_MAX:(uint64_t)free_b,media_progress,&j->pr.cancel,1,error);media_job=NULL;
   if(result==0)result=ws_media_record_base(WS_DL "/nothuman-stage/NotHuman",root,archive_hash);
  }
  fs_rm_rf(stage);
  if(result<0||j->pr.cancel){fail(j,j->pr.cancel?"Canceled":error[0]?error:"Could not install game data; existing files were preserved.");return -1;}
 return 0;
}
static void run_nothuman_install(Job*j,int public_download){
 BetaProject p;const BetaAsset *selected=NULL,*data=NULL;
 const char *root="ux0:data/NotHuman";
 const char *data_zip=WS_DL "/nothuman-data.zip",*vpk=WS_DL "/nothuman.vpk";
 char url[512],public_urls[2][512];
 if(public_download){
  set_state(j,J_RESOLVE);
  int manifest=nh_public_project(&p,public_urls);
  if(manifest<0){
   const char *why="Could not reach the download server. Check Wi-Fi and try again.";
   if(manifest==NH_MANIFEST_CLOCK)why="Check Settings > Date & Time on your PS Vita, then retry the download.";
   else if(manifest==NH_MANIFEST_FORMAT)why="Invalid game download details. Refresh the Store and try again.";
   else if(manifest==NH_MANIFEST_MEMORY)why="Not enough memory. Restart the Store and try again.";
   fail(j,why);return;
  }
  if(j->dl<0||j->dl>2){fail(j,"Invalid game download selection.");return;}
  selected=&p.assets[j->dl==1?1:0];data=&p.assets[1];j->size_hint=selected->size;snprintf(j->version,sizeof(j->version),"%s",p.version);
 }else{
 if(!beta_project(j->slug,&p)){fail(j,"Refresh Wolff's Store beta access.");return;}
 for(int i=0;i<p.count;i++){
  const BetaAsset*a=&p.assets[i];snprintf(url,sizeof(url),BETA_API "/v1/download/%s/%s",p.slug,a->id);
  if(!strcmp(url,j->url)&&!strcmp(a->sha256,j->background_sha256)&&a->size==j->size_hint)selected=a;
  if(!strcmp(a->type,"data")&&!strcmp(a->name,"NotHuman_Data.zip")){if(data){fail(j,"Ambiguous beta data package.");return;}data=a;}
 }
 if(!selected||!data||strcmp(p.version,j->version)){fail(j,"Beta build changed. Refresh the project and retry.");return;}
 }
 if(j->pr.cancel){fail(j,"Canceled");return;}
 if(j->background){
  queue_nh_files(j,selected,data,public_download?public_urls:NULL);
  return;
 }
 if((!public_download||j->dl!=0)&&!ws_media_ready(root,data->sha256)){
  long long free_b=fs_free_space("ux0:");
  if(free_b>=0&&free_b<data->size+16*1024*1024){fail(j,"Not enough free space for the game-data download.");return;}
  fs_mkdir_p(WS_DL);
  snprintf(j->msg,sizeof(j->msg),"Downloading first-install game data");
  if(private_asset(j,data,data_zip,public_download?public_urls[1]:NULL)<0)return;
  if(install_nh_archive(j,data_zip,data->sha256,1)<0)return;
 }else snprintf(j->msg,sizeof(j->msg),"Keeping installed game data");
 if(strcmp(selected->type,"vpk")){j->kind=JK_DATA;j->dl=1;snprintf(j->msg,sizeof(j->msg),"ux0:data/NotHuman");set_state(j,J_DONE);return;}
 if(j->pr.cancel){fail(j,"Canceled");return;}
 if(!check_space(j,2.2))return;
 if(private_asset(j,selected,vpk,public_download?public_urls[0]:NULL)<0)return;
 set_state(j,J_EXTRACT);j->pr.done=0;
 sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
 int result=inst_install_vpk(vpk,&j->pr,&j->phase);
 sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);sceIoRemove(vpk);
 if(result<0){fail(j,inst_error());return;}
 j->kind=JK_VPK;j->dl=0;snprintf(j->msg,sizeof(j->msg),"ux0:app/%s",inst_last_titleid());set_state(j,J_DONE);
}
static void run_nothuman_beta(Job*j){run_nothuman_install(j,0);}
#endif

static void run(Job *j) {
#ifdef WS_BETA_TEST
    if(j->kind==JK_NH_PUBLIC){run_nothuman_install(j,1);return;}
    if(j->kind==JK_BETA_FILE){
        if(!strcmp(j->slug,"no-im-not-a-human")){run_nothuman_beta(j);return;}
        if(!check_space(j,1.05))return;
        char dst[300],part[320];fs_mkdir_p("ux0:Downloads/Beta");
        snprintf(dst,sizeof(dst),"ux0:Downloads/Beta/%s",j->file);
        snprintf(part,sizeof(part),"%s.part",dst);
        if(fs_exists(dst)){fail(j,"Beta file already exists; remove it first.");return;}
        set_state(j,J_DOWNLOAD);
        char transfer[33]={0};
        int result=net_beta_download(j->url,part,&j->pr,j->size_hint,j->background_sha256,transfer);
        if(result!=NET_OK||j->pr.cancel){sceIoRemove(part);fail(j,j->pr.cancel?"Canceled":net_error());return;}
        if(fs_exists(dst)||sceIoRename(part,dst)<0){sceIoRemove(part);fail(j,"Cannot finalize beta file");return;}
        if(transfer[0])net_beta_complete(j->url,j->background_sha256,transfer);
        j->bg_fileonly=lp_vpk_name_valid(j->file)?LP_DATA_VPK_FILE:LP_DATA_BETA_ZIP;
        snprintf(j->msg,sizeof(j->msg),"%s",dst);set_state(j,J_DONE);return;
    }
#endif

    char path[300];
    fs_mkdir_p(WS_DL);
    switch (j->kind) {
    case JK_VPK:
    case JK_SELF: {
        const char *ext = strrchr(j->file, '.');
        int wrapped = j->kind == JK_VPK && ext &&
                      (!strcasecmp(ext, ".zip") || !strcasecmp(ext, ".rar"));
        if (!check_space(j, wrapped ? 4.5 : 2.2)) return;
        snprintf(path, sizeof(path), WS_DL "/%s",
                 j->kind == JK_SELF ? "self.vpk" : wrapped ? "wrapped-app.zip" : "app.vpk");
        if (download(j, path) < 0) return;
        if (j->kind == JK_SELF) {
            /* só prepara; quem instala é o updater, com o app fechado */
            set_state(j, J_EXTRACT);
            fs_rm_rf(WS_PKG_SELF);
            fs_mkdir_p(WS_PKG_SELF);
            int r = inst_extract(path, WS_PKG_SELF, NULL, 0, &j->pr);
            if (r == 0) r = inst_make_head_bin(WS_PKG_SELF);
            sceIoRemove(path);
            if (r < 0) {
                fail(j, inst_error());
                return;
            }
            snprintf(j->msg, sizeof(j->msg), "pronto");
            set_state(j, J_DONE);
            return;
        }
        char inner[512];
        const char *to_install = path;
        const char *stage = WS_DL "/wrapped-vpk";
        if (wrapped) {
            set_state(j, J_EXTRACT);
            fs_rm_rf(stage);
            fs_mkdir_p(stage);
            j->pr.done = 0;
            int r = inst_extract_password(path, stage, NULL, 0, j->password, &j->pr);
            if (r < 0 || !find_nested_vpk(stage, inner, sizeof(inner), 0)) {
                fs_rm_rf(stage);
                sceIoRemove(path);
                fail(j, r < 0 ? inst_error() : "O ZIP não contém um VPK instalável.");
                return;
            }
            to_install = inner;
        }
        set_state(j, J_EXTRACT);
        sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN); /* não sair no meio da instalação */
        j->pr.done = 0;
        int r = inst_install_vpk(to_install, &j->pr, &j->phase); /* promoter nativo do app */
        sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
        if (wrapped) fs_rm_rf(stage);
        sceIoRemove(path);
        if (r < 0) {
            fail(j, inst_error());
            return;
        }
        snprintf(j->msg, sizeof(j->msg), "ux0:app/%s", inst_last_titleid());
        set_state(j, J_DONE);
        return;
    }
    case JK_APP_FILES: {
        /* Arquivos de tradução do jogo base: nunca instala um torrent ou RAR vazio. */
        if (j->ntids != 1 || strcmp(j->tids[0], "PCSF00007")) {
            fail(j, "Pacote app_arquivos sem TitleID WipEout válido."); return;
        }
        if (!j->confirm_replace) {
            fail(j, "Confirme a instalação sobre os arquivos do jogo."); return;
        }
        const char *dst = "ux0:app/PCSF00007";
        const char *stage = WS_DL "/app-files-stage";
        const char *backup = WS_DATA "/backups/PCSF00007";
        if (!fs_is_dir(dst)) {
            fail(j, "Instale WipEout 2048 PCSF00007 antes da tradução."); return;
        }
        if (!check_space(j, 5.0)) return;
        snprintf(path, sizeof(path), WS_DL "/app-files.rar");
        if (download(j, path) < 0) return;
        set_state(j, J_EXTRACT);
        fs_rm_rf(stage);
        fs_mkdir_p(stage);
        const char *strip[] = { "CONSOLE/ux0/app/", "CONSOLE/app/", "ux0/app/", "app/" };
        j->pr.done = 0;
        int r = inst_extract_password(path, stage, strip, 4, j->password, &j->pr);
        char payload[256];
        snprintf(payload, sizeof(payload), "%s/%s", stage, j->tids[0]);
        int count = 0;
        if (r < 0 || !fs_is_dir(payload) ||
            app_payload_valid(payload, 0, &count) < 0 || !count) {
            fs_rm_rf(stage);
            sceIoRemove(path);
            fail(j, r < 0 ? inst_error() :
                 "Arquivo só tem torrent ou não contém PCSF00007. Obtenha o pacote completo.");
            return;
        }
        if (app_preflight(payload, dst, backup, 0) < 0) {
            fs_rm_rf(stage);
            sceIoRemove(path);
            fail(j, "Backup ou arquivo do jogo em conflito; instalação cancelada.");
            return;
        }
        set_state(j, J_INSTALL);
        sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
        r = app_apply_files(payload, dst, backup, 0, &j->pr.cancel);
        sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
        fs_rm_rf(stage);
        sceIoRemove(path);
        if (r < 0) {
            fail(j, "Falha na cópia; confira os backups em ux0:data/WolffsStore/backups.");
            return;
        }
        snprintf(j->msg, sizeof(j->msg), "%s", dst);
        set_state(j, J_DONE);
        return;
    }
    case JK_TRANS: {
        if (!check_space(j, 4.0)) return;
        if (j->ntids < 1) { fail(j, "Tradução sem TitleID."); return; }
        snprintf(path, sizeof(path), WS_DL "/traducao.zip");
        if (download(j, path) < 0) return;
        set_state(j, J_EXTRACT);
        fs_mkdir_p("ux0:rePatch");
        for (int i = 0; i < j->ntids; i++) {
            char dst[80], backup[96], stage[112], marker[32];
            snprintf(dst, sizeof(dst), "ux0:rePatch/%s", j->tids[i]);
            snprintf(backup, sizeof(backup), "%s_bkp", dst);
            snprintf(stage, sizeof(stage), "ux0:rePatch/.WolffsStore-%s.tmp", j->tids[i]);
            snprintf(marker, sizeof(marker), "@%s/", j->tids[i]);
            const char *strip[1] = {marker};
            if (fs_is_dir(dst) && !j->confirm_replace) {
                sceIoRemove(path);
                fail(j, "Já existe mod para este jogo; confirme o backup antes de instalar.");
                return;
            }
            if (fs_exists(dst) && fs_exists(backup)) {
                sceIoRemove(path);
                fail(j, "Backup _bkp já existe. Renomeie-o no VitaShell antes de substituir.");
                return;
            }
            /* Prepara fora da pasta ativa; falha de ZIP/senha não altera o mod instalado. */
            if (fs_exists(stage)) fs_rm_rf(stage);
            fs_mkdir_p(stage);
            j->pr.done = 0;
            int r = inst_extract_password(path, stage, strip, 1, j->password, &j->pr);
            int files = 0;
            if (r < 0 || app_payload_valid(stage, 0, &files) < 0 || !files) {
                fs_rm_rf(stage);
                sceIoRemove(path);
                fail(j, j->pr.cancel ? "Cancelado." :
                     (r < 0 ? inst_error() : "Pacote sem arquivos sob TitleID: tradução inválida."));
                return;
            }
            if (j->pr.cancel) {
                fs_rm_rf(stage);
                sceIoRemove(path);
                fail(j, "Cancelado.");
                return;
            }
            int had_old = fs_exists(dst);
            if (had_old && sceIoRename(dst, backup) < 0) {
                fs_rm_rf(stage);
                sceIoRemove(path);
                fail(j, "Não foi possível criar PCSE..._bkp; mod anterior preservado.");
                return;
            }
            if (sceIoRename(stage, dst) < 0) {
                if (had_old && sceIoRename(backup, dst) < 0)
                    ws_log("ERRO: falha ao restaurar mod %s de %s", dst, backup);
                fs_rm_rf(stage);
                sceIoRemove(path);
                fail(j, "Não foi possível ativar tradução; verifique o backup _bkp.");
                return;
            }
            ws_log("rePatch: %s instalado; backup existente=%d", dst, had_old);
        }
        sceIoRemove(path);
        snprintf(j->msg, sizeof(j->msg), "ux0:rePatch/%s%s", j->tids[0], j->ntids > 1 ? " (+)" : "");
        set_state(j, J_DONE);
        return;
    }
    case JK_DATA: { /* dados do jogo: zip extraído em ux0:data/ */
        if (j->re4_mode) {
            if (j->re4_mode != 3 && !check_space(j, j->re4_mode == 1 ? 1.65 : 3.0)) return;
            char err[192] = "";
            if (re4_install(j, set_state, err, sizeof(err)) != 0) { fail(j, err[0] ? err : "RE4 installation failed."); return; }
            snprintf(j->msg, sizeof(j->msg), "ux0:data/re4gc/");
            set_state(j, J_DONE);
            return;
        }
        if (!check_space(j, 3.0)) return;
        snprintf(path, sizeof(path), WS_DL "/dados.zip");
        if (download(j, path) < 0) return;
        set_state(j, J_EXTRACT);
        const char *strip[2] = {"ux0/data/", "data/"};
        if (inst_extract(path, "ux0:data", strip, 2, &j->pr) < 0) {
            sceIoRemove(path);
            fail(j, j->pr.cancel ? "Cancelado." : inst_error());
            return;
        }
        sceIoRemove(path);
        snprintf(j->msg, sizeof(j->msg), "ux0:data/");
        set_state(j, J_DONE);
        return;
    }
    case JK_TAI_PLUGIN: {
        /* Download first; the confirmed, allowlisted installer is separate. */
        if(!check_space(j, 4.0))return;
        fs_mkdir_p("ux0:Downloads/Plugins");
        snprintf(path,sizeof(path),"ux0:Downloads/Plugins/%s",j->file);
        if(download(j,path)<0)return;
        if(j->pr.cancel){fail(j,"Cancelado.");return;}
        set_state(j,J_INSTALL);
        sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
        int result=touch_plugin_install(path,&j->pr);
        sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
        if(result<0){fail(j,touch_plugin_error());return;}
        snprintf(j->msg,sizeof(j->msg),"ur0:tai/DDTouchUI.suprx");
        set_state(j,J_DONE);
        return;
    }
    default: { /* plugin / arquivo: download only, no taiHEN changes */
        if (!check_space(j, 1.05)) return;
        fs_mkdir_p(j->kind==JK_PLUGIN ? "ux0:Downloads/Plugins" : "ux0:Downloads");
        snprintf(path, sizeof(path), "%s/%s",
                 j->kind==JK_PLUGIN ? "ux0:Downloads/Plugins" : "ux0:Downloads", j->file);
        if (download(j, path) < 0) return;
        snprintf(j->msg, sizeof(j->msg), "%s", path);
        set_state(j, J_DONE);
        return;
    }
    }
}

static int background_index(const Job*j){
 for(int p=0;p<g_nposts;p++)if(!strcmp(g_posts[p].slug,j->slug))for(int d=0;d<g_posts[p].ndls;d++){
  const Download*x=&g_posts[p].dls[d];if(x->type==(j->bg_fileonly==LP_DATA_VPK_FILE?DL_VPK:DL_DATA)&&(!strcmp(x->url,j->url)||!strcmp(x->file,j->file)))return d;}
 return -1;
}
enum {BG_MSG_NONE,BG_MSG_PREPARING,BG_MSG_QUEUED,BG_MSG_WAIT,BG_MSG_EXTRACT,BG_MSG_INSTALL,BG_MSG_ERROR,BG_MSG_VERIFY};
static void bg_message(Job*j,int kind,int result){
 char text[192];const char*msg=NULL;
 j->bg_message_kind=kind;j->bg_result=result;
 switch(kind){
 case BG_MSG_PREPARING:msg=ws_bg_text("Preparando LiveArea...","Preparing LiveArea...");break;
 case BG_MSG_QUEUED:msg=ws_bg_text("LiveArea: pode fechar a loja.","LiveArea: you can close the store.");break;
 case BG_MSG_WAIT:msg=ws_bg_text("Finalizando arquivos...","Finalizing files...");break;
 case BG_MSG_EXTRACT:msg=ws_bg_text("Extraindo dados na LiveArea...","Extracting data in LiveArea...");break;
 case BG_MSG_INSTALL:msg=ws_bg_text("Concluindo...","Finishing...");break;
 case BG_MSG_VERIFY:msg=ws_bg_text("Verificando...","Verifying...");break;
 case BG_MSG_ERROR:ws_bg_format_error(text,sizeof(text),result,j->bg_fileonly);msg=text;break;
 default:break;
 }
 if(msg)utf8_to_latin1(msg,j->msg,sizeof(j->msg));
}
void jobs_set_language(int lang){
 ws_bg_set_language(lang);
 for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].background&&jobs[i].bg_message_kind)
  bg_message(&jobs[i],jobs[i].bg_message_kind,jobs[i].bg_result);
 version++;
}
static void background_status(Job*j,const LpDataJob*s){
 j->pr.done=s->state==LP_DATA_EXTRACT?s->written:s->downloaded;j->pr.total=s->state==LP_DATA_EXTRACT?s->unpacked:s->total;
 int pending=ws_bg_pause_pending(s->token);
 int paused=s->state<=LP_DATA_DOWNLOAD?(s->reserved2==LP_DATA_PAUSED?(pending?1:2):(pending?2:0)):0;
 int can_pause=lp_data_can_pause(s);
 if(j->paused!=paused||j->can_pause!=can_pause){j->paused=paused;j->can_pause=can_pause;version++;}
 uint64_t now=sceKernelGetProcessTimeWide();
 if(s->state==LP_DATA_DOWNLOAD&&!paused){
  if(j->sample_time&&now>j->sample_time&&j->pr.done>=j->sample_bytes){
   float speed=(float)((double)(j->pr.done-j->sample_bytes)*1000000/(now-j->sample_time));
   j->pr.speed=speed>0?(j->pr.speed>0?0.65f*j->pr.speed+0.35f*speed:speed):0;
  }else j->pr.speed=0;
  j->sample_bytes=j->pr.done;j->sample_time=now;
 }else{j->pr.speed=0;j->sample_time=0;}

 int state=s->state==LP_DATA_QUEUED?J_QUEUED:s->state==LP_DATA_VERIFY?J_RESOLVE:s->state==LP_DATA_EXTRACT?J_EXTRACT:s->state==LP_DATA_WAIT||s->state==LP_DATA_COMMIT?J_INSTALL:s->state==LP_DATA_DONE?J_DONE:s->state==LP_DATA_ERROR?J_ERROR:s->state==LP_DATA_CANCELLED?J_CANCELED:J_DOWNLOAD;
 j->bg_fileonly=(int)s->reserved;
 if(s->total)j->size_hint=s->total;
 if(s->state==LP_DATA_DONE&&s->reserved==LP_DATA_VPK_FILE&&j->bg_installed&&
    !strcmp(j->slug,"no-im-not-a-human")&&!fs_exists("ux0:app/NHVT00001/sce_sys/param.sfo"))j->bg_installed=0;
 if(s->state==LP_DATA_WAIT)bg_message(j,BG_MSG_WAIT,0);
 else if(s->state==LP_DATA_VERIFY)bg_message(j,BG_MSG_VERIFY,0);
 else if(state==J_DONE){
#ifdef WS_BETA_TEST
 if(lp_beta_job(s))j->bg_beta_report=1;
#endif
 j->bg_message_kind=BG_MSG_NONE;if(j->bg_fileonly)snprintf(j->msg,sizeof(j->msg),"ux0:Downloads/%s",s->filename);else snprintf(j->msg,sizeof(j->msg),"ux0:data/%s",s->root);j->dl=(lp_beta_job(s)||s->reserved==LP_DATA_BETA_ZIP||!strcmp(s->slug,"no-im-not-a-human"))?s->download_index:background_index(j);}
 else if(state==J_ERROR)bg_message(j,BG_MSG_ERROR,s->result);
 else if(state==J_CANCELED){j->bg_message_kind=BG_MSG_NONE;j->msg[0]=0;}
 else bg_message(j,state==J_EXTRACT?BG_MSG_EXTRACT:state==J_INSTALL?BG_MSG_INSTALL:BG_MSG_QUEUED,0);
 if(j->state!=state)set_state(j,state);
}
static void background_restore(const LpDataJob*s){
 Job*j=slot();if(!j)return;j->background=1;j->background_token=s->token;j->size_hint=s->total;snprintf(j->background_sha256,sizeof(j->background_sha256),"%s",s->sha256);j->kind=s->reserved==LP_DATA_VPK_FILE?JK_VPK:s->reserved==LP_DATA_R2_RE4?JK_FILE:JK_DATA;
 utf8_to_latin1(s->title,j->name,sizeof(j->name));snprintf(j->slug,sizeof(j->slug),"%s",s->slug);snprintf(j->version,sizeof(j->version),"%s",s->release);
 snprintf(j->url,sizeof(j->url),"%s",s->url);snprintf(j->file,sizeof(j->file),"%s",s->filename);j->dl=s->download_index;char installed[192];lp_data_path(installed,sizeof(installed),s->token,"store-installed");j->bg_installed=fs_exists(installed);background_status(j,s);
 if(s->state<LP_DATA_DONE)background_resume_needed=1;
}
static void background_refresh(void){
 static uint64_t last;uint64_t now=sceKernelGetProcessTimeWide();if(now-last<1000000)return;last=now;
 for(int i=0;i<MAX_JOBS;i++){
  Job*j=&jobs[i];if(!j->used||!j->background||!j->background_token)continue;
  if(j->state==J_DONE&&j->dl<0&&!j->bg_fileonly){int dl=background_index(j);if(dl>=0){j->dl=dl;j->seen=0;set_state(j,J_DONE);}}
  if(j->state>=J_DONE)continue;
  LpDataJob status;
  if(ws_bg_status(j->background_token,&status)<0)continue;
  if(j->pr.cancel){
   ws_bg_cancel(j->background_token);
   if(status.state==LP_DATA_QUEUED){
    char cancel[192];
    snprintf(cancel,sizeof(cancel),LP_DATA_ROOT "/%08x/cancel",(unsigned)j->background_token);
    if(fs_exists(cancel)){set_state(j,J_CANCELED);continue;}
   }
  }
  if(!background_resume_needed||status.state>=LP_DATA_DONE)background_status(j,&status);
 }
}
static void background_submit(Job*j){
 set_state(j,J_RESOLVE);bg_message(j,BG_MSG_PREPARING,0);
 LpDataJob job={0};snprintf(job.slug,sizeof(job.slug),"%s",j->slug);snprintf(job.release,sizeof(job.release),"%s",j->version);
 snprintf(job.url,sizeof(job.url),"%s",j->url);snprintf(job.filename,sizeof(job.filename),"%s",j->file);snprintf(job.root,sizeof(job.root),"%s",j->background_root);snprintf(job.sha256,sizeof(job.sha256),"%s",j->background_sha256);
 if(j->kind==JK_BETA_FILE||j->kind==JK_NH_PUBLIC){
  if(!lp_vpk_name_valid(job.filename)&&!lp_zip_name_valid(job.filename)){fail(j,"Invalid beta filename.");return;}
  job.reserved=lp_zip_name_valid(job.filename)?LP_DATA_BETA_ZIP:LP_DATA_VPK_FILE;
  job.root[0]=0;j->bg_fileonly=job.reserved;
 }else if(j->kind==JK_VPK){job.reserved=LP_DATA_VPK_FILE;job.root[0]=0;j->bg_fileonly=LP_DATA_VPK_FILE;if(!lp_vpk_name_valid(job.filename))snprintf(job.filename,sizeof(job.filename),"download.vpk");}
 /* Catalog sizes may be rounded; the verified HTTP response defines total. */
 job.download_index=j->dl;job.total=j->kind==JK_NH_PUBLIC?j->size_hint:!strcmp(job.slug,LP_DIAG_SLUG)?LP_DIAG_SIZE:0;
#ifdef WS_R2_TEST
 if(j->kind==JK_FILE&&!strcmp(j->url,LP_DATA_R2_URL)&&!strcmp(j->file,LP_DATA_R2_FILE)){
  job.reserved=0;job.total=LP_DATA_R2_SIZE;j->bg_fileonly=0;j->kind=JK_DATA;
  snprintf(job.root,sizeof(job.root),"re4gc");
  snprintf(job.sha256,sizeof(job.sha256),"%s",LP_DATA_R2_HASH);
 }
#endif
#ifdef WS_BETA_TEST
 if(j->kind==JK_BETA_FILE){
  char device[65]={0},credential[65]={0};int valid=beta_credentials(device,credential);memset(credential,0,sizeof(credential));
  if(!valid||fs_write(WS_DATA "/beta-device",device,64)<0){memset(device,0,sizeof(device));fail(j,"Beta access required");return;}memset(device,0,sizeof(device));job.total=j->size_hint;
 }
#endif
 if(j->pr.cancel){set_state(j,J_CANCELED);return;}
 int r=ws_bg_submit_icon(&job,j->name,j->notification_titleid,j->notification_icon);if(r<0){ws_log("resident: submit failed %08X",(unsigned)r);bg_message(j,BG_MSG_ERROR,r);set_state(j,j->pr.cancel?J_CANCELED:J_ERROR);return;}
 j->background_token=job.token;if(j->pr.cancel)ws_bg_cancel(job.token);
 if(j->bg_fileonly==LP_DATA_BETA_ZIP&&!strcmp(j->slug,"no-im-not-a-human")){
  for(int i=0;i<MAX_JOBS;i++)if(&jobs[i]!=j&&jobs[i].used&&jobs[i].background&&!jobs[i].background_token&&jobs[i].state==J_RESOLVE&&!strcmp(jobs[i].slug,j->slug)){
   bg_message(j,BG_MSG_PREPARING,0);set_state(j,J_DOWNLOAD);return;
  }
 }
 bg_message(j,BG_MSG_QUEUED,0);set_state(j,J_DOWNLOAD);
}

#ifdef WS_BETA_TEST
static int install_nh_dependency(Job*j){
 BetaProject p;char urls[2][512];const BetaAsset *data=NULL;int matched=0;
 net_init();
 if(lp_beta_url(j->url)?!beta_project(j->slug,&p):nh_public_project(&p,urls)<0){
  fail(j,"Refresh the beta before installing.");return -1;
 }
 for(int k=0;k<p.count;k++){
  const BetaAsset *a=&p.assets[k];
  if(!strcmp(a->type,"vpk")&&!strcmp(a->sha256,j->background_sha256))matched++;
  if(!strcmp(a->type,"data")&&!strcmp(a->name,"NotHuman_Data.zip")){if(data){fail(j,"Ambiguous data.");return -1;}data=a;}
 }
 if(matched!=1||!data){fail(j,"Game release changed. Refresh the Store.");return -1;}
 if(ws_media_ready("ux0:data/NotHuman",data->sha256))return 0;
 char path[192]="";uint32_t token=0;
 lock();
 for(int i=0;i<MAX_JOBS;i++){
  Job *d=&jobs[i];
  if(d->used&&d->background&&d->state==J_DONE&&d->bg_fileonly==LP_DATA_BETA_ZIP&&
     !strcmp(d->slug,j->slug)&&!strcmp(d->background_sha256,data->sha256)&&
     !strncmp(d->msg,"ux0:Downloads/",14)&&lp_zip_name_valid(d->msg+14)&&fs_exists(d->msg)){
   snprintf(path,sizeof(path),"%s",d->msg);token=d->background_token;break;
  }
 }
 unlock();
 if(!token){fail(j,"Finish the game data download first.");return -1;}
 if(!ws_media_verify(path,data->sha256,data->size,&j->pr.cancel)){fail(j,"Invalid game data.");return -1;}
 if(install_nh_archive(j,path,data->sha256,0)<0)return -1;
 char mark[192];lp_data_path(mark,sizeof(mark),token,"store-installed");fs_write(mark,"1",1);
 for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].background_token==token)jobs[i].bg_installed=1;
 return 0;
}
#endif
static void install_downloaded(Job*j){
 set_state(j,J_RESOLVE);
#ifdef WS_BETA_TEST
 if((lp_beta_url(j->url)||!strcmp(j->slug,"no-im-not-a-human"))&&(!j->background_sha256[0]||!ws_media_verify(j->local_vpk,j->background_sha256,j->size_hint,&j->pr.cancel))){
  fail(j,"Downloaded file missing or changed.");goto finished;
 }
 if(j->bg_fileonly==LP_DATA_BETA_ZIP){
  if(!ws_media_ready("ux0:data/NotHuman",j->background_sha256)&&install_nh_archive(j,j->local_vpk,j->background_sha256,0)<0)goto finished;
  j->dl=1;snprintf(j->msg,sizeof(j->msg),"ux0:data/NotHuman");set_state(j,J_DONE);goto finished;
 }
 if(!strcmp(j->slug,"no-im-not-a-human")&&j->dl==2&&install_nh_dependency(j)<0)goto finished;
 if(lp_beta_url(j->url)||!strcmp(j->slug,"no-im-not-a-human"))j->dl=0;
 if(j->pr.cancel){set_state(j,J_CANCELED);goto finished;}
#endif
 SceIoStat st={0};int r=sceIoGetstat(j->local_vpk,&st);
 if(r<0||st.st_size<=0){fail(j,"VPK downloaded file was not found.");}
 else{
  j->size_hint=j->pr.total=st.st_size;
  if(check_space(j,2.2)){
   set_state(j,J_EXTRACT);sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
   r=inst_install_vpk(j->local_vpk,&j->pr,&j->phase);
   sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
   if(r<0)fail(j,inst_error());else{snprintf(j->msg,sizeof(j->msg),"ux0:app/%s",inst_last_titleid());set_state(j,J_DONE);}
  }
 }
 finished: ;
 const int installed=j->state==J_DONE;
 if(installed&&j->downloaded_from_token){char p[192];lp_data_path(p,sizeof(p),j->downloaded_from_token,"store-installed");if(fs_write(p,"1",1)<0)ws_log("background VPK: cannot save installed marker");}
 for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].id==j->source_id){jobs[i].bg_install_queued=0;if(installed)jobs[i].bg_installed=1;}
 version++;
}

static int worker(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    for (;;) {
        static uint64_t next_resume;
        uint64_t now=sceKernelGetProcessTimeWide();
        if(background_resume_needed && now>=next_resume){
            next_resume=now+10000000;
            int resumed=ws_bg_resume();if(resumed>=0)background_resume_needed=0;
            else {next_resume=UINT64_MAX;for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].background&&jobs[i].background_token&&jobs[i].state<J_DONE){bg_message(&jobs[i],BG_MSG_ERROR,resumed);set_state(&jobs[i],J_RESOLVE);}}
        }
        background_refresh();
#ifdef WS_BETA_TEST
        for(int i=0;i<MAX_JOBS;i++)if(jobs[i].used&&jobs[i].bg_beta_report){
         Job*j=&jobs[i];j->bg_beta_report=0;char complete[192];lp_data_path(complete,sizeof(complete),j->background_token,"beta-complete");
         if(!fs_exists(complete)){LpDataJob record;if(ws_bg_status(j->background_token,&record)>=0&&record.state==LP_DATA_DONE&&lp_beta_job(&record)){char transfer[33];lp_beta_transfer(&record,transfer);net_beta_complete(record.url,record.sha256,transfer);fs_write(complete,"1",1);}}
        }
#endif
        Job *j = NULL;
        lock();
        for (int i = 0; i < MAX_JOBS; i++)
            if (jobs[i].used && jobs[i].state == J_QUEUED && (!jobs[i].background || !jobs[i].background_token) && (!j || jobs[i].id < j->id)) j = &jobs[i];
        unlock();
        if (!j) {
            sceKernelDelayThread(150 * 1000);
            continue;
        }
        #ifdef WS_BETA_TEST
        if(j->background&&(j->kind==JK_NH_PUBLIC||(j->kind==JK_BETA_FILE&&!strcmp(j->slug,"no-im-not-a-human")))){
            set_state(j,J_RESOLVE);
            net_init();
            if(!net_online(5000)){fail(j,"Check Wi-Fi and try again.");continue;}
            run_nothuman_install(j,j->kind==JK_NH_PUBLIC);continue;
        }
#endif
        if(j->background){background_submit(j);continue;}
        if(j->local_vpk[0]){install_downloaded(j);continue;}
        net_init();
        if (!net_online(5000)) {
            fail(j, "Sem conexão com a internet.");
            continue;
        }
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
        run(j);
    }
    return 0;
}

/* mantém o Vita acordado enquanto houver download */
static int ticker(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    for (;;) {
        if (jobs_active()) sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
        sceKernelDelayThread(1000 * 1000);
    }
    return 0;
}

void jobs_init(void) {
    mtx = sceKernelCreateMutex("ws_jobs", 0, 0, NULL);
    sceShellUtilInitEvents(0);
    fs_rm_rf(WS_DL); /* legacy downloads only; shared queue is outside WS_DL */
    ws_bg_restore(background_restore);
    SceUID t = sceKernelCreateThread("ws_jobs", worker, 0x10000100 + 20, 0x20000, 0, 0, NULL);
    if (t >= 0) sceKernelStartThread(t, 0, NULL);
    t = sceKernelCreateThread("ws_tick", ticker, 0x10000100 + 30, 0x1000, 0, 0, NULL);
    if (t >= 0) sceKernelStartThread(t, 0, NULL);
}
