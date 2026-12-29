"""Exercise the Vita UI's actual cache ownership, installer state and beta detection on the host."""
from pathlib import Path
import subprocess

root=Path(__file__).resolve().parents[1]
src=(root/'src/main.c').read_text(encoding='utf8')
jobs=(root/'src/jobs.c').read_text(encoding='utf8')
def section(s,begin,end):
    a=s.index(begin)
    return s[a:s.index(end,a)]
code=r'''
#include "jobs.h"
#include "registry.h"
#include "vpk_version.h"
#include "vendor/liveareaplus/beta_transfer.h"
#include <assert.h>
#include <stdlib.h>
typedef struct {unsigned bytes;} vita2d_texture;
static int freed,reads,requests,exists=1,bad,removed,fences;
static double now_s;
static int feat=0,view_post=0;
Post g_posts[MAX_POSTS];int g_nposts=MAX_POSTS;
static void vita2d_wait_rendering_done(void){fences++;}
static void vita2d_free_texture(vita2d_texture*t){assert(fences>freed);freed++;free(t);}
static unsigned vita2d_texture_get_stride(vita2d_texture*t){return t->bytes;}
static unsigned vita2d_texture_get_height(vita2d_texture*t){return 1;}
static vita2d_texture *load_cached_image(const char *p,int pixel){
 reads++;if(bad)return NULL;
 vita2d_texture *t=malloc(sizeof(*t));t->bytes=1024*1024;return t;
}
static vita2d_texture *load_image(const char *a,const char *b,const char *c,int d){return NULL;}
static vita2d_texture *vita2d_load_PNG_file(const char *p){return NULL;}
void store_cache_path(const char *rel,char *out,int cap){snprintf(out,cap,"%s",rel);}
int fs_exists(const char *s){return exists;}
int sceIoRemove(const char *s){removed++;exists=0;return 0;}
void sync_request_image(const char *rel){requests++;}
static RegEntry reg;
static int present,wrong;
RegEntry *reg_find(const char *slug,int dl){return reg.dl==dl&&reg.path[0]?&reg:NULL;}
int version_cmp(const char *a,const char *b){return strcmp(a,b);}
int sfo_get(const char *p,const char *k,char *o,int cap){
 if(!present||strcmp(p,"ux0:app/NHVT00001/sce_sys/param.sfo"))return -1;
 snprintf(o,cap,"%s",!strcmp(k,"TITLE_ID")?(wrong?"FAKE00001":"NHVT00001"):"00.33");return 0;
}
'''
code+=section(src,'static vita2d_texture *cover_tex','/* Linha do tempo')
code+=section(src,'static void free_covers(void)','static void prepare_visible_images(void)')
code+=section(src,'typedef struct {\n    int installed, update;', 'static int beta_installed(')
code+=section(src,'static int beta_installed(', '\n}')+'\n}\n'
code+=section(jobs,'int jobs_install_ready(', 'int jobs_install_downloaded(')
code+=r'''
int main(void){
 Job j={0};j.background=1;j.bg_fileonly=LP_DATA_BETA_ZIP;j.state=J_DONE;
 assert(!jobs_install_ready(&j));strcpy(j.slug,"no-im-not-a-human");assert(jobs_install_ready(&j));
 j.bg_fileonly=LP_DATA_VPK_FILE;assert(jobs_install_ready(&j));j.bg_installed=1;assert(!jobs_install_ready(&j));
 DlStatus st;Post *p=g_posts;strcpy(p->slug,j.slug);
 assert(!beta_installed(p,&st));present=1;assert(beta_installed(p,&st)&&!strcmp(st.tid,"NHVT00001"));
 wrong=1;assert(!beta_installed(p,&st));wrong=0;
 reg.dl=BETA_REG_VPK;reg.kind=DL_VPK;strcpy(reg.path,"ux0:app/NHVT00001");strcpy(reg.version,"01.00");
 assert(beta_installed(p,&st)&&!strcmp(st.inst_ver,"01.00"));present=0;assert(!beta_installed(p,&st));
 p->cover_url="store/a.webp";p->cover=1;load_covers();assert(reads==1&&cover_tex[0]);
 vita2d_texture *first=cover_tex[0];free_covers();g_posts[1]=*p;
 int budget=0;prepare_image(1,1,&budget);assert(cover_tex[1]==first&&reads==1);
 budget=100;for(int i=2;i<22;i++){g_posts[i]=*p;snprintf(g_posts[i].slug,48,"game%d",i);prepare_image(1,i,&budget);}
 assert(art_bytes<=ART_BYTES&&freed==5&&!cover_tex[1]);
 bad=1;prepare_image(1,0,&budget);assert(!cover_tex[0]&&!removed);
 now_s=2;prepare_image(1,0,&budget);assert(!cover_tex[0]&&removed==1&&requests==1);
 bad=0;exists=1;now_s=4;prepare_image(1,0,&budget);assert(cover_tex[0]);
 while(art_bytes)art_release(art_oldest());
 LpDataJob req={0};req.magic=LP_DATA_MAGIC;req.version=1;req.token=123;req.reserved=LP_DATA_BETA_ZIP;
 strcpy(req.slug,"beta");strcpy(req.owner,"WFFS00042");strcpy(req.title,"Data");
 strcpy(req.filename,"data.zip");strcpy(req.url,LP_BETA_PREFIX "beta/file");memset(req.sha256,'a',64);req.total=100;
 assert(lp_data_job_valid(&req));strcpy(req.filename,"../data.zip");assert(!lp_data_job_valid(&req));
 strcpy(req.filename,"data.zip");req.total=0;assert(!lp_data_job_valid(&req));
 req.total=100;req.sha256[0]=0;assert(!lp_data_job_valid(&req));
 puts("PASS actual beta detection, stale SFO, ZIP validation, rebind after reorder, bounded cache, recovery and eviction");
}
'''
out=root/'build-host'
out.mkdir(exist_ok=True)
(out/'beta-ui.c').write_text(code)
subprocess.run(['gcc','-O1','-fsanitize=address,undefined','-Isrc','-Isrc/vendor/liveareaplus/service-client/include','build-host/beta-ui.c','src/vendor/liveareaplus/data_job.c','-o','build-host/beta-ui'],check=True,cwd=root)
subprocess.run(['build-host/beta-ui'],check=True,cwd=root)
