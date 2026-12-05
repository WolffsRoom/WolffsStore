#ifndef WS_RE4_TEXTURE_SIGNATURE_H
#define WS_RE4_TEXTURE_SIGNATURE_H

#include <string.h>

/* Signatures from the released texture archives; no scan of the large hd.pak.
 * Match sizes plus SHA-256 of the small hd.pak.sum file, not install history. */
typedef struct {
    const char *file;
    long long pak_bytes, sum_bytes, manifest_bytes;
    const char *sum_sha256;
} Re4TextureSignature;

static const Re4TextureSignature re4_texture_signatures[] = {
    {"Textures-1-Basic.zip", 82995456LL, 5628LL, 405819LL, "7af276fa0fd7342a1aec90b650485a8ae5817689878bf9ac5c32c7871e372554"},
    {"Textures-2-Medium.zip", 230667264LL, 11012LL, 769930LL, "0e126be089366798d7808013dd9abe7d1d3a041d851964bc868658b4bc964dac"},
    {"Textures-3-High.zip", 361468160LL, 15872LL, 1103072LL, "a9171d786731a8725be8ead1eb336c14d52713bd493d1c19f7303b4c11dcad79"},
    {"Textures-4-Complete.zip", 494505984LL, 22108LL, 1527034LL, "8c8062794146352bfff1fb610493714821ba37daddfccb91fa865a891bb2cae2"},
};

static inline int re4_texture_level(const char *file) {
    if (!file) return -1;
    if (!strcmp(file, "Textures-0-None.zip")) return 0;
    for (unsigned i = 0; i < sizeof(re4_texture_signatures) / sizeof(re4_texture_signatures[0]); i++)
        if (!strcmp(file, re4_texture_signatures[i].file)) return (int)i + 1;
    return -1;
}
static inline int re4_texture_size_match(int level, long long pak, long long sum, long long manifest) {
    if (level < 1 || level > 4) return 0;
    const Re4TextureSignature *s = &re4_texture_signatures[level - 1];
    return pak == s->pak_bytes && sum == s->sum_bytes && manifest == s->manifest_bytes;
}
static inline int re4_texture_matches(int level, long long pak, long long sum, long long manifest,
                                      const char *sha256) {
    return re4_texture_size_match(level, pak, sum, manifest) && sha256 &&
           !strcmp(re4_texture_signatures[level - 1].sum_sha256, sha256);
}
static inline int re4_original_active(int data_exists, int pak_exists, int sum_exists, int manifest_exists) {
    return data_exists && !pak_exists && !sum_exists && !manifest_exists;
}
#endif
