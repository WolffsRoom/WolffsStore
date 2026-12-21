#include "beta.h"
#include "net.h"
#include "fsutil.h"
#include "json.h"
#include <psp2/kernel/openpsid.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <psp2/io/stat.h>
#include <strings.h>
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define PATH WS_DATA "/beta-credential"
#define MAX_PROJECTS BETA_MAX_PROJECTS
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static BetaState state;
static BetaProject projects[MAX_PROJECTS];
static int count;
static char pending_key[65];
static int hex64(const char *s){return s&&strlen(s)==64&&strspn(s,"0123456789abcdef")==64;}
static int activation_format(const char*s,char out[65]){
 if(!s)return 0;
 size_t n=strlen(s);
 if(n==64){
  for(size_t i=0;i<n;i++){char c=s[i];if(c>='A'&&c<='F')c+=32;if(!strchr("0123456789abcdef",c))return 0;out[i]=c;}out[64]=0;return 1;
 }
 if(n!=12&&n!=14)return 0;
 size_t j=0;
 for(size_t i=0;i<n;i++){
  char c=s[i];
  if(n==14&&(i==4||i==9)){if(c!='-')return 0;continue;}
  if(c>='a'&&c<='z')c-=32;
  if(!strchr("23456789ABCDEFGHJKLMNPQRSTUVWXYZ",c)||j>=12)return 0;
  out[j++]=c;
 }
 out[j]=0;return j==12;
}

