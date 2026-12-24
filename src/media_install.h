#ifndef WS_MEDIA_INSTALL_H
#define WS_MEDIA_INSTALL_H
#include <stdint.h>
typedef void (*WsMediaProgress)(const char *,unsigned,unsigned);
int ws_media_install(const char *package,const char *root,uint64_t free_bytes,WsMediaProgress progress,volatile int *cancel,int move_files,char error[512]);
int ws_media_ready(const char *root,const char *archive_sha);
int ws_media_record_base(const char *package,const char *root,const char *archive_sha);
#endif
