#include "re4_texture_signature.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(re4_texture_level("Textures-0-None.zip") == 0);
    assert(re4_texture_level("re4gc.zip") == -1);
    assert(re4_texture_level(NULL) == -1);
    assert(re4_original_active(1,0,0,0));
    assert(!re4_original_active(0,0,0,0));
    assert(!re4_original_active(1,1,0,0));
    assert(!re4_original_active(1,0,1,0));
    assert(!re4_original_active(1,0,0,1));
    for (int active = 1; active <= 4; active++) {
        const Re4TextureSignature *s = &re4_texture_signatures[active-1];
        assert(re4_texture_level(s->file) == active);
        for (int option = 0; option <= 4; option++)
            assert(re4_texture_matches(option,s->pak_bytes,s->sum_bytes,s->manifest_bytes,s->sum_sha256) == (active == option));
        assert(!re4_texture_matches(active,s->pak_bytes-1,s->sum_bytes,s->manifest_bytes,s->sum_sha256));
        assert(!re4_texture_matches(active,s->pak_bytes,s->sum_bytes-1,s->manifest_bytes,s->sum_sha256));
        assert(!re4_texture_matches(active,s->pak_bytes,s->sum_bytes,s->manifest_bytes-1,s->sum_sha256));
        assert(!re4_texture_matches(active,s->pak_bytes,s->sum_bytes,s->manifest_bytes,"invalid"));
        assert(!re4_texture_matches(active,s->pak_bytes,s->sum_bytes,s->manifest_bytes,NULL));
    }
    puts("All RE4 texture signature, replacement, partial file and None cases passed.");
    return 0;
}