static int slug_ok(const char*s){return s&&s[0]&&strlen(s)<64&&strspn(s,"abcdefghijklmnopqrstuvwxyz0123456789-")==strlen(s);}
static int attachment_path_ok(const char *s){
 if(!s||strncmp(s,"ux0:data/",9)||strlen(s)>240||strstr(s,"..")||strstr(s,"//")||strstr(s,"/./"))return 0;
 const char *ext=strrchr(s,'.');if(!ext||(strcasecmp(ext,".log")&&strcasecmp(ext,".psp2dmp")))return 0;
 for(const char *p=s+9;*p;p++)if(!strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _./-",*p))return 0;
 return 1;
}
static int identity(char out[65]){
 SceKernelOpenPsId raw;if(sceKernelGetOpenPsId(&raw)<0)return 0;
 static const char domain[]="WolffsRoom/VitaBeta/1";
 unsigned char material[sizeof(domain)-1+16],digest[32];
 memcpy(material,domain,sizeof(domain)-1);memcpy(material+sizeof(domain)-1,raw.id,16);
 SHA256(material,sizeof(material),digest);memset(material,0,sizeof(material));memset(&raw,0,sizeof(raw));
 for(int i=0;i<32;i++)snprintf(out+i*2,3,"%02x",digest[i]);return 1;
}
int beta_credentials(char device[65],char credential[65]){
 int n=0;char *p=fs_read(PATH,&n);int ok=p&&n==64&&hex64(p)&&identity(device);
 if(ok)memcpy(credential,p,65);
 if(p){memset(p,0,n);free(p);}
 return ok;
}
void beta_state(BetaState*out){pthread_mutex_lock(&mutex);*out=state;pthread_mutex_unlock(&mutex);}
int beta_project(const char*slug,BetaProject*out){
 int found=0;pthread_mutex_lock(&mutex);
 if(state.active)for(int i=0;i<count;i++)if(!strcmp(projects[i].slug,slug)){*out=projects[i];found=1;break;}
 pthread_mutex_unlock(&mutex);return found;
}
int beta_project_list(BetaProjectRef *out,int max){
 int n=0;pthread_mutex_lock(&mutex);
 if(state.active)for(;n<count&&n<max;n++){snprintf(out[n].slug,sizeof(out[n].slug),"%s",projects[n].slug);snprintf(out[n].version,sizeof(out[n].version),"%s",projects[n].version);}
 pthread_mutex_unlock(&mutex);return n;
}
static void finish(int ok,int status,const char*github,const char*msg,BetaProject *p,int n,int activated){
 pthread_mutex_lock(&mutex);state.active=ok;state.busy=0;state.version++;state.status=status;
 snprintf(state.github,sizeof(state.github),"%s",github?github:"");snprintf(state.message,sizeof(state.message),"%s",msg);
 if(activated&&pending_key[0]){
  if(strlen(pending_key)==12)snprintf(state.session_key,sizeof(state.session_key),"%.4s-%.4s-%.4s",pending_key,pending_key+4,pending_key+8);
  else snprintf(state.session_key,sizeof(state.session_key),"%s",pending_key);
 }
 if(status==BETA_REVOKED||status==BETA_EXPIRED||status==BETA_INVALID)memset(state.session_key,0,sizeof(state.session_key));
 count=ok?n:0;if(ok&&n)memcpy(projects,p,n*sizeof(*p));memset(pending_key,0,sizeof(pending_key));pthread_mutex_unlock(&mutex);
}
static int request(const char*route,const char*data,char*out,int cap){
 char url[192];snprintf(url,sizeof(url),BETA_API "/v1/%s",route);return net_json_verified(url,data,out,cap);
}
static int worker(SceSize args,void*arg){
 (void)args;(void)arg;
 char device[65]={0},credential[65]={0},key[65]={0},github[40]={0},payload[256];
 char *response=malloc(256*1024);BetaProject *next=calloc(MAX_PROJECTS,sizeof(*next));int n=0,ok=0,status=BETA_UNAVAILABLE,activated=0;
 const char*msg="Service unavailable";
 pthread_mutex_lock(&mutex);memcpy(key,pending_key,65);pthread_mutex_unlock(&mutex);
 if(!response||!next||!identity(device))goto done;
 if(!net_online(3000)){msg="No network";goto done;}
 if(key[0]){
  snprintf(payload,sizeof(payload),"{\"key\":\"%s\",\"device\":\"%s\"}",key,device);
  int http=request("activate",payload,response,256*1024);
  memset(payload,0,sizeof(payload));memset(key,0,sizeof(key));
  if(http!=201){msg=http==403?"Invalid or used key":http==429?"Try again in 10 min":"Activation unavailable";goto done;}
  JsonValue *r=json_parse(response);const char*t=json_string(json_object_get(r,"credential"),"");
  if(!hex64(t)){json_free(r);msg="Invalid response";goto done;}
  memcpy(credential,t,65);json_free(r);
  fs_mkdir_p(WS_DATA);
  if(fs_write(PATH ".new",credential,64)<0){msg="Save failed: request key reset";goto done;}
  int existed=fs_exists(PATH);
  if(existed){sceIoRemove(PATH ".old");if(sceIoRename(PATH,PATH ".old")<0){sceIoRemove(PATH ".new");msg="Save failed: request key reset";goto done;}}
  if(sceIoRename(PATH ".new",PATH)<0){if(existed)sceIoRename(PATH ".old",PATH);sceIoRemove(PATH ".new");msg="Save failed: request key reset";goto done;}
  sceIoRemove(PATH ".old");activated=1;
 }else if(!beta_credentials(device,credential)){msg="Not activated";status=BETA_NOT_ACTIVATED;goto done;}
 snprintf(payload,sizeof(payload),"{\"device\":\"%s\",\"credential\":\"%s\"}",device,credential);
 int http=request("status",payload,response,256*1024);
 if(http!=200){
  if(http==401||http==403){
   JsonValue *err=json_parse(response);const char *reason=json_string(json_object_get(err,"error"),"");
   status=!strcmp(reason,"revoked")?BETA_REVOKED:!strcmp(reason,"expired")?BETA_EXPIRED:BETA_INVALID;
   json_free(err);msg="Access denied; request key reset";
  }else msg="Status unavailable";
  goto done;
 }
 JsonValue *r=json_parse(response);const char *name=json_string(json_object_get(json_object_get(r,"tester"),"github"),"");
 if(!name[0]||strlen(name)>=sizeof(github)){json_free(r);msg="Invalid account";goto done;}
 snprintf(github,sizeof(github),"%s",name);json_free(r);
 http=request("catalog",payload,response,256*1024);
 if(http!=200){msg="Catalog unavailable";goto done;}
 r=json_parse(response);const JsonValue *list=json_object_get(r,"projects");
 if(json_type(list)!=JSON_ARRAY){json_free(r);msg="Invalid catalog";goto done;}
 for(int i=0;i<json_array_count(list)&&n<MAX_PROJECTS;i++){
  const JsonValue*p=json_array_get(list,i);const char*s=json_string(json_object_get(p,"slug"),"");
  if(!slug_ok(s))continue;
  BetaProject *q=&next[n++];snprintf(q->slug,sizeof(q->slug),"%s",s);
  utf8_to_latin1(json_string(json_object_get(p,"version"),""),q->version,sizeof(q->version));
  utf8_to_latin1(json_string(json_object_get(p,"notes"),""),q->notes,sizeof(q->notes));
  q->report=json_bool(json_object_get(json_object_get(p,"report"),"enabled"),0);
  const JsonValue *attachments=json_object_get(json_object_get(p,"report"),"attachments");
  for(int j=0;j<json_array_count(attachments)&&q->attachment_count<BETA_MAX_ATTACHMENTS;j++){
   const char *path=json_string(json_array_get(attachments,j),"");if(!attachment_path_ok(path))continue;
   snprintf(q->attachment_paths[q->attachment_count++],241,"%s",path);
  }

  const JsonValue *ds=json_object_get(p,"downloads");
  for(int j=0;j<json_array_count(ds)&&q->count<BETA_MAX_ASSETS;j++){
   const JsonValue*d=json_array_get(ds,j);const char*id=json_string(json_object_get(d,"id"),""),*type=json_string(json_object_get(d,"type"),""),*hash=json_string(json_object_get(d,"sha256"),"");
   double size=json_number(json_object_get(d,"size"),0);
   if(!slug_ok(id)||(strcmp(type,"data")&&strcmp(type,"vpk"))||!hex64(hash)||size<=0||size>17179869184.0)continue;
   BetaAsset*a=&q->assets[q->count++];snprintf(a->id,sizeof(a->id),"%s",id);snprintf(a->type,sizeof(a->type),"%s",type);
   utf8_to_latin1(json_string(json_object_get(d,"name"),""),a->name,sizeof(a->name));memcpy(a->sha256,hash,65);a->size=(long long)size;
  }
 }
 json_free(r);ok=1;status=BETA_ACTIVE;msg="Active";
 done:
 memset(payload,0,sizeof(payload));memset(credential,0,sizeof(credential));memset(key,0,sizeof(key));
 if(response){memset(response,0,256*1024);free(response);}
 finish(ok,status,github,msg,next,n,activated);free(next);
 return sceKernelExitDeleteThread(0);
}
static int start(const char*key){
 pthread_mutex_lock(&mutex);
 if(state.busy){pthread_mutex_unlock(&mutex);return 0;}
 char canonical[65]={0};
 if(key&&!activation_format(key,canonical)){snprintf(state.message,sizeof(state.message),"Invalid key format");state.version++;pthread_mutex_unlock(&mutex);return 0;}
 state.busy=1;state.active=0;state.version++;count=0;snprintf(state.message,sizeof(state.message),"Checking...");
 snprintf(pending_key,sizeof(pending_key),"%s",key?canonical:"");memset(canonical,0,sizeof(canonical));pthread_mutex_unlock(&mutex);
 SceUID t=sceKernelCreateThread("ws_beta",worker,0x10000100-16,0x10000,0,0,NULL);
 if(t<0||sceKernelStartThread(t,0,NULL)<0){if(t>=0)sceKernelDeleteThread(t);finish(0,BETA_UNAVAILABLE,NULL,"Thread error",NULL,0,0);return 0;}
 return 1;
}
int beta_activate(const char*key){return start(key);}
int beta_refresh(void){return start(NULL);}
void beta_init(void){pthread_mutex_lock(&mutex);state.status=BETA_NOT_ACTIVATED;snprintf(state.message,sizeof(state.message),"Not activated");pthread_mutex_unlock(&mutex);}

/* Native report transport, using existing authenticated Beta API. */
typedef struct {
 char slug[64],version[41],category[32],title[121],description[513];
 int include_version;
 unsigned selected;
 BetaProject mapped;
} ReportDraft;
static ReportDraft report_draft;
static BetaReportResult report_result;
void beta_report_result(BetaReportResult *out){
 pthread_mutex_lock(&mutex);*out=report_result;pthread_mutex_unlock(&mutex);
}
void beta_report_reset(void){
 pthread_mutex_lock(&mutex);if(!report_result.busy)memset(&report_result,0,sizeof(report_result));pthread_mutex_unlock(&mutex);
}
static void report_finish(int http,int issue,const char *message){
 pthread_mutex_lock(&mutex);
 memset(&report_draft,0,sizeof(report_draft));report_result.busy=0;report_result.done=1;report_result.http=http;report_result.issue=issue;
 snprintf(report_result.message,sizeof(report_result.message),"%s",message);
 pthread_mutex_unlock(&mutex);
}
static int report_quote(char *out,size_t cap,size_t *pos,const char *text){
 if(*pos+2>=cap)return 0;
 out[(*pos)++]='"';
 for(const unsigned char *p=(const unsigned char*)text;*p;p++){
  if(*pos+7>=cap)return 0;
  if(*p=='"'||*p=='\\'){out[(*pos)++]='\\';out[(*pos)++]=(char)*p;}
  else if(*p<32||*p>=127){snprintf(out+*pos,7,"\\u%04x",*p);*pos+=6;}
  else out[(*pos)++]=(char)*p;
 }
 out[(*pos)++]='"';out[*pos]=0;return 1;
}
static int report_field(char *out,size_t cap,size_t *pos,const char *key,const char *text){
 int n=snprintf(out+*pos,cap-*pos,",\"%s\":",key);
 if(n<0||(size_t)n>=cap-*pos)return 0;
 *pos+=(size_t)n;
 return report_quote(out,cap,pos,text);
}
static int report_thread(SceSize args,void *arg){
 (void)args;(void)arg;
 ReportDraft d;pthread_mutex_lock(&mutex);d=report_draft;pthread_mutex_unlock(&mutex);
 char reply[2048]={0};
 size_t cap=d.selected?2900000:6000;char *payload=calloc(1,cap);unsigned char *raw=NULL;
 if(!payload){report_finish(0,0,"Not enough memory");return sceKernelExitDeleteThread(0);}
 int http=0,issue=0;
 const char *message="Report unavailable";
 BetaProject project;
 if(!beta_project(d.slug,&project)||!project.report||strcmp(project.version,d.version)){message="Refresh beta access";goto done;}
 if(d.selected){
  if(project.attachment_count!=d.mapped.attachment_count){message="Attachment list changed";goto done;}
  for(int j=0;j<project.attachment_count;j++)if(strcmp(project.attachment_paths[j],d.mapped.attachment_paths[j])){message="Attachment list changed";goto done;}
 }
 if(!net_online(3000)){message="No network";goto done;}
 /* Same local session and TLS-verified API used by status/catalog. */
 char device[65]={0},session[65]={0};
 if(!beta_credentials(device,session)){message="Access denied";goto done;}
 int n=snprintf(payload,cap,"{\"device\":\"%s\",\"credential\":\"%s\"",device,session);
 memset(session,0,sizeof(session));memset(device,0,sizeof(device));
 if(n<0||(size_t)n>=cap)goto done;
 size_t pos=(size_t)n;
 if(!report_field(payload,cap,&pos,"project",d.slug)||
    !report_field(payload,cap,&pos,"version",d.version)||
    !report_field(payload,cap,&pos,"title",d.title)||
    !report_field(payload,cap,&pos,"category",d.category)||
    !report_field(payload,cap,&pos,"storeVersion",d.include_version?WS_VERSION:"")||
    !report_field(payload,cap,&pos,"description",d.description))goto done;
 n=snprintf(payload+pos,cap-pos,",\"consent\":true,\"attachmentConsent\":%s,\"logs\":[",d.selected?"true":"false");if(n<0||(size_t)n>=cap-pos)goto done;pos+=(size_t)n;
 size_t total=0;int attached=0;
 for(int j=0;j<project.attachment_count;j++)if(d.selected&(1u<<j)){
  const char *path=project.attachment_paths[j];SceIoStat st;
  if(!attachment_path_ok(path)||sceIoGetstat(path,&st)<0||!SCE_S_ISREG(st.st_mode)||st.st_size<=0){message="Attachment unavailable";goto done;}
  int isdump=!strcasecmp(strrchr(path,'.'),".psp2dmp");
  if(isdump&&st.st_size>BETA_ATTACHMENT_LIMIT){message="Dump exceeds 2 MiB";goto done;}
  size_t length=isdump?(size_t)st.st_size:(size_t)(st.st_size>16384?16384:st.st_size);
  if(total+length>BETA_ATTACHMENT_LIMIT){message="Attachments exceed 2 MiB";goto done;}
  SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0){message="Cannot read attachment";goto done;}
  raw=malloc(length);if(!raw){sceIoClose(fd);message="Not enough memory";goto done;}
  if(sceIoLseek(fd,st.st_size-length,SCE_SEEK_SET)<0){sceIoClose(fd);message="Cannot seek attachment";goto done;}
  size_t read=0;while(read<length){int got=sceIoRead(fd,raw+read,length-read);if(got<=0)break;read+=(size_t)got;}sceIoClose(fd);
  if(read!=length){message="Attachment changed; retry";goto done;}
  if(pos+64>=cap)goto done;
  if(attached)payload[pos++]=',';
  memcpy(payload+pos,"{\"path\":",8);pos+=8;
  if(!report_quote(payload,cap,&pos,path))goto done;
  n=snprintf(payload+pos,cap-pos,",\"encoding\":\"base64\",\"data\":\"");if(n<0||(size_t)n>=cap-pos)goto done;pos+=(size_t)n;
  size_t encoded=4*((length+2)/3);if(pos+encoded+8>=cap)goto done;
  if(EVP_EncodeBlock((unsigned char*)payload+pos,raw,(int)length)!=(int)encoded)goto done;
  memset(raw,0,length);free(raw);raw=NULL;pos+=encoded;payload[pos++]='"';payload[pos++]='}';total+=length;attached++;
 }
 if(pos+3>=cap)goto done;
 payload[pos++]=']';payload[pos++]='}';payload[pos]=0;
 http=request("report",payload,reply,sizeof(reply));
 if(http==200||http==201){
  JsonValue *r=json_parse(reply);double value=json_number(json_object_get(r,"issue"),0);
  if(value>=1&&value<=2147483647&&!strcmp(json_string(json_object_get(r,"state"),""),"done"))issue=(int)value;
  json_free(r);message=issue?"Report sent":"Invalid response";
 }else if(http==429)message="Wait 1 minute";
 else if(http==401||http==403)message="Access denied";
 else if(http==409)message="Build changed or report pending";
 else if(http==502)message="Submission needs DEV review";
 else if(http==413)message="Attachments exceed limit";
 else if(http==400)message="Invalid report";
 else message="Service unavailable";
 done:
 if(raw)free(raw);
 memset(payload,0,cap);free(payload);memset(reply,0,sizeof(reply));memset(&d,0,sizeof(d));
 report_finish(http,issue,message);return sceKernelExitDeleteThread(0);
}
int beta_report_submit(const char *slug,const char *version,const char *category,const char *title,const char *description,int include_version,const BetaProject *mapped,unsigned selected){
 if(!mapped||!slug_ok(slug)||!version||!category||!title||!description||strlen(version)>40||strlen(category)>31||!title[0]||strlen(title)>120||!description[0]||strlen(description)>512)return 0;
 pthread_mutex_lock(&mutex);
 if(report_result.busy||!state.active){pthread_mutex_unlock(&mutex);return 0;}
 memset(&report_result,0,sizeof(report_result));report_result.busy=1;
 snprintf(report_draft.slug,sizeof(report_draft.slug),"%s",slug);snprintf(report_draft.version,sizeof(report_draft.version),"%s",version);
 snprintf(report_draft.category,sizeof(report_draft.category),"%s",category);snprintf(report_draft.title,sizeof(report_draft.title),"%s",title);
 snprintf(report_draft.description,sizeof(report_draft.description),"%s",description);report_draft.include_version=include_version;report_draft.mapped=*mapped;report_draft.selected=selected;
 pthread_mutex_unlock(&mutex);
 SceUID t=sceKernelCreateThread("ws_report",report_thread,0x10000100-16,0x14000,0,0,NULL);
 if(t<0||sceKernelStartThread(t,0,NULL)<0){if(t>=0)sceKernelDeleteThread(t);report_finish(0,0,"Thread error");return 0;}
 return 1;
}
