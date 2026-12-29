/* Independent resident client; never hot-reload an existing SceShell module. */
#include "background_data.h"
#include "fsutil.h"
#include "bg_messages.h"
#include "vendor/liveareaplus/beta_transfer.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#if WS_BACKGROUND_DATA
#include <taihen.h>
#include <psp2/rtc.h>
#include "loader_guard.h"
#include <psp2/appmgr.h>
extern int sceAppMgrGetIdByName(SceUID *,const char *);
#ifndef WS_BG_OWNER
#define WS_BG_OWNER "WFFS00042"
#endif
#if WS_UNIFIED_SERVICE
#include "liveareaplus/service.h"
#define WS_HELPER_PATH "ux0:app/" WS_BG_OWNER "/" LP_SERVICE_MODULE
#else
#define WS_HELPER_PATH "ux0:app/" WS_BG_OWNER "/module/wolffs-download-service.suprx"
#endif
/* 0: missing, 1: expected version, 2: other/unrecognized tag. */
static int read_ready(const char *path,const char *expected){
 char text[32]={0};SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0)return fs_exists(path)?2:0;
 int n=sceIoRead(fd,text,sizeof(text));sceIoClose(fd);
 return n==(int)strlen(expected)&&!memcmp(text,expected,n)?1:2;
}
static int ready(void){return read_ready(LP_DATA_READY,LP_DATA_READY_TAG)==1;}
static int r2_ready(void){return read_ready(LP_DATA_R2_READY,LP_DATA_R2_TAG)==1;}
static int claim_load(SceUID shell){
 const char *path="ux0:data/WolffsStoreService/loader.claim";
 SceRtcTick rtc={0};SceInt64 uptime=sceKernelGetSystemTimeWide();
 if(uptime<0||sceRtcGetCurrentTick(&rtc)<0||rtc.tick<(uint64_t)uptime)return WS_LOAD_UNCERTAIN;
 WsLoadClaim cur={WS_LOAD_CLAIM_MAGIC,shell,rtc.tick-(uint64_t)uptime},old={0};
 SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);
 if(fd>=0){int n=sceIoRead(fd,&old,sizeof(old));sceIoClose(fd);
  if(n==(int)sizeof(old)&&ws_same_load_boot(old,cur))return WS_LOAD_RESTART;
  if(n!=(int)sizeof(old)||old.magic!=WS_LOAD_CLAIM_MAGIC)return WS_LOAD_UNCERTAIN;
 }else if(fs_exists(path))return WS_LOAD_UNCERTAIN;
 fs_mkdir_p("ux0:data/WolffsStoreService");
 /* Claim is closed before injection; never loop or launch another module
  * if the kernel loader fails or does not return. */
 if(fs_write(path,&cur,sizeof(cur))<0||sceIoSync("ux0:",0)<0)return WS_LOAD_UNCERTAIN;
 return 0;
}
#if WS_UNIFIED_SERVICE
static int ensure(void){
 /* Ordinary ZIP data jobs use the public capability, even in the beta UI.
    A private R2 fixture must not block all downloads on the shared resident. */
 unsigned required=LP_CAP_DATA;
 ws_log("resident: unified probe start");
 int r=lp_service_ensure(WS_HELPER_PATH,required);
 ws_log("resident: unified ensure %08X",(unsigned)r);
 if(r>=0){
  int cleared=sceIoRemove(LP_DATA_TRANSPORT_READY);
  if(cleared<0&&(unsigned)cleared!=0x80010002u)return cleared;
  for(unsigned i=0;i<30;i++){int tag=read_ready(LP_DATA_TRANSPORT_READY,LP_DATA_TRANSPORT_TAG);if(tag==1)return 0;if(tag==2)return LP_SERVICE_RESTART;sceKernelDelayThread(100000);}
  return LP_SERVICE_RESTART;
 }
 return r;
}
#else
static int ensure(void){
 static int verified,attempted,blocked;
 if(verified){if(ready()&&r2_ready())return 0;return WS_LOAD_RESTART;}
 if(blocked)return blocked;
 if(attempted){if(ready()&&r2_ready()){verified=1;return 0;}return WS_LOAD_RESTART;}
 int before=read_ready(LP_DATA_READY,LP_DATA_READY_TAG);
 ws_log("resident: probe start (previous marker=%d)",before);
 if((sceIoRemove(LP_DATA_READY)<0&&fs_exists(LP_DATA_READY))||
    (sceIoRemove(LP_DATA_R2_READY)<0&&fs_exists(LP_DATA_R2_READY))){
  ws_log("resident: cannot clear readiness probe");return blocked=WS_LOAD_UNCERTAIN;
 }
 /* Old versions recreate their marker every 100ms. Wait for both tags
  * without interpreting a disk marker from an earlier boot as live. */
 int seen=0;
 for(int i=0;i<20;i++){
  sceKernelDelayThread(100000);
  int tag=read_ready(LP_DATA_READY,LP_DATA_READY_TAG);
  int r2=read_ready(LP_DATA_R2_READY,LP_DATA_R2_TAG);
  if(tag==1&&r2==1){ws_log("resident: compatible live service");verified=1;return 0;}
  if(tag||r2)seen=1;
 }
 if(seen){ws_log("resident: incompatible live responder; no injection");return blocked=WS_LOAD_RESTART;}
 SceUID shell=-1;int r=sceAppMgrGetIdByName(&shell,"NPXS19999");
 if(r<0){ws_log("resident: Shell lookup failed %08X",(unsigned)r);return blocked=r;}
 r=claim_load(shell);
 if(r<0){ws_log("resident: load claim refused %08X",(unsigned)r);return blocked=r;}
 attempted=1;
 sceIoRemove("ux0:data/WolffsStoreService/startup.result");
 ws_log("resident: before taiLoadStartModuleForPid (one attempt)");
 r=taiLoadStartModuleForPid(shell,WS_HELPER_PATH,0,NULL,0);
 ws_log("resident: after taiLoadStartModuleForPid %08X",(unsigned)r);
 for(int i=0;i<50;i++){
  if(ready()&&r2_ready()){verified=1;ws_log("resident: compatible service ready");return 0;}
  sceKernelDelayThread(100000);
 }
 ws_log("resident: no compatible readiness after load; retry blocked");
 if(r==(int)0x8002D000){
  int detail=0;SceUID fd=sceIoOpen("ux0:data/WolffsStoreService/startup.result",SCE_O_RDONLY,0);
  if(fd>=0){int n=sceIoRead(fd,&detail,sizeof(detail));sceIoClose(fd);
   if(n==sizeof(detail)&&detail<0){ws_log("resident: startup detail %08X",(unsigned)detail);r=detail;}
  }
 }
 return blocked=r<0?r:WS_LOAD_RESTART;
}
#endif

