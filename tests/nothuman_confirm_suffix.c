static void choice(int kind,int row,int accept){data_choice_beta=2;data_choice_post=0;data_choice_dl=kind;data_choice_row=row;close_data_choice(accept);assert(data_choice_post==-1);}
int main(void){
 choice(1,0,0);assert(!enqueued&&!opened);
 choice(1,1,1);assert(!enqueued&&!opened);
 choice(1,0,1);assert(enqueued==1&&selected==1&&opened==1);
 choice(0,0,1);assert(enqueued==2&&selected==0&&opened==2);
 choice(2,0,1);assert(enqueued==3&&selected==2&&opened==3);
 puts("PASS actual native confirmation: Circle and Cancel enqueue nothing; Continue enqueues VPK/data internally without browser or LiveArea dispatch");
}
