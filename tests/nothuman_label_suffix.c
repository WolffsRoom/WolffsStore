
int main(void){
 Job j={0};j.kind=JK_NH_PUBLIC;strcpy(j.slug,"no-im-not-a-human");
 for(int language=LANG_EN;language<=LANG_PT;language++){
  lang=language;
  for(int state=J_QUEUED;state<=J_CANCELED;state++){
   j.state=state;strcpy(j.file,"NoNotHuman-Vita-Beta.vpk");assert(!strcmp(job_file_label(&j),lang==LANG_PT?"Arquivo: VPK":"File: VPK"));
   strcpy(j.file,"NotHuman_Data.zip");assert(!strcmp(job_file_label(&j),lang==LANG_PT?"Arquivo: Dados":"File: Data"));
  }
 }
 lang=LANG_EN;j.kind=JK_FILE;strcpy(j.slug,"other");strcpy(j.file,"mod.zip");assert(!strcmp(job_file_label(&j),"File: Mods/Add-on"));
 puts("PASS actual queue labels: public VPK/data in every state including errors, both languages; mods unaffected");
}
