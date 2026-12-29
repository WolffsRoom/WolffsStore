/* File-level update transaction. Only validated Media-relative paths are owned. */
#include "media_install.h"
#include <openssl/sha.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define STAT _stat64
#define MKDIR(p) _mkdir(p)
#else
#define STAT stat
#define MKDIR(p) mkdir(p,0777)
#endif
#define LIMIT 4096
typedef struct {char sha[65],path[384];uint64_t size;long long mtime;int changed;} Entry;
static unsigned char buffer[65536];
static volatile int *active_cancel;
static int move_staged_files;
static int join(char out[1024],const char *a,const char *b){int n=snprintf(out,1024,"%s/%s",a,b);return n<0||n>=1024?-1:0;}
static void message(char out[512],const char *text,const char *path){snprintf(out,512,"%s%s%s",text,path?"\n":"",path?path:"");}
static int hex(const char *s){unsigned i;if(strlen(s)!=64)return 0;for(i=0;i<64;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return 0;return 1;}
static int path_ok(const char *s){
 const char *at=s;size_t n=strlen(s);if(n<7||n>=384||strncmp(s,"Media/",6)||s[n-1]=='/')return 0;
 if(strchr(s,'\\')||strchr(s,':')||strchr(s,'\t')||strchr(s,'\r')||strchr(s,'\n'))return 0;
 while(*at){const char *end=strchr(at,'/');size_t k=end?(size_t)(end-at):strlen(at);if(k==0||(k==1&&at[0]=='.')||(k==2&&at[0]=='.'&&at[1]=='.'))return 0;if(!end)break;at=end+1;}
 return 1;
}
static void trim(char *s){size_t n=strlen(s);while(n&&(s[n-1]=='\r'||s[n-1]=='\n'))s[--n]=0;}
static char *field(char *s){char *t=strchr(s,'\t');if(!t)return NULL;*t=0;return t+1;}
static int integer(const char *s,uint64_t *out){uint64_t n=0;const char *p=s;if(!*p)return -1;for(;*p;p++){unsigned d=(unsigned)(*p-'0');if(d>9||n>(UINT64_MAX-d)/10)return -1;n=n*10+d;}*out=n;return 0;}
static void digest_hex(const unsigned char hash[32],char out[65]){unsigned i;static const char map[]="0123456789abcdef";for(i=0;i<32;i++){out[2*i]=map[hash[i]>>4];out[2*i+1]=map[hash[i]&15];}out[64]=0;}
static int hash_file(const char *name,char out[65],uint64_t *size){
 FILE *f=fopen(name,"rb");SHA256_CTX context;unsigned char hash[32];size_t n;int bad=0;
 if(!f)return -1;*size=0;SHA256_Init(&context);
 while((n=fread(buffer,1,sizeof(buffer),f))>0){if(active_cancel&&*active_cancel){bad=1;break;}*size+=n;SHA256_Update(&context,buffer,n);}
 if(ferror(f))bad=1;fclose(f);SHA256_Final(hash,&context);digest_hex(hash,out);return bad?-1:0;
}
int ws_media_verify(const char *path,const char *sha,uint64_t size,volatile int *cancel){
 char digest[65];uint64_t bytes=0;
 active_cancel=cancel;
 int ok=hash_file(path,digest,&bytes)==0&&bytes==size&&!strcmp(digest,sha);
 active_cancel=NULL;
 return ok;
}
static int matches(const char *path,const Entry *entry){char sha[65];uint64_t size;struct STAT st;if(STAT(path,&st)||st.st_size<0||(uint64_t)st.st_size!=entry->size)return 0;return hash_file(path,sha,&size)==0&&size==entry->size&&!strcmp(sha,entry->sha);}
static int parents(const char *file){char path[1024];size_t i,n=strlen(file);if(n>=sizeof(path))return -1;memcpy(path,file,n+1);for(i=1;i<n;i++)if(path[i]=='/'){struct STAT st;path[i]=0;if(STAT(path,&st)&&MKDIR(path)&&errno!=EEXIST)return -1;path[i]='/';}return 0;}
static int load_manifest(const char *path,Entry **out,unsigned *count,char id[65]){
 FILE *f=fopen(path,"rb");char line[512],*a,*b;uint64_t amount;Entry *entries=NULL;unsigned used=0,i;SHA256_CTX context;unsigned char hash[32];char actual[65];int result=-1;
 if(!f)return -1;if(!fgets(line,sizeof(line),f))goto done;trim(line);a=field(line);if(!a||strcmp(line,"NH_DATA_V1"))goto done;b=field(a);
 if(!b||!hex(a)||integer(b,&amount)||amount<1||amount>LIMIT)goto done;strcpy(id,a);entries=calloc((size_t)amount,sizeof(*entries));if(!entries)goto done;
 SHA256_Init(&context);
 while(fgets(line,sizeof(line),f)){
  if(used>=amount||!strchr(line,'\n'))goto hashed;
  SHA256_Update(&context,(unsigned char*)line,strlen(line));trim(line);a=field(line);if(!a)goto hashed;b=field(a);
  if(!b||!hex(line)||integer(a,&entries[used].size)||!path_ok(b))goto hashed;
  for(i=0;i<used;i++)if(!strcmp(entries[i].path,b))goto hashed;
  strcpy(entries[used].sha,line);strcpy(entries[used].path,b);used++;
 }
 if(ferror(f)||used!=amount)goto hashed;
 SHA256_Final(hash,&context);digest_hex(hash,actual);if(strcmp(actual,id))goto hashed;
 *out=entries;*count=used;entries=NULL;result=0;
hashed:
done:if(entries)free(entries);fclose(f);return result;
}
static unsigned load_cache(const char *path,Entry *entries){
 FILE *f=fopen(path,"rb");char line[512];unsigned n=0;if(!f)return 0;
 while(n<LIMIT&&fgets(line,sizeof(line),f)){char *a,*b,*c,*end;trim(line);a=field(line);if(!a)break;b=field(a);if(!b)break;c=field(b);if(!c||!hex(line)||integer(a,&entries[n].size)||!path_ok(c))break;
  errno=0;entries[n].mtime=strtoll(b,&end,10);if(errno||*end)break;strcpy(entries[n].sha,line);strcpy(entries[n].path,c);n++;
 }fclose(f);return n;
}
static int cached(const char *file,const Entry *entry,Entry *cache,unsigned count){
 unsigned i;struct STAT st;if(STAT(file,&st)||st.st_size<0||(uint64_t)st.st_size!=entry->size)return 0;
 for(i=0;i<count;i++)if(!strcmp(entry->path,cache[i].path)&&!strcmp(entry->sha,cache[i].sha)&&entry->size==cache[i].size&&(long long)st.st_mtime==cache[i].mtime)return 1;
 return 0;
}
static int copy_verified(const char *source,const char *target,const Entry *entry){
 FILE *in=NULL,*out=NULL;SHA256_CTX context;unsigned char hash[32];char sha[65];size_t n;uint64_t total=0;int bad=0;
 if(parents(target))return -1;
 /* The Store's disposable extraction directory and destination share ux0:.
    Verify then rename, avoiding a second 1.4 GB copy on the memory card. */
 if(move_staged_files)return matches(source,entry)&&rename(source,target)==0?0:-1;
 in=fopen(source,"rb");if(!in)return -1;out=fopen(target,"wb");if(!out){fclose(in);return -1;}
 SHA256_Init(&context);
 while((n=fread(buffer,1,sizeof(buffer),in))>0){if((active_cancel&&*active_cancel)||total>entry->size||n>entry->size-total||fwrite(buffer,1,n,out)!=n){bad=1;break;}total+=n;SHA256_Update(&context,buffer,n);}
 if(ferror(in)||fflush(out))bad=1;if(fclose(out))bad=1;fclose(in);SHA256_Final(hash,&context);digest_hex(hash,sha);
 if(total!=entry->size||strcmp(sha,entry->sha))bad=1;if(bad){remove(target);return -1;}return 0;
}
int ws_media_install(const char *package,const char *root,uint64_t free_bytes,WsMediaProgress progress,volatile int *cancel,int move_files,char error[512]){
 char path[1024],source[1024],stage_root[1024],backup_root[1024],target[1024],staged[1024],backup[1024],id[65],name[512];
 Entry *entries=NULL,*cache=NULL;unsigned count=0,cache_count=0,i;uint64_t needed=0;int result=-1;FILE *f=NULL;
 active_cancel=cancel;move_staged_files=move_files;error[0]=0;if(join(path,package,"data-manifest.tsv")||load_manifest(path,&entries,&count,id)){message(error,"Invalid game-data manifest. Reinstall the data package.",NULL);return -1;}
 cache=calloc(LIMIT,sizeof(*cache));if(!cache){message(error,"Not enough memory to prepare game data.",NULL);goto done;}
 if(join(path,root,".installed.tsv"))goto done;cache_count=load_cache(path,cache);
 snprintf(name,sizeof(name),".pending/%s",id);if(join(stage_root,root,name))goto done;
 snprintf(name,sizeof(name),".previous/%s",id);if(join(backup_root,root,name))goto done;
 for(i=0;i<count;i++){
  if(cancel&&*cancel){message(error,"Canceled.",NULL);goto done;}
  Entry *e=entries+i;if(progress)progress("Checking game data",i,count);
  if(join(target,root,e->path)||join(staged,stage_root,e->path))goto done;
  if(cached(target,e,cache,cache_count)||matches(target,e))continue;
  e->changed=1;if(matches(staged,e))continue;
  snprintf(name,sizeof(name),"updates/%s",e->path);if(join(source,package,name))goto done;
  {struct STAT st;if(STAT(source,&st)){if(join(source,package,e->path)||STAT(source,&st)){message(error,"Game data is missing or outdated.\nExtract NotHuman_Data.zip into ux0:data.",e->path);goto done;}}if(st.st_size<0||(uint64_t)st.st_size!=e->size){message(error,"Update file has the wrong size. Reinstall the VPK.",e->path);goto done;}}
  if(UINT64_MAX-needed<e->size)goto done;needed+=e->size;
 }
 if(move_files)needed=0;
 if(needed>free_bytes||free_bytes-needed<1048576){message(error,"Not enough free space on ux0: for this update.",NULL);goto done;}
 /* Prepare every new file before replacing any existing data. */
 for(i=0;i<count;i++)if(entries[i].changed){Entry *e=entries+i;if(progress)progress("Preparing update",i,count);
  if(cancel&&*cancel){message(error,"Canceled.",NULL);goto done;}
  if(join(staged,stage_root,e->path)||join(target,root,e->path))goto done;if(matches(staged,e))continue;
  snprintf(name,sizeof(name),"updates/%s",e->path);if(join(source,package,name))goto done;
  {struct STAT st;if(STAT(source,&st)&&join(source,package,e->path))goto done;}
  if(copy_verified(source,staged,e)){message(error,"Could not prepare update. Existing data was preserved.",e->path);goto done;}
 }
 active_cancel=NULL; /* Complete the short rename/commit phase once all files are verified. */
 for(i=0;i<count;i++)if(entries[i].changed){Entry *e=entries+i;struct STAT st;if(progress)progress("Applying update",i,count);
  if(join(target,root,e->path)||join(staged,stage_root,e->path)||join(backup,backup_root,e->path)||parents(target)||parents(backup))goto done;
  if(!STAT(target,&st)){remove(backup);if(rename(target,backup)){message(error,"Could not back up an updated file.",e->path);goto done;}}
  if(rename(staged,target)){rename(backup,target);message(error,"Could not apply update. Retry to recover.",e->path);goto done;}
 }
 if(join(path,root,".installed.new")||parents(path))goto done;f=fopen(path,"wb");if(!f){message(error,"Could not save the game-data index.",NULL);goto done;}
 for(i=0;i<count;i++){struct STAT st;Entry *e=entries+i;if(join(target,root,e->path)||STAT(target,&st)||fprintf(f,"%s\t%llu\t%lld\t%s\n",e->sha,(unsigned long long)e->size,(long long)st.st_mtime,e->path)<0){message(error,"Could not verify the installed data index.",e->path);goto done;}}
 if(fflush(f)){message(error,"Could not flush the game-data index.",NULL);goto done;}if(fclose(f)){f=NULL;goto done;}f=NULL;
 if(join(target,root,".installed.tsv")||join(backup,root,".installed.old"))goto done;
 remove(backup);{struct STAT st;if(!STAT(target,&st)&&rename(target,backup))goto done;}
 if(rename(path,target)){rename(backup,target);message(error,"Could not commit the game-data index.",NULL);goto done;}remove(backup);
 for(i=0;i<count;i++)if(entries[i].changed){if(!join(backup,backup_root,entries[i].path))remove(backup);}
 if(progress)progress("Game data ready",count,count);result=0;
done:active_cancel=NULL;if(f)fclose(f);free(entries);free(cache);if(result<0&&!error[0])message(error,"Could not prepare game data. Retry or reinstall the data package.",NULL);return result;
}

/* The baseline marker belongs to the data archive, never to a VPK version.
 * Check presence without comparing baseline sizes: later VPK deltas can replace
 * a file with a different size. Unity validates the current content separately. */
int ws_media_ready(const char *root,const char *archive_sha){
 char path[1024],mark[66],id[65];Entry *entries=NULL;unsigned count=0,i;int ok=0;FILE*f;
 if(!hex(archive_sha)||join(path,root,".wolffs-store-base"))return 0;
 f=fopen(path,"rb");if(!f)return 0;size_t n=fread(mark,1,sizeof(mark),f);fclose(f);
 if(n!=64||memcmp(mark,archive_sha,64)||join(path,root,".wolffs-store-files.tsv"))return 0;
 if(load_manifest(path,&entries,&count,id))return 0;
 for(i=0;i<count;i++){struct STAT st;if(join(path,root,entries[i].path)||STAT(path,&st)||!S_ISREG(st.st_mode))goto done;}
 ok=1;
done:free(entries);return ok;
}

int ws_media_record_base(const char *package,const char *root,const char *archive_sha){
 char source[1024],dest[1024],temp[1024],marker[1024];FILE*in=NULL,*out=NULL;int result=-1;size_t n;
 if(!hex(archive_sha)||join(source,package,"data-manifest.tsv")||join(dest,root,".wolffs-store-files.tsv")||join(temp,root,".wolffs-store-files.new")||join(marker,root,".wolffs-store-base"))return -1;
 remove(marker);in=fopen(source,"rb");if(!in)return -1;out=fopen(temp,"wb");if(!out)goto done;
 while((n=fread(buffer,1,sizeof(buffer),in))>0)if(fwrite(buffer,1,n,out)!=n)goto done;
 if(ferror(in)||fflush(out))goto done;if(fclose(out)){out=NULL;goto done;}out=NULL;
 remove(dest);if(rename(temp,dest))goto done;
 out=fopen(marker,"wb");if(!out)goto done;
 if(fwrite(archive_sha,1,64,out)!=64||fflush(out))goto done;
 if(fclose(out)){out=NULL;goto done;}out=NULL;result=0;
done:if(in)fclose(in);if(out)fclose(out);if(result<0){remove(marker);remove(temp);}return result;
}
