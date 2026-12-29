static void choice(int kind,int row,int accept){data_choice_beta=2;data_choice_post=0;data_choice_dl=kind;data_choice_row=row;close_data_choice(accept);assert(data_choice_post==-1);}
int main(void){
 choice(1,0,0);assert(!enqueued&&!opened);
 choice(1,1,1);assert(!enqueued&&!opened);
 choice(1,0,1);assert(enqueued==1&&selected==1&&opened==1);
 choice(0,0,1);assert(enqueued==2&&selected==0&&opened==2);
 choice(2,0,1);assert(enqueued==3&&selected==2&&opened==3);
 background_downloads=1;blocked=1;choice(0,1,1);assert(enqueued==3);
 blocked=0;choice(1,1,1);assert(enqueued==4&&mode&&selected==1);
 choice(2,1,1);assert(enqueued==5&&mode&&selected==2);
 puts("PASS foreground, cancel, LiveArea and compatibility guard");
}
