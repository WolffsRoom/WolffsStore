#include "background_check.h"
#include "liveareaplus/data_job.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 Post p;ws_background_check(&p,"Background download test","WFFS00042");
 LpDataJob j={0};j.magic=LP_DATA_MAGIC;j.version=1;j.token=1;j.state=LP_DATA_QUEUED;
 strcpy(j.owner,p.notification_titleid);strcpy(j.slug,p.slug);strcpy(j.title,p.dls[0].name);
 strcpy(j.url,p.dls[0].url);strcpy(j.filename,p.dls[0].file);strcpy(j.root,p.dls[0].data_root);strcpy(j.sha256,p.dls[0].data_sha256);
 assert(!p.dls[0].version[0]&&j.root[0]&&lp_data_job_valid(&j)&&!lp_data_is_diagnostic(&j));
 strcpy(j.owner,"WFFS90042");assert(lp_data_job_valid(&j));
 strcpy(j.owner,"WFFS00042");strcpy(j.root,LP_DIAG_ROOT);strcpy(j.slug,LP_DIAG_SLUG);strcpy(j.url,LP_DIAG_URL);strcpy(j.filename,LP_DIAG_FILE);strcpy(j.sha256,LP_DIAG_HASH);j.total=LP_DIAG_SIZE;
 assert(!lp_data_job_valid(&j));
 puts("PASS main Store and isolated Store public test accepted, old beta-only diagnostic still rejected for main");
}
