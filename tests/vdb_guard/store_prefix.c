#include <assert.h>
#include <stdio.h>
#include "liveareaplus/vdb_guard.h"
#define WS_UNIFIED_SERVICE 1
#define WS_BETA_TEST 1
static int betafg,betabg;
static int jobs_add_beta_mode(const char*s,int a,int bg){(void)s;(void)a;if(bg)++betabg;else ++betafg;return 0;}
static int vdb_modal,vdb_row,vdb_touch=-1,vdb_error,vdb_disable_failed,background_downloads=0;
static unsigned vdb_generation,vdb_touch_generation;
static double vdb_opened,now_s=1;
static int result=0,disabled_result=LP_VDB_RESTART,check_count,disable_count,saves,reboots,jobs,bgjobs;
int lp_vdb_check_vita(LpVdbReport*p){(void)p;++check_count;return result;}
int lp_vdb_disable_vita(LpVdbReport*p){(void)p;++disable_count;return disabled_result;}
static int scePowerRequestColdReset(void){++reboots;return 0;}
static void settings_save(void){++saves;}
static void sfx(const char*p){(void)p;}
struct Download{const char*name;};
struct Text{const char*title;};
typedef struct {char slug[48];struct Text t[2];struct Download dls[1];} Post;
static Post g_posts[1]={{.t={{.title="Test"},{.title="Test"}},.dls={{.name="data"}}}};
static int data_choice_beta;
static int data_choice_post,data_choice_dl,data_choice_row,lang=0;
static int jobs_add_background(Post*p,int i,const char*t){(void)p;(void)i;(void)t;++bgjobs;return 0;}
static int jobs_add(Post*p,int i,const char*t,int flag){(void)p;(void)i;(void)t;(void)flag;++jobs;return 0;}
#define V_DLS 1
static void go(int x,int y){(void)x;(void)y;}
static int jobs_add_nothuman_mode(int d,int bg){(void)d;(void)bg;return 0;}
static void toast(const char *s){(void)s;}
