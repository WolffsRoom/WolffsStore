from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1];w=Path(sys.argv[1])
s=(r/'src/gfx.c').read_text();a=s.index('void tex_draw(');b=s.index('int gfx_init(',a)
prefix='''#include <assert.h>
#include <stddef.h>
#include <math.h>
#define SCR_W 960
#define SCR_H 544
typedef struct{int w,h;} vita2d_texture;
static float gx,gy,gw,gh,gu,gv;static int draws;
static unsigned vita2d_texture_get_width(vita2d_texture*t){return t->w;}
static unsigned vita2d_texture_get_height(vita2d_texture*t){return t->h;}
static void vita2d_draw_texture_tint_part_scale(vita2d_texture*t,float x,float y,float u,float v,float w,float h,float sx,float sy,unsigned c){(void)t;(void)c;gx=x;gy=y;gw=w*sx;gh=h*sy;gu=u;gv=v;++draws;}
'''
main='''int main(void){
 vita2d_texture t={480,270};
 tex_draw(&t,20,-50,200,100,~0u);assert(draws==1);assert(gy==0&&fabsf(gh-50)<.01f);assert(fabsf(gv-135)<.01f);
 draws=0;tex_draw(&t,-50,20,100,100,~0u);assert(draws==1&&gx==0&&fabsf(gw-50)<.01f&&fabsf(gu-240)<.01f);
 draws=0;tex_draw(&t,20,500,200,100,~0u);assert(draws==1&&gy==500&&fabsf(gh-44)<.01f);
 draws=0;tex_draw(&t,20,20,200,100,~0u);assert(draws==1&&gx==20&&gy==20&&gu==0&&gv==0&&gw==200&&gh==100);
 draws=0;tex_draw(&t,960,0,200,100,~0u);tex_draw(&t,0,544,200,100,~0u);tex_draw(&t,NAN,0,200,100,~0u);tex_draw(&t,0,0,0,100,~0u);tex_draw(NULL,0,0,100,100,~0u);assert(!draws);
 for(float y=-300;y<600;y+=.25f){draws=0;tex_draw(&t,20,y,264,148,~0u);if(draws){assert(gx>=0&&gy>=0&&gx+gw<=960.01f&&gy+gh<=544.01f);assert(gv>=0&&gv<270&&gh>0);}}
 return 0;
}
'''
(w/'clip_test.c').write_text(prefix+s[a:b]+main)
