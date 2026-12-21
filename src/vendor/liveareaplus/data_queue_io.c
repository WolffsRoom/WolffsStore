/* GPL-3.0-or-later. Shared client/resident disk protocol; no application CRT. */
#include "liveareaplus/data_job.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
void lp_data_path(char*out,size_t n,uint32_t token,const char*leaf){sceClibSnprintf(out,n,LP_DATA_ROOT "/%08x/%s",(unsigned)token,leaf);}
static int read_file(const char*path,LpDataJob*j){
 SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0)return fd;int r=0;
 for(unsigned done=0;done<sizeof(*j);){int n=sceIoRead(fd,(char*)j+done,sizeof(*j)-done);if(n<=0){r=(int)0x80010016;break;}done+=n;}
 unsigned char extra;if(r>=0&&sceIoRead(fd,&extra,1)!=0)r=(int)0x80010016;
 sceIoClose(fd);return r<0?r:lp_data_job_valid(j)?0:(int)0x80010016;
}
int lp_data_read(uint32_t token,const char*leaf,LpDataJob*j){char p[192];lp_data_path(p,sizeof(p),token,leaf);int r=read_file(p,j);if(r<0){size_t n=0;while(p[n])n++;if(n+4>=sizeof(p))return r;sceClibMemcpy(p+n,".bak",5);r=read_file(p,j);}return r>=0&&j->token!=token?(int)0x80010016:r;}
int lp_data_save(const LpDataJob*j,const char*leaf,int sync){
 if(!lp_data_job_valid(j))return (int)0x80010016;
 char path[192],tmp[200],bak[200];lp_data_path(path,sizeof(path),j->token,leaf);
 sceClibSnprintf(tmp,sizeof(tmp),"%s.tmp",path);sceClibSnprintf(bak,sizeof(bak),"%s.bak",path);
 SceUID fd=sceIoOpen(tmp,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);if(fd<0)return fd;int r=0;
 for(unsigned done=0;done<sizeof(*j);){int n=sceIoWrite(fd,(const char*)j+done,sizeof(*j)-done);if(n<=0){r=n<0?n:(int)0x80010005;break;}done+=n;}
 int closed=sceIoClose(fd);if(r>=0)r=closed;if(r<0){sceIoRemove(tmp);return r;}
 sceIoRemove(bak);r=sceIoRename(path,bak);if(r<0&&(uint32_t)r!=0x80010002u){sceIoRemove(tmp);return r;}
 r=sceIoRename(tmp,path);if(r<0){sceIoRename(bak,path);return r;}
 sceIoRemove(bak);return sync?sceIoSync("ux0:",0):0;
}
static int icon_status;
static const char*submit_stage="idle";
int lp_data_submit_icon_status(void){return icon_status;}
const char*lp_data_submit_stage(void){return submit_stage;}
static int copy_icon(const LpDataJob*j,const char*icon){
 SceIoStat st={0};int r=sceIoGetstat(icon,&st);if(r<0)return r;
 if(!SCE_S_ISREG(st.st_mode)||st.st_size<33||st.st_size>262144)return (int)0x80010016;
 SceUID in=sceIoOpen(icon,SCE_O_RDONLY,0);if(in<0)return in;
 char path[192];lp_data_path(path,sizeof(path),j->token,"notification.png");
 /* Same public artwork mode as the other queue metadata. */
 SceUID out=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);
 if(out<0){sceIoClose(in);return out;}char buf[4096];long long at=0;r=0;
 while(at<st.st_size){int n=sceIoRead(in,buf,st.st_size-at>sizeof(buf)?sizeof(buf):(unsigned)(st.st_size-at));if(n<=0){r=n<0?n:(int)0x80010005;break;}
  int done=0;while(done<n){int z=sceIoWrite(out,buf+done,n-done);if(z<=0){r=z<0?z:(int)0x80010005;break;}done+=z;}if(r<0)break;at+=n;
 }
 int a=sceIoClose(in),b=sceIoClose(out);if(r>=0&&a<0)r=a;if(r>=0&&b<0)r=b;
 if(r<0)sceIoRemove(path);return r;
}
int lp_data_submit_icon_file(LpDataJob*j,const char*titleid,const char*icon){
 submit_stage="queue-create";icon_status=0;
 sceIoMkdir("ux0:data",0777);sceIoMkdir("ux0:data/WolffsStoreService",0777);sceIoMkdir(LP_DATA_ROOT,0777);
 j->magic=LP_DATA_MAGIC;j->version=1;j->state=LP_DATA_QUEUED;j->result=0;
 j->token=(uint32_t)sceKernelGetSystemTimeWide();if(!j->token)j->token=1;
 char p[192];int r=-1;for(unsigned i=0;i<64;i++,j->token++){lp_data_path(p,sizeof(p),j->token,"");r=sceIoMkdir(p,0777);if(r>=0||(uint32_t)r!=0x80010011u)break;}
 if(r<0)return r;
 if(lp_data_icon_title_valid(titleid)){
  lp_data_path(p,sizeof(p),j->token,"notification.titleid");
  SceUID fd=sceIoOpen(p,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);
  if(fd>=0){int n=sceIoWrite(fd,titleid,9);int closed=sceIoClose(fd);if(n!=9||closed<0)sceIoRemove(p);}
 }
 /* Artwork is auxiliary: a missing or unreadable cache must not block the task. */
 icon_status=0;
 if(icon&&icon[0]){submit_stage="notification-icon";icon_status=copy_icon(j,icon);}
 submit_stage="request-publish";
 return lp_data_save(j,"request",1);
}
int lp_data_submit_icon(LpDataJob*j,const char*t){return lp_data_submit_icon_file(j,t,0);}
int lp_data_submit(LpDataJob*j){return lp_data_submit_icon(j,0);}
int lp_data_cancel(uint32_t token){char p[192];lp_data_path(p,sizeof(p),token,"cancel");SceUID fd=sceIoOpen(p,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);if(fd<0)return fd;int r=sceIoWrite(fd,"1",1);sceIoClose(fd);return r==1?0:(int)0x80010005;}
