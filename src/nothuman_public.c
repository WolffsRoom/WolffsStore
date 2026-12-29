#include "nothuman_public.h"
#include "json.h"
#include "net.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

int nh_public_link_type(const char *slug,const char *url){
 static const char prefix[]="https://downloads.wolffsroom.store/v1/download/nothuman/";
 if(!slug||strcmp(slug,"no-im-not-a-human")||!url||strncmp(url,prefix,sizeof(prefix)-1))return -1;
 const char *version=url+sizeof(prefix)-1,*name=strchr(version,'/');
 if(!name||name==version||name-version>40||strspn(version,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")!=(size_t)(name-version)||strstr(version,".."))return -1;
 name++;
 if(!strcmp(name,"NotHuman_Data.zip"))return 1;
 size_t n=strlen(name);
 if(n>20&&n<121&&!strncmp(name,"NoNotHuman-Vita-",15)&&!strcmp(name+n-4,".vpk")&&strspn(name,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")==n)return 0;
 return -1;
}

int nh_public_parse(const char *text,BetaProject *project,char urls[2][512]){
 JsonValue *root=json_parse(text);int result=-1,seen=0;
 if(!root)return -1;
 const char *slug=json_string(json_object_get(root,"slug"),""),*version=json_string(json_object_get(root,"version"),"");
 const JsonValue *files=json_object_get(root,"downloads");
 if(json_number(json_object_get(root,"schema"),0)!=1||strcmp(slug,"no-im-not-a-human")||!version[0]||strlen(version)>23||strspn(version,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")!=strlen(version)||json_array_count(files)!=2)goto done;
 memset(project,0,sizeof(*project));memset(urls,0,2*512);snprintf(project->slug,sizeof(project->slug),"%s",slug);snprintf(project->version,sizeof(project->version),"%s",version);
 for(int i=0;i<2;i++){
  const JsonValue *file=json_array_get(files,i);
  const char *type=json_string(json_object_get(file,"type"),""),*url=json_string(json_object_get(file,"url"),""),*name=json_string(json_object_get(file,"name"),""),*sha=json_string(json_object_get(file,"sha256"),"");
  int kind=!strcmp(type,"vpk")?0:!strcmp(type,"data")?1:-1;double size=json_number(json_object_get(file,"size"),0);
  if(kind<0||(seen&(1<<kind))||strlen(url)>=512||nh_public_link_type(slug,url)!=kind||strlen(sha)!=64||strspn(sha,"0123456789abcdef")!=64||size<=0||size>17179869184.0||size!=(double)(long long)size||!strrchr(url,'/')||strcmp(strrchr(url,'/')+1,name))goto done;
  BetaAsset *asset=&project->assets[kind];snprintf(asset->type,sizeof(asset->type),"%s",type);snprintf(asset->name,sizeof(asset->name),"%s",name);snprintf(asset->sha256,sizeof(asset->sha256),"%s",sha);asset->size=(long long)size;
  snprintf(urls[kind],512,"%s",url);seen|=1<<kind;
 }
 if(seen==3){project->count=2;result=0;}
done:json_free(root);return result;
}

int nh_public_project(BetaProject *project,char urls[2][512]){
 char *reply=malloc(16384);if(!reply)return NH_MANIFEST_MEMORY;
 int status=net_json_verified(WS_NH_PUBLIC_MANIFEST,NULL,reply,16384);
 int result=NH_MANIFEST_OFFLINE;
 if(status==NET_CERT_TIME)result=NH_MANIFEST_CLOCK;
 else if(status==200)result=nh_public_parse(reply,project,urls)==0?0:NH_MANIFEST_FORMAT;
 free(reply);
 return result;
}
