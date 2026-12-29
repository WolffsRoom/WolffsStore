#include "nothuman_public.h"
#include "net.h"
#include <assert.h>
static int simulated=404;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int net_json_verified(const char*u,const char*p,char*r,int n){(void)u;(void)p;(void)r;(void)n;return simulated;}
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"clock")){
  BetaProject p; char urls[2][512];
  simulated=NET_CERT_TIME;assert(nh_public_project(&p,urls)==NH_MANIFEST_CLOCK);
  simulated=503;assert(nh_public_project(&p,urls)==NH_MANIFEST_OFFLINE);
  simulated=NET_ERR;assert(nh_public_project(&p,urls)==NH_MANIFEST_OFFLINE);
  puts("PASS certificate time and connection errors remain distinct");return 0;
 }
 if(argc==4&&!strcmp(argv[1],"link")){int kind=nh_public_link_type(argv[2],argv[3]);printf("%d\n",kind);return 0;}
 if(argc!=2)return 2;
 FILE*f=fopen(argv[1],"rb");if(!f)return 2;char text[16384];size_t n=fread(text,1,sizeof(text)-1,f);fclose(f);text[n]=0;
 BetaProject p;char urls[2][512];int result=nh_public_parse(text,&p,urls);
 if(!result)printf("%s %s %s\n",p.version,p.assets[0].name,p.assets[1].name);
 return result?1:0;
}
