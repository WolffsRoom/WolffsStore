#ifndef WS_BACKGROUND_DATA_H
#define WS_BACKGROUND_DATA_H
#include "catalog.h"
#include "vendor/liveareaplus/data_job.h"
void ws_bg_set_language(int lang);
const char *ws_bg_text(const char *pt,const char *en);
void ws_bg_format_error(char *out,size_t cap,int code,int fileonly);
int ws_bg_supported(const Download *d);
const char *ws_bg_url(const Download *d);
int ws_bg_submit_icon(LpDataJob*job,const char*title,const char*titleid,const char*icon);
int ws_bg_submit(LpDataJob *job,const char *title,const char *titleid);
int ws_bg_resume(void);
int ws_bg_status(uint32_t token,LpDataJob *job);
int ws_bg_pause(uint32_t token,int pause);
int ws_bg_pause_pending(uint32_t token);
void ws_bg_cancel(uint32_t token);
void ws_bg_forget(uint32_t token);
void ws_bg_restore(void (*accept)(const LpDataJob*));
const char *ws_bg_error(void);
#endif
