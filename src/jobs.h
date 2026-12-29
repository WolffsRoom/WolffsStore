#ifndef WS_JOBS_H
#define WS_JOBS_H

#include <stdint.h>
#include "catalog.h"
#include "net.h"

/* Fila de downloads/instalações em segundo plano (estilo PKGj): um trabalho por vez,
 * a interface continua livre. */

enum { J_QUEUED, J_RESOLVE, J_DOWNLOAD, J_EXTRACT, J_INSTALL, J_DONE, J_ERROR, J_CANCELED };
enum { JK_VPK, JK_TRANS, JK_PLUGIN, JK_FILE, JK_SELF, JK_DATA, JK_APP_FILES, JK_TAI_PLUGIN, JK_BETA_FILE, JK_NH_PUBLIC };

#define MAX_JOBS 24

typedef struct {
    int id, kind, source_id;
    int background;
    uint32_t background_token;
    volatile int paused,can_pause;
    int bg_message_kind,bg_result,bg_fileonly;
    int bg_install_queued,bg_installed,bg_beta_report;
    uint32_t downloaded_from_token;
    char local_vpk[192],notification_icon[256];
    uint64_t sample_time;
    long long sample_bytes;
    char background_root[96],background_sha256[65],notification_titleid[10];
    char name[96], url[512], file[128], version[24];
    char mirrors[MAX_MIRRORS][512]; int nmirrors;
    char password[64];
    int re4_mode;
    char re4_hash[65];
    int confirm_replace;   /* explicit user approval required to back up an existing rePatch */
    char slug[48];
    int dl;                 /* índice do download no post */
    char tids[8][10];
    int ntids;
    long long size_hint;
    int used;
    volatile int state;
    volatile int phase;     /* VPK: 0 extraindo, 1 instalando */
    NetProgress pr;
    char msg[192];          /* erro, ou onde ficou o arquivo (Latin-1) */
    int seen;               /* a interface já avisou do resultado */
} Job;

int jobs_install_ready(const Job *job);
int jobs_install_downloaded(int id);
void jobs_init(void);
void jobs_set_language(int lang);
#ifdef WS_BETA_TEST
int jobs_add_beta(const char*slug,int asset_index);
int jobs_add_nothuman_mode(int kind,int background);
int jobs_add_nothuman_public(int kind); /* 0: VPK only, 1: data only, 2: coordinated install/update */
int jobs_add_beta_mode(const char*slug,int asset_index,int background);
#endif
int jobs_add_background(const Post *p,int dl,const char *title);
int jobs_add(const Post *p, int dl_index, const char *title, int confirm_replace); /* id ou -1 */
int jobs_add_self(const AppRelease *app);                  /* atualização do app */
int jobs_count(void);
Job *jobs_get(int i);                                      /* 0 = mais antigo */
Job *jobs_find(const char *slug, int dl_index);            /* trabalho mais recente desse download */
int jobs_active(void);                                     /* na fila ou rodando */
int jobs_toggle_pause(int id);
void jobs_cancel(int id);
void jobs_clear_finished(void);
unsigned jobs_version(void);                               /* muda quando algum estado muda */

#endif
