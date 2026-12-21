from pathlib import Path
import re,sys
r=Path(__file__).resolve().parents[1]
w=Path(sys.argv[1]).parent
s=(r/'src/audio.c').read_text();defs='\n'.join(re.findall(r'^#define OST_(?:AUTO|ORIGINAL|MORNING|AFTERNOON|NIGHT|DARKNESS|DAWN|LAST)\b.*$',s,re.M))
a=s.index('void audio_set_ost_mode(int mode) {');b=s.index('\nvoid audio_ost_refresh_clock',a)
code='#include <assert.h>\n#include <stdio.h>\n'+defs+'\nstatic volatile int ost_mode=OST_DARKNESS,ost_desired=OST_DARKNESS;static int ost_hour=-1;\n'+s[a:b]+'''
int main(void){
 assert(ost_mode==OST_DARKNESS);
 for(int h=0;h<24;h++){ost_hour=h;audio_set_ost_mode(OST_AUTO);int expected=h<6?OST_DAWN:h<12?OST_MORNING:h<18?OST_AFTERNOON:OST_NIGHT;assert(ost_desired==expected);}
 for(int mode=OST_ORIGINAL;mode<=OST_LAST;mode++){audio_set_ost_mode(mode);assert(ost_mode==mode&&ost_desired==mode);}
 audio_set_ost_mode(-1);assert(ost_mode==OST_DARKNESS);audio_set_ost_mode(99);assert(ost_mode==OST_DARKNESS);
 puts("PASS actual audio selector: Darkness default, four dayparts at all 24 clock hours, legacy IDs and Original preserved, invalid mode fallback");
}
'''
Path(sys.argv[1]).write_text(code)
