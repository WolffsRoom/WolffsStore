#include "bg_messages.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
 int codes[]={ (int)0x80024302,(int)0x8002d000,WS_LOAD_RESTART,WS_LOAD_UNCERTAIN,-10004,(int)0x80010011,(int)0x8001001c,(int)0x8001004a,-401,-403,-404,-5};
 for(unsigned i=0;i<sizeof(codes)/sizeof(codes[0]);i++){
  const char *pt=ws_bg_error_text(codes[i],1,0),*en=ws_bg_error_text(codes[i],0,0);
  assert(pt&&en&&strcmp(pt,en));
 }
 assert(strstr(ws_bg_error_text((int)0x80024302,0,0),"memory"));
 assert(strstr(ws_bg_error_text((int)0x8002d000,0,0),"startup"));
 assert(strstr(ws_bg_error_text(-10004,0,0),"Another"));
 assert(ws_bg_error_text(12345,0,0)==NULL);
 puts("PASS: PT-BR/EN LiveArea errors, distinct startup, conflict and physical memory");
}
