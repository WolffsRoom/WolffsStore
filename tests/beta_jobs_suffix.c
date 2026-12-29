int main(void){
 strcpy(project.slug,"test");strcpy(project.version,"R2");project.count=1;strcpy(project.assets[0].type,"vpk");strcpy(project.assets[0].id,"build");strcpy(project.assets[0].name,"Beta game");memset(project.assets[0].sha256,'a',64);project.assets[0].size=100;
 strcpy(g_posts[0].slug,"test");g_posts[0].download_icon_url="store/test/icon.png";strcpy(g_posts[0].notification_titleid,"GAME00001");
 allowed=0;assert(jobs_add_beta_mode("test",0,1)<0&&!created);allowed=1;
 strcpy(project.assets[0].type,"zip");assert(jobs_add_beta_mode("test",0,1)<0&&!created);strcpy(project.assets[0].type,"vpk");
 assert(jobs_add_beta_mode("test",11,1)<0&&!created);
 for(int image=0;image<=3;image++){
  images=image;int id=jobs_add_beta_mode("test",0,1);assert(id>0);Job*j=&jobs[id-1];assert(j->background&&j->kind==JK_BETA_FILE&&j->dl==0&&j->size_hint==100&&j->background_sha256[0]=='a'&&!strcmp(j->slug,"test")&&!strcmp(j->notification_titleid,"WFFS00042"));
  const char*needle=image==1?"cache/":image==2?"data/download-icons/":image==3?"ux0:app/":"app0:sce_sys/icon0.png";assert(strstr(j->notification_icon,needle));
  int count=created;assert(jobs_add_beta_mode("test",0,1)==id&&created==count);j->kind=JK_VPK;assert(jobs_add_beta_mode("test",0,1)==id&&created==count);j->state=J_DONE;
 }
 int id=jobs_add_beta("test",0);assert(id>0&&!jobs[id-1].background&&jobs[id-1].dl==0&&!jobs[id-1].notification_icon[0]);
 strcpy(project.slug,"no-im-not-a-human");
 id=jobs_add_beta_mode(project.slug,0,1);assert(id>0&&jobs[id-1].background&&jobs[id-1].kind==JK_BETA_FILE);
 strcpy(project.assets[0].type,"data");strcpy(project.assets[0].id,"data");
 id=jobs_add_beta_mode(project.slug,0,1);assert(id>0&&jobs[id-1].background&&lp_zip_name_valid(jobs[id-1].file));
 allowed=0;
 int public_id=jobs_add_nothuman_public(0);assert(public_id>0&&jobs[public_id-1].kind==JK_NH_PUBLIC&&!jobs[public_id-1].background);
 assert(jobs_add_nothuman_public(0)==public_id);
 int data_id=jobs_add_nothuman_public(1);assert(data_id>0&&data_id!=public_id&&jobs[data_id-1].kind==JK_NH_PUBLIC);
 int combined_id=jobs_add_nothuman_public(2);assert(combined_id>0&&combined_id!=data_id&&combined_id!=public_id);assert(jobs_add_nothuman_public(3)<0);
 puts("PASS real beta job creation: access gate, VPK and ZIP background, pinned size/hash, cached/bundled/installed/default icons, active/restored dedup and preserved foreground mode");
}
