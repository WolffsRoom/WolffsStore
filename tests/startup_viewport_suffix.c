int main(void) {
    nops = 5;
    ops[0] = (Op){.image_kind=1,.image_index=1,.y=20,.h=100};
    ops[1] = (Op){.image_kind=1,.image_index=2,.y=1000,.h=100};
    ops[2] = (Op){.image_kind=2,.image_index=3,.y=300,.h=100};
    ops[3] = (Op){.type=OP_DECK_CARD,.scale=4,.y=0,.h=200,.pop=10};
    ops[4] = (Op){.image_kind=1,.image_index=5,.y=-300,.h=100};
    prepare_visible_images();
    assert(seen[1]==1 && seen[2]==0 && seen[4]==0 && seen[5]==0 && shots[3]==1 && decoded==1);
    now_s=.05; prepare_visible_images(); assert(seen[1]==1 && decoded==1);
    now_s=1; cam=900; prepare_visible_images();
    assert(seen[2]==1 && decoded==2);
    first_sync=1; now_s=2; prepare_visible_images();
    assert(seen[7]==1 && seen[2]==1);
    viewer=6; first_sync=0; now_s=3; prepare_visible_images(); assert(shots[6]==1);
    puts("PASS actual viewport scheduler: offscreen/future images stay deferred, scroll/viewer demand, one decoder per tick and stable layout");
}