static const char *direct_url(const Download*d){
 for(int i=-1;i<d->nmirrors;i++){const char*u=i<0?d->url:d->mirrors[i];
  if(u&&!strncmp(u,"https://",8)&&!strstr(u,"mega.nz/")&&!strstr(u,"mediafire.com/file/"))return u;}
 return NULL;
}
static int zip_name(const char *name){
 if(!name)return 0;
 const char*q=strchr(name,'?');
 size_t n=q?(size_t)(q-name):strlen(name);
 return n>=4&&!strncasecmp(name+n-4,".zip",4);
}
static void utf8_title(const char*latin,char*out,size_t cap){size_t n=0;for(const unsigned char*p=(const unsigned char*)latin;*p;p++){size_t need=*p<128?1:2;if(n+need>=cap)break;if(need==2){out[n++]=0xc0|(*p>>6);out[n++]=0x80|(*p&63);}else out[n++]=*p;}out[n]=0;}
#endif
static char error[192];
static volatile int bg_lang=LANG_EN;
void ws_bg_set_language(int lang){bg_lang=lang==LANG_PT?LANG_PT:LANG_EN;}
const char *ws_bg_text(const char*pt,const char*en){return bg_lang==LANG_PT?pt:en;}
void ws_bg_format_error(char*out,size_t cap,int code,int fileonly){
 const char*msg=ws_bg_error_text(code,bg_lang==LANG_PT,fileonly);
 if(msg)snprintf(out,cap,"%s (0x%08X)",msg,(unsigned)code);
 else snprintf(out,cap,ws_bg_text("LiveArea indisponível (0x%08X). Use Na Loja.","LiveArea unavailable (0x%08X). Use In Store."),(unsigned)code);
}
const char*ws_bg_error(void){return error;}
int ws_bg_supported(const Download*d){
#if WS_BACKGROUND_DATA
#ifdef WS_R2_TEST
 if(d&&d->type==DL_FILE&&d->url&&!strcmp(d->url,LP_DATA_R2_URL)&&d->file&&!strcmp(d->file,LP_DATA_R2_FILE))return 1;
#endif
 if(!d||(d->type!=DL_DATA&&d->type!=DL_VPK)||d->re4_mode||(d->password&&d->password[0])||!direct_url(d))return 0;
 const char*u=direct_url(d);if(d->type==DL_VPK)return (!d->file||!d->file[0]||lp_vpk_name_valid(d->file));if(d->file&&d->file[0])return zip_name(d->file);return zip_name(u)||strstr(u,"https://drive.google.com/")==u||strstr(u,"https://drive.usercontent.google.com/")==u;
#else
 (void)d;return 0;
#endif
}
const char *ws_bg_url(const Download*d){
#if WS_BACKGROUND_DATA
 return direct_url(d);
#else
 (void)d;return NULL;
#endif
}
int ws_bg_resume(void){
#if WS_BACKGROUND_DATA
 int r=ensure();if(r<0){
  ws_bg_format_error(error,sizeof(error),r,0);
  return r;
 }
 return 0;
#else
 return -1;
#endif
}
int ws_bg_submit_icon(LpDataJob*job,const char*title,const char*titleid,const char*icon){
#if WS_BACKGROUND_DATA
 int r=ws_bg_resume();if(r<0)return r;
 if(job->reserved==LP_DATA_BETA_ZIP){
  int c=sceIoRemove(LP_ZIP_READY);if(c<0&&(unsigned)c!=0x80010002u)return c;
  int ok=0;for(int i=0;i<30;i++){if(read_ready(LP_ZIP_READY,LP_ZIP_TAG)==1){ok=1;break;}sceKernelDelayThread(100000);}
  if(!ok){ws_bg_format_error(error,sizeof(error),WS_LOAD_RESTART,0);return WS_LOAD_RESTART;}
 }
 if(job->reserved==LP_DATA_VPK_FILE){
  int c=sceIoRemove(LP_VPK_READY);if(c<0&&(unsigned)c!=0x80010002u)return c;
  int ok=0;for(int i=0;i<30;i++){if(read_ready(LP_VPK_READY,LP_VPK_TAG)==1){ok=1;break;}sceKernelDelayThread(100000);}
  if(!ok){ws_bg_format_error(error,sizeof(error),WS_LOAD_RESTART,0);return WS_LOAD_RESTART;}
 }

 if(job->reserved==LP_DATA_R2_RE4){
#if WS_UNIFIED_SERVICE
  r=lp_service_ensure(WS_HELPER_PATH,LP_CAP_DATA|LP_CAP_R2_TEST);
  if(r<0){ws_bg_format_error(error,sizeof(error),r,1);return r;}
#endif
  for(int i=0;i<20&&!r2_ready();i++)sceKernelDelayThread(100000);
  if(!r2_ready()){ws_bg_format_error(error,sizeof(error),WS_LOAD_RESTART,1);return WS_LOAD_RESTART;}
 }
 snprintf(job->owner,sizeof(job->owner),"%s",WS_BG_OWNER);
 if(lp_beta_job(job)){
  int cleared=sceIoRemove(LP_BETA_READY);if(cleared<0&&(unsigned)cleared!=0x80010002u)return cleared;
  int ok=0;for(unsigned i=0;i<30;i++){if(read_ready(LP_BETA_READY,LP_BETA_TAG)==1){ok=1;break;}sceKernelDelayThread(100000);}
  if(!ok){ws_bg_format_error(error,sizeof(error),WS_LOAD_RESTART,0);return WS_LOAD_RESTART;}
 }
 utf8_title(title,job->title,sizeof(job->title));
 r=lp_data_submit_icon_file(job,titleid,icon);
 ws_log("resident: queue stage=%s result=%08X icon=%08X valid=%d mode=%u index=%d total=%llu",lp_data_submit_stage(),(unsigned)r,(unsigned)lp_data_submit_icon_status(),lp_data_job_valid(job),(unsigned)job->reserved,job->download_index,(unsigned long long)job->total);
 if(r<0)ws_bg_format_error(error,sizeof(error),r,job->reserved==LP_DATA_R2_RE4);return r;
#else
 (void)job;(void)title;(void)titleid;(void)icon;return -1;
#endif
}

