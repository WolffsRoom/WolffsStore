#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "catalog.h"
static char arena[65536];static size_t used;
char *dup_latin1(const char *s){size_t n=strlen(s)+1;assert(used+n<=sizeof(arena));char*p=arena+used;memcpy(p,s,n);used+=n;return p;}
void utf8_to_latin1(const char *s,char *out,int size){snprintf(out,size,"%s",s);}
void poll_set_api(const char *s){(void)s;}
static Post posts[2];
int main(void){
 const char*current="{\"posts\":[{\"slug\":\"sample\",\"capturas\":[\"store/a.png\",\"store/b.png\"],\"capturas_hd\":[\"store/a-full.png\",\"store/../outside.png\",\"store/extra.png\"]}]}";
 assert(store_parse(current,posts,2,NULL)==1);assert(posts[0].shots==2);
 assert(!strcmp(posts[0].shot_full_url[0],"store/a-full.png"));assert(!posts[0].shot_full_url[1]);
 const char*legacy="{\"posts\":[{\"slug\":\"old\",\"capturas\":[\"store/a.png\"]}]}";
 assert(store_parse(legacy,posts,2,NULL)==1);assert(posts[0].shots==1&&!posts[0].shot_full_url[0]);
 const char*external="{\"posts\":[{\"slug\":\"bad\",\"capturas\":[\"store/a.png\"],\"capturas_hd\":[\"https://example.com/image.png\"]}]}";
 assert(store_parse(external,posts,2,NULL)==1);assert(!posts[0].shot_full_url[0]);
 puts("PASS: aligned HD images, legacy fallback, extra/unsafe/external URLs ignored");return 0;
}
