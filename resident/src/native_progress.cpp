/* GPL-3.0-or-later. Notification ABI and one-shot owner attribution adapted from FileManager native_progress.cpp. The hook is dormant outside our own notification lookup. */
#include "native_progress.h"
#include "liveareaplus/data_job.h"
#include <stddef.h>
#include <stdint.h>
#include <psp2/kernel/clib.h>
#include <psp2/notificationutil.h>
#include <psp2/sysmodule.h>
#include <psp2/appmgr.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <taihen.h>
struct NoticeText {uint16_t title[63];int16_t z0;uint16_t sub[63];int16_t z1;};
struct NoticeBegin {NoticeText text;uint8_t reserved[0x3e8];uint32_t callback,zero;uint16_t question[64];};
static_assert(sizeof(NoticeBegin)==0x570,"native begin ABI");
static_assert(offsetof(NoticeBegin,callback)==0x4e8,"native callback ABI");
static volatile int cancelled;
static int live,finishing,finishResult;
static char label[128];
static int use_pt;
/* Only SceShell's own one-shot owner lookup during our ProgressBegin may
 * be attributed to a real installed application. Never rewrite game
 * metadata or unrelated application status queries. */
static tai_hook_ref_t icon_ref;
static SceUID icon_hook=-1;
static int icon_attempted;
static volatile int icon_pending,icon_gate,icon_applied;
static uint64_t icon_started;
static char icon_title[10];
static int owner_lookup(int appid,uint8_t*status){
 _tai_hook_user *entry=(_tai_hook_user *)icon_ref;
 _tai_hook_user *next=(_tai_hook_user *)entry->next;
 typedef int (*Original)(int,uint8_t*);
 int original=((Original)(next?next->func:entry->old))(appid,status);
 if(!status||!icon_pending)return original;
 if(original>=0&&status[0x70]==0&&status[0x0c]&&sceClibStrncmp((char*)status+0x0c,"NPXS",4))return original;
 if(sceAppMgrGetProcessIdByAppIdForShell(appid)!=sceKernelGetProcessId())return original;
 if(__sync_lock_test_and_set(&icon_gate,1))return original;
 int result=original;
 if(icon_pending&&sceKernelGetProcessTimeWide()-icon_started<1000000ull){
  if(original<0)sceClibMemset(status,0,0x80);
  sceClibMemcpy(status+0x0c,icon_title,sizeof(icon_title));status[0x70]=0;
  icon_pending=0;icon_applied=1;result=0;
 }else icon_pending=0;
 __sync_lock_release(&icon_gate);return result;
}
static int installed_icon(const char*id){
 if(!lp_data_icon_title_valid(id))return 0;
 char p[96];SceIoStat st={};
 sceClibSnprintf(p,sizeof(p),"ux0:app/%s/sce_sys/icon0.png",id);
 return sceIoGetstat(p,&st)>=0&&SCE_S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=1024*1024;
}
static void prepare_icon(const char*target,const char*owner){
 icon_pending=0;icon_applied=0;
 const char*selected=installed_icon(target)?target:installed_icon(owner)?owner:nullptr;
 if(!selected)return;
 if(!icon_attempted){
  icon_attempted=1;
  icon_hook=taiHookFunctionImport(&icon_ref,"SceShell",0xA6605D6Fu,0x47958DE5u,(const void*)owner_lookup);
 }
 if(icon_hook<0)return;
 if(__sync_lock_test_and_set(&icon_gate,1))return;
 sceClibMemcpy(icon_title,selected,10);icon_started=sceKernelGetProcessTimeWide();icon_pending=1;
 __sync_lock_release(&icon_gate);
}
int fm_native_progress_icon_hook(){return icon_hook;}
int fm_native_progress_icon_applied(){return icon_applied;}

void fm_native_progress_language(int pt){use_pt=pt;}
const char*fm_native_progress_text(const char*pt,const char*en){return use_pt?pt:en;}
static void utf16(uint16_t*out,unsigned cap,const char*in){
 unsigned i=0;const unsigned char*p=(const unsigned char*)in;
 while(*p&&i+1<cap){unsigned c=*p++;if(c>=0xc2&&c<=0xdf&&(*p&0xc0)==0x80){c=((c&31)<<6)|(*p++&63);}else if(c>=128){while((*p&0xc0)==0x80)p++;c='?';}out[i++]=(uint16_t)c;}out[i]=0;
}
static void event(int id){if(id==0)cancelled=1;}
int fm_native_progress_busy(){if(live&&finishing)fm_native_progress_finish(finishResult);return live;}
int fm_native_progress_cancelled(){return cancelled;}
int fm_native_progress_begin(uint32_t token,const char*name,const char*target,const char*owner){
 (void)token;if(live)return (int)0x80010010;
 if(sceSysmoduleIsLoaded(SCE_SYSMODULE_NOTIFICATION_UTIL)<0){int r=sceSysmoduleLoadModule(SCE_SYSMODULE_NOTIFICATION_UTIL);if(r<0)return r;}
 NoticeBegin p={};utf16(p.text.title,63,name);utf16(p.text.sub,63,fm_native_progress_text("Preparando download...","Preparing download..."));utf16(p.question,64,fm_native_progress_text("Cancelar download?","Cancel download?"));
 p.callback=(uint32_t)(uintptr_t)&event;
 prepare_icon(target,owner);
 int r=sceNotificationUtilProgressBegin((SceNotificationUtilProgressInitParam*)&p);
 /* Limit attribution to the synchronous Begin call. If the firmware uses
  * a later lookup, fall back instead of rewriting an unrelated event. */
 icon_pending=0;
 if(r>=0){live=1;finishing=0;cancelled=0;sceClibSnprintf(label,sizeof(label),"%s",name);}return r;
}
int fm_native_progress_update(float percent,const char*stage){
 if(!live)return -1;
 SceNotificationUtilProgressUpdateParam p={};utf16(p.notificationText,63,label);utf16(p.notificationSubText,63,stage);
 p.targetProgress=percent<0?0:percent>100?100:percent;return sceNotificationUtilProgressUpdate(&p);
}
int fm_native_progress_finish(int result){
 if(!live)return 0;
 finishing=1;finishResult=result;
 SceNotificationUtilProgressFinishParam p={};utf16(p.notificationText,63,label);utf16(p.notificationSubText,63,result==LP_DATA_PAUSE_RESULT?fm_native_progress_text("Download pausado","Download paused"):result>=0?fm_native_progress_text("Download concluído","Download complete"):fm_native_progress_text("Download interrompido","Download interrupted"));
 int r=sceNotificationUtilProgressFinish(&p);if(r>=0){live=0;finishing=0;cancelled=0;}return r;
}