int ws_bg_submit(LpDataJob*j,const char*t,const char*id){return ws_bg_submit_icon(j,t,id,NULL);}
int ws_bg_status(uint32_t token,LpDataJob*j){
#if WS_BACKGROUND_DATA
 int r=lp_data_read(token,"status",j);if(r<0)r=lp_data_read(token,"request",j);return r>=0&&strcmp(j->owner,WS_BG_OWNER)?-1:r;
#else
 (void)token;(void)j;return -1;
#endif
}
int ws_bg_pause_pending(uint32_t token){
#if WS_BACKGROUND_DATA
 char p[192];lp_data_path(p,sizeof(p),token,"pause");return fs_exists(p);
#else
 (void)token;return 0;
#endif
}
int ws_bg_pause(uint32_t token,int pause){
#if WS_BACKGROUND_DATA
 LpDataJob job={0};int r=-1;
 /* status is replaced atomically via a backup; don't reject a transient read. */
 for(int i=0;i<3;i++){
  r=lp_data_read(token,"status",&job);
  if(r>=0)break;
  if(i<2)sceKernelDelayThread(15000);
 }
 if(r<0)r=lp_data_read(token,"request",&job);
 if(r<0){ws_log("pause: read failed %08X",(unsigned)r);return r;}
 if(strcmp(job.owner,WS_BG_OWNER)||!lp_data_can_pause(&job)){
  ws_log("pause: unavailable state=%u",(unsigned)job.state);return LP_DATA_PAUSE_STAGE;
 }
 char p[192];lp_data_path(p,sizeof(p),token,"pause");
 if(!pause){
  if(job.reserved2!=LP_DATA_PAUSED)return LP_DATA_PAUSE_PENDING_ERROR;
  if(!fs_exists(p))return 0;
  r=sceIoRemove(p);ws_log("resume: marker remove %08X",(unsigned)r);
  return r<0&&fs_exists(p)?r:0;
 }
 if(fs_exists(p))return 0; /* idempotent */
 SceUID fd=sceIoOpen(p,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);
 if(fd<0){ws_log("pause: marker open %08X",(unsigned)fd);return fs_exists(p)?0:fd;}
 int n=sceIoWrite(fd,"1",1);int closed=sceIoClose(fd);
 if(n!=1||closed<0){sceIoRemove(p);r=n<0?n:closed<0?closed:(int)0x80010005;ws_log("pause: marker write %08X",(unsigned)r);return r;}
 /* Do not call whole-device sync on the UI thread. The worker closes the
  * partial and durably acknowledges the pause before showing Retomar. */
 ws_log("pause: marker accepted");return 0;
#else
 (void)token;(void)pause;return LP_DATA_PAUSE_STAGE;
#endif
}
void ws_bg_cancel(uint32_t token){
#if WS_BACKGROUND_DATA
 lp_data_cancel(token);
#else
 (void)token;
#endif
}
void ws_bg_forget(uint32_t token){
#if WS_BACKGROUND_DATA
 char p[192];lp_data_path(p,sizeof(p),token,"hidden");fs_write(p,"1",1);
#else
 (void)token;
#endif
}
void ws_bg_restore(void(*accept)(const LpDataJob*)){
#if WS_BACKGROUND_DATA
 SceUID dir=sceIoDopen(LP_DATA_ROOT);if(dir<0)return;SceIoDirent e={0};
 while(sceIoDread(dir,&e)>0){unsigned token=0;char extra;if(strlen(e.d_name)!=8||sscanf(e.d_name,"%8x%c",&token,&extra)!=1)continue;
  LpDataJob job;char hidden[192];lp_data_path(hidden,sizeof(hidden),token,"hidden");if(fs_exists(hidden))continue;
  if(ws_bg_status(token,&job)>=0)accept(&job);}
 sceIoDclose(dir);
#else
 (void)accept;
#endif
}
