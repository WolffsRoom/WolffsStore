#define WS_BETA_TEST 1
#define WS_BG_OWNER "WFFS00042"
#include "jobs.h"
#include "beta.h"
#include "vendor/liveareaplus/beta_transfer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Job jobs[MAX_JOBS];static int created,allowed=1,images=0;
Post g_posts[MAX_POSTS];int g_nposts=1;static BetaProject project;
static void lock(void){}static void unlock(void){}
static Job*slot(void){Job*j=&jobs[created++];memset(j,0,sizeof(*j));j->id=created;j->used=1;return j;}
static void set_state(Job*j,int state){j->state=state;}
int beta_project(const char*s,BetaProject*p){if(!allowed||strcmp(s,project.slug))return 0;*p=project;return 1;}
int fs_exists(const char*p){return (images==1&&strstr(p,"cache/"))||(images==2&&strstr(p,"data/download-icons/"))||(images==3&&strstr(p,"ux0:app/"));}
void store_cache_path(const char*rel,char*out,int cap){snprintf(out,cap,"ux0:data/WolffsStore/cache/%s",rel);}
