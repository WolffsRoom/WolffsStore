#include <map>
#include <string>
#include <vector>
#include <cassert>
#include <cstring>
#include <cstdio>
#include "queue_mock.h"
#include "../src/vendor/liveareaplus/data_queue_io.c"
static std::map<std::string,std::vector<unsigned char>> files;
struct Handle {std::string path;size_t at;};static std::map<int,Handle> handles;
static int nextfd=1;static uint64_t clock_us=1;static bool fail_icon_read=false,fail_request=false;
extern "C" uint64_t sceKernelGetSystemTimeWide(){return ++clock_us;}
extern "C" int sceIoGetstat(const char*p,SceIoStat*s){if(!files.count(p))return (int)0x80010002;s->st_size=files[p].size();s->st_mode=1;return 0;}
extern "C" int sceIoOpen(const char*p,int flags,int){if(fail_request&&strstr(p,"request.tmp"))return -5;if((flags&SCE_O_EXCL)&&files.count(p))return (int)0x80010011;if(!(flags&SCE_O_CREAT)&&!files.count(p))return (int)0x80010002;if(flags&SCE_O_TRUNC||((flags&SCE_O_CREAT)&&!files.count(p)))files[p]={};int fd=nextfd++;handles[fd]={p,0};return fd;}
extern "C" int sceIoClose(int fd){handles.erase(fd);return 0;}
extern "C" int sceIoRead(int fd,void*p,unsigned n){auto&h=handles.at(fd);if(fail_icon_read&&h.path=="icon.png")return -5;auto&b=files[h.path];n=std::min((size_t)n,b.size()-h.at);memcpy(p,b.data()+h.at,n);h.at+=n;return n;}
extern "C" int sceIoWrite(int fd,const void*p,unsigned n){auto&b=files[handles.at(fd).path];auto*c=(const unsigned char*)p;b.insert(b.end(),c,c+n);return n;}
extern "C" int sceIoRename(const char*a,const char*b){if(!files.count(a))return (int)0x80010002;if(files.count(b))return (int)0x80010011;files[b]=files[a];files.erase(a);return 0;}
extern "C" int sceIoRemove(const char*p){return files.erase(p)?0:(int)0x80010002;}
extern "C" int sceIoMkdir(const char*,int){return 0;}extern "C" int sceIoSync(const char*,int){return 0;}
static LpDataJob job(){LpDataJob j={};strcpy(j.owner,"WFFS00042");strcpy(j.slug,"no-im-not-a-human");strcpy(j.release,"R2 Test");strcpy(j.title,"No, I Am Not Human");strcpy(j.url,"https://wolffs-store-beta.gabrielfwchaves.workers.dev/v1/download/no-im-not-a-human/vpk");strcpy(j.filename,"no-im-not-a-human-vpk-aaaaaaaaaaaa.vpk");memset(j.sha256,'a',64);j.total=500000000;j.reserved=LP_DATA_VPK_FILE;return j;}
static bool file(const LpDataJob&j,const char*leaf){char p[192];lp_data_path(p,sizeof(p),j.token,leaf);return files.count(p);}
int main(){
 LpDataJob j=job();files["icon.png"]=std::vector<unsigned char>(100,1);assert(lp_data_submit_icon_file(&j,"WFFS00042","icon.png")==0&&file(j,"request")&&file(j,"notification.png"));
 j=job();assert(lp_data_submit_icon_file(&j,"WFFS00042","missing.png")==0&&file(j,"request")&&!file(j,"notification.png"));
 j=job();files["short.png"]={1,2};assert(lp_data_submit_icon_file(&j,"WFFS00042","short.png")==0&&file(j,"request")&&!file(j,"notification.png"));
 j=job();fail_icon_read=true;assert(lp_data_submit_icon_file(&j,"WFFS00042","icon.png")==0&&file(j,"request")&&!file(j,"notification.png"));fail_icon_read=false;
 j=job();j.download_index=-1;assert(lp_data_submit_icon_file(&j,"WFFS00042","icon.png")<0&&!file(j,"request"));
 j=job();fail_request=true;assert(lp_data_submit_icon_file(&j,"WFFS00042","icon.png")<0&&!file(j,"request"));assert(handles.empty());
 puts("PASS real client queue: valid beta VPK, complete icon before request, missing/truncated/unreadable icon fallback, invalid task rejection and request IO failure");
}
