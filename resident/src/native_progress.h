#pragma once
#include <stdint.h>
int fm_native_progress_busy();
int fm_native_progress_cancelled();
void fm_native_progress_language(int pt);
const char*fm_native_progress_text(const char*pt,const char*en);
int fm_native_progress_begin(uint32_t,const char*,const char*,const char*);
int fm_native_progress_icon_hook();
int fm_native_progress_icon_applied();
int fm_native_progress_update(float,const char*);
int fm_native_progress_finish(int);
