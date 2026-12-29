#define WS_BETA_TEST 1
#include "jobs.h"
#include "beta.h"
#include "install.h"
#include "media_install.h"
#include "nothuman_public.h"
#include "fsutil.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN 1
#include "vendor/liveareaplus/beta_transfer.h"
static Job jobs[MAX_JOBS];
static void lock(void){}
static void unlock(void){}
static Job *slot(void){memset(jobs,0,sizeof(jobs));jobs[0].used=1;return jobs;}
static int sent_zip,sent_vpk;
static void background_submit(Job*j){
 assert(j->background&&strlen(j->background_sha256)==64&&j->size_hint>0);
 if(j->dl==1){assert(lp_zip_name_valid(j->file));sent_zip++;j->bg_fileonly=LP_DATA_BETA_ZIP;}
 else {assert(lp_vpk_name_valid(j->file));sent_vpk++;}
 j->background_token=7;j->state=J_DOWNLOAD;
}
static BetaProject project;
static int access_ok=1,ready,downloads_data,downloads_vpk,installs,extracts,records,fail_download,fail_extract,fail_media,cancel_download,fail_record;
static long long space=4000000000LL,unpacked=1423000000LL;
static int public_transfers,private_transfers,beta_lookups,manifest_fail,standalone_vpk,last_transfer_kind,download_dir_exists;
static void set_state(Job*j,int s){j->state=s;}
static void fail(Job*j,const char*s){j->state=j->pr.cancel?J_CANCELED:J_ERROR;snprintf(j->msg,sizeof(j->msg),"%s",s);}
static int check_space(Job*j,double factor){(void)j;(void)factor;return 1;}
int beta_project(const char*s,BetaProject*p){beta_lookups++;if(!access_ok||strcmp(s,project.slug))return 0;*p=project;return 1;}
int nh_public_project(BetaProject*p,char urls[2][512]){if(manifest_fail)return -manifest_fail;*p=project;strcpy(urls[0],"https://downloads.wolffsroom.store/v1/download/nothuman/0.20-bootfix1/NoNotHuman-Vita-v0.20-ExternalData.vpk");strcpy(urls[1],"https://downloads.wolffsroom.store/v1/download/nothuman/0.20/NotHuman_Data.zip");return 0;}
int net_nothuman_download(const char*u,const char*p,NetProgress*pr,long long size,const char*h){
 if(!download_dir_exists)return NET_DISK;(void)p;assert(strstr(u,"https://downloads.wolffsroom.store/")&&size>0&&strlen(h)==64);public_transfers++;
 if(strstr(u,"NotHuman_Data.zip")){downloads_data++;last_transfer_kind=1;assert(size==project.assets[1].size&&!strcmp(h,project.assets[1].sha256));}else{downloads_vpk++;last_transfer_kind=0;assert(size==project.assets[0].size&&!strcmp(h,project.assets[0].sha256));}
 if(cancel_download){pr->cancel=1;return NET_CANCELED;}return fail_download?NET_ERR:NET_OK;
}
int fs_exists(const char*p){(void)p;return 0;}
void fs_mkdir_p(const char*p){if(!strcmp(p,WS_DL))download_dir_exists=1;}
void fs_rm_rf(const char*p){assert(!strcmp(p,WS_DL "/nothuman-stage"));}
long long fs_free_space(const char*p){assert(!strcmp(p,"ux0:"));return space;}
int sceIoRemove(const char*p){(void)p;return 0;}
void sceShellUtilLock(int x){(void)x;}
void sceShellUtilUnlock(int x){(void)x;}
int ws_media_ready(const char*r,const char*h){assert(!strcmp(r,"ux0:data/NotHuman")&&strlen(h)==64);return ready;}
int ws_media_record_base(const char*p,const char*r,const char*h){(void)p;(void)r;(void)h;records++;if(fail_record)return -1;ready=1;return 0;}
int ws_media_install(const char*p,const char*r,uint64_t f,WsMediaProgress progress,volatile int*c,int move,char e[512]){
 (void)f;(void)c;assert(!strcmp(p,WS_DL "/nothuman-stage/NotHuman")&&!strcmp(r,"ux0:data/NotHuman")&&move);
 progress("Checking game data",1,1);if(fail_media){strcpy(e,"Invalid manifest");return -1;}return 0;
}
int net_beta_download(const char*u,const char*p,NetProgress*pr,long long size,const char*h,char t[33]){
 private_transfers++;
 (void)p;assert(strlen(h)==64&&size>0&&strstr(u,BETA_API "/v1/download/no-im-not-a-human/"));
 if(strstr(u,"/base")){downloads_data++;last_transfer_kind=1;}else{downloads_vpk++;last_transfer_kind=0;}
 if(cancel_download){pr->cancel=1;return NET_CANCELED;}strcpy(t,"0123456789abcdef0123456789abcdef");return fail_download?NET_ERR:NET_OK;
}
void net_beta_complete(const char*u,const char*h,const char*t){(void)u;(void)h;assert(strlen(t)==32);}
const char*net_error(void){return "network error";}
long long inst_archive_bytes(const char*p){(void)p;return unpacked;}
int inst_extract(const char*a,const char*b,const char**c,int d,NetProgress*pr){(void)a;(void)b;(void)c;(void)d;(void)pr;assert(last_transfer_kind==1);extracts++;return fail_extract?-1:0;}
int inst_install_vpk(const char*p,NetProgress*pr,volatile int*phase){(void)p;(void)pr;(void)phase;assert(last_transfer_kind==0&&(ready||standalone_vpk));installs++;return 0;}
const char*inst_error(void){return "archive error";}
const char*inst_last_titleid(void){return "NHVT00001";}
