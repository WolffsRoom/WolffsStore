#include "re4_install.h"
#include "fsutil.h"
#include "install.h"
#include "json.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <openssl/sha.h>
#include <zip.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAGE WS_DL "/re4-stage"
#define BACKUP WS_DL "/re4-backup"
#define ARCHIVE WS_DL "/re4-part.zip"
#define DEST "ux0:data"
#define MAX_FILES 32
#define PAK "re4gc/data.pak"

typedef struct {
    char rel[240];
    int old_moved, new_moved;
} Move;
typedef void (*State)(Job *, int);
static unsigned char io_buf[64 * 1024];

static int error(char *err, size_t cap, const char *msg) {
    snprintf(err, cap, "%s", msg);
    return -1;
}
static const JsonValue *field(const JsonValue *o, const char *key) {
    return json_object_get(o, key);
}
static const char *str(const JsonValue *o, const char *key) {
    return json_string(field(o, key), "");
}
static long long num(const JsonValue *o, const char *key) {
    double x = json_number(field(o, key), -1);
    return x >= 0 && x <= 4294967296.0 ? (long long)x : -1;
}
static int hash_ok(const unsigned char digest[SHA256_DIGEST_LENGTH], const char *expected) {
    char hex[65];
    if (!expected || strlen(expected) != 64) return 0;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
        snprintf(hex + i * 2, 3, "%02x", digest[i]);
    return !strcmp(hex, expected);
}
static int hash_file(const char *path, long long bytes, const char *expected, Job *j) {
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) return -1;
    SHA256_CTX ctx;
    unsigned char digest[SHA256_DIGEST_LENGTH];
    SHA256_Init(&ctx);
    long long total = 0;
    int n;
    while ((n = sceIoRead(fd, io_buf, sizeof(io_buf))) > 0) {
        if (j->pr.cancel || (total += n) > bytes) { n = -1; break; }
        SHA256_Update(&ctx, io_buf, n);
    }
    sceIoClose(fd);
    SHA256_Final(digest, &ctx);
    return n == 0 && total == bytes && hash_ok(digest, expected) ? 0 : -1;
}
/* Switch servers on failure, preserving the expected archive SHA-256. */
static int verified_download(Job *j, State state, const char *url, const char *mirror,
                             long long bytes, const char *sha, const char *name,
                             char *err, size_t cap) {
    if (strncmp(url, "https://", 8) || bytes <= 0 || strlen(sha) != 64)
        return error(err, cap, "Invalid RE4 package manifest.");
    int has_mirror = mirror && !strncmp(mirror, "https://www.mediafire.com/file/", 31);
    int saw_quota = 0;
    char last[160] = "Download or SHA-256 verification failed.";
    for (int round = 0; round < 3 && !j->pr.cancel; round++) {
        for (int attempt = 0; attempt <= has_mirror && !j->pr.cancel; attempt++) {
            int source = has_mirror ? 1 - attempt : 0;
            if (source == 0 && saw_quota && has_mirror) continue;
            const char *candidate = source ? mirror : url;
            char resolved[640];
            if (source) {
                state(j, J_RESOLVE);
                if (net_resolve_mediafire(candidate, resolved, sizeof(resolved)) < 0) {
                    snprintf(last, sizeof(last), "MediaFire link unavailable.");
                    ws_log("RE4: %s MediaFire resolution failed", name);
                    continue;
                }
                candidate = resolved;
            }
            if (j->pr.cancel) return error(err, cap, "Cancelado.");
            sceIoRemove(ARCHIVE);
            j->pr.done = 0; j->pr.total = bytes; j->pr.speed = 0;
            state(j, J_DOWNLOAD);
            int r = net_download(candidate, ARCHIVE, &j->pr);
            if (r == NET_OK && hash_file(ARCHIVE, bytes, sha, j) == 0) {
                ws_log("RE4: %s verified (%s)", name, source ? "MediaFire" : "primary");
                return 0;
            }
            if (r == NET_QUOTA) {
                saw_quota = 1;
                snprintf(last, sizeof(last), "Google Drive quota exceeded.");
            } else if (r != NET_OK) {
                snprintf(last, sizeof(last), "%s", net_error());
            } else {
                snprintf(last, sizeof(last), "Size/SHA-256 mismatch.");
            }
            ws_log("RE4: %s source %d attempt %d failed: %s", name, source, round + 1, last);
            sceIoRemove(ARCHIVE);
            if (r == NET_CANCELED || j->pr.cancel)
                return error(err, cap, "Cancelado.");
            if (r == NET_DISK) return error(err, cap, last);
            if (r == NET_QUOTA && !has_mirror) return error(err, cap, last);
        }
    }
    sceIoRemove(ARCHIVE);
    if (j->pr.cancel) return error(err, cap, "Cancelado.");
    snprintf(err, cap, "%s: %s%s", name, saw_quota ? "Drive quota. " : "",
             last);
    return -1;
}
static int parent(const char *path) {
    char dir[512];
    if (snprintf(dir, sizeof(dir), "%s", path) >= (int)sizeof(dir)) return -1;
    char *s = strrchr(dir, '/');
    if (!s) return -1;
    *s = 0;
    fs_mkdir_p(dir);
    return fs_is_dir(dir) ? 0 : -1;
}
static int paths(const char *rel, char *src, char *dst, char *bak) {
    return snprintf(src, 512, STAGE "/%s", rel) < 512 &&
           snprintf(dst, 512, DEST "/%s", rel) < 512 &&
           snprintf(bak, 512, BACKUP "/%s", rel) < 512 ? 0 : -1;
}
static int valid_data_path(const char *s) {
    return !strncmp(s, "re4gc/", 6) && s[6] &&
           strlen(s) < sizeof(((Move *)0)->rel) &&
           !strstr(s, "..") && !strchr(s, ':') && !strchr(s, '\\') &&
           strncmp(s, "re4gc/card/", 11) && strncmp(s, "re4gc/HD/", 9) &&
           strcmp(s, "re4gc/card") && strcmp(s, "re4gc/HD") &&
           !strstr(s, "/.wolffs-parts/");
}
static int stat_size(const char *p, long long bytes) {
    SceIoStat st;
    memset(&st, 0, sizeof(st));
    return sceIoGetstat(p, &st) >= 0 && SCE_S_ISREG(st.st_mode) && st.st_size == bytes;
}
static int commit_files(Job *j, State state, Move *moves, int count, int remove_only, char *err, size_t cap) {
    char src[512], dst[512], bak[512];
    if (fs_exists(BACKUP)) return error(err, cap, "RE4 backup from interrupted installation exists. Inspect re4-backup before retrying.");
    for (int i = 0; i < count; i++) {
        if (paths(moves[i].rel, src, dst, bak) < 0 ||
            (!remove_only && (!fs_exists(src) || fs_is_dir(src))) ||
            (fs_exists(dst) && fs_is_dir(dst)))
            return error(err, cap, "RE4 staging/destination validation failed.");
    }
    if (j->pr.cancel) return error(err, cap, "Cancelado.");
    fs_mkdir_p(BACKUP);
    if (!fs_is_dir(BACKUP)) return error(err, cap, "Cannot create RE4 backup.");
    state(j, J_INSTALL);
    j->pr.done = 0; j->pr.total = count;
    int success = 1;
    for (int i = 0; i < count; i++) {
        Move *m = &moves[i];
        if (j->pr.cancel || paths(m->rel, src, dst, bak) < 0) { success = 0; break; }
        if (fs_exists(dst)) {
            if (parent(bak) < 0 || sceIoRename(dst, bak) < 0) { success = 0; break; }
            m->old_moved = 1;
        }
        if (!remove_only) {
            if (parent(dst) < 0 || sceIoRename(src, dst) < 0) { success = 0; break; }
            m->new_moved = 1;
        }
        j->pr.done++;
    }
    if (success) {
        fs_rm_rf(BACKUP);
        return 0;
    }
    int restored = 1;
    for (int i = count - 1; i >= 0; i--) {
        Move *m = &moves[i];
        if (paths(m->rel, src, dst, bak) < 0) { restored = 0; continue; }
        if (m->new_moved && sceIoRename(dst, src) < 0) { restored = 0; continue; }
        if (m->old_moved && sceIoRename(bak, dst) < 0) restored = 0;
    }
    if (restored) fs_rm_rf(BACKUP);
    return error(err, cap, restored ? "RE4 installation interrupted; original files restored." :
                 "RE4 rollback incomplete. Keep re4-stage and re4-backup; restore manually before retrying.");
}
static int append_part(Job *j, const JsonValue *part, int index, SceUID fd, SHA256_CTX *whole) {
    char member[100];
    snprintf(member, sizeof(member), "re4gc/.wolffs-parts/data.pak.part%02d", index);
    long long expected = num(part, "part_bytes");
    const char *sha = str(part, "part_sha256");
    if (strcmp(str(part, "member"), member) || num(part, "index") != index ||
        expected <= 0 || expected > 512LL * 1024 * 1024 || strlen(sha) != 64) return -1;
    int ze = 0;
    zip_t *za = zip_open(ARCHIVE, ZIP_RDONLY, &ze);
    if (!za) return -1;
    zip_stat_t st;
    zip_stat_init(&st);
    if (zip_get_num_entries(za, 0) != 1 || zip_stat(za, member, 0, &st) < 0 ||
        !(st.valid & ZIP_STAT_SIZE) || st.size != (zip_uint64_t)expected) {
        zip_discard(za); return -1;
    }
    zip_file_t *zf = zip_fopen(za, member, 0);
    if (!zf) { zip_discard(za); return -1; }
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
    long long total = 0;
    zip_int64_t n;
    j->pr.done = 0; j->pr.total = expected;
    while ((n = zip_fread(zf, io_buf, sizeof(io_buf))) > 0) {
        if (j->pr.cancel || total + n > expected ||
            sceIoWrite(fd, io_buf, (SceSize)n) != n) { n = -1; break; }
        SHA256_Update(&ctx, io_buf, (size_t)n);
        SHA256_Update(whole, io_buf, (size_t)n);
        total += n;
        j->pr.done = total;
    }
    unsigned char digest[SHA256_DIGEST_LENGTH];
    SHA256_Final(digest, &ctx);
    int closed = zip_fclose(zf);
    zip_discard(za);
    return n == 0 && closed == 0 && total == expected && hash_ok(digest, sha) ? 0 : -1;
}
static int install_parts(Job *j, State state, char *err, size_t cap) {
    int len = 0;
    state(j, J_RESOLVE);
    char *raw = net_fetch_timeout(j->url, &len, 30);
    if (!raw || len <= 0 || len > 128 * 1024) {
        free(raw); return error(err, cap, "RE4 manifest unavailable.");
    }
    unsigned char digest[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char *)raw, (size_t)len, digest);
    if (!hash_ok(digest, j->re4_hash)) { free(raw); return error(err, cap, "RE4 manifest SHA-256 mismatch."); }
    JsonValue *root = json_parse(raw);
    free(raw);
    const JsonValue *pak = field(root, "data_pak"), *parts = field(pak, "parts");
    const JsonValue *extras = field(root, "extras"), *entries = field(extras, "entries");
    int n = json_array_count(parts), ne = json_array_count(entries);
    int result = -1;
    Move moves[MAX_FILES];
    memset(moves, 0, sizeof(moves));
    SceUID fd = -1;
    if (strcmp(str(root, "game"), "RE4GC0001") || strcmp(str(pak, "path"), PAK) ||
        n != 6 || ne <= 0 || ne >= MAX_FILES || num(pak, "bytes") <= 0) {
        error(err, cap, "Invalid RE4 split manifest."); goto done;
    }
    snprintf(moves[0].rel, sizeof(moves[0].rel), PAK);
    for (int i = 0; i < ne; i++) {
        const JsonValue *e = json_array_get(entries, i);
        const char *rel = str(e, "path");
        if (!valid_data_path(rel) || num(e, "bytes") < 0) {
            error(err, cap, "Invalid RE4 extra file path."); goto done;
        }
        for (int k = 0; k <= i; k++) if (!strcmp(moves[k].rel, rel)) {
            error(err, cap, "Duplicate RE4 file path."); goto done;
        }
        snprintf(moves[i+1].rel, sizeof(moves[i+1].rel), "%s", rel);
    }
    if (parent(STAGE "/" PAK) < 0 ||
        (fd = sceIoOpen(STAGE "/" PAK, SCE_O_CREAT | SCE_O_WRONLY | SCE_O_TRUNC, 0777)) < 0) {
        error(err, cap, "Cannot create staged data.pak."); goto done;
    }
    SHA256_CTX whole;
    SHA256_Init(&whole);
    long long sum = 0;
    for (int i = 0; i < n; i++) {
        const JsonValue *part = json_array_get(parts, i);
        snprintf(j->msg, sizeof(j->msg), "RE4 data part %d/%d", i + 1, n);
        if (verified_download(j, state, str(part, "direct_url"), str(part, "mediafire_url"),
                              num(part, "bytes"), str(part, "sha256"), str(part, "filename"), err, cap) < 0) goto done;
        state(j, J_EXTRACT);
        if (append_part(j, part, i + 1, fd, &whole) < 0) {
            error(err, cap, "RE4 data part CRC/SHA-256 or write failed. Use full fallback if retry fails.");
            goto done;
        }
        sceIoRemove(ARCHIVE);
        sum += num(part, "part_bytes");
    }
    sceIoClose(fd); fd = -1;
    SHA256_Final(digest, &whole);
    if (sum != num(pak, "bytes") || !hash_ok(digest, str(pak, "sha256")) ||
        hash_file(STAGE "/" PAK, sum, str(pak, "sha256"), j) < 0) {
        error(err, cap, "Reconstructed data.pak failed verification."); goto done;
    }
    snprintf(j->msg, sizeof(j->msg), "RE4 extra data");
    if (verified_download(j, state, str(extras, "direct_url"), str(extras, "mediafire_url"),
                          num(extras, "bytes"), str(extras, "sha256"), str(extras, "filename"), err, cap) < 0) goto done;
    state(j, J_EXTRACT);
    if (inst_extract(ARCHIVE, STAGE, NULL, 0, &j->pr) < 0) {
        error(err, cap, inst_error()); goto done;
    }
    sceIoRemove(ARCHIVE);
    for (int i = 0; i < ne; i++) {
        char path[512];
        snprintf(path, sizeof(path), STAGE "/%s", moves[i+1].rel);
        if (!stat_size(path, num(json_array_get(entries, i), "bytes"))) {
            error(err, cap, "RE4 extra data size mismatch."); goto done;
        }
    }
    /* Publish data.pak last, after all dependencies have been staged. */
    Move first = moves[0];
    memmove(moves, moves + 1, ne * sizeof(Move));
    moves[ne] = first;
    result = commit_files(j, state, moves, ne + 1, 0, err, cap);
