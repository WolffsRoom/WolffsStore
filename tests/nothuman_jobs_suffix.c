static Job job(int data){
 Job j={0};j.used=1;strcpy(j.slug,"no-im-not-a-human");strcpy(j.version,project.version);
 BetaAsset*a=&project.assets[data?1:0];
 snprintf(j.url,sizeof(j.url),BETA_API "/v1/download/%s/%s",j.slug,a->id);
 strcpy(j.background_sha256,a->sha256);j.size_hint=a->size;return j;
}
static void reset(void){download_dir_exists=0;last_transfer_kind=-1;standalone_vpk=public_transfers=private_transfers=beta_lookups=manifest_fail=0;downloads_data=downloads_vpk=installs=extracts=records=0;fail_download=fail_extract=fail_media=cancel_download=fail_record=0;access_ok=1;space=4000000000LL;unpacked=1423000000LL;}
int main(void){
 strcpy(project.slug,"no-im-not-a-human");strcpy(project.version,"0.20-external-data");project.count=2;
 strcpy(project.assets[0].id,"vpk");strcpy(project.assets[0].type,"vpk");strcpy(project.assets[0].name,"small.vpk");memset(project.assets[0].sha256,'a',64);project.assets[0].size=35062110;
 strcpy(project.assets[1].id,"base");strcpy(project.assets[1].type,"data");strcpy(project.assets[1].name,"NotHuman_Data.zip");memset(project.assets[1].sha256,'b',64);project.assets[1].size=557960396;
 reset();Job j=job(0);run_nothuman_beta(&j);assert(j.state==J_DONE&&downloads_data==1&&downloads_vpk==1&&installs==1&&extracts==1&&records==1);
 reset();j=job(0);run_nothuman_beta(&j);assert(j.state==J_DONE&&!downloads_data&&downloads_vpk==1&&installs==1&&!extracts);
 reset();strcpy(project.version,"0.21");project.assets[0].sha256[0]='c';j=job(0);run_nothuman_beta(&j);assert(j.state==J_DONE&&!downloads_data&&installs==1);
 reset();ready=0;fail_download=1;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&!installs&&!extracts&&!downloads_vpk&&!ready);
 reset();cancel_download=1;j=job(0);run_nothuman_beta(&j);assert(j.state==J_CANCELED&&!installs&&!downloads_vpk);
 reset();fail_extract=1;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&!installs&&!ready);
 reset();fail_media=1;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&!installs&&!ready);
 reset();fail_record=1;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&!installs&&!ready);
 reset();space=100;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&!downloads_data&&!installs);
 reset();unpacked=5000000000LL;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&downloads_data==1&&!extracts&&!installs);
 reset();access_ok=0;j=job(0);run_nothuman_beta(&j);assert(j.state==J_ERROR&&!downloads_data&&!installs);
 reset();j=job(0);j.background_sha256[0]='d';run_nothuman_beta(&j);assert(j.state==J_ERROR&&!downloads_data&&!installs);
 reset();j=job(1);run_nothuman_beta(&j);assert(j.state==J_DONE&&downloads_data==1&&!downloads_vpk&&!installs&&ready);
 puts("PASS 13 real install-flow cases: first install, data reuse, VPK update, download/extract/manifest/index failures, cancellation, space, revoked access, stale queue and data-only install");
 reset();ready=0;access_ok=0;standalone_vpk=1;j=job(0);j.kind=JK_NH_PUBLIC;j.dl=0;run_nothuman_install(&j,1);assert(j.state==J_DONE&&!downloads_data&&downloads_vpk==1&&public_transfers==1&&!private_transfers&&!beta_lookups&&installs==1&&!extracts&&!records);
 reset();ready=0;access_ok=0;j=job(1);j.dl=1;run_nothuman_install(&j,1);assert(j.state==J_DONE&&downloads_data==1&&!downloads_vpk&&!installs&&!beta_lookups);
 reset();ready=0;access_ok=0;j=job(0);j.dl=2;run_nothuman_install(&j,1);assert(j.state==J_DONE&&downloads_data==1&&downloads_vpk==1&&public_transfers==2&&!beta_lookups&&installs==1);
 reset();access_ok=0;j=job(0);j.dl=2;run_nothuman_install(&j,1);assert(j.state==J_DONE&&!downloads_data&&downloads_vpk==1&&installs==1);
 reset();manifest_fail=-NH_MANIFEST_CLOCK;j=job(0);j.dl=0;run_nothuman_install(&j,1);
 assert(j.state==J_ERROR&&strstr(j.msg,"Date & Time")&&!public_transfers&&!private_transfers&&!installs);
 reset();manifest_fail=1;j=job(0);j.dl=0;run_nothuman_install(&j,1);assert(j.state==J_ERROR&&!public_transfers&&!private_transfers&&!installs);
 reset();ready=0;j=job(0);j.background=1;j.dl=2;run_nothuman_install(&j,1);
 assert(sent_vpk==1&&sent_zip==1&&j.dl==2&&jobs[0].dl==1&&!downloads_data&&!downloads_vpk);
 assert(strstr(j.url,"downloads.wolffsroom.store")&&!lp_beta_url(j.url));
 reset();j=job(0);j.background=1;run_nothuman_beta(&j);
 assert(sent_vpk==2&&sent_zip==1&&lp_beta_url(j.url)&&j.dl==2);
 reset();ready=1;j=job(0);j.background=1;run_nothuman_beta(&j);
 assert(sent_vpk==3&&sent_zip==1);
 reset();ready=0;j=job(1);j.background=1;run_nothuman_beta(&j);
 assert(sent_vpk==3&&sent_zip==2&&j.dl==1&&lp_beta_url(j.url));
 reset();ready=0;j=job(0);j.background=1;j.dl=0;run_nothuman_install(&j,1);
 assert(sent_vpk==4&&sent_zip==2&&j.dl==0);
 reset();access_ok=0;j=job(0);j.background=1;run_nothuman_beta(&j);
 assert(j.state==J_ERROR&&sent_vpk==4&&sent_zip==2);
 puts("PASS background dispatch: both files, VPK only, ZIP only, installed base, active dependency, revoked access");
 puts("PASS independent public buttons: VPK never downloads data even on a fresh install; data never downloads VPK; combined install prepares both; combined update reuses data");
}
