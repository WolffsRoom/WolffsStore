#define WS_BETA_TEST 1
#include "jobs.h"
#include <assert.h>
#include <string.h>
static int data_choice_post,data_choice_dl,data_choice_row,data_choice_beta;
static int enqueued,selected,opened,background_downloads,mode,blocked;
static int lang=LANG_EN;
Post g_posts[MAX_POSTS];
#define V_DLS 1
static int ws_vdb_request(void){return blocked;}
static void sfx(const char*x){(void)x;}
static void toast(const char*x){(void)x;}
static void go(int view,int arg){assert(view==V_DLS);(void)arg;opened++;}
int jobs_add_nothuman_mode(int kind,int bg){mode=bg;enqueued++;selected=kind;return 1;}
int jobs_add_beta_mode(const char*s,int d,int b){(void)s;(void)d;(void)b;assert(0);return -1;}
int jobs_add_background(const Post*p,int d,const char*t){(void)p;(void)d;(void)t;assert(0);return -1;}
int jobs_add(const Post*p,int d,const char*t,int c){(void)p;(void)d;(void)t;(void)c;assert(0);return -1;}

#include <stdio.h>