done:
    if (fd >= 0) sceIoClose(fd);
    json_free(root);
    return result;
}
static int install_texture(Job *j, State state, char *err, size_t cap) {
    Move files[4];
    memset(files, 0, sizeof(files));
    const char *names[] = {"re4gc/HD/hd.pak", "re4gc/HD/hd.pak.sum", "re4gc/HD/manifest.tsv", "re4gc/HD/LEIA-ME.txt"};
    for (int i = 0; i < 4; i++) snprintf(files[i].rel, sizeof(files[i].rel), "%s", names[i]);
    if (j->re4_mode == 3) return commit_files(j, state, files, 3, 1, err, cap);
    if (verified_download(j, state, j->url, j->nmirrors ? j->mirrors[0] : "", j->size_hint, j->re4_hash, j->file, err, cap) < 0) return -1;
    state(j, J_EXTRACT);
    if (inst_extract(ARCHIVE, STAGE, NULL, 0, &j->pr) < 0) return error(err, cap, inst_error());
    return commit_files(j, state, files, 4, 0, err, cap);
}
int re4_install(Job *j, State state, char *err, size_t cap) {
    if (strcmp(j->slug, "resident-evil-4-livearea-manual") || j->re4_mode < 1 || j->re4_mode > 3)
        return error(err, cap, "Unsupported RE4 installation mode.");
    if (fs_exists(BACKUP)) return error(err, cap, "RE4 backup exists. Inspect ux0:data/WolffsStore/dl/re4-backup before retrying.");
    fs_rm_rf(STAGE);
    fs_mkdir_p(STAGE);
    int r = j->re4_mode == 1 ? install_parts(j, state, err, cap) : install_texture(j, state, err, cap);
    sceIoRemove(ARCHIVE);
    /* Never remove staged files if rollback failed or the backup still exists. */
    if (!fs_exists(BACKUP)) fs_rm_rf(STAGE);
    return r;
}
