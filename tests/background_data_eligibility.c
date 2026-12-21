#include "background_data.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 Download d={0};d.type=DL_DATA;d.url="https://example.org/data.zip";d.file="data.ZIP";
#if WS_BACKGROUND_DATA
 assert(ws_bg_supported(&d));assert(!strcmp(ws_bg_url(&d),d.url));
 d.type=DL_VPK;assert(!ws_bg_supported(&d));d.file="game.vpk";assert(ws_bg_supported(&d));d.file="data.ZIP";d.type=DL_TRANS;assert(!ws_bg_supported(&d));d.type=DL_DATA;
 d.password="password";assert(!ws_bg_supported(&d));d.password=NULL;
 d.re4_mode=1;assert(!ws_bg_supported(&d));d.re4_mode=0;
 d.file="data.rar";assert(!ws_bg_supported(&d));d.file="data.7z";assert(!ws_bg_supported(&d));d.file="data.zip";
 d.url="https://mega.nz/file/example";assert(!ws_bg_supported(&d));
 d.url="https://www.mediafire.com/file/abc/data.zip/file";assert(!ws_bg_supported(&d));
 d.url="http://example.org/data.zip";assert(!ws_bg_supported(&d));
 d.mirrors[0]="https://cdn.example.org/data.zip";d.nmirrors=1;
 assert(ws_bg_supported(&d)&&!strcmp(ws_bg_url(&d),d.mirrors[0]));
 /* A direct catalog ZIP remains eligible even when the optional display
    filename is absent; this is the shape used by generic data posts. */
 d.url="https://github.com/WolffsRoom/PizzaTowerSage2019Mod2024Vita/releases/download/v1.0.1/pt19plus.zip?download=1";
 d.file="";d.nmirrors=0;
 assert(ws_bg_supported(&d)&&!strcmp(ws_bg_url(&d),d.url));
 d.url="https://drive.google.com/file/d/1CBof60EExpF4IrZMhyix6CvRicqSONRA/view?usp=sharing";
 assert(ws_bg_supported(&d)&&!strcmp(ws_bg_url(&d),d.url));
 d.type=DL_VPK;assert(ws_bg_supported(&d));d.file="game.vpk";assert(ws_bg_supported(&d));
 puts("PASS: optional data ZIPs from GitHub, R2 and public Drive; VPK downloads optional; existing installer unchanged");
#else
 assert(!ws_bg_supported(&d)&&!ws_bg_url(&d));puts("PASS: default Store build has no new download option");
#endif
 return 0;
}
