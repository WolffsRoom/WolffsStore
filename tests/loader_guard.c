#include "loader_guard.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 WsLoadClaim old={WS_LOAD_CLAIM_MAGIC,10,100000000},cur=old;
 assert(ws_same_load_boot(old,cur));
 cur.boot_tick+=1000000;assert(ws_same_load_boot(old,cur));
 cur.boot_tick+=30000000;assert(!ws_same_load_boot(old,cur));
 cur=old;cur.shell++;assert(!ws_same_load_boot(old,cur));
 cur=old;cur.magic=0;assert(!ws_same_load_boot(old,cur));
 puts("PASS: duplicate load claim blocked within same boot; different boot accepted");
}
