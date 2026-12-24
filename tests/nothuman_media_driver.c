#include "media_install.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char**argv){
 if(argc<2)return 2;
 if(!strcmp(argv[1],"ready")&&argc==4)return ws_media_ready(argv[2],argv[3])?0:1;
 if(!strcmp(argv[1],"record")&&argc==5)return ws_media_record_base(argv[2],argv[3],argv[4])?1:0;
 if(strcmp(argv[1],"install")||argc!=7)return 2;
 volatile int cancel=atoi(argv[6]);char error[512];
 int result=ws_media_install(argv[2],argv[3],strtoull(argv[4],NULL,10),NULL,&cancel,atoi(argv[5]),error);
 printf("%d %s\n",result,error);return result?1:0;
}
