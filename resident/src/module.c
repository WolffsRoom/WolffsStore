/* GPL-3.0-or-later. Dedicated Store worker. */
#include "liveareaplus/data_job.h"
#include "data_worker.h"
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/io/stat.h>
#define START_LOG "ux0:data/WolffsStoreService/startup.log"
#define START_RESULT "ux0:data/WolffsStoreService/startup.result"
static void start_trace(const char *stage,int result){
 char line[96];int n=sceClibSnprintf(line,sizeof(line),"%s %08X\n",stage,(unsigned)result);
 SceUID fd=sceIoOpen(START_LOG,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_APPEND,0666);
 if(fd>=0){if(n>0&&n<(int)sizeof(line))sceIoWrite(fd,line,n);sceIoClose(fd);}
}
static int start_failed(const char *stage,int result){
 start_trace(stage,result);SceUID fd=sceIoOpen(START_RESULT,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
 if(fd>=0){sceIoWrite(fd,&result,sizeof(result));sceIoClose(fd);}return SCE_KERNEL_START_FAILED;
}
static int other_resident(void){
 SceUID ids[128];SceSize n=128;
 if(sceKernelGetModuleList(0xff,ids,&n)<0)return 0;
 if(n>128)n=128;
 unsigned own=0;
 for(unsigned i=0;i<n;i++){
  SceKernelModuleInfo info={0};info.size=sizeof(info);
  if(sceKernelGetModuleInfo(ids[i],&info)<0)continue;
  info.module_name[27]=0;info.path[255]=0;
  if(!sceClibStrcmp(info.module_name,"WolffsDownloadService")||sceClibStrstr(info.path,"/module/wolffs-download-service.suprx")){if(++own>1)return 2;}
  if(!sceClibStrcmp(info.module_name,"FMBackgroundInstaller9")||!sceClibStrcmp(info.module_name,"LiveAreaPlus")||sceClibStrstr(info.path,"/module/shared-data-service.suprx")||sceClibStrstr(info.path,"/module/bginstaller_v9.suprx")||sceClibStrstr(info.path,"/module/bginstaller_v7.suprx"))return 1;
 }
 return 0;
}
static volatile int running,started;
static SceUID worker=-1,heartbeat=-1;
static int beat(SceSize args,void *arg){
 (void)args;(void)arg;while(running&&!started)sceKernelDelayThread(10000);while(running){lp_data_ready_tick();sceKernelDelayThread(100000);}return 0;
}
static int poll(SceSize args,void *arg){
 (void)args;(void)arg;while(running&&!started)sceKernelDelayThread(10000);while(running){if(!other_resident())lp_data_poll(&running);sceKernelDelayThread(250000);}return 0;
}
int module_start(SceSize args,void *arg){
 (void)args;(void)arg;
 sceIoMkdir("ux0:data",0777);sceIoMkdir("ux0:data/WolffsStoreService",0777);sceIoMkdir(LP_DATA_ROOT,0777);
 sceIoRemove(START_LOG);sceIoRemove(START_RESULT);start_trace("module-start",0);
 int conflict=other_resident();
 if(conflict)return start_failed(conflict==2?"duplicate-resident":"other-resident",-10004);
 started=0;running=1;heartbeat=sceKernelCreateThread("WS::Heartbeat",beat,0x10000100,0x4000,0,0,0);
 if(heartbeat<0){running=0;return start_failed("heartbeat-create",heartbeat);}
 worker=sceKernelCreateThread("WS::Downloads",poll,0x10000100,0x20000,0,0,0);
 if(worker<0){running=0;sceKernelDeleteThread(heartbeat);return start_failed("worker-create",worker);}
 int r=sceKernelStartThread(heartbeat,0,0);
 if(r<0){running=0;sceKernelDeleteThread(worker);sceKernelDeleteThread(heartbeat);return start_failed("heartbeat-start",r);}
 r=sceKernelStartThread(worker,0,0);
 if(r<0){running=0;sceKernelWaitThreadEnd(heartbeat,0,0);sceKernelDeleteThread(heartbeat);sceKernelDeleteThread(worker);return start_failed("worker-start",r);}
 started=1;start_trace("module-ready",0);
 return SCE_KERNEL_START_SUCCESS;
}
int module_stop(SceSize args,void *arg){(void)args;(void)arg;return SCE_KERNEL_STOP_CANCEL;}
