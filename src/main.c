#include <psp2/power.h>
#ifdef WS_UNIFIED_SERVICE
#include "liveareaplus/vdb_guard.h"
#endif
#include "download_choice.h"
/* Wolff's Store - o site Wolff's Room no PS Vita.
 * Mesmo visual, fontes, animações e sons do site (repo WolffsRoom.github.io). */
#include <psp2/appmgr.h>
#include <psp2/common_dialog.h>
#include <psp2/ctrl.h>
#include <psp2/ime_dialog.h>
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>
#include <psp2/touch.h>
#include <vita2d.h>

#include <math.h>
#include <openssl/sha.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "audio.h"
#include "catalog.h"
#include "fsutil.h"
#include "gfx.h"
#include "install.h"
#include "jobs.h"
#include "background_data.h"
#include "vendor/liveareaplus/beta_transfer.h"
#include "background_check.h"
#include "video.h"
#include "net.h"
#include "registry.h"
#include "polls.h"
#ifdef WS_BETA_TEST
#include "beta.h"
#include "nothuman_public.h"
static void open_beta_key(void);
#endif
#include "vpk_version.h"
#include "sync.h"
#include <webp/decode.h>
#include "re4_texture_signature.h"

#ifndef WS_VERSION
#define WS_VERSION "1.3.37"
#endif

/* ================================================================ textos */

enum {
    S_CAT0, S_CAT1, S_CAT2, S_CAT3,
    S_GRP0, S_GRP1, S_GRP2, S_GRP3,
    S_NOTHING, S_BACK, S_BACK_HOME, S_REPOS, S_SHOTS, S_VIDEO, S_WATCH, S_VIDEO_NOTE,
    S_INFO, S_LINKS, S_TOTAL, S_PROGRESS, S_LATEST, S_SEE_ALL, S_DETAILS, S_GITHUB,
    S_START, S_TAP, S_KICKER, S_SUBTITLE, S_COPY, S_H_OPEN, S_H_BACK, S_H_TOP, S_H_LANG, S_H_SOUND,
    S_H_SCROLL, S_H_CLOSE, S_H_NEXT,
    S_DOWNLOADS, S_DL_INSTALL, S_DL_UPDATE, S_DL_REINSTALL, S_DL_TRANS, S_DL_TRANS_RE, S_DL_GET, S_DATA_WARN, S_INSTR,
    S_REPATCH_OK, S_REPATCH_NO, S_TRANS_TO, S_PLUGIN_NOTE, S_INSTALLED_V, S_QUEUED, S_DOWNLOADING, S_EXTRACTING,
    S_INSTALLING, S_DONE, S_ERROR, S_CANCELED, S_CANCEL, S_CLEAR, S_NO_JOBS, S_SYNCING, S_SYNC_OK, S_SYNC_OFF,
    S_SYNC_FAIL, S_UPD_TITLE, S_UPD_SKIP, S_SAVED_TO, S_H_DLS, S_H_SYNC, S_T_INSTALLED, S_T_TRANS, S_T_SAVED,
    S_T_FAILED, S_UPD_RESTART, S_CHIP_UPDATE, S_CHIP_TRANS, S_SEE_DLS, S_BACK_TO,
    S_HOME, S_TIP_SYNC, S_TIP_DLS, S_TIP_LANG, S_TIP_SOUND_ON, S_TIP_SOUND_OFF, S_PROJECTS,
    S_TIP_SET, S_TIP_SEARCH, S_SETTINGS, S_SET_SFX, S_SET_MUSIC, S_SET_OST, S_SET_LANG, S_SET_BRIGHT, S_ON, S_OFF, S_LANG_NAME, S_AUTO_OST, S_SET_CAT_AUDIO, S_SET_CAT_VISUAL, S_SET_CAT_GENERAL,
    S_SET_HINT, S_SET_KEYS, S_H_MOVE, S_H_SELECT, S_SEARCH, S_SEARCH_FOR, S_RESULTS, S_NO_RESULTS, S_SEARCH_EMPTY,
    S_EDIT_SEARCH, S_ST_UPTODATE, S_ST_NEWVER, S_ST_INSTALLED, S_CHIP_INSTALLED, S_INSTALLED_LIST, S_OPEN_PROJECT,
    S_QUEUE, S_SOURCE, S_CLOCK, S_DL_DATA, S_DATA_TO, S_SYNC_SHORT, S_MUSIC, S_SFX, S_TIP_AUDIO, S_VID_LOAD,
    S_VID_FAIL, S_VID_HINT, S_BARK, S_WATCH_APP, S_VIDEO_NOTE_APP, S_LATEST3, S_TROPHIES, S_OPEN_APP, S_LBL_SYNC, S_LBL_DLS, S_LBL_AUDIO, S_LBL_SETTINGS, S_LBL_SEARCH, S_POST_PUBLISHED, S_POST_UPDATED, S_APP_LIVEAREA,
    S_TRANS_DIALOG_TITLE, S_TRANS_REQUIRE, S_TRANS_DETECTED, S_TRANS_MISSING,
    S_TRANS_CONFIRM, S_TRANS_CANCEL, S_TRANS_INSTALLING, S_RESOLVING_LINK, S_CONNECTING,
    S_CAP_TITLE, S_CAP_RECOMMEND, S_CAP_CPU, S_CAP_OPTIONAL, S_COUNT
};

static const char *UI_UTF8[2][S_COUNT] = {
    [LANG_EN] = {
        "Ports", "Apps/Mods", "Translations", "Journal",
        "In development", "Completed", "Upcoming", "Other teams",
        "Nothing here yet.", "Back", "Back to home", "All repositories on GitHub", "Screenshots", "Video",
        "Watch on YouTube", "The video opens in the browser.",
        "Details", "Downloads", "Total", "Progress", "Latest in", "See all", "See details", "View on GitHub",
        "Press start", "or tap the screen", "What could Wolff be up to...?",
        "Translations, Mods and much more.", "© 2026 Wolff's Room. All rights reserved.",
        "Open", "Back", "Top", "Language", "Sound", "Scroll", "Close", "Next",
        "Downloads", "Download and install", "Update", "Reinstall", "Install translation", "Reinstall translation",
        "Download", "This game needs the game's data files, check the instructions on GitHub.", "Instructions on GitHub",
        "rePatch plugin found.", "Needs the rePatch plugin: install it and restart the Vita.", "Goes to",
        "The file goes to ux0:Downloads. Follow the instructions on GitHub to install it.", "Installed: v",
        "Queued", "Downloading", "Extracting", "Installing", "Done", "Error", "Canceled", "Cancel", "Clear finished",
        "No downloads yet. Open a project and pick a download.", "Syncing", "Catalog updated",
        "Offline: using the saved catalog", "Couldn't sync the catalog", "Updating Wolff's Store", "Skip for now",
        "Saved to", "Downloads", "Sync", "installed", "translation installed", "saved to ux0:Downloads", "failed",
        "The app will close and reopen on its own.", "Update", "Translation", "See downloads", "Back",
        "Home", "Sync", "Downloads", "Language: English", "Sound: on", "Sound: off", "projects",
        "Settings", "Search", "Settings", "Sound effects", "Background music", "Background OST", "Language", "Brightness", "On", "Off",
        "English", "By time", "Audio", "Visual", "General", "Left/Right: change", "Shortcuts: Triangle sync \xb7 Square downloads \xb7 SELECT search \xb7 START settings",
        "Move", "Select", "Search", "Search for", "results", "Nothing found. Try another word.",
        "Search ports, translations, tools and reviews.", "Edit search", "Up to date", "New version: v", "Installed",
        "Installed", "Installed", "Open project", "Queue",
        "Source", "Recommended clock", "Download data", "Extracted to ux0:data/", "Syncing...", "Music", "Effects", "Audio",
        "Loading video", "Couldn't play the video.", "X pause \xb7 Left/Right 10 s \xb7 O close", "WOOF!", "Watch here",
        "The video plays right here in the app.", "Check out more updates...", "Native trophies", "Open", "Sync", "Downloads", "Audio", "Settings", "Search",
        "Published on", "Last update",
        "After installation: refresh LiveArea with FMVita or File Manager.",
        "INSTALL TRANSLATION", "This translation requires the rePatch plugin!",
        "Plugin detected in taiHEN.", "Plugin missing from taiHEN.",
        "CONFIRM", "CANCEL", "Installing the translation.",
        "Resolving link...", "Connecting...",
        "RECOMMENDED PLUGIN", "Recommended: ", "CapUnlocker enables all four CPU cores.",
        "Optional. The app can be installed without this plugin.",
    },
    [LANG_PT] = {
        "Ports", "Apps/Mods", "Traduções", "Journal",
        "Em desenvolvimento", "Finalizados", "Próximos", "Outras equipes",
        "Nada por aqui ainda.", "Voltar", "Voltar ao início", "Todos os repositórios no GitHub",
        "Capturas de tela", "Vídeo", "Assistir no YouTube", "O vídeo abre no navegador.",
        "Detalhes", "Downloads", "Total", "Progresso", "Últimos em", "Ver todos", "Ver detalhes", "Ver no GitHub",
        "Pressione start", "ou toque na tela", "O que será que o Wolff está fazendo...?",
        "Traduções, Modificações e muito mais.", "© 2026 Wolff's Room. Todos os direitos reservados.",
        "Abrir", "Voltar", "Topo", "Idioma", "Som", "Rolar", "Fechar", "Trocar",
        "Downloads", "Baixar e instalar", "Atualizar", "Reinstalar", "Instalar tradução", "Reinstalar tradução",
        "Baixar", "Esse jogo precisa dos arquivos de dados do jogo, confira as instruções no GitHub.",
        "Instruções no GitHub", "Plugin rePatch encontrado.",
        "Precisa do plugin rePatch: instale-o e reinicie o Vita.", "Vai para",
        "O arquivo vai para ux0:Downloads. Siga as instruções no GitHub para instalar.", "Instalado: v",
        "Na fila", "Baixando", "Extraindo", "Instalando", "Concluído", "Erro", "Cancelado", "Cancelar",
        "Limpar concluídos", "Nenhum download por enquanto. Abra um projeto e escolha um download.",
        "Sincronizando", "Catálogo atualizado", "Sem internet: usando o catálogo salvo",
        "Não deu para sincronizar o catálogo", "Atualizando o Wolff's Store", "Pular por agora", "Salvo em",
        "Downloads", "Sincronizar", "instalado", "tradução instalada", "salvo em ux0:Downloads", "falhou",
        "O app vai fechar e abrir de novo sozinho.", "Atualizar", "Tradução", "Ver downloads", "Voltar",
        "Início", "Sincronizar", "Downloads", "Idioma: português", "Som: ligado", "Som: desligado", "projetos",
        "Configurações", "Pesquisar", "Configurações", "Efeitos sonoros", "Música de fundo", "Background OST", "Idioma", "Brilho", "Ligado",
        "Desligado", "Português (BR)", "Por horário", "Áudio", "Visual", "Geral", "Esquerda/direita: muda",
        "Atalhos: Triângulo sincroniza \xb7 Quadrado downloads \xb7 SELECT pesquisa \xb7 START configurações",
        "Mover", "Selecionar", "Pesquisa", "Pesquisar", "resultados", "Nada encontrado. Tente outra palavra.",
        "Procure ports, traduções, ferramentas e reviews.", "Editar pesquisa", "Atualizado", "Nova versão: v", "Instalado",
        "Instalado", "Instalados", "Abrir projeto", "Fila",
        "Source", "Clock recomendado", "Baixar dados", "Extraído em ux0:data/", "Sincron...", "Música", "Efeitos", "Áudio",
        "Carregando vídeo", "Não deu para tocar o vídeo.", "X pausa \xb7 Esq./Dir. 10 s \xb7 O fecha", "AU AU!", "Assistir aqui",
        "O vídeo toca aqui mesmo no app.", "Confira também outras novidades...", "Troféus nativos", "Abrir", "Sincronizar", "Downloads", "Áudio", "Configurações", "Pesquisar",
        "Publicado em", "Atualizado em",
        "Após instalar, atualize a LiveArea pelo FMVita ou File Manager.",
        "INSTALAR TRADUÇÃO", "Essa tradução exige o plugin rePatch instalado!",
        "Plugin detectado no taiHEN.", "Plugin ausente no taiHen.",
        "CONFIRMAR", "CANCELAR", "Instalando tradução.",
        "Resolvendo link...", "Conectando...",
        "PLUGIN RECOMENDADO", "Recomendado: ", "CapUnlocker libera o uso dos quatro núcleos da CPU.",
        "Opcional. A instalação também funciona sem esse plugin.",
    },
};
static char UI[2][S_COUNT][128];

static int lang = LANG_EN;
#define TXT(k) (UI[lang][k])

/* ================================================================ estado */

enum { V_HOME, V_CAT, V_POST, V_DLS, V_SEARCH };
#define BADGE 52 /* botões do topo */
static int view = V_HOME, view_cat = 0, view_post = -1, from_view = V_HOME, peek = -1;
/* -1 means All; filters belong to each category and survive post navigation. */
static int cat_filter[CAT_COUNT] = {-1, -1, -1, -1};

/* Visual chronology starts as 4 / 3 / 1 / 2 / 5, front card in slot 2.
 * Array indices refer to the CURRENT synced catalog: no duplicate textures. */
#define DECK_LIMIT 12
static int deck_order[DECK_LIMIT], deck_rank[DECK_LIMIT];
static int deck_n = 0, deck_pos = 2, deck_last_count = 0;
static double deck_access_t0 = 1e9; /* prevent clicks and D-pad before intro */
static double deck_moved_t0 = -100;
static int deck_direction = 0;
static int dls_from = V_HOME, dls_from_arg = 0;
static float hint_h = 36; /* barra de dicas (+ faixa de status quando aparece) */
static int brightness = 100;  /* % (escurece a imagem do app; 40..100) */
/* Preference only controls whether new jobs may be offered/submitted. Jobs
 * already handed to the resident keep running when this is turned off. */
static int background_downloads = 0;
static int vdb_modal=0,vdb_row=0,vdb_touch=-1;
static unsigned vdb_generation=0,vdb_touch_generation=0;
static int vdb_error=0,vdb_disable_failed=0;
static double vdb_opened=0;
static int ws_vdb_request(void);
static void ws_vdb_select(int choice);
static int ws_vdb_hit(float x,float y);

static int settings_open = 0, settings_row = 0, settings_page = 0, settings_root_row = 0;
static int poll_selected = -1;
static double poll_anim_t0 = -100;
static double poll_success_t0 = -100;
static int poll_anim_post = -1;
/* Page position of the ballot box, directly below the confirm button. */
static float poll_box_page_y = -1.f;
static float poll_receipt_page_y = -1.f;
static vita2d_texture *poll_box_tex = NULL, *poll_paper_tex = NULL;
static unsigned poll_seen_version = 0;
static int trans_confirm_post = -1, trans_confirm_dl = -1;
static int trans_confirm_mod = 0, trans_confirm_backup = 0, trans_confirm_plugin = 0;
static int trans_confirm_app = 0, trans_confirm_base_missing = 0;
static int plugin_advice_post = -1, plugin_advice_dl = -1;
static int data_choice_beta;
static int data_choice_post = -1, data_choice_dl = -1, data_choice_row = 0, data_choice_touch = -1;
static double settings_t0 = -10;
static char search_q[128] = "";
static int ime_open = 0;
#ifdef WS_BETA_TEST
static int report_open,report_row,report_category,report_consent,report_system;
static BetaProject report_mapped;
static unsigned report_selected;
static long long report_sizes[BETA_MAX_ATTACHMENTS];
static int report_attach_open,report_attach_row,report_attach_page;
static char report_slug[64],report_version[41],report_name[160],report_title[121],report_description[513],report_user[40],report_notice[128];
#else
#define report_open 0
#endif
static int sync_manual = 0, sync_reported = 1;
static AppRelease app_rel;
static int upd_job = -1, upd_skipped = 0; /* atualização do próprio app */
static int update_notes_pending = 0, update_notes_visible = 0;
static double update_notes_t0 = -100;
static double letter_hop[16] = {-100, -100, -100, -100, -100, -100, -100, -100, -100, -100, -100, -100, -100, -100, -100, -100};
static double bark_t0 = -100, sync_done_t = -100;
static int snd_menu = 0, snd_row = 0, vid_open = 0, vid_music = 0;
static double now_s, view_t0, peek_t0, intro_t0 = -1, wipe_t0 = -100, wave_t0 = -100, pressed_t0 = -100;
static int started = 0, pressed_item = -1;
static int first_sync = 0;
static double title_t0 = 0, first_sync_t0 = 0;
static vita2d_texture *startup_layers[3]; /* original layers: 3, 2, 1 */
static unsigned startup_sfx_mask = 0;
#define STARTUP_FINISH 3.42
#define STARTUP_NOTICE_MIN .85

static double app_clock_t0 = 0; /* monotonic origin for post-sync typewriter */
static double home_t0 = -100; /* animação de volta ao início */
static int feat = 0;
/* Track the latest news post by ID, not just date: two posts may share a day. */
static char journal_seen_slug[48] = "";
static const char *journal_latest_slug(void) {
    for (int i = 0; i < g_nposts; i++)
        if (g_posts[i].cat == CAT_REVIEWS && g_posts[i].subcat == SUB_NEWS)
            return g_posts[i].slug;
    return "";
}
static int journal_has_unread_news(void) {
    const char *latest = journal_latest_slug();
    return latest[0] && strcmp(latest, journal_seen_slug) != 0;
}
static void journal_mark_seen(void) {
    const char *latest = journal_latest_slug();
    if (!latest[0]) return;
    snprintf(journal_seen_slug, sizeof(journal_seen_slug), "%s", latest);
    fs_write(WS_DATA "/journal_seen_slug.txt", journal_seen_slug,
             (int)strlen(journal_seen_slug));
}

static vita2d_texture *cover_tex[MAX_POSTS], *download_icon_tex[MAX_POSTS];
static vita2d_texture *mos_tex[8];
static const int MOS_W[8] = {12, 20, 32, 48, 72, 112, 176, 288};
static vita2d_texture *shot_tex[16];
static vita2d_texture *viewer_full_tex;
static int viewer_full_index=-1, viewer_full_failed=-1;
static int shot_count = 0, viewer = -1;
/* The LRU owns the textures. Post and gallery slots only borrow them. */
typedef struct {char key[288];vita2d_texture *tex;unsigned bytes,last;int final;} Artwork;
#define ART_SLOTS 48
#define ART_BYTES (16u*1024*1024)
static Artwork art[ART_SLOTS];
static unsigned art_clock,art_bytes;
static int art_rebind;
typedef struct {double retry;int failures;} ArtRetry;
static ArtRetry cover_retry[MAX_POSTS],icon_retry[MAX_POSTS],shot_retry[16];

/* Linha do tempo da intro, em segundos depois do toque/START */
#define T_TV    .30   /* TV liga com a capa do projeto atual, grande no centro */
#define T_MOS   .58   /* depixelização: 8 camadas, uma a cada .13 s */
#define T_HALO  1.60  /* halo de pixels em volta */
#define T_MOVE  2.20  /* a capa encaixa no lugar dela na página (.5 s) */
#define T_HEAD  2.50  /* topo com a pata e o logo */
#define T_INFO  2.80  /* textos do destaque */
#define T_NAV   3.20  /* categorias, uma a cada .1 s */
#define T_UI    3.70  /* barra de dicas e botões de idioma/som */
#define T_DONE  4.30

static double clock_s(void) { return sceKernelGetProcessTimeWide() / 1000000.0; }

/* ================================================================ lista de desenho */

enum { OP_RECT, OP_FRAME, OP_TITLE, OP_BODY, OP_TEX, OP_HALO, OP_BAR, OP_STAGE, OP_LOGO, OP_PLAY, OP_TRI,
       OP_BADGE, OP_DLJOB, OP_JOBROW, OP_WARN, OP_HLABEL, OP_ICON, OP_TROPHY, OP_DECK_CARD };
enum { A_NONE, A_POST, A_PEEK, A_ALL, A_HOME, A_BACK, A_URL, A_SHOT, A_TOP, A_START,
       A_SYNC, A_DLS, A_LANG, A_SOUND, A_DL, A_CANCEL, A_CLEAR, A_SETTINGS, A_SEARCH, A_SEARCHBOX, A_REGUPD, A_VIDEO, A_LAUNCH,
       A_POLL_CHOOSE, A_POLL_SEND, A_CAT_FILTER, A_DECK_CARD, A_DECK_ARROW, A_BETA_DL, A_BETA_REPORT, A_PAUSE, A_INSTALL_READY, A_NH_PUBLIC };

typedef struct {
    int type, item, scale, bold;
    int image_kind, image_index; /* 1 cover, 2 screenshot, 3 download icon */
    float x, y, w, h;
    unsigned c, cf;        /* cor normal / com foco */
    unsigned shadow;       /* sombra do título (0 = nenhuma) */
    float a, af;           /* halo: opacidade normal / com foco */
    const char *s;
    vita2d_texture *tex;
    double pop;            /* início da animação "pop" (<0 = sem) */
} Op;

typedef struct {
    float x, y, w, h;
    int act, arg;
    const char *url;
    double pop;
} Item;

#define MAX_OPS 4096
#define MAX_ITEMS 256
static Op ops[MAX_OPS];
static int nops;
static Item items[MAX_ITEMS];
static int nitems, focus = -1;
static float page_h = SCR_H, cam = 0, cam_target = 0;

static char arena[512 * 1024];
static int arena_used;

static const char *keep(const char *s) {
    int n = (int)strlen(s) + 1;
    if (arena_used + n > (int)sizeof(arena)) return "";
    char *d = arena + arena_used;
    memcpy(d, s, n);
    arena_used += n;
    return d;
}

static const char *keep_upper(const char *s) {
    char *d = (char *)keep(s);
    upper_latin1(d);
    return d;
}

static Op *op(int type, float x, float y, float w, float h) {
    if (nops >= MAX_OPS) {
        static Op dummy;
        return &dummy;
    }
    Op *o = &ops[nops++];
    memset(o, 0, sizeof(*o));
    o->type = type;
    o->x = x;
    o->y = y;
    o->w = w;
    o->h = h;
    o->item = -1;
    o->pop = -1;
    o->c = o->cf = C_WHITE;
    return o;
}

static int item(float x, float y, float w, float h, int act, int arg, const char *url) {
    if (nitems >= MAX_ITEMS) return -1;
    Item *it = &items[nitems];
    it->x = x;
    it->y = y;
    it->w = w;
    it->h = h;
    it->act = act;
    it->arg = arg;
    it->url = url;
    it->pop = -1;
    return nitems++;
}


/* ---------------------------------------------------------------- peças */

static Op *rect(float x, float y, float w, float h, unsigned c) {
    Op *o = op(OP_RECT, x, y, w, h);
    o->c = o->cf = c;
    return o;
}

static Op *frame(float x, float y, float w, float h, unsigned c, unsigned cf, int it) {
    Op *o = op(OP_FRAME, x, y, w, h);
    o->c = c;
    o->cf = cf;
    o->item = it;
    return o;
}

static Op *title(const char *s, float x, float y, int scale, unsigned c, unsigned shadow) {
    Op *o = op(OP_TITLE, x, y, title_width(s, scale), 8 * scale);
    o->s = s;
    o->scale = scale;
    o->c = o->cf = c;
    o->shadow = shadow;
    return o;
}

static Op *body(const char *s, float x, float y, unsigned c) {
    Op *o = op(OP_BODY, x, y, body_width(s), BODY_LINE);
    o->s = s;
    o->c = o->cf = c;
    return o;
}

static Op *halo(float x, float y, float w, float h, int big, float a, float af, int it) {
    /* .wr-sh::before inset -28 / .wr-sh-s::before inset -16 */
    float in = big ? 28 : 16;
    Op *o = op(OP_HALO, x - in, y - in, w + 2 * in, h + 2 * in);
    o->scale = big;
    o->a = a;
    o->af = af;
    o->item = it;
    return o;
}

/* Texto corrido com quebra de linha; align: 0 esquerda, 1 centro, 2 direita. Devolve a altura. */
static float para(const char *s, float x, float y, float w, unsigned c, int align, int maxlines, int bold) {
    char *lines[64];
    static char buf[8192];
    if (maxlines > 64) maxlines = 64;
    int n = wrap_body(s, (int)w, lines, maxlines, buf, sizeof(buf));
    for (int i = 0; i < n; i++) {
        int lw = body_width(lines[i]);
        float lx = align == 1 ? x + (w - lw) / 2 : align == 2 ? x + w - lw : x;
        Op *o = body(keep(lines[i]), (int)lx, y + i * BODY_LINE, c);
        o->bold = bold;
    }
    return n * BODY_LINE;
}

static int para_lines(const char *s, float w, int maxlines) {
    char *lines[64];
    static char buf[8192];
    return wrap_body(s, (int)w, lines, maxlines > 64 ? 64 : maxlines, buf, sizeof(buf));
}

/* Título em Press Start 2P com quebra; line = altura da linha. */
static float heading(const char *s, float x, float y, float w, int scale, unsigned c, unsigned shadow, int align, int upper, float line) {
    char *lines[16];
    static char buf[2048];
    const char *src = upper ? keep_upper(s) : s;
    int n = wrap_title(src, scale, (int)w, lines, 16, buf, sizeof(buf));
    for (int i = 0; i < n; i++) {
        int lw = title_width(lines[i], scale);
        float lx = align == 1 ? x + (w - lw) / 2 : align == 2 ? x + w - lw : x;
        title(keep(lines[i]), (int)lx, y + i * line, scale, c, shadow);
    }
    return n * line;
}

static int heading_lines(const char *s, int scale, float w) {
    char *lines[16];
    static char buf[2048];
    char up[1024];
    snprintf(up, sizeof(up), "%s", s);
    upper_latin1(up);
    return wrap_title(up, scale, (int)w, lines, 16, buf, sizeof(buf));
}

/* Botão do site: borda 4px, Press Start 16px em maiúsculas.
 * filled: fundo branco e texto escuro (botão principal, com sombra 4px). */
static int button(const char *label, float x, float y, float w, int filled, int act, int arg, const char *url, double pop) {
    const char *s = keep_upper(label);
    float tw = title_width(s, 2);
    if (w <= 0) w = tw + 48;
    float h = 48;
    int lines = 1;
    if (tw > w - 40) {
        lines = heading_lines(label, 2, w - 40);
        h = 24 + lines * 24;
    }
    int it = item(x, y, w, h, act, arg, url);
    if (it >= 0) items[it].pop = pop;
    if (filled) {
        Op *o = rect(x + 4, y + 4, w, h, C_SH1);
        o->item = it;
        o->pop = pop;
    }
    Op *bg = rect(x, y, w, h, filled ? C_WHITE : C_DARK);
    bg->item = it;
    bg->pop = pop;
    Op *fr = frame(x, y, w, h, filled ? C_WHITE : C_BTNBRD, C_WHITE, it);
    fr->pop = pop;
    int first = nops;
    heading(s, x + 20, y + 16, w - 40, 2, filled ? C_DARK : C_WHITE, 0, 1, 0, 24);
    for (int i = first; i < nops; i++) {
        ops[i].item = it;
        ops[i].pop = pop;
    }
    Op *hl = halo(x, y, w, h, 0, 0, 1, it);
    hl->pop = pop;
    return it;
}

/* Site-style square control for the other releases deck. A native pixel
 * triangle avoids the double "<</>>" glyph and text-width inconsistencies. */
static int deck_arrow(float x, float y, int direction, double pop) {
    const float w = 48.f, h = 48.f;
    int it = item(x, y, w, h, A_DECK_ARROW, direction, NULL);
    if (it >= 0) items[it].pop = pop;
    Op *bg = rect(x, y, w, h, C_DARK);
    bg->item = it;
    bg->pop = pop;
    Op *fr = frame(x, y, w, h, C_BTNBRD, C_WHITE, it);
    fr->pop = pop;
    Op *arrow = op(OP_TRI, x + 16, y + 15, 16, 16);
    arrow->scale = direction > 0 ? 1 : 0;
    arrow->c = arrow->cf = C_WHITE;
    arrow->item = it;
    arrow->pop = pop;
    Op *glow = halo(x, y, w, h, 0, 0, 1, it);
    glow->pop = pop;
    return it;
}

/* ---------------------------------------------------------------- estado dos downloads */

typedef struct {
    int installed, update;
    char inst_ver[24];
    char tid[16]; /* VPK instalado: TitleID para o botão Abrir */
} DlStatus;
/* A beta can exist only in the private feed, with no catalog Download row.
 * Reserve a separate registry slot so a data or mod entry cannot hide it. */
#define BETA_REG_VPK 100
static int beta_installed(const Post *p,DlStatus *st){
 memset(st,0,sizeof(*st));
 RegEntry *r=reg_find(p->slug,BETA_REG_VPK);
 int nh=!strcmp(p->slug,"no-im-not-a-human");
 if(!r&&nh)r=reg_find(p->slug,0);
 if(!r&&!nh&&p->ndls)return 0;
 const char *saved=r&&r->kind==DL_VPK&&!strncmp(r->path,"ux0:app/",8)?r->path+8:"";
 const char *known=!strcmp(p->slug,"no-im-not-a-human")?"NHVT00001":p->notification_titleid;
 for(int i=0;i<2;i++){
  const char *id=i?known:saved;
  if(!lp_data_icon_title_valid(id)||!strcmp(id,"WFFS00042")||!strcmp(id,"WFFS90042"))continue;
  if(!strcmp(p->slug,"no-im-not-a-human")&&strcmp(id,known))continue;
  char path[96],ver[24]="",actual[16]="";
  snprintf(path,sizeof(path),"ux0:app/%s/sce_sys/param.sfo",id);
  if(sfo_get(path,"TITLE_ID",actual,sizeof(actual))||strcmp(actual,id)||sfo_get(path,"APP_VER",ver,sizeof(ver)))continue;
  snprintf(st->tid,sizeof(st->tid),"%s",id);
  snprintf(st->inst_ver,sizeof(st->inst_ver),"%s",ws_vpk_installed_version(ver,r?r->version:NULL,r?r->path:NULL,id));
  st->installed=1;return 1;
 }
 return 0;
}


/* Identify the active pack on disk, even if installed outside the Store or
 * registered against an older catalog index. Never hash hundreds of MB on UI. */
static int re4_download_texture_level(const Post *p, const Download *d) {
    if (d->type != DL_DATA || strcmp(p->slug, "resident-evil-4-livearea-manual"))
        return -1;
    return re4_texture_level(d->file);
}

static long long re4_regular_size(const char *path) {
    SceIoStat st;
    memset(&st, 0, sizeof(st));
    if (sceIoGetstat(path, &st) < 0 || !SCE_S_ISREG(st.st_mode)) return -1;
    return st.st_size;
}

static int re4_texture_installed(int level) {
    const char *pak = "ux0:data/re4gc/HD/hd.pak";
    const char *sum = "ux0:data/re4gc/HD/hd.pak.sum";
    const char *manifest = "ux0:data/re4gc/HD/manifest.tsv";
    /* An interrupted transaction must not advertise a partly installed pack. */
    if (fs_exists(WS_DL "/re4-backup")) return 0;
    if (level == 0)
        return re4_original_active(re4_regular_size("ux0:data/re4gc/data.pak") > 0,
                                  fs_exists(pak), fs_exists(sum), fs_exists(manifest));
    long long ps = re4_regular_size(pak), ss = re4_regular_size(sum), ms = re4_regular_size(manifest);
    if (!re4_texture_size_match(level, ps, ss, ms)) return 0;
    int size = 0;
    char *contents = fs_read(sum, &size);
    if (!contents || size != ss) { free(contents); return 0; }
    unsigned char digest[SHA256_DIGEST_LENGTH];
    char hex[65];
    SHA256((const unsigned char *)contents, (size_t)size, digest);
    free(contents);
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
        snprintf(hex + i * 2, 3, "%02x", digest[i]);
    return re4_texture_matches(level, ps, ss, ms, hex);
}

/* Estado de um download: o registro do que o app instalou (installed.txt) + o que existe no cartão.
 * Instalado por fora do app (VPK com o mesmo TitleID) também conta. */
static void dl_status(const Post *p, int idx, DlStatus *s) {
    const Download *d = &p->dls[idx];
    RegEntry *r = reg_find(p->slug, idx);
    memset(s, 0, sizeof(*s));
    int texture_level = re4_download_texture_level(p, d);
    if (texture_level >= 0) {
        s->installed = re4_texture_installed(texture_level);
        return; /* Never infer an active texture pack from installed.txt. */
    }
    if (d->type == DL_VPK) {
        char tid[16] = "";
        if (r && !strncmp(r->path, "ux0:app/", 8) && r->path[8]) snprintf(tid, sizeof(tid), "%s", r->path + 8);
        for (int i = 0; i <= d->ntids && !s->installed; i++) {
            const char *t = i == 0 ? tid : d->tids[i - 1];
            if (!t[0]) continue;
            char sfo[96], av[24] = "";
            snprintf(sfo, sizeof(sfo), "ux0:app/%s/sce_sys/param.sfo", t);
            if (sfo_get(sfo, "APP_VER", av, sizeof(av)) == 0) {
                s->installed = 1;
                snprintf(s->tid, sizeof(s->tid), "%s", t);
                /* Prefer the version registered by a successful Store VPK
                 * install when the package's APP_VER was not bumped. Verify
                 * matching TitleID/path first; otherwise keep real SFO. */
                const char *installed_version = ws_vpk_installed_version(
                    av,
                    r && r->kind == DL_VPK ? r->version : NULL,
                    r && r->kind == DL_VPK ? r->path : NULL,
                    t);
                snprintf(s->inst_ver, sizeof(s->inst_ver), "%s", installed_version);
            }
        }
    } else if (d->type == DL_TRANS) {
        for (int i = 0; i < d->ntids && !s->installed; i++) {
            char path[64], game[96];
            snprintf(path, sizeof(path), "ux0:rePatch/%s", d->tids[i]);
            s->installed = fs_is_dir(path);
            if (s->installed) {
                snprintf(game, sizeof(game), "ux0:app/%s/sce_sys/param.sfo", d->tids[i]);
                if (fs_exists(game)) snprintf(s->tid, sizeof(s->tid), "%s", d->tids[i]);
            }
        }
        if (s->installed && r) snprintf(s->inst_ver, sizeof(s->inst_ver), "%s", r->version);
    } else if (d->type == DL_TAI_PLUGIN) {
        s->installed=fs_exists("ur0:tai/DDTouchUI.suprx");
        if(s->installed && r)snprintf(s->inst_ver,sizeof(s->inst_ver),"%s",r->version);
    } else if (d->type == DL_APP_FILES) {
        /* O jogo base instalado não equivale à tradução aplicada. */
        if (r && d->ntids > 0 && fs_is_dir(r->path)) {
            char sfo[96];
            snprintf(sfo, sizeof(sfo), "ux0:app/%s/sce_sys/param.sfo", d->tids[0]);
            if (fs_exists(sfo)) {
                s->installed = 1;
                snprintf(s->tid, sizeof(s->tid), "%s", d->tids[0]);
                snprintf(s->inst_ver, sizeof(s->inst_ver), "%s", r->version);
            }
        }
    } else if (r && fs_exists(r->path)) {
        s->installed = 1;
        snprintf(s->inst_ver, sizeof(s->inst_ver), "%s", r->version);
    }
    if (s->installed && d->version[0] && s->inst_ver[0]) s->update = version_cmp(s->inst_ver, d->version) < 0;
}

/* plugin rePatch listado no config do taiHEN */
static int repatch_from_config(const char *config) {
    char *text = fs_read(config, NULL);
    if (!text) return 0;
    int found = 0;
    char *save = NULL;
    for (char *line = strtok_r(text, "\n", &save); line;
         line = strtok_r(NULL, "\n", &save)) {
        while (*line && isspace((unsigned char)*line)) line++;
        if (!*line || *line == '#' || *line == ';' || *line == '*') continue;
        char *end = line;
        while (*end && !isspace((unsigned char)*end) && *end != '#') end++;
        *end = 0;
        char path[260];
        snprintf(path, sizeof(path), "%s", line);
        for (char *c = path; *c; c++) *c = (char)tolower((unsigned char)*c);
        if (strstr(path, "repatch") && (strstr(path, ".skprx") || strstr(path, ".suprx"))
            && fs_exists(line)) { found = 1; break; }
    }
    free(text);
    return found;
}

static int repatch_plugin(void) {
    return repatch_from_config("ur0:tai/config.txt") ||
           repatch_from_config("ux0:tai/config.txt");
}

static void open_translation_confirm(int pi, int di) {
    if (pi < 0 || pi >= g_nposts || di < 0 || di >= g_posts[pi].ndls) return;
    const Download *dl = &g_posts[pi].dls[di];
    if (dl->type != DL_TRANS && dl->type != DL_APP_FILES) return;
    trans_confirm_post = pi;
    trans_confirm_dl = di;
    trans_confirm_mod = 0;
    trans_confirm_backup = 0;
    trans_confirm_app = dl->type == DL_APP_FILES;
    trans_confirm_base_missing = 0;
    trans_confirm_plugin = trans_confirm_app ? 1 : repatch_plugin();
    if (trans_confirm_app) {
        char game[96];
        snprintf(game, sizeof(game), "ux0:app/%s", dl->ntids ? dl->tids[0] : "?");
        trans_confirm_base_missing = !dl->ntids || !fs_is_dir(game);
        sfx("notice");
        return;
    }
    for (int i = 0; i < dl->ntids; i++) {
        char dir[80], bak[96];
        snprintf(dir, sizeof(dir), "ux0:rePatch/%s", dl->tids[i]);
        snprintf(bak, sizeof(bak), "%s_bkp", dir);
        if (fs_exists(dir)) trans_confirm_mod = 1;
        if (fs_exists(dir) && fs_exists(bak)) trans_confirm_backup = 1;
    }
    sfx("open");
}

static void open_plugin_advice(int pi, int di) {
    if (pi < 0 || pi >= g_nposts || di < 0 || di >= g_posts[pi].ndls) return;
    const Download *d = &g_posts[pi].dls[di];
    if(d->type != DL_TAI_PLUGIN &&
       (d->type != DL_VPK || !d->advisory_plugin || !d->advisory_plugin[0]))return;
    plugin_advice_post = pi;
    plugin_advice_dl = di;
    sfx("notice");
}

static void fmt_size(long long b, char *out, int n) {
    if (b <= 0) out[0] = 0;
    else if (b >= 1024LL * 1024 * 1024) snprintf(out, n, "%.1f GB", b / (1024.0 * 1024 * 1024));
    else if (b >= 1024 * 1024) snprintf(out, n, "%.1f MB", b / (1024.0 * 1024));
    else snprintf(out, n, "%lld KB", (b + 1023) / 1024);
}

/* ---------------------------------------------------------------- card */

#define CARD_W 288
#define COVER_W 280
#define COVER_H 158

/* Release/update is a yellow text suffix of the featured app title.
 * Never overlay it on navigation buttons or cards. */
static const char *feature_suffix(int kind) {
    return kind == 1 ? " - Release" : kind == 2 ? " - Update" : "";
}

/* Compute the same wrapped title height used by the renderer, reserving an
 * extra row only when the suffix cannot fit after the last title word. */
static int feature_title_rows(const char *name, int scale, float width, int kind) {
    char *lines[16], buf[2048];
    int n = wrap_title(name, scale, (int)width, lines, 16, buf, sizeof(buf));
    const char *suffix = feature_suffix(kind);
    if (n > 0 && suffix[0] &&
        title_width(lines[n - 1], scale) + 8 + title_width(suffix, 2) > width)
        n++;
    return n;
}

static float feature_title(const char *name, float x, float y, float width,
                           int scale, int kind, double pop) {
    char *lines[16], buf[2048];
    int n = wrap_title(name, scale, (int)width, lines, 16, buf, sizeof(buf));
    float line_h = scale * 8 + 12;
    for (int i = 0; i < n; i++) {
        Op *o = title(keep(lines[i]), x, y + i * line_h,
                      scale, C_WHITE, C_SHADOW);
        o->pop = pop;
    }
    const char *suffix = feature_suffix(kind);
    if (n > 0 && suffix[0]) {
        float sx = x + title_width(lines[n - 1], scale) + 8;
        float sy = y + (n - 1) * line_h + (scale > 2 ? 5 : 0);
        if (sx + title_width(suffix, 2) > x + width) {
            sx = x;
            sy = y + n * line_h;
            n++;
        }
        Op *o = title(keep(suffix), sx, sy, 2, C_GOLD, 0);
        o->pop = pop + .08; /* a subtle second pixel-art entrance */
    }
    return n * line_h;
}

static float card_height(int pi) {
    PostText *t = &g_posts[pi].t[lang];
    float h = 4 + COVER_H + 4 + 16;
    char tag[256];
    snprintf(tag, sizeof(tag), "%s", t->tag);
    upper_latin1(tag);
    h += para_lines(tag, CARD_W - 40, 2) * BODY_LINE + 10; /* tag */
    if (g_posts[pi].author && g_posts[pi].author[0]) {
        char by[128];
        snprintf(by, sizeof(by), "by: %s", g_posts[pi].author);
        h += para_lines(by, CARD_W - 56, 2) * BODY_LINE + 12 + 10;
    }
    h += heading_lines(t->title, 2, CARD_W - 40) * 24 + 10; /* título */
    h += para_lines(t->desc, CARD_W - 40, 6) * BODY_LINE + 10;
    h += BODY_LINE + 16 + 4;                               /* status */
    return h;
}

static void card(int pi, float x, float y, float h, double pop) {
    Post *p = &g_posts[pi];
    PostText *t = &p->t[lang];
    int it = item(x, y, CARD_W, h, A_POST, pi, NULL);
    if (it >= 0) items[it].pop = pop;
    int first = nops;
    rect(x, y, CARD_W, h, C_PANEL);
    if (g_posts[pi].cover) {
        Op *o = op(OP_TEX, x + 4, y + 4, COVER_W, COVER_H);
        o->image_kind = 1; o->image_index = pi;
        o->c = o->cf = C_WHITE;
    } else {
        rect(x + 4, y + 4, COVER_W, COVER_H, RGBA8(0x16, 0x16, 0x16, 0xFF));
        para(t->title, x + 16, y + 4 + COVER_H / 2 - BODY_LINE / 2, COVER_W - 24, C_MUTED, 1, 2, 0);
    }
    if (p->poll_id[0]) {
        const char *chip=poll_local_answered(p->poll_id)?
            (lang==LANG_PT?"RESPONDIDA":"ANSWERED"):
            (lang==LANG_PT?"ENQUETE":"POLL");
        float cw=body_width(chip)+22;
        rect(x+12,y+12,cw,28,RGBA8(0x06,0x06,0x06,0xE6));
        frame(x+12,y+12,cw,28,C_GOLD,C_GOLD,-1)->bold=2;
        body(chip,x+23,y+13,C_WHITE)->bold=1;
    }
    DlStatus beta_card;
    int has_beta=beta_installed(p,&beta_card);
    if (p->ndls||has_beta) {
        /* etiqueta no canto da capa: atualização disponível ou o tipo do download */
        const char *chip = has_beta?TXT(S_CHIP_INSTALLED):p->dls[0].type == DL_TRANS ? TXT(S_CHIP_TRANS) : (p->dls[0].type == DL_PLUGIN || p->dls[0].type == DL_TAI_PLUGIN) ? "Plugin" : "VPK";
        for (int i = 0; i < p->ndls; i++) {
            DlStatus s;
            dl_status(p, i, &s);
            if (s.update) chip = TXT(S_CHIP_UPDATE);
            else if (s.installed && chip != TXT(S_CHIP_UPDATE)) chip = TXT(S_CHIP_INSTALLED);
        }
        const char *c = keep_upper(chip);
        float cw = body_width(c) + 20;
        rect(x + 12, y + 12, cw, 28, RGBA8(0x06, 0x06, 0x06, 0xE6));
        frame(x + 12, y + 12, cw, 28, C_WHITE, C_WHITE, -1)->bold = 2; /* borda fina */
        Op *t = body(c, x + 22, y + 13, C_WHITE);
        t->bold = 1;
    }
    if (p->trophies) { /* só o troféu em pixel art no canto da capa (troféus nativos, NoTrpDrm) */
        Op *o = op(OP_TROPHY, x + 4 + COVER_W - 12 - 30, y + 12, 30, 30);
        o->scale = 3;
    }
    rect(x + 4, y + 4 + COVER_H, COVER_W, 4, C_LINE);
    float cy = y + 4 + COVER_H + 4 + 16;
    char tag[256];
    snprintf(tag, sizeof(tag), "%s", t->tag);
    upper_latin1(tag);
    cy += para(tag, x + 20, cy, CARD_W - 40, C_MUTED, 1, 2, 0) + 10;
    if (p->author && p->author[0]) {
        char by[128];
        snprintf(by, sizeof(by), "by: %s", p->author);
        float bh = para_lines(by, CARD_W - 56, 2) * BODY_LINE + 12;
        rect(x + 20, cy, CARD_W - 40, bh, RGBA8(0x19, 0x19, 0x19, 0xFF));
        frame(x + 20, cy, CARD_W - 40, bh, C_BORDER, C_BORDER, -1);
        para(by, x + 28, cy + 5, CARD_W - 56, C_WHITE, 1, 2, 0);
        cy += bh + 10;
    }
    cy += heading(t->title, x + 20, cy, CARD_W - 40, 2, C_WHITE, 0, 1, 0, 24) + 10;
    cy += para(t->desc, x + 20, cy, CARD_W - 40, C_SOFT, 1, 6, 0) + 10;
    para(t->status, x + 20, y + h - 4 - 16 - BODY_LINE, CARD_W - 40, C_WHITE, 1, 1, 1);
    frame(x, y, CARD_W, h, C_BORDER, C_WHITE, it);
    halo(x, y, CARD_W, h, 0, 0, 1, it);
    for (int i = first; i < nops; i++) {
        ops[i].item = it;
        ops[i].pop = pop;
    }
}

/* Grade de 3 colunas; devolve a altura usada. */
static float grid(const int *ids, int n, float y, double pop0, double step) {
    float yy = y;
    for (int r = 0; r < n; r += 3) {
        float h = 0;
        for (int c = 0; c < 3 && r + c < n; c++) {
            float ch = card_height(ids[r + c]);
            if (ch > h) h = ch;
        }
        for (int c = 0; c < 3 && r + c < n; c++)
            card(ids[r + c], 24 + c * (CARD_W + 24), yy, h, pop0 < 0 ? -1 : pop0 + (r + c) * step);
        yy += h + 36;
    }
    return yy - y - (n ? 36 : 0);
}

/* ---------------------------------------------------------------- topo e rodapé */

static const char *LOGO = "WOLFF'S STORE";
#define LOGO_SC 3                 /* letras do logo: 24 px (abre espaço para os nomes dos botões do topo) */
#define LOGO_X 112                /* x da primeira letra */
#define LOGO_STEP (8 * LOGO_SC)

/* colunas dos botões do topo (ícone com o nome embaixo), calculadas em header() */
static float hdr_x[5], hdr_w[5];
static const int HDR_ACTS[5] = {A_SYNC, A_DLS, A_SOUND, A_SETTINGS, A_SEARCH};
#define HDR_COL_W 72
#define HDR_GAP 10

static void hdr_label(int act, char *t, int n) {
    if (act == A_SYNC) {
        int running = sync_state() == SYNC_RUNNING;
        snprintf(t, n, "%s", TXT(running || now_s - sync_done_t < 1.2 ? S_SYNC_SHORT : S_LBL_SYNC));
    } else if (act == A_DLS) {
        int k = jobs_active();
        if (k) snprintf(t, n, "%s (%d)", TXT(S_LBL_DLS), k);
        else snprintf(t, n, "%s", TXT(S_LBL_DLS));
    } else if (act == A_SOUND) snprintf(t, n, "%s", TXT(S_LBL_AUDIO));
    else if (act == A_SETTINGS) snprintf(t, n, "%s", TXT(S_LBL_SETTINGS));
    else snprintf(t, n, "%s", TXT(S_LBL_SEARCH));
}

static double intro_pop(double k) { return started ? intro_t0 + k : 1e9; }
/* Na volta ao início os elementos entram de novo, mais rápido que na intro */
static double home_pop(double k_intro, double k_home) {
    if (started && home_t0 >= intro_t0 + T_DONE) return home_t0 + k_home;
    return intro_pop(k_intro);
}

static float header(void) {
    Op *o = op(OP_LOGO, 24, 16, 0, 68);
    o->pop = intro_pop(T_HEAD);
    o = rect(24, 108, 912, 4, C_LINE);
    o->pop = intro_pop(T_HEAD + .08);
    /* botões do topo: sincronizar, downloads, áudio (abre Música/Efeitos), configurações, pesquisa.
     * Cada um é uma coluna com o ícone e o nome centralizado embaixo; as colunas vêm da direita. */
    float right = 936;
    for (int i = 4; i >= 0; i--) {
        hdr_w[i] = HDR_COL_W;
        hdr_x[i] = right - hdr_w[i];
        right = hdr_x[i] - HDR_GAP;
    }
    for (int i = 0; i < 5; i++) {
        float bx = hdr_x[i] + (hdr_w[i] - BADGE) / 2, by = 18;
        int it = item(hdr_x[i], by, hdr_w[i], BADGE + 26, HDR_ACTS[i], 0, NULL);
        if (it >= 0) items[it].pop = intro_pop(T_UI);
        o = op(OP_BADGE, bx, by, BADGE, BADGE);
        o->scale = HDR_ACTS[i];
        o->item = it;
        o->pop = intro_pop(T_UI + i * .05);
        o = op(OP_HLABEL, hdr_x[i] + hdr_w[i] / 2, by + BADGE - 2, 0, 0);
        o->scale = HDR_ACTS[i];
        o->item = it;
        o->pop = intro_pop(T_UI + i * .05);
    }
    return 112;
}

static float footer(float y) {
    y += 56;
    rect(24, y, 912, 4, C_LINE);
    y += 40;
    const char *name = "WOLFF'S ROOM";
    float w = title_width(name, 4);
    int it = item(SCR_W / 2 - w / 2 - 8, y - 8, w + 24, 48, A_TOP, 0, NULL);
    Op *o = title(name, SCR_W / 2 - w / 2, y, 4, C_WHITE, 0);
    o->item = it;
    o->bold = 2; /* sombra dupla do logo: 4px #3a3a3a e 8px #1a1a1a */
    halo(SCR_W / 2 - w / 2 - 8, y - 8, w + 24, 48, 0, 0, 1, it);
    y += 56;
    y += para(TXT(S_SUBTITLE), 24, y, 912, C_MUTED, 1, 2, 0) + 8;
    y += para(TXT(S_COPY), 24, y, 912, RGBA8(0x7A, 0x7A, 0x7A, 0xFF), 1, 2, 0);
    y += 8 + para("Wolff's Store v" WS_VERSION, 24, y + 8, 912, RGBA8(0x5A, 0x5A, 0x5A, 0xFF), 1, 1, 0);
    return y + 64; /* espaço para a barra de dicas */
}

/* ================================================================ telas */

static void layout_begin(void) {
    nops = 0;
    nitems = 0;
    arena_used = 0;
}

/* Anima (pop) tudo o que foi criado desde 'first' que ainda não tem animação própria */
static void pop_range(int first, double at) {
    for (int i = first; i < nops; i++)
        if (ops[i].pop < 0) ops[i].pop = at;
}

static int find_item(int act, int arg) {
    for (int i = 0; i < nitems; i++)
        if (items[i].act == act && items[i].arg == arg) return i;
    return -1;
}

static double nav_pop(int i) {
    /* .wr-cat aparece em 4,7 / 4,8 / 4,9 / 5,0 s depois do start */
    return home_pop(T_NAV + i * 0.1, .42 + i * .06);
}

static const char *vita_github_url(const char *url, char *out, size_t cap);

static int featured_post_for_device(void) {
    int chosen=catalog_featured();
    if(chosen>=0 && chosen<g_nposts &&
       g_posts[chosen].poll_id[0] && poll_local_answered(g_posts[chosen].poll_id)) {
        for(int i=0;i<g_nposts;i++)
            if(!g_posts[i].poll_id[0] && g_posts[i].news_kind &&
               g_posts[i].cat != CAT_REVIEWS) return i;
        for(int i=0;i<g_nposts;i++)
            if(!g_posts[i].poll_id[0] && g_posts[i].cat != CAT_REVIEWS) return i;
    }
    return chosen;
}

static void build_home(void) {
    layout_begin();
    float y = header() + 32;
    Post *p = &g_posts[feat];
    PostText *t = &p->t[lang];

    /* palco: capa do destaque com TV, mosaico e texto digitado */
    float sx = 40, sw = 448, sh = 252, sy = y;
    op(OP_STAGE, sx, sy, sw, sh);
    int st = item(sx, sy, sw, sh, started ? A_POST : A_START, feat, NULL);
    (void)st;

    /* informações à direita */
    float ix = 528, iw = 408;
    double ip = home_pop(T_INFO, .3);
    char line[512];
    snprintf(line, sizeof(line), "%s \xb7 %s", t->tag, t->status);
    upper_latin1(line);
    /* a coluna precisa caber na altura do palco (o resto fica longe das categorias) */
    int tsc = feature_title_rows(t->title, 3, iw, p->news_kind) <= 2 ? 3 : 2, fl = 5;
    float th, total;
    for (;;) {
        th = feature_title_rows(t->title, tsc, iw, p->news_kind) * (tsc * 8 + 12);
        int n = para_lines(t->feature, iw, fl);
        total = BODY_LINE + 10 + (p->author && p->author[0] ? BODY_LINE + 8 : 0)
              + th + 10 + n * BODY_LINE + 16 + 48;
        if (total <= sh || (tsc == 2 && fl <= 2)) {
            fl = n;
            break;
        }
        if (tsc == 3) tsc = 2;
        else fl--;
    }
    float iy = sy + (sh - total) / 2;
    if (iy < sy) iy = sy;
    int first = nops;
    iy += para(line, ix, iy, iw, C_MUTED, 0, 1, 0) + 10;
    for (int i = first; i < nops; i++) ops[i].pop = ip;
    if (p->author && p->author[0]) {
        char by[128];
        snprintf(by, sizeof(by), "by: %s", p->author);
        first = nops;
        iy += para(by, ix, iy, iw, C_GOLD, 0, 2, 0) + 8;
        for (int i = first; i < nops; i++) ops[i].pop = ip + .04;
    }
    iy += feature_title(t->title, ix, iy, iw, tsc,
                        p->news_kind, ip + .08) + 10;
    first = nops;
    iy += para(t->feature, ix, iy, iw, C_SOFT, 0, fl, 0) + 16;
    for (int i = first; i < nops; i++) ops[i].pop = ip + 0.16;
    char poll_action[72];
    if (p->poll_id[0]) utf8_to_latin1(lang==LANG_PT ?
        "Participe agora!" : "Vote now!",poll_action,sizeof(poll_action));
    int b1 = button(p->poll_id[0] ? poll_action : TXT(S_DETAILS),
                    ix, iy, 0, 1, A_POST, feat, NULL, ip + 0.24);
    /* A source repository is not the same as a release VPK download. */
    const char *gh = NULL;
    for (int i = 0; i < t->nsrcs && !gh; i++) {
        const char *url = t->srcs[i].b;
        if (url && strstr(url, "github.com/") && !strstr(url, "/releases/download/"))
            gh = url;
    }
    for (int i = 0; i < t->nlinks && !gh; i++) {
        const char *url = t->links[i].b;
        if (url && strstr(url, "github.com/") && !strstr(url, "/releases/"))
            gh = url;
    }
    if (gh && b1 >= 0) {
        char mapped[520];
        const char *url = vita_github_url(gh, mapped, sizeof(mapped));
        button("GitHub", items[b1].x + items[b1].w + 16, iy, 0, 0,
               A_URL, 0, keep(url), ip + 0.32);
    }
    /* Last three updates use the traditional large cards. The deck below
     * displays ONLY older entries (4th onward), with no repeated posts. */
    y = sy + sh + 44;
    int latest_ids[3], latest_n = 0;
    int older_ids[DECK_LIMIT];
    deck_n = 0;
    for (int i = 0; i < g_nposts; i++) {
        if (i == feat || g_posts[i].poll_id[0] || g_posts[i].cat == CAT_REVIEWS) continue;
        if (latest_n < 3) latest_ids[latest_n++] = i;
        else if (deck_n < DECK_LIMIT) older_ids[deck_n++] = i;
        if (latest_n == 3 && deck_n == DECK_LIMIT) break;
    }
    if (latest_n) {
        int heading_first = nops;
        y += heading(TXT(S_LATEST3), 24, y, 912, 2, C_SOFT, 0, 1, 1, 24) + 24;
        for (int i = heading_first; i < nops; i++) ops[i].pop = nav_pop(0);
        y += grid(latest_ids, latest_n, y, nav_pop(0) + .05, .08) + 44;
    }

    /* Stored chronologically, so arrows advance 01 -> 02 -> 03.
     * Only the first five-card layout uses the special visual fan
     * 4 / 3 / 1 / 2 / 5; this does not shuffle the navigation order. */
    for (int i = 0; i < deck_n; ++i) {
        deck_order[i] = older_ids[i];
        deck_rank[i] = i + 1;
    }
    if (deck_n != deck_last_count || deck_pos >= deck_n) {
        deck_pos = 0;
        deck_last_count = deck_n;
    }
    deck_access_t0 = 1e9;
    if (deck_n) {
        /* The whole section begins only AFTER the first Home intro (T_DONE).
         * Do not let the deck/arrow/counter render or become touchable while
         * the logo/typewriter/CRT animation is running. Returning Home uses
         * the shorter existing re-entry timeline instead of replaying intro. */
        const double others_pop = home_pop(T_DONE + .12, .72);
        deck_access_t0 = others_pop;
        int heading_first = nops;
        char release_heading[48];
        utf8_to_latin1(lang == LANG_PT ? "Explore outros lançamentos" : "Explore other releases",
                       release_heading, sizeof(release_heading));
        y += heading(keep(release_heading),
                     24, y, 912, 2, C_SOFT, 0, 1, 1, 24) + 22;
        for (int i = heading_first; i < nops; i++) ops[i].pop = others_pop;

        const int visual[5] = {-2, 2, -1, 1, 0}; /* paint center LAST */
        const int small4[4] = {-2, 1, -1, 0};
        const int small3[3] = {-1, 1, 0};
        const int small2[2] = {1, 0};
        for (int v = 0; v < (deck_n >= 5 ? 5 : deck_n); ++v) {
            const int slot = deck_n >= 5 ? visual[v] :
                             deck_n == 4 ? small4[v] :
                             deck_n == 3 ? small3[v] :
                             deck_n == 2 ? small2[v] : 0;
            int di = (deck_pos + slot + deck_n) % deck_n;
            if (deck_pos == 0 && deck_n >= 5) {
                /* At first view, positions are 4,3,1,2,5. */
                if (slot == -2) di = 3;
                else if (slot == -1) di = 2;
                else if (slot == 0) di = 0;
                else if (slot == 1) di = 1;
                else if (slot == 2) di = 4;
            }
            const int pi = deck_order[di];
            float bx, by, bw, bh;
            switch (slot) {
            case -2: bx = 62; by = y + 56; bw = 188; bh = 222; break;
            case  2: bx = 710; by = y + 56; bw = 188; bh = 222; break;
            case -1: bx = 208; by = y + 35; bw = 248; bh = 264; break;
            case  1: bx = 504; by = y + 35; bw = 248; bh = 264; break;
            default: bx = 332; by = y + 10; bw = 296; bh = 306; break;
            }
            int it = item(bx, by, bw, bh, A_DECK_CARD, di, NULL);
            if (it >= 0) items[it].pop = others_pop + .04;
            Op *o = op(OP_DECK_CARD, bx, by, bw, bh);
            o->scale = pi;
            o->bold = slot + 2;
            o->item = it;
            o->pop = others_pop + .04;
        }
        y += 338;
        /* Square pixel-arrow buttons: same 4px borders, 48px height and
         * grayscale focus state as the site. */
        deck_arrow(340, y, -1, others_pop + .08);
        char counter[24];
        snprintf(counter, sizeof(counter), "%02d / %02d",
                 deck_rank[deck_pos], deck_n);
        int counter_first = nops;
        title(keep(counter), (SCR_W - title_width(counter, 2)) / 2,
              y + 16, 2, C_SOFT, 0);
        for (int i = counter_first; i < nops; i++)
            ops[i].pop = others_pop + .08;
        deck_arrow(572, y, 1, others_pop + .08);
        y += 48 + 32;
        int caption_first = nops;
        y += para(lang == LANG_PT
                 ? "Explore outros trabalhos finalizados ou em desenvolvimento..."
                 : "Explore other completed and in-development projects...",
                 24, y, 912, C_SOFT, 1, 2, 0) + 24;
        for (int i = caption_first; i < nops; i++)
            ops[i].pop = others_pop + .12;
    }

    /* categorias */
    float bw = (912 - 3 * 32) / 4.f;
    for (int c = 0; c < CAT_COUNT; c++) {
        float bx = 24 + c * (bw + 32);
        int it = item(bx, y, bw, 56, A_PEEK, c, NULL);
        if (it >= 0) items[it].pop = nav_pop(c);
        int sel = peek == c;
        int journal_alert = c == CAT_REVIEWS && journal_has_unread_news();
        Op *o = rect(bx, y, bw, 56, sel ? C_WHITE : C_BTN);
        o->item = it;
        o->pop = nav_pop(c);
        o = frame(bx, y, bw, 56, sel ? C_WHITE : C_BTNBRD, C_WHITE, it);
        o->pop = nav_pop(c);
        int f0 = nops;
        heading(TXT(S_CAT0 + c), bx + 4, y + 20, bw - 8, 2,
                sel ? C_DARK : journal_alert ? C_GOLD : C_WHITE, 0, 1, 1, 24);
        for (int i = f0; i < nops; i++) {
            if (journal_alert && !sel && ops[i].type == OP_TITLE)
                ops[i].bold = 3; /* special subtle gold pulse */
            ops[i].item = it;
            ops[i].pop = nav_pop(c);
        }
        o = halo(bx, y, bw, 56, 0, .75f, 1, it); /* .wr-sh-s: 75% parado, 100% com foco */
        o->pop = nav_pop(c);
    }
    y += 56;

    /* "Últimos em ..." */
    if (peek >= 0) {
        y += 48;
        char h[128];
        snprintf(h, sizeof(h), "%s %s", TXT(S_LATEST), TXT(S_CAT0 + peek));
        y += heading(h, 24, y, 912, 2, C_SOFT, 0, 1, 1, 24) + 24;
        int ids[3], n = 0, total = 0;
        for (int i = 0; i < g_nposts; i++)
            if (g_posts[i].cat == peek) {
                if (n < 3) ids[n++] = i;
                total++;
            }
        if (n) {
            y += grid(ids, n, y, peek_t0, 0.1) + 24;
        } else {
            y += para(TXT(S_NOTHING), 24, y, 912, C_MUTED, 1, 1, 0) + 24;
        }
        char all[64];
        snprintf(all, sizeof(all), "%s (%d)", TXT(S_SEE_ALL), total);
        float w = title_width(all, 2) + 48;
        button(all, SCR_W / 2 - w / 2, y, w, 1, A_ALL, peek, NULL, peek_t0 + .3);
        y += 48;
    }
    page_h = footer(y);
}

/* Barra de navegação das páginas internas: botão voltar à esquerda e o caminho (migalhas) ao lado. */
static float page_bar(float y, int act, const char *c1, const char *c2) {
    const char *lbl = keep_upper(TXT(S_BACK));
    float tw = title_width(lbl, 2), w = 20 + 16 + 12 + tw + 20, h = 48;
    int it = item(24, y, w, h, act, 0, NULL);
    int first = nops;
    rect(24, y, w, h, C_DARK);
    frame(24, y, w, h, C_BTNBRD, C_WHITE, it);
    Op *t = op(OP_TRI, 24 + 20, y + 16, 16, 16);
    t->c = C_WHITE;
    t->cf = C_WHITE;
    title(lbl, 24 + 20 + 16 + 12, y + 16, 2, C_WHITE, 0);
    for (int i = first; i < nops; i++) ops[i].item = it;
    halo(24, y, w, h, 0, 0, 1, it);
    /* migalhas: Início » categoria » projeto */
    char crumb[256];
    snprintf(crumb, sizeof(crumb), "%s \xbb %s%s%s", TXT(S_HOME), c1, c2 ? " \xbb " : "", c2 ? c2 : "");
    para(crumb, 24 + w + 24, y + 11, 936 - (24 + w + 24), C_MUTED, 0, 1, 0);
    return y + h;
}

/* Preserve the original post groups, but display Finalizados first. */
static const int cat_group_order[4] = {GRP_DONE, GRP_DOING, GRP_NEXT, GRP_OTHERS};
static const int cat_apps_order[4] = {SUB_APP, SUB_TOOL, SUB_MOD, SUB_PLUGIN};
static const int cat_journal_order[3] = {SUB_NEWS, SUB_REVIEW, SUB_POLL};

static int cat_section_count(int c) {
    return c == CAT_REVIEWS ? 3 : 4;
}
static int cat_section_key(int c, int slot) {
    if (slot < 0 || slot >= cat_section_count(c)) return -1;
    if (c == CAT_TOOLS) return cat_apps_order[slot];
    if (c == CAT_REVIEWS) return cat_journal_order[slot];
    return cat_group_order[slot];
}
static int cat_post_in_section(int c, int section, const Post *p) {
    int key = cat_section_key(c, section);
    return key >= 0 && p->cat == c &&
           ((c == CAT_TOOLS || c == CAT_REVIEWS) ? p->subcat == key : p->group == key);
}
static const char *cat_section_label(int c, int section) {
    static const char *en[] = {"Apps", "Tools", "Mods", "Plugins", "News", "Reviews", "Polls"};
    static const char *pt[] = {"Apps", "Ferramentas", "Modificações", "Plugins", "Notícias", "Reviews", "Enquetes"};
    int key = cat_section_key(c, section);
    if (key < 0) return "";
    if (c == CAT_TOOLS || c == CAT_REVIEWS) {
        char tmp[96];
        utf8_to_latin1(lang == LANG_PT ? pt[key] : en[key], tmp, sizeof(tmp));
        return keep(tmp);
    }
    return TXT(S_GRP0 + key);
}

/* Compact labels ONLY on the "Ver somente" controls. Category headings
 * preserve their full names, while the clickable filter tiles stay equal. */
static const char *cat_filter_label(int c, int section) {
    int key = cat_section_key(c, section);
    if (c == CAT_TOOLS && key == SUB_MOD) return "Mods";
    if (c != CAT_TOOLS && c != CAT_REVIEWS) {
        if (key == GRP_DOING) return lang == LANG_PT ? "Andamento" : "Progress";
        if (key == GRP_OTHERS) return lang == LANG_PT ? "Terceiros" : "Third-party";
    }
    return cat_section_label(c, section);
}

/* Beta-only filter is an independent view, not a public post group. */
#define CAT_FILTER_BETA 4
static int cat_has_beta_filter(int c){
#ifdef WS_BETA_TEST
    return c==CAT_PORTS||c==CAT_TOOLS;
#else
    (void)c;return 0;
#endif
}
static int cat_beta_match(int c,const Post *p){
#ifdef WS_BETA_TEST
    BetaProject bp;
    return p->cat==c&&beta_project(p->slug,&bp);
#else
    (void)c;(void)p;return 0;
#endif
}
static void build_cat(int c) {
    layout_begin();
    float y = page_bar(header() + 24, A_HOME, TXT(S_CAT0 + c), NULL) + 32;
    char h[64];
    snprintf(h, sizeof(h), "%s", TXT(S_CAT0 + c));
    upper_latin1(h);
    title(keep(h), 24, y, 4, C_WHITE, C_SHADOW);
    int total = 0;
    for (int i = 0; i < g_nposts; i++) total += g_posts[i].cat == c;
    char cnt[48];
    snprintf(cnt, sizeof(cnt), "%d %s", total, TXT(S_PROJECTS));
    para(cnt, 24, y + 4, 912, C_MUTED, 2, 1, 0);
    y += 56;
    rect(24, y, 912, 4, C_LINE);
    y += 4 + 26;
    y += heading(lang == LANG_PT ? "VER SOMENTE:" : "SHOW ONLY:",
                 24, y, 912, 2, C_SOFT, 0, 1, 1, 24) + 18;
    const int count = cat_section_count(c);
    /* Two uniform 344x48 tiles per row. The final odd tile (normally All
     * plus four sections = five buttons) is centered, not left-aligned. */
    const int columns = 2;
    const int total_buttons = count + 1 + cat_has_beta_filter(c);
    const float fw = 344.f, gap_x = 16.f, gap_y = 70.f;
    for (int slot = -1; slot < count + cat_has_beta_filter(c); ++slot) {
        int number = 0;
        for (int i = 0; i < g_nposts; ++i)
            if (slot < 0 ? g_posts[i].cat == c : slot==CAT_FILTER_BETA ? cat_beta_match(c,&g_posts[i]) : cat_post_in_section(c, slot, &g_posts[i]))
                ++number;
        char label[112];
        snprintf(label, sizeof(label), "%s (%d)",
                 slot < 0 ? (lang == LANG_PT ? "Todos" : "All") : slot==CAT_FILTER_BETA ? "Beta-test" : cat_filter_label(c, slot),
                 number);
        int position = slot + 1, row = position / columns;
        int row_remaining = total_buttons - row * columns;
        int row_count = row_remaining < columns ? row_remaining : columns;
        float row_w = row_count * fw + (row_count - 1) * gap_x;
        float row_left = (SCR_W - row_w) / 2.f;
        float fx = row_left + (position % columns) * (fw + gap_x);
        float fy = y + row * gap_y;
        button(label, fx, fy, fw, cat_filter[c] == slot,
               A_CAT_FILTER, slot, NULL, view_t0 + .08 + .035 * position);
    }
    y += ((total_buttons + columns - 1) / columns) * gap_y + 12.f;
    rect(24, y, 912, 4, C_LINE);
    y += 32;
    if(cat_has_beta_filter(c)&&cat_filter[c]==CAT_FILTER_BETA){
        int ids[MAX_POSTS],n=0;
        for(int i=0;i<g_nposts;i++)if(cat_beta_match(c,&g_posts[i]))ids[n++]=i;
        char gh[64];snprintf(gh,sizeof(gh),"BETA-TEST (%d)",n);
        y+=heading(gh,24,y,912,2,C_SOFT,0,1,1,24)+28;
        if(n)y+=grid(ids,n,y,view_t0+.12,.06);
        else y+=para(lang==LANG_PT?"Nenhum projeto beta autorizado nesta categoria.":"No authorized beta projects in this category.",24,y,912,C_MUTED,1,3,0);
        y+=44;
    }else
    for (int section = 0; section < count; ++section) {
        if (cat_filter[c] >= 0 && cat_filter[c] != section) continue;
        int ids[MAX_POSTS], n = 0;
        for (int i = 0; i < g_nposts; i++)
            if (cat_post_in_section(c, section, &g_posts[i])) ids[n++] = i;
        char gh[112];
        snprintf(gh, sizeof(gh), "%s (%d)", cat_section_label(c, section), n);
        y += heading(gh, 24, y, 912, 2, C_SOFT, 0, 1, 1, 24) + 28;
        if (n) y += grid(ids, n, y, view_t0 + .12 + section * .08, .06);
        else y += para(TXT(S_NOTHING), 24, y, 912, C_MUTED, 1, 1, 0);
        y += 44;
    }
    if (c == CAT_PORTS || c == CAT_TOOLS) {
        float w = title_width(keep_upper(TXT(S_REPOS)), 2) + 48;
        if (w > 912) w = 912;
        button(TXT(S_REPOS), SCR_W / 2 - w / 2, y, w, 0, A_URL, 0, "https://wolffsroom.github.io/WolffsStore/", -1);
        y += 48 + 24;
    }
    float bw = title_width(keep_upper(TXT(S_BACK_HOME)), 2) + 64;
    if (bw > 912) bw = 912;
    button(TXT(S_BACK_HOME), (SCR_W - bw) / 2, y, bw, 1, A_HOME, 0, NULL, -1);
    y += 48;
    page_h = footer(y);
}

/* Caixa da coluna lateral (.wr-sh-s com borda #5a5a5a). Desenha o fundo antes do conteúdo. */
static int box_begin(float x, float y, float w) {
    Op *o = rect(x, y, w, 10, C_PANEL);
    (void)o;
    return nops - 1;
}

static float box_end(int bg, float x, float y, float w, float bottom) {
    float h = bottom - y + 20;
    ops[bg].h = h;
    frame(x, y, w, h, C_BORDER, C_BORDER, -1);
    halo(x, y, w, h, 0, .75f, .75f, -1);
    return h;
}

static void section_title(const char *s, float x, float *y, float w) {
    *y += heading(s, x, *y, w, 2, C_WHITE, 0, 0, 1, 24) + 10;
    rect(x, *y, w, 4, C_LINE);
    *y += 4 + 12;
}

static vita2d_texture *load_cached_image(const char *path, int pixel) {
    size_t n = strlen(path);
    vita2d_texture *t = NULL;
    if (n > 5 && !strcasecmp(path + n - 5, ".webp")) {
        int size = 0, w = 0, h = 0;
        unsigned char *data = (unsigned char *)fs_read(path, &size);
        if (data && size > 0 && WebPGetInfo(data, size, &w, &h) &&
            w > 0 && h > 0 && w <= 2048 && h <= 2048) {
            unsigned char *rgba = WebPDecodeRGBA(data, size, &w, &h);
            if (rgba) { t = tex_from_rgba(rgba, w, h, pixel); WebPFree(rgba); }
        }
        free(data);
    } else if (n > 4 && !strcasecmp(path + n - 4, ".png")) {
        t = vita2d_load_PNG_file(path);
    } else {
        t = vita2d_load_JPEG_file(path);
    }
    if (t) vita2d_texture_set_filters(t,
        pixel ? SCE_GXM_TEXTURE_FILTER_POINT : SCE_GXM_TEXTURE_FILTER_LINEAR,
        pixel ? SCE_GXM_TEXTURE_FILTER_POINT : SCE_GXM_TEXTURE_FILTER_LINEAR);
    return t;
}

/* Cached artwork first, then the bundled .wrt; never wait for the network. */
static vita2d_texture *load_image(const char *rel, const char *slug, const char *wrt, int pixel) {
    vita2d_texture *t = NULL;
    if (rel && rel[0]) {
        char path[256];
        store_cache_path(rel, path, sizeof(path));
        if (fs_exists(path)) {
            t = load_cached_image(path, pixel);
        }
    }
    if (!t) {
        char path[160];
        snprintf(path, sizeof(path), "app0:data/posts/%s/%s", slug, wrt);
        t = tex_load(path, pixel);
    }
    return t;
}

static void free_viewer_image(void) {
    if (viewer_full_tex) {
        vita2d_wait_rendering_done();
        vita2d_free_texture(viewer_full_tex); viewer_full_tex=NULL;
    }
    viewer_full_index=viewer_full_failed=-1;
}
static void select_shot(int index) {
    free_viewer_image(); viewer=index;
}
static void update_viewer_image(void) {
    if (viewer<0 || viewer>=shot_count || view_post<0 || view_post>=g_nposts ||
        viewer_full_index==viewer || viewer_full_failed==viewer) return;
    const Post *p=&g_posts[view_post]; const char *rel=p->shot_full_url[viewer];
    if (!rel || !rel[0]) return;
    char path[256]; store_cache_path(rel,path,sizeof(path));
    if (!fs_exists(path)) {sync_request_image(rel);return;}
    vita2d_texture *texture=load_image(rel,p->slug,"",p->pixel);
    if (!texture) {viewer_full_failed=viewer;return;}
    if (vita2d_texture_get_width(texture)>960 || vita2d_texture_get_height(texture)>544) {
        vita2d_free_texture(texture); viewer_full_failed=viewer; return;
    }
    viewer_full_tex=texture; viewer_full_index=viewer;
}

static void free_shots(void) {
    free_viewer_image();
    memset(shot_tex,0,sizeof(shot_tex));
    shot_count = 0;
}

static void load_shots(int pi) {
    art_rebind=1;
    free_shots();
    shot_count = g_posts[pi].shots < 16 ? g_posts[pi].shots : 16;
    if (shot_count < 0) shot_count = 0;
    memset(shot_retry, 0, sizeof(shot_retry));
}

static int post_date_display(const char *iso, char *out, size_t len) {
    if (!iso || strlen(iso) != 10 || iso[4] != '-' || iso[7] != '-') return 0;
    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && (iso[i] < '0' || iso[i] > '9')) return 0;
    }
    int y, m, d;
    if (sscanf(iso, "%4d-%2d-%2d", &y, &m, &d) != 3 ||
        y < 1 || m < 1 || m > 12 || d < 1) return 0;
    static const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int last = days[m - 1] + (m == 2 && (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0)));
    if (d > last) return 0;
    if (lang == LANG_PT) snprintf(out, len, "%02d/%02d/%04d", d, m, y);
    else {
        static const char *months[] = {
            "January", "February", "March", "April", "May", "June",
            "July", "August", "September", "October", "November", "December"
        };
        snprintf(out, len, "%s %d, %d", months[m - 1], d, y);
    }
    return 1;
}

/* Fully native pixel-art bars for the closed community Poll result post.
 * Uses the same localized bars supplied by site metadata, in cached and
 * bundled catalogs, so no HTML renderer or web browser is needed. */
static float news_poll_result_chart(const PostText *t, float y) {
    const float bx=110.f, bw=740.f, left=138.f, iw=684.f;
    const int count=t->nbars<4?t->nbars:4;
    const float row_h=112.f, pad_top=72.f;
    const float full_h=pad_top+row_h*count+18.f;
    rect(bx+6,y+6,bw,full_h,C_SH1);
    rect(bx,y,bw,full_h,RGBA8(10,10,10,255));
    frame(bx,y,bw,full_h,C_BORDER,C_WHITE,-1);
    const char *heading_text=lang==LANG_PT?"RESULTADO FINAL":"FINAL RESULTS";
    heading(heading_text,bx+16,y+18,bw-32,2,C_WHITE,C_SHADOW,1,0,24);
    for(int i=0;i<count;i++) {
        const Pair *bar=&t->bars[i];
        int pct=bar->pct<0?0:bar->pct>100?100:bar->pct;
        const float yy=y+pad_top+i*row_h;
        const unsigned accent=(i==0)?RGBA8(255,0,51,255):C_WHITE;
        rect(left-8,yy-5,iw+16,row_h-7,RGBA8(i==0?30:19,10,14,255));
        frame(left-8,yy-5,iw+16,row_h-7,i==0?accent:C_BORDER,C_WHITE,-1);
        heading(bar->a,left,yy+4,iw,1,C_WHITE,0,1,0,21);
        rect(left+12,yy+37,iw-24,22,RGBA8(30,30,30,255));
        frame(left+12,yy+37,iw-24,22,C_BORDER,C_BORDER,-1);
        float fill=(iw-32)*pct/100.f;
        if(fill>0) {
            /* 12px block cadence, no interpolation, sharp old-school edges. */
            const int blocks=(int)(fill/12.f);
            for(int j=0;j<blocks;j++)
                rect(left+16+j*12,yy+41,10,14,accent);
        }
        char stats[72];
        snprintf(stats,sizeof(stats),"%s",bar->c);
        para(stats,left,yy+66,iw,C_SOFT,1,2,0);
    }
    return full_h+22.f;
}

/* Journal/News: brief feed-style native article, media and timestamp.
 * Separate from verbose release/port details. */
static void build_news(int pi) {
    Post *p = &g_posts[pi];
    PostText *t = &p->t[lang];
    layout_begin();
    float y = page_bar(header() + 24, A_BACK, TXT(S_CAT3), t->title) + 24;
    rect(80, y, 800, 5, C_LINE);
    y += 22;
    y += heading(t->title, 90, y, 780, 3, C_WHITE, C_SHADOW, 1, 0, 32) + 12;
    char stamp[54];
    if (post_date_display(p->updated[0] ? p->updated : p->date, stamp, sizeof(stamp)))
        y += para(stamp, 90, y, 780, C_MUTED, 0, 2, 0) + 20;
    if (t->about && t->about[0])
        y += para(t->about, 90, y, 780, C_TEXT, 0, 36, 0) + 18;
    const int is_poll_result=!strcmp(p->slug,"next-vita-project-poll-result");
    for (int j = 0; j < t->nblocks; j++) {
        Block *block = &t->blocks[j];
        if (is_poll_result && block->type == BLK_SEC &&
            (!strcmp(block->text,"Final results") ||
             !strcmp(block->text,"Resultado final"))) {
            if(t->nbars) y += news_poll_result_chart(t,y);
            continue;
        }
        if (block->type == BLK_SEC)
            y += heading(block->text, 90, y, 780, 2, C_SOFT, 0, 0, 1, 24) + 8;
        else if (block->type == BLK_ITEM) {
            rect(93, y + 9, 6, 6, C_GOLD);
            y += para(block->text, 112, y, 744, C_TEXT, 0, 16, 0) + 10;
        } else y += para(block->text, 90, y, 780, C_TEXT, 0, 20, 0) + 10;
    }
    if (g_posts[pi].cover) {
        float h = 780 * 9 / 16.f;
        rect(90, y, 780, h, C_DARK);
        Op *pic = op(OP_TEX, 94, y + 4, 772, h - 8);
        pic->image_kind = 1; pic->image_index = pi;
        frame(90, y, 780, h, C_BORDER, C_WHITE, -1);
        y += h + 24;
    }
    if (shot_count) {
        const float sw=382, sh=214;
        for (int j=0; j<shot_count; j++) {
            const float x=90 + (j % 2) * 398;
            const float py=y + (j/2) * (sh+18);
            int it=item(x,py,sw,sh,A_SHOT,j,NULL);
            int first_shot_op=nops;
            rect(x,py,sw,sh,C_DARK);
            Op *pic=op(OP_TEX,x+4,py+4,sw-8,sh-8);
            pic->image_kind = 2; pic->image_index = j;
            frame(x,py,sw,sh,C_BORDER,C_WHITE,it);
            for(int oi=first_shot_op;oi<nops;++oi)ops[oi].item=it;
        }
        y += ((shot_count+1)/2) * (sh+18) + 4;
    }
    if (p->video_file || p->video) {
        y += heading(TXT(S_VIDEO),90,y,780,2,C_SOFT,0,0,1,24) + 18;
        int it = p->video_file
            ? item(90,y,780,250,A_VIDEO,pi,NULL)
            : item(90,y,780,250,A_URL,0,p->video);
        rect(90,y,780,250,C_DARK);
        if (g_posts[pi].cover) {
            Op *o=op(OP_TEX,94,y+4,772,242);
            o->image_kind = 1; o->image_index = pi;
        }
        frame(90,y,780,250,C_BORDER,C_WHITE,it);
        op(OP_PLAY,448,y+83,64,64);
        y += 270;
    }
    rect(80,y,800,5,C_LINE);
    page_h=footer(y+28);
}

static void build_poll(int pi) {
    Post *p=&g_posts[pi];
    PollState ps;
    poll_state(&ps);
    /* The official results embedded in the synced catalog override the Vita
     * clock, which can be incorrect or unset on homebrew consoles. */
    const int ended=p->poll_closed || poll_local_ended(p->poll_ends_at);
    poll_box_page_y = -1.f;
    poll_receipt_page_y = -1.f;
    layout_begin();
    float y=page_bar(header()+24,A_BACK,TXT(S_CAT3),p->t[lang].title)+28;
    char title_text[144];
    snprintf(title_text,sizeof(title_text),"%s",
        lang==LANG_PT ? "ENQUETE!" : "POLL!");
    y+=heading(title_text,24,y,912,4,C_WHITE,C_SHADOW,1,0,48)+24;
    const char *poll_question = lang==LANG_EN && p->poll_question_en[0]
        ? p->poll_question_en : p->poll_question;
    y+=para(poll_question,24,y,912,C_WHITE,0,5,1)+24;
    char time_label[96];
    char countdown_utf8[96];
    if (ended) {
        snprintf(countdown_utf8,sizeof(countdown_utf8),"%s",
                 lang==LANG_PT ? "Votação encerrada!" : "Poll ended!");
    } else snprintf(countdown_utf8,sizeof(countdown_utf8),
             lang==LANG_PT ? "Resultado sairá em %d dia(s)" : "Results in %d day(s)",
             poll_days_remaining(p->poll_ends_at));
    utf8_to_latin1(countdown_utf8,time_label,sizeof(time_label));
    /* The receipt has its countdown beneath the thank-you message. */
    const int matched_before_layout=strcmp(ps.id,p->poll_id)==0;
    const int answered_before_layout=matched_before_layout ? ps.answered :
                                     poll_local_answered(p->poll_id);
    if (!answered_before_layout || ended)
        y+=para(time_label,24,y,912,C_MUTED,1,2,0)+16;
    /* The poll's own cover appears centered before its voting options. */
    if (g_posts[pi].cover) {
        y += 18;
        /* Same pixel-card treatment as Home: offset square shadow, a 4px
         * black mat and stepped white border corners (no smooth rounding). */
        rect(184,y+8,608,346,C_SH1);
        rect(176,y,608,346,C_DARK);
        Op *cover = op(OP_TEX,184,y+8,592,330);
        cover->image_kind = 1; cover->image_index = pi;
        frame(176,y,608,346,C_WHITE,C_WHITE,-1);
        frame(180,y+4,600,338,C_BORDER,C_WHITE,-1);
        /* Four 8-bit cut-corner accents give the frame its low-pixel shape. */
        rect(176,y,8,8,C_DARK);
        rect(776,y,8,8,C_DARK);
        rect(176,y+338,8,8,C_DARK);
        rect(776,y+338,8,8,C_DARK);
        y += 346 + 28;
    }
    rect(24,y,912,4,C_LINE);
    y+=24;
    int matched=strcmp(ps.id,p->poll_id)==0;
    int answered=matched ? ps.answered : poll_local_answered(p->poll_id);
    /* Once the player submits, hide the options throughout the pending POST.
     * A failed request restores them for a safe, explicit retry. */
    const int submitting = matched && ps.busy && poll_anim_post == pi;
    if(ended) {
        const char *heading_text=lang==LANG_PT?"RESULTADOS":"RESULTS";
        y+=heading(heading_text,24,y,912,3,C_SOFT,0,0,1,32)+20;
        if((matched && ps.results_ready) || p->poll_has_counts) {
            const int use_live=matched && ps.results_ready;
            const int total=use_live ? ps.total : p->poll_total;
            const int *votes=use_live ? ps.votes : p->poll_votes;
            for(int i=0;i<p->poll_count;i++) {
                int pct=total ? (votes[i]*100+total/2)/total : 0;
                char label[172], right[24];
                const char *choice_label = lang==LANG_EN && p->poll_options_en[i][0]
                    ? p->poll_options_en[i] : p->poll_options[i];
                snprintf(label,sizeof(label),"%s%s",choice_label,
                         ps.selected==i ? (lang==LANG_PT?" * SUA ESCOLHA":" * YOUR CHOICE") : "");
                snprintf(right,sizeof(right),"%d%%",pct);
                body(keep(label),24,y,ps.selected==i ? C_GOLD : C_WHITE);
                title(keep(right),844,y,2,C_GOLD,0);
                y+=32;
                Op *bar=op(OP_BAR,24,y,912,24);
                bar->scale=pct;
                bar->bold=3; /* animate result fill from 0% on opening */
                bar->pop=view_t0+.08+i*.15;
                y+=56;
            }
        } else {
            y+=para(!poll_api_ready()
                     ? (lang==LANG_PT ? "Resultados indisponíveis: servidor não configurado." :
                                         "Results unavailable: backend not configured.")
                     : (matched && ps.error)
                     ? (lang==LANG_PT ? "Falha ao obter resultados. Tente abrir novamente." :
                                         "Unable to load results. Reopen the poll to retry.")
                     : (lang==LANG_PT ? "Carregando resultados..." : "Loading results..."),
                     24,y,912,C_MUTED,0,4,0)+16;
        }
    } else if(answered) {
        /* A recorded vote is a clean receipt. Stop drawing the ballot box
         * and the floating paper as soon as the server confirms success. */
        poll_receipt_page_y = y;
        const int just_confirmed =
            poll_anim_post == pi && poll_success_t0 >= 0 &&
            now_s - poll_success_t0 < 2.2;
        if (just_confirmed)
            y+=heading(lang==LANG_PT?"VOTO PROCESSADO!":"VOTE PROCESSED!",
                       24,y,912,3,C_GOLD,0,1,1,36)+20;
        char thanks[112];
        utf8_to_latin1(lang==LANG_PT ? "Obrigado por participar!" :
                       "Thank you for participating!",thanks,sizeof(thanks));
        y+=para(thanks,24,y,912,C_WHITE,1,3,1)+18;
        y+=para(time_label,24,y,912,C_SOFT,1,2,0)+42;
    } else {
        if (!submitting) {
            char poll_prompt[128];
            utf8_to_latin1(lang==LANG_PT ? "Escolha uma opção:" : "Choose one option:",
                           poll_prompt,sizeof(poll_prompt));
            y+=para(poll_prompt,24,y,912,C_SOFT,0,2,0)+18;
            for(int i=0;i<p->poll_count;i++) {
                char label[178];
                /* Selection is represented by the filled pixel button itself. */
                const char *choice_label = lang==LANG_EN && p->poll_options_en[i][0]
                ? p->poll_options_en[i] : p->poll_options[i];
            snprintf(label,sizeof(label),"%s",choice_label);
                int button_id=button(keep(label),24,y,912,poll_selected==i,
                                     A_POLL_CHOOSE,i,NULL,view_t0+.07+i*.09);
                y+=(button_id>=0?items[button_id].h:48)+16;
            }
        }
        if(!submitting && matched && ps.error) {
            char msg[192];
            if (ps.http_status > 0)
                snprintf(msg,sizeof(msg),lang==LANG_PT?
                         "Falha ao votar (HTTP %d). Tente novamente.":
                         "Vote failed (HTTP %d). Please retry.",ps.http_status);
            else if (ps.error_detail[0])
                snprintf(msg,sizeof(msg),lang==LANG_PT?
                         "Erro de conexão HTTPS: %.110s":
                         "HTTPS connection error: %.110s",ps.error_detail);
            else snprintf(msg,sizeof(msg),"%s",lang==LANG_PT?
                         "Falha ao conectar ao serviço. Tente novamente.":
                         "Could not connect to voting service. Retry.");
            char localized[192];
            utf8_to_latin1(msg,localized,sizeof(localized));
            y+=para(localized,24,y,912,C_MUTED,0,4,0)+18;
        }
        y += 24;
        if (submitting) {
            int button_id=button(lang==LANG_PT?"CONFIRMANDO...":"CONFIRMING...",
                                 308,y,344,0,A_POLL_SEND,-1,NULL,view_t0+.45);
            if(button_id>=0)items[button_id].act=-1;
            y+=(button_id>=0?items[button_id].h:48)+16;
        } else if (poll_selected >= 0 && poll_api_ready() && !(matched && ps.busy)) {
            int button_id=button(lang==LANG_PT?"CONFIRMAR VOTO":"CONFIRM VOTE",
                                  308,y,344,1,A_POLL_SEND,0,NULL,view_t0+.45);
            y+=(button_id>=0?items[button_id].h:48)+16;
        } else if(!poll_api_ready()) {
            char missing_api[128];
            utf8_to_latin1(lang==LANG_PT?
                           "Votação indisponível: servidor não configurado.":
                           "Voting unavailable: backend not configured.",
                           missing_api,sizeof(missing_api));
            y+=para(missing_api,24,y,912,C_MUTED,0,4,0)+16;
        } else if (matched && ps.busy) {
            y += 12;
        } else {
            char select_hint[160];
            utf8_to_latin1(lang==LANG_PT?"Selecione uma opção para confirmar o voto.":
                           "Select an option to confirm your vote.",
                           select_hint,sizeof(select_hint));
            y+=para(select_hint,24,y,912,C_MUTED,1,2,0)+12;
        }
        /* Reserve an actual paper-sized vertical lane BETWEEN the button
         * and the ballot box. At box top -126 the 121px paper never overlaps
         * the 48px confirmation button: >50px clear space stays visible. */
        poll_box_page_y = y + 172;
        if (poll_box_tex) {
            Op *box=op(OP_TEX,376,poll_box_page_y,208,163);
            box->tex=poll_box_tex;
            box->pop=view_t0+.45;
        }
        y = poll_box_page_y + 163 + 14;
    }
    y+=32;
    rect(24,y,912,4,C_LINE);
    y+=20;
    y+=para(lang==LANG_PT?
            "Privacidade: somente um identificador derivado por hash sai do Vita.":
            "Privacy: only a hashed device pseudonym leaves your Vita.",
            24,y,912,C_MUTED,0,3,0)+12;
    page_h=footer(y);
}

static void build_post(int pi) {
    if(pi>=0 && pi<g_nposts && g_posts[pi].poll_id[0]) {
        build_poll(pi);
        return;
    }
    if(pi>=0 && pi<g_nposts && g_posts[pi].cat==CAT_REVIEWS &&
       g_posts[pi].subcat==SUB_NEWS) {
        build_news(pi);
        return;
    }
    layout_begin();
    Post *p = &g_posts[pi];
    PostText *t = &p->t[lang];
    float y = page_bar(header() + 24, A_BACK, TXT(S_CAT0 + p->cat), t->title) + 32;
    y += heading(t->title, 24, y, 912, 4, C_WHITE, C_SHADOW, 1, 0, 48) + 8;
    char line[512];
    snprintf(line, sizeof(line), "%s \xb7 %s", t->tag, t->status);
    upper_latin1(line);
    y += para(line, 24, y, 912, C_MUTED, 1, 2, 0) + 12;
    char published[40], updated[40];
    if (post_date_display(p->date, published, sizeof(published))) {
        snprintf(line, sizeof(line), "%s: %s", TXT(S_POST_PUBLISHED), published);
        if (post_date_display(p->updated, updated, sizeof(updated))) {
            size_t used = strlen(line);
            snprintf(line + used, sizeof(line) - used, "  \xb7  %s: %s", TXT(S_POST_UPDATED), updated);
        }
        y += para(line, 24, y, 912, C_MUTED, 1, 3, 0) + 16;
    } else y += 4;
    rect(24, y, 912, 4, C_LINE);
    y += 4 + 28;

    pop_range(0, view_t0 + .05);
    /* coluna principal */
    int first_left = nops;
    float lx = 24, lw = 560, ly = y;
    if (g_posts[pi].cover) {
        float ch = (lw - 8) * 9 / 16;
        rect(lx, ly, lw, ch + 8, C_WHITE);
        Op *o = op(OP_TEX, lx + 4, ly + 4, lw - 8, ch);
        o->image_kind = 1; o->image_index = pi;
        halo(lx, ly, lw, ch + 8, 0, .75f, .75f, -1);
        ly += ch + 8 + 28;
    }
    if (t->about[0]) ly += para(t->about, lx, ly, lw, RGBA8(0xE0, 0xE0, 0xE0, 0xFF), 0, 64, 0) + 28;
    for (int b = 0; b < t->nblocks; b++) {
        Block *k = &t->blocks[b];
        if (k->type == BLK_SEC) {
            if (b) ly += 16;
            section_title(k->text, lx, &ly, lw);
        } else if (k->type == BLK_PARA) {
            ly += para(k->text, lx, ly, lw, C_TEXT, 0, 64, 0) + 8;
        } else {
            rect(lx + 4, ly + 10, 6, 6, C_TEXT); /* list-style: square */
            ly += para(k->text, lx + 22, ly, lw - 22, C_TEXT, 0, 64, 0) + 6;
        }
    }
    if (shot_count) {
        ly += 22;
        section_title(TXT(S_SHOTS), lx, &ly, lw);
        float sw = (lw - 16) / 2, sh = (sw - 8) * 9 / 16 + 8;
        for (int i = 0; i < shot_count; i++) {
            float x = lx + (i % 2) * (sw + 16), yy = ly + (i / 2) * (sh + 16);
            int it = item(x, yy, sw, sh, A_SHOT, i, NULL);
            int first_shot_op=nops;
            rect(x, yy, sw, sh, RGBA8(0, 0, 0, 0xFF));
            Op *o = op(OP_TEX, x + 4, yy + 4, sw - 8, sh - 8);
            o->image_kind = 2; o->image_index = i;
            frame(x, yy, sw, sh, C_BORDER, C_WHITE, it);
            halo(x, yy, sw, sh, 0, 0, 1, it);
            for(int oi=first_shot_op;oi<nops;++oi)ops[oi].item=it;
        }
        ly += ((shot_count + 1) / 2) * (sh + 16) - 16;
    }
    if (p->video || p->video_file) {
        ly += 28;
        section_title(TXT(S_VIDEO), lx, &ly, lw);
        float vh = (lw - 8) * 9 / 16 + 8;
        int it = p->video_file ? item(lx, ly, lw, vh, A_VIDEO, pi, NULL) : item(lx, ly, lw, vh, A_URL, 0, p->video);
        rect(lx, ly, lw, vh, RGBA8(0, 0, 0, 0xFF));
        if (g_posts[pi].cover) {
            Op *o = op(OP_TEX, lx + 4, ly + 4, lw - 8, vh - 8);
            o->image_kind = 1; o->image_index = pi;
            o->c = o->cf = RGBA8(0xFF, 0xFF, 0xFF, 0x73); /* opacity .45 */
        }
        frame(lx, ly, lw, vh, C_WHITE, C_WHITE, it);
        op(OP_PLAY, lx + lw / 2 - 32, ly + vh / 2 - 52, 64, 64);
        const char *w = keep_upper(TXT(p->video_file ? S_WATCH_APP : S_WATCH));
        float ww = title_width(w, 2);
        title(w, lx + lw / 2 - ww / 2 + 4, ly + vh / 2 + 32 + 4, 2, RGBA8(0, 0, 0, 0xFF), 0);
        title(w, lx + lw / 2 - ww / 2, ly + vh / 2 + 32, 2, C_WHITE, 0);
        halo(lx, ly, lw, vh, 0, 0, 1, it);
        ly += vh + 12;
        ly += para(TXT(p->video_file ? S_VIDEO_NOTE_APP : S_VIDEO_NOTE), lx, ly, lw, C_MUTED, 0, 3, 0);
    }

    pop_range(first_left, view_t0 + .15);
    /* coluna lateral: cada caixa entra um pouco depois da outra */
    double box_pop = view_t0 + .25;
    float rx = 616, rw = 320, ry = y, in = 20;
    if (p->ndls) {
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in, iw = rw - 2 * in;
        yy += heading(TXT(S_DOWNLOADS), rx + in, yy, iw, 2, C_WHITE, 0, 0, 1, 24) + 16;
        int special_re4=0;
        for (int i=0;i<p->ndls;++i)
            if (p->dls[i].type==DL_DATA && p->dls[i].re4_mode) {special_re4=1;break;}
        if (background_downloads && special_re4) {
            char note[128];
            utf8_to_latin1(lang==LANG_PT ? "Dados e texturas do RE4 são instalados na loja." :
                "RE4 data and textures are installed in the store.",note,sizeof(note));
            yy+=para(note,rx+in,yy,iw,C_MUTED,0,3,0)+12;
        }
        int plug = -1;
        for (int i = 0; i < p->ndls; i++) {
            Download *d = &p->dls[i];
            DlStatus st;
            dl_status(p, i, &st);
            int texture_level = re4_download_texture_level(p, d);
            if (i) {
                rect(rx + in, yy, iw, 4, C_LINE);
                yy += 4 + 14;
            }
            yy += para(d->name, rx + in, yy, iw, C_WHITE, 0, 3, 1);
            char meta[96], sz[24];
            fmt_size(d->size, sz, sizeof(sz));
            snprintf(meta, sizeof(meta), "%s%s%s%s", d->version[0] ? "v" : "", d->version, d->version[0] && sz[0] ? " \xb7 " : "", sz);
            if (meta[0]) yy += para(meta, rx + in, yy, iw, C_MUTED, 0, 1, 0);
            if (st.installed) {
                /* Instalado v1.3 · Atualizado  /  Instalado v1.3 · Nova versão: v1.4 */
                char iv[128];
                if (st.inst_ver[0]) snprintf(iv, sizeof(iv), "%s%s", TXT(S_INSTALLED_V), st.inst_ver);
                else if (texture_level >= 0)
                    snprintf(iv, sizeof(iv), "%s", lang == LANG_PT ? "Instalado / Ativo" : "Installed / Active");
                else snprintf(iv, sizeof(iv), "%s", TXT(S_ST_INSTALLED));
                if (st.update) snprintf(iv + strlen(iv), sizeof(iv) - strlen(iv), " \xb7 %s%s", TXT(S_ST_NEWVER), d->version);
                else if (st.inst_ver[0] && d->version[0]) snprintf(iv + strlen(iv), sizeof(iv) - strlen(iv), " \xb7 %s", TXT(S_ST_UPTODATE));
                yy += para(iv, rx + in, yy, iw, st.update ? C_WHITE : C_MUTED, 0, 2, st.update);
            }
            yy += 10;
            const char *label = st.update ? TXT(S_DL_UPDATE)
                              : d->type == DL_VPK ? (st.installed ? TXT(S_DL_REINSTALL) : TXT(S_DL_INSTALL))
                              : d->type == DL_TAI_PLUGIN
                              ? (st.installed ? TXT(S_DL_REINSTALL) : TXT(S_DL_INSTALL))
                              : d->type == DL_TRANS || d->type == DL_APP_FILES
                              ? (st.installed ? TXT(S_DL_TRANS_RE) : TXT(S_DL_TRANS))
                              : d->type == DL_DATA ? (texture_level == 0 ? (lang == LANG_PT ? "Restaurar originais" : "Restore original")
                                  : texture_level > 0 ? (st.installed ? (lang == LANG_PT ? "Reinstalar texturas" : "Reinstall textures")
                                      : (lang == LANG_PT ? "Instalar texturas" : "Install textures"))
                                  : TXT(S_DL_DATA))
                                                    : TXT(S_DL_GET);
            if (st.installed && st.tid[0]) { /* baixado e instalado: Abrir primeiro */
                int ob = button(TXT(S_OPEN_APP), rx + in, yy, iw, !st.update, A_LAUNCH, i, NULL, -1);
                if (ob >= 0) yy += items[ob].h + 12;
            }
            int it = -1;
            if (!(texture_level == 0 && st.installed))
                it = button(label, rx + in, yy, iw, !(st.installed && (st.tid[0] || texture_level > 0)) || st.update, A_DL, i, NULL, -1);
            if (it >= 0) {
                Op *o = op(OP_DLJOB, items[it].x, items[it].y, items[it].w, items[it].h);
                o->scale = i;
                o->s = p->slug;
                o->item = it;
                yy += items[it].h + 14;
            }
            if(ws_bg_supported(d) && background_downloads){
                yy+=para(lang==LANG_PT?"Ao baixar, escolha Na Loja ou Segundo plano.":"When downloading, choose In Store or In background.",rx+in,yy,iw,C_MUTED,0,2,0)+8;

            }
            if (d->type == DL_VPK && d->needs_data) {
                op(OP_WARN, rx + in, yy + 2, 20, 20);
                yy += para(TXT(S_DATA_WARN), rx + in + 28, yy, iw - 28, C_TEXT, 0, 6, 0) + 10;
                if (d->instr[0]) {
                    int b = button(TXT(S_INSTR), rx + in, yy, iw, 0, A_URL, 0, d->instr, -1);
                    if (b >= 0) yy += items[b].h + 14;
                }
            } else if (d->type == DL_TRANS) {
                char to[160];
                snprintf(to, sizeof(to), "%s ux0:rePatch/%s%s", TXT(S_TRANS_TO), d->ntids ? d->tids[0] : "?", d->ntids > 1 ? " (+)" : "");
                yy += para(to, rx + in, yy, iw, C_MUTED, 0, 3, 0) + 6;
                if (plug < 0) plug = repatch_plugin();
                if (!plug) {
                    op(OP_WARN, rx + in, yy + 2, 20, 20);
                    yy += para(TXT(S_REPATCH_NO), rx + in + 28, yy, iw - 28, C_TEXT, 0, 4, 0) + 10;
                } else {
                    yy += para(TXT(S_REPATCH_OK), rx + in, yy, iw, C_MUTED, 0, 2, 0) + 10;
                }
            } else if (d->type == DL_APP_FILES) {
                char to[128];
                snprintf(to, sizeof(to), "ux0:app/%s/", d->ntids ? d->tids[0] : "?");
                yy += para(to, rx + in, yy, iw, C_MUTED, 0, 2, 0) + 8;
                op(OP_WARN, rx + in, yy + 2, 20, 20);
                yy += para(TXT(S_APP_LIVEAREA), rx + in + 28, yy, iw - 28, C_TEXT, 0, 5, 0) + 10;
            } else if (d->type == DL_DATA) {
                yy += para(TXT(S_DATA_TO), rx + in, yy, iw, C_MUTED, 0, 3, 0) + 10;
            } else if (d->type == DL_TAI_PLUGIN) {
                const char *notice=lang==LANG_PT
                    ? "Backup do taiHEN; instala em ur0:tai. Reinicie o jogo."
                    : "Backs up taiHEN; installs to ur0:tai. Restart the game.";
                yy += para(notice, rx + in, yy, iw, C_TEXT, 0, 4, 0) + 10;
            } else if (d->type == DL_PLUGIN || d->type == DL_FILE) {
                const char *notice=d->type==DL_PLUGIN
                    ? (lang==LANG_PT ? "Arquivo em ux0:Downloads/Plugins." : "Saved to ux0:Downloads/Plugins.")
                    : TXT(S_PLUGIN_NOTE);
                yy += para(notice, rx + in, yy, iw, C_TEXT, 0, 4, 0) + 10;
                if (d->instr[0]) {
                    int b = button(TXT(S_INSTR), rx + in, yy, iw, 0, A_URL, 0, d->instr, -1);
                    if (b >= 0) yy += items[b].h + 14;
                }
            }
        }
        ry += box_end(bg, rx, ry, rw, yy - 14) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
    /* Download links get the same priority as native install buttons:
     * always the first side box, before Details and progress metrics. */
    if (!p->ndls && t->nlinks) {
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in;
        yy += heading(TXT(S_DOWNLOADS), rx + in, yy, rw - 2 * in, 2, C_WHITE, 0, 0, 1, 24) + 16;
        int nh_files=0;
        for (int i = 0; i < t->nlinks; i++) {
            int action=A_URL,arg=0;
#ifdef WS_BETA_TEST
            int native=nh_public_link_type(p->slug,t->links[i].b);
            if(native>=0){action=A_NH_PUBLIC;arg=native;nh_files|=1<<native;}
#endif
            int it = button(t->links[i].a, rx + in, yy, rw - 2 * in, i == 0, action, arg, t->links[i].b, -1);
            yy += (it >= 0 ? items[it].h : 48) + 12;
        }
#ifdef WS_BETA_TEST
        if(nh_files&1){
            DlStatus b;
            if(beta_installed(p,&b)){
                char line[96];snprintf(line,sizeof(line),"%s%s",TXT(S_INSTALLED_V),b.inst_ver);
                yy+=para(keep(line),rx+in,yy,rw-2*in,C_GOLD,0,2,0)+8;
                int it=button(TXT(S_OPEN_APP),rx+in,yy,rw-2*in,1,A_LAUNCH,-1,keep(b.tid),-1);
                yy+=(it>=0?items[it].h:48)+12;
            }
        }
        if(nh_files==3){
            int it=button(lang==LANG_PT?"Instalar / Atualizar jogo":"Install / Update game",rx+in,yy,rw-2*in,1,A_NH_PUBLIC,2,NULL,-1);
            yy+=(it>=0?items[it].h:48)+12;
        }
#endif
        ry += box_end(bg, rx, ry, rw, yy - 12) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
#ifdef WS_BETA_TEST
    { BetaProject bp;
      if(beta_project(p->slug,&bp)){
        int bg=box_begin(rx,ry,rw);float yy=ry+in,iw=rw-2*in;
        yy+=heading("BETA TESTING",rx+in,yy,iw,2,C_GOLD,0,0,1,24)+16;
        yy+=para(keep(bp.version),rx+in,yy,iw,C_MUTED,0,2,0)+10;
        if(bp.notes[0])yy+=para(keep(bp.notes),rx+in,yy,iw,C_TEXT,0,8,0)+14;
        DlStatus bst;
        int opened_beta=0;
        for(int bi=0;bi<bp.count;bi++){
            if(!opened_beta&&!strcmp(bp.assets[bi].type,"vpk")&&beta_installed(p,&bst)){
                char line[96];snprintf(line,sizeof(line),"%s%s",TXT(S_INSTALLED_V),bst.inst_ver);
                yy+=para(keep(line),rx+in,yy,iw,C_GOLD,0,2,0)+8;
                int ob=button(TXT(S_OPEN_APP),rx+in,yy,iw,1,A_LAUNCH,-1,keep(bst.tid),-1);
                yy+=(ob>=0?items[ob].h:48)+12;opened_beta=1;
            }
            char label[160],sz[24];fmt_size(bp.assets[bi].size,sz,sizeof(sz));
            snprintf(label,sizeof(label),"%s: %s (%s)",!strcmp(bp.assets[bi].type,"vpk")?"VPK":"Data",bp.assets[bi].name,sz);
            yy+=para(keep(label),rx+in,yy,iw,C_WHITE,0,3,0)+8;
            const char *action=!strcmp(bp.assets[bi].type,"vpk")?"VPK":"Data";
            if(!strcmp(p->slug,"no-im-not-a-human"))action=!strcmp(bp.assets[bi].type,"vpk")?(lang==LANG_PT?"Instalar / Atualizar":"Install / Update"):(lang==LANG_PT?"Instalar dados":"Install data");
            int bit=button(action,rx+in,yy,iw,1,A_BETA_DL,bi,NULL,-1);
            yy+=(bit>=0?items[bit].h:48)+12;
        }
        const char *install_note=!strcmp(p->slug,"no-im-not-a-human")?(lang==LANG_PT?"Beta fechada. A primeira instalacao inclui os dados em ux0:data/NotHuman. Atualizacoes compativeis mantem esses dados. Na LiveArea, finalize em Downloads.":"Closed beta. The first installation includes game data in ux0:data/NotHuman. Compatible updates keep those data files. Finish background installs in Downloads."):(lang==LANG_PT?"Arquivos em Downloads ou Downloads/Beta.":"Files in Downloads or Downloads/Beta.");
        yy+=para(install_note,rx+in,yy,iw,C_MUTED,0,6,0)+8;
         if(bp.report){int first=nops;int bit=button("Report Issue",rx+in,yy,iw,0,A_BETA_REPORT,0,NULL,-1);
          for(int oi=first;oi<nops;oi++)if(ops[oi].type==OP_TITLE||ops[oi].type==OP_FRAME)ops[oi].c=ops[oi].cf=C_PROGRESS_LOW;
          yy+=(bit>=0?items[bit].h:48)+12;}
        ry+=box_end(bg,rx,ry,rw,yy)+36;pop_range(bg,box_pop);box_pop+=.1;
      }
    }
#endif
    /* GitHub release asset downloads: appears after Downloads, before Details.
     * Unknown counts remain hidden instead of showing a misleading zero. */
    if (p->github_downloads_total >= 0 && (p->ndls || t->nlinks)) {
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in;
        const char *caption = lang == LANG_PT ? "Total de downloads" : "Total downloads";
        yy += para(caption, rx + in, yy, rw - 2 * in, C_MUTED, 1, 2, 0) + 12;
        char value[48], formatted[64];
        snprintf(value, sizeof(value), "%lld", p->github_downloads_total);
        int digits = (int)strlen(value), z=0;
        for(int k=0;k<digits && z<(int)sizeof(formatted)-2;k++) {
            formatted[z++]=value[k];
            if((digits-k-1)%3==0 && k<digits-1)formatted[z++]='.';
        }
        formatted[z]=0;
        yy += heading(keep(formatted), rx + in, yy, rw - 2 * in,
                      2, C_WHITE, 0, 1, 1, 24) + 10;
        ry += box_end(bg, rx, ry, rw, yy) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
    if (t->ninfo) {
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in;
        yy += heading(TXT(S_INFO), rx + in, yy, rw - 2 * in, 2, C_WHITE, 0, 0, 1, 24) + 16;
        for (int i = 0; i < t->ninfo; i++) {
            float kw = body_width(t->info[i].a), full = rw - 2 * in;
            if (kw > 120) kw = 120;
            float vw = full - kw - 16;
            /* valor com palavra comprida demais para o lado da chave: vai para a linha de baixo */
            int fits = 1;
            const char *v = t->info[i].b;
            while (*v) {
                char word[256];
                int n = 0;
                while (v[n] && v[n] != ' ' && n < 255) n++;
                memcpy(word, v, n);
                word[n] = 0;
                if (body_width(word) + 2 > vw) fits = 0;
                v += n;
                while (*v == ' ') v++;
            }
            if (fits) {
                float a = para(t->info[i].a, rx + in, yy, kw + 4, C_MUTED, 0, 4, 0);
                float b = para(t->info[i].b, rx + in + kw + 16, yy, vw, C_WHITE, 2, 6, 1);
                yy += (a > b ? a : b) + 8;
            } else {
                yy += para(t->info[i].a, rx + in, yy, full, C_MUTED, 0, 4, 0);
                yy += para(t->info[i].b, rx + in, yy, full, C_WHITE, 2, 6, 1) + 8;
            }
            rect(rx + in, yy, rw - 2 * in, 4, C_LINE);
            yy += 4 + 8;
        }
        ry += box_end(bg, rx, ry, rw, yy - 8) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
    if (p->progress >= 0 || t->nbars) {
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in;
        yy += heading(t->bars_title ? t->bars_title : TXT(S_PROGRESS), rx + in, yy, rw - 2 * in, 2, C_WHITE, 0, 0, 1, 24) + 16;
        for (int i = -1; i < t->nbars; i++) {
            if (i < 0 && p->progress < 0) continue;
            const char *label = i < 0 ? TXT(S_TOTAL) : t->bars[i].a;
            int pct = i < 0 ? p->progress : t->bars[i].pct;
            char v[64];
            if (i >= 0 && t->bars[i].c[0]) snprintf(v, sizeof(v), "%s", t->bars[i].c);
            else snprintf(v, sizeof(v), "%d%%", pct);
            float vw = title_width(v, 2);
            float lh = para(label, rx + in, yy, rw - 2 * in - vw - 12, C_WHITE, 0, 3, 0);
            title(keep(v), rx + rw - in - vw, yy + 5, 2, C_WHITE, 0);
            yy += lh + 8;
            Op *o = op(OP_BAR, rx + in + 4, yy + 4, rw - 2 * in - 8, 24);
            o->scale = pct;
            yy += 32 + 12;
        }
        ry += box_end(bg, rx, ry, rw, yy - 12) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
    /* Downloads (links do site) só quando o post não tem downloads do app, que já fazem o mesmo aqui dentro;
     * depois a caixa Source e o Clock recomendado, na ordem do site */
    for (int b = 0; b < 2; b++) {
        int n = b ? t->nsrcs : 0; /* manual Downloads was shown above Details */
        if (!n) continue;
        Pair *lk = b ? t->srcs : t->links;
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in;
        yy += heading(TXT(b ? S_SOURCE : S_LINKS), rx + in, yy, rw - 2 * in, 2, C_WHITE, 0, 0, 1, 24) + 16;
        for (int i = 0; i < n; i++) {
            int it = button(lk[i].a, rx + in, yy, rw - 2 * in, i == 0 && !b, A_URL, 0, lk[i].b, -1);
            yy += (it >= 0 ? items[it].h : 48) + 12;
        }
        ry += box_end(bg, rx, ry, rw, yy - 12) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
    if (p->trophies) { /* troféus nativos: abaixo da caixa Source, só o ícone e o texto */
        const char *tl = keep_upper(TXT(S_TROPHIES));
        float tw = title_width(tl, 2), bw = 30 + 14 + tw, bx = rx + rw / 2 - bw / 2;
        int f0 = nops;
        Op *o = op(OP_TROPHY, bx, ry, 30, 30);
        o->scale = 3;
        title(tl, bx + 30 + 14, ry + 7, 2, C_GOLD, 0);
        pop_range(f0, box_pop);
        box_pop += .1;
        ry += 30 + 36;
    }
    if (t->nclock) {
        int bg = box_begin(rx, ry, rw);
        float yy = ry + in, full = rw - 2 * in;
        yy += heading(TXT(S_CLOCK), rx + in, yy, full, 2, C_WHITE, 0, 0, 1, 24) + 16;
        for (int i = 0; i < t->nclock; i++) {
            yy += para(t->clock[i].a, rx + in, yy, full, C_MUTED, 0, 3, 0);
            yy += para(t->clock[i].b, rx + in, yy, full, C_WHITE, 2, 4, 1) + 8;
            rect(rx + in, yy, full, 4, C_LINE);
            yy += 4 + 8;
        }
        ry += box_end(bg, rx, ry, rw, yy - 8) + 36;
        pop_range(bg, box_pop);
        box_pop += .1;
    }
    float end = ly > ry ? ly : ry;
    page_h = footer(end);
}

static const char *job_state_text(const Job *j) {
    if(j->bg_installed&&j->state==J_DONE)return TXT(S_ST_INSTALLED);
    if(jobs_install_ready(j))return lang==LANG_PT?"Pronto para instalar":"Ready to install";
    if(j->paused&&j->state<J_DONE)return j->paused==1?(lang==LANG_PT?"Pausado":"Paused"):(lang==LANG_PT?"Aguarde...":"Please wait...");
    if (j->background && (j->state == J_INSTALL || j->state == J_RESOLVE) && j->msg[0]) return j->msg;
    switch (j->state) {
    case J_QUEUED: return TXT(S_QUEUED);
    case J_RESOLVE: return TXT(S_RESOLVING_LINK);
    case J_DOWNLOAD: return j->pr.done > 0 ? TXT(S_DOWNLOADING) : TXT(S_CONNECTING);
    case J_EXTRACT: return j->phase ? TXT(S_INSTALLING) : TXT(S_EXTRACTING);
    case J_INSTALL: return TXT(S_INSTALLING);
    case J_DONE: return TXT(S_DONE);
    case J_CANCELED: return TXT(S_CANCELED);
    default: return TXT(S_ERROR);
    }
}

/* Use the queued job snapshot, not the mutable catalog: textures also use JK_DATA. */
static const char *job_file_label(const Job *j) {
    if(j->kind==JK_NH_PUBLIC||j->kind==JK_BETA_FILE){
        const char *ext=strrchr(j->file,'.');
        if(ext&&!strcasecmp(ext,".vpk"))return lang==LANG_PT?"Arquivo: VPK":"File: VPK";
        if(ext&&!strcasecmp(ext,".zip"))return lang==LANG_PT?"Arquivo: Dados":"File: Data";
    }
    if (j->kind == JK_VPK || j->kind == JK_SELF)
        return lang == LANG_PT ? "Arquivo: VPK" : "File: VPK";
    if(!strcmp(j->slug,"resident-evil-4-livearea-manual")&&!strcmp(j->file,"re4gc-r2-test.zip"))return lang==LANG_PT?"Arquivo: Dados":"File: Data";
    if (j->kind == JK_DATA && j->re4_mode != 2 && j->re4_mode != 3 &&
        !(strcmp(j->slug, "resident-evil-4-livearea-manual") == 0 &&
          strncmp(j->file, "Textures-", 9) == 0))
        return lang == LANG_PT ? "Arquivo: Dados" : "File: Data";
    return lang == LANG_PT ? "Arquivo: Mods/Complemento" : "File: Mods/Add-on";
}

static const char *job_texture_level(const Job *j) {
    if (strcmp(j->slug, "resident-evil-4-livearea-manual") != 0 || j->kind != JK_DATA)
        return "";
    if (j->re4_mode == 3 || !strcmp(j->file, "Textures-0-None.zip")) return "None";
    if (!strcmp(j->file, "Textures-1-Basic.zip")) return "Basic";
    if (!strcmp(j->file, "Textures-2-Medium.zip")) return "Medium";
    if (!strcmp(j->file, "Textures-3-High.zip")) return "High";
    if (!strcmp(j->file, "Textures-4-Complete.zip")) return "Complete";
    return "";
}

static int job_post_index(const char*slug){
 for(int i=0;i<g_nposts;i++)if(!strcmp(slug,g_posts[i].slug))return i;
 return -1;
}
static void build_dls(void) {
    layout_begin();
    float y = page_bar(header() + 24, A_BACK, TXT(S_DOWNLOADS), NULL) + 32;
    char h[64];
    snprintf(h, sizeof(h), "%s", TXT(S_DOWNLOADS));
    upper_latin1(h);
    title(keep(h), 24, y, 4, C_WHITE, C_SHADOW);
    int n = jobs_count(), finished = 0;
    for (int i = 0; i < n; i++) {
        Job *j = jobs_get(i);
        if (j && j->state >= J_DONE) finished = 1;
    }
    if (finished) { /* "Limpar concluídos" na linha do título */
        float w = title_width(keep_upper(TXT(S_CLEAR)), 2) + 48;
        button(TXT(S_CLEAR), 936 - w, y - 8, w, 0, A_CLEAR, 0, NULL, -1);
    }
    y += 56;
    rect(24, y, 912, 4, C_LINE);
    y += 4 + 32;
    if (!n && !reg_count()) y += para(TXT(S_NO_JOBS), 24, y, 912, C_MUTED, 1, 3, 0) + 24;
    if (n) {
        y += heading(TXT(S_QUEUE), 24, y, 912, 2, C_SOFT, 0, 0, 1, 24) + 10;
        rect(24, y, 912, 4, C_LINE);
        y += 4 + 20;
    }
    for (int i = n - 1; i >= 0; i--) { /* mais recente primeiro */
        Job *j = jobs_get(i);
        if (!j) continue;
        char t[128];
        int pi=job_post_index(j->slug);
        const char*name=pi>=0&&g_posts[pi].t[lang].title&&g_posts[pi].t[lang].title[0]?g_posts[pi].t[lang].title:j->name;
        if(!strcmp(j->slug,"resident-evil-4-livearea-manual"))name="Resident Evil 4 - DE";
        snprintf(t, sizeof(t), "%s%s%s", name, j->version[0]&&strcmp(j->version,"R2 Beta") ? " v" : "", strcmp(j->version,"R2 Beta")?j->version:"");
        int icon = pi >= 0;
        float tx=icon?142:48,tw=icon?548:642;
        char *lines[2];
        static char buf[256];
        int nl = wrap_title(t, 2, tw, lines, 2, buf, sizeof(buf));
        float extra = nl > 1 ? 24 : 0;
        float rh = 164 + extra;
        int first = nops;
        rect(24, y, 912, rh, C_PANEL);
        frame(24, y, 912, rh, C_BORDER, C_BORDER, -1);
        if(icon){Op*im=op(OP_TEX,48,y+20,78,78);im->image_kind=3;im->image_index=pi;im->c=C_WHITE;}
        for (int k = 0; k < nl; k++) title(keep(lines[k]), tx, y + 18 + k * 24, 2, C_WHITE, 0);
        char label[96];
        const char *level = job_texture_level(j);
        snprintf(label, sizeof(label), "%s%s%s", job_file_label(j), level[0] ? " - " : "", level);
        body(keep(label), tx, y + 44 + extra, C_MUTED);
        Op *o = op(OP_JOBROW, tx, y + 76 + extra, tw, 64);
        o->scale = j->id;
        if(jobs_install_ready(j))button(lang==LANG_PT?"Instalar":"Install",692,y+20+extra*.5f,220,0,A_INSTALL_READY,j->id,NULL,-1);
        else if(pi>=0&&j->state==J_DONE&&(j->bg_installed||j->source_id||!j->background)&&
                (j->kind==JK_VPK||j->bg_fileonly==LP_DATA_VPK_FILE)&&
                (lp_beta_url(j->url)||!strcmp(j->slug,"no-im-not-a-human"))){
            DlStatus st;
            if(beta_installed(&g_posts[pi],&st))
                button(TXT(S_OPEN_APP),692,y+20+extra*.5f,220,1,A_LAUNCH,-1,keep(st.tid),-1);
        }
        if(j->state<J_DONE){
            float by=y+20+extra*.5f;
            if(j->background&&j->can_pause&&j->paused!=2){
                button(j->paused?(lang==LANG_PT?"Retomar":"Resume"):(lang==LANG_PT?"Pausar":"Pause"),692,by,220,0,A_PAUSE,j->id,NULL,-1);by+=54;
            }
            button(TXT(S_CANCEL),692,by,220,0,A_CANCEL,j->id,NULL,-1);
        }
        pop_range(first, view_t0 + .08 + (n - 1 - i) * .05);
        y += rh + 20;
    }
    /* o que já foi instalado pelo app, com o estado de cada um */
    int shown = 0;
    for (int r = reg_count() - 1; r >= 0; r--) {
        RegEntry *e = reg_get(r);
        int pi = -1;
        for (int i = 0; i < g_nposts; i++)
            if (!strcmp(g_posts[i].slug, e->slug)) pi = i;
        if (pi < 0 || e->dl<0) continue;
        int beta_entry=e->kind==DL_VPK&&(e->dl==BETA_REG_VPK||(!strcmp(e->slug,"no-im-not-a-human")&&e->dl==0));
        if(!beta_entry&&e->dl>=g_posts[pi].ndls)continue;
        if(beta_entry&&e->dl!=BETA_REG_VPK&&reg_find(e->slug,BETA_REG_VPK))continue;
        DlStatus st;
        if(beta_entry)beta_installed(&g_posts[pi],&st);
        else dl_status(&g_posts[pi], e->dl, &st);
        if (!st.installed) continue;
        if (!shown++) {
            y += 20;
            y += heading(TXT(S_INSTALLED_LIST), 24, y, 912, 2, C_SOFT, 0, 0, 1, 24) + 10;
            rect(24, y, 912, 4, C_LINE);
            y += 4 + 20;
        }
        const Download *d = beta_entry?NULL:&g_posts[pi].dls[e->dl];
        float rh = 96;
        int first = nops;
        rect(24, y, 912, rh, C_PANEL);
        frame(24, y, 912, rh, C_BORDER, C_BORDER, -1);
        char *lines[2];
        static char buf2[256];
        int icon=1;float tx=130;
        if(icon){Op*im=op(OP_TEX,48,y+16,64,64);im->image_kind=3;im->image_index=pi;im->c=C_WHITE;}
        const char *display_name = g_posts[pi].t[lang].title;
        if (!display_name || !display_name[0])
            display_name = e->name[0] ? e->name : d?d->name:e->slug;
        if (wrap_title(display_name, 2, 560, lines, 1, buf2, sizeof(buf2)))
            title(keep(lines[0]), tx, y + 20, 2, C_WHITE, 0);
        char s[192];
        snprintf(s, sizeof(s), "%s%s", TXT(S_INSTALLED_V), st.inst_ver[0] ? st.inst_ver : "?");
        if (st.update) snprintf(s + strlen(s), sizeof(s) - strlen(s), " \xb7 %s%s", TXT(S_ST_NEWVER), d->version);
        else if(!beta_entry)snprintf(s + strlen(s), sizeof(s) - strlen(s), " \xb7 %s", TXT(S_ST_UPTODATE));
        snprintf(s + strlen(s), sizeof(s) - strlen(s), " \xb7 %s", e->path);
        para(s, tx, y + 50, 642-tx+48, st.update ? C_WHITE : C_MUTED, 0, 1, st.update);
        if (st.update) button(TXT(S_DL_UPDATE), 936 - 24 - 220, y + 24, 220, 1, A_REGUPD, r, NULL, -1);
        else if (st.tid[0]) {
            static char tids[MAX_REG][16]; /* o botão guarda o ponteiro */
            snprintf(tids[r], sizeof(tids[r]), "%s", st.tid);
            button(TXT(S_OPEN_APP), 936 - 24 - 220, y + 24, 220, 1, A_LAUNCH, -1, tids[r], -1);
        } else button(TXT(S_OPEN_PROJECT), 936 - 24 - 220, y + 24, 220, 0, A_POST, pi, NULL, -1);
        pop_range(first, view_t0 + .15 + shown * .05);
        y += rh + 20;
    }
    page_h = footer(y);
}

/* ---------------------------------------------------------------- pesquisa */

/* minúsculas e sem acento (Latin-1) para comparar */
static void fold(const char *in, char *out, int n) {
    static const char *from = "\xe0\xe1\xe2\xe3\xe4\xe7\xe8\xe9\xea\xeb\xec\xed\xee\xef\xf1\xf2\xf3\xf4\xf5\xf6\xf9\xfa\xfb\xfc";
    static const char *to = "aaaaaceeeeiiiinooooouuuu";
    int o = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && o < n - 1; p++) {
        unsigned c = *p;
        if (c >= 'A' && c <= 'Z') c += 32;
        else if (c >= 0xC0 && c <= 0xDE && c != 0xD7) c += 32;
        const char *f = strchr(from, (int)c);
        out[o++] = (char)(c >= 0xE0 && f ? to[f - from] : c);
    }
    out[o] = 0;
}

static int post_matches(const Post *p, const char *query) {
    static char hay[4096], q[256], w[64];
    hay[0] = 0;
    for (int l = 0; l < 2; l++) {
        const PostText *t = &p->t[l];
        snprintf(hay + strlen(hay), sizeof(hay) - strlen(hay), " %s %s %s %s %s", t->title, t->tag, t->desc, t->status, UI[l][S_CAT0 + p->cat]);
    }
    snprintf(hay + strlen(hay), sizeof(hay) - strlen(hay), " %s", p->slug);
    fold(hay, hay, sizeof(hay));
    fold(query, q, sizeof(q));
    int any = 0;
    for (char *s = q; *s;) { /* todas as palavras precisam aparecer */
        while (*s == ' ') s++;
        int n = 0;
        while (s[n] && s[n] != ' ' && n < 63) n++;
        if (!n) break;
        memcpy(w, s, n);
        w[n] = 0;
        if (!strstr(hay, w)) return 0;
        any = 1;
        s += n;
    }
    return any;
}

static void build_search(void) {
    layout_begin();
    float y = page_bar(header() + 24, A_BACK, TXT(S_SEARCH), NULL) + 32;
    char h[64];
    snprintf(h, sizeof(h), "%s", TXT(S_SEARCH));
    upper_latin1(h);
    title(keep(h), 24, y, 4, C_WHITE, C_SHADOW);
    y += 56;
    rect(24, y, 912, 4, C_LINE);
    y += 4 + 28;
    /* campo de busca: abre o teclado do Vita */
    int it = item(24, y, 912, 64, A_SEARCHBOX, 0, NULL);
    int first = nops;
    rect(24, y, 912, 64, C_DARK);
    frame(24, y, 912, 64, C_BTNBRD, C_WHITE, it);
    op(OP_ICON, 24 + 20, y + 16, 32, 32)->scale = A_SEARCH;
    if (search_q[0]) body(keep(search_q), 24 + 68, y + 19, C_WHITE)->bold = 1;
    else body(TXT(S_TIP_SEARCH), 24 + 68, y + 19, C_MUTED);
    for (int i = first; i < nops; i++) ops[i].item = it;
    halo(24, y, 912, 64, 0, 0, 1, it);
    y += 64 + 28;
    if (!search_q[0]) {
        y += para(TXT(S_SEARCH_EMPTY), 24, y, 912, C_MUTED, 1, 2, 0);
    } else {
        int ids[MAX_POSTS], n = 0;
        for (int i = 0; i < g_nposts; i++)
            if (post_matches(&g_posts[i], search_q)) ids[n++] = i;
        char c[192];
        snprintf(c, sizeof(c), "%d %s \"%s\"", n, TXT(S_RESULTS), search_q);
        if (!n) snprintf(c, sizeof(c), "%s", TXT(S_NO_RESULTS));
        y += para(c, 24, y, 912, C_SOFT, 1, 2, 0) + 24;
        if (n) y += grid(ids, n, y, view_t0 + .1, .05);
    }
    page_h = footer(y);
}

static void rebuild(void) {
    if (view == V_HOME) build_home();
    else if (view == V_CAT) build_cat(view_cat);
    else if (view == V_DLS) build_dls();
    else if (view == V_SEARCH) build_search();
    else build_post(view_post);
    if (focus >= nitems) focus = nitems - 1;
}

/* ================================================================ desenho */

static void draw_image_placeholder(float x, float y, float w, float h, float alpha) {
    if(!isfinite(x)||!isfinite(y)||!isfinite(w)||!isfinite(h)||w<=0||h<=0||alpha<=0)return;
    float l=fmaxf(x,0),top=fmaxf(y,0),right=fminf(SCR_W,x+w),bottom=fminf(SCR_H,y+h);
    if(right<=l||bottom<=top)return;
    vita2d_draw_rectangle(l,top,right-l,bottom-top,col_alpha(C_PANEL, alpha));
    if(y<0||x<0||y+h>SCR_H||x+w>SCR_W||h<24)return;
    unsigned shade = col_alpha(C_BORDER, alpha * (.22f + .08f * sinf((float)now_s * 3.f)));
    float bar = fmaxf(4.f, fminf(12.f, h / 12.f));
    vita2d_draw_rectangle(x + w * .12f, y + h * .40f, w * .62f, bar, shade);
    vita2d_draw_rectangle(x + w * .12f, y + h * .40f + bar * 2, w * .42f, bar, shade);
}

/* wr-pop: translateY(16px) e opacidade 0 -> normal em .32s, 4 passos */
static int pop_state(double pop, float *dy, float *alpha) {
    *dy = 0;
    *alpha = 1;
    if (pop < 0) return 1;
    double e = now_s - pop;
    if (e < 0) return 0;
    if (e >= .32) return 1;
    int st = (int)(e / .08) + 1; /* steps(4, end) */
    if (st > 4) st = 4;
    float k = st / 4.f;
    *dy = 16 * (1 - k);
    *alpha = k;
    return 1;
}

static void draw_play(float x, float y) {
    /* o mesmo ícone 16x16 do site, ampliado 4x */
    vita2d_draw_rectangle(x, y, 64, 64, C_DARK);
    vita2d_draw_rectangle(x + 4, y + 4, 56, 56, C_WHITE);
    vita2d_draw_rectangle(x + 8, y + 8, 48, 48, C_DARK);
    vita2d_draw_rectangle(x + 20, y + 16, 8, 32, C_WHITE);
    vita2d_draw_rectangle(x + 28, y + 20, 8, 24, C_WHITE);
    vita2d_draw_rectangle(x + 36, y + 24, 8, 16, C_WHITE);
    vita2d_draw_rectangle(x + 44, y + 28, 4, 8, C_WHITE);
}

static unsigned progress_color(int pct) {
    return pct < 40 ? C_PROGRESS_LOW : pct < 80 ? C_PROGRESS_MID : C_PROGRESS_HIGH;
}

static void draw_bar(float x, float y, float w, int pct) {
    /* .wr-pb: moldura branca 4px, fundo escuro, segmentos de 8px a cada 12px */
    frame_rect(x - 4, y - 4, w + 8, 32, 4, C_WHITE);
    vita2d_draw_rectangle(x, y, w, 24, C_DARK);
    float iw = w - 8;
    for (float sx = 0; sx < iw; sx += 12) {
        float sw = sx + 8 > iw ? iw - sx : 8;
        vita2d_draw_rectangle(x + 4 + sx, y + 4, sw, 16, RGBA8(0x24, 0x24, 0x24, 0xFF));
    }
    /* wr-fill: 1,1 s em 12 passos, começando 0,35 s depois de abrir a tela */
    double e = now_s - view_t0 - .35;
    float k = e <= 0 ? 0 : e >= 1.1 ? 1 : ((int)(e / (1.1 / 12)) + 1) / 12.f;
    float fw = iw * pct / 100.f * (k > 1 ? 1 : k);
    for (float sx = 0; sx < fw; sx += 12) {
        float sw = sx + 8 > fw ? fw - sx : 8;
        vita2d_draw_rectangle(x + 4 + sx, y + 4, sw, 16, progress_color(pct));
    }
}

static void draw_logo(float x, float y) {
    /* latido: a pata pula em 6 passos (como o wr-bark do site) e aparece o balão */
    double be = now_s - bark_t0;
    float pdy = 0, pdx = 0;
    if (be >= 0 && be < .6) {
        static const float dy[6] = {4, -12, 0, -6, 0, 0}, dx[6] = {0, -2, 0, 2, 0, 0};
        int st = (int)(be / .1);
        pdy = dy[st];
        pdx = dx[st];
    }
    paw_draw(x + pdx, y + pdy, 1, 1);
    float lx = LOGO_X - 24 + x, ly = y + 22;
    for (int i = 0; LOGO[i]; i++) {
        char ch[2] = {LOGO[i], 0};
        /* .wr-l:hover sobe 10px; aqui a onda passa pelas letras (triângulo) */
        double e = now_s - wave_t0 - i * .06, eh = i < 16 ? now_s - letter_hop[i] : 1;
        float up = ((e >= 0 && e < .14) || (eh >= 0 && eh < .14)) ? 8 : 0;
        float cx = lx + i * LOGO_STEP;
        title_draw(ch, cx + 6, ly + 6 - up, LOGO_SC, C_SH2);
        title_draw(ch, cx + 3, ly + 3 - up, LOGO_SC, C_SH1);
        title_draw(ch, cx, ly - up, LOGO_SC, C_WHITE);
    }
    if (be >= .05 && be < .95) {
        const char *b = TXT(S_BARK);
        float bw = title_width(b, 2) + 16, bx = x + 76, by = y - 4 - (be > .7 ? 4 : 0);
        vita2d_draw_rectangle(bx + 4, by + 4, bw, 28, C_SH2);
        vita2d_draw_rectangle(bx, by, bw, 28, C_DARK);
        frame_rect(bx, by, bw, 28, 4, C_WHITE);
        title_draw(b, bx + 8, by + 6, 2, C_WHITE);
    }
}

/* Botões do topo: ícones de pixel 8x8 (ampliados 4x), no estilo da pata */
static const char *ICON_SYNC[8] = {"..####..", ".#....##", "#....###", "#.......", "#......#", ".#....#.", "..####..", "........"};
static const char *ICON_DL[8] = {"...##...", "...##...", "...##...", ".######.", "..####..", "...##...", "#......#", "########"};
static const char *ICON_SND_ON[8] = {"...#....", "..##..#.", "####...#", "####.#.#", "####.#.#", "####...#", "..##..#.", "...#...."};
static const char *ICON_SND_OFF[8] = {"...#....", "..##....", "####.#.#", "####..#.", "####..#.", "####.#.#", "..##....", "...#...."};
static const char *ICON_GEAR[8] = {"..#..#..", ".######.", "###..###", ".#....#.", ".#....#.", "###..###", ".######.", "..#..#.."};
static const char *ICON_SEARCH[8] = {".####...", "#....#..", "#....#..", "#....#..", ".####...", "....##..", ".....##.", "......##"};

static void icon8(const char **ic, float x, float y, int s, unsigned c) {
    for (int r = 0; r < 8; r++)
        for (int k = 0; k < 8; k++)
            if (ic[r][k] == '#') vita2d_draw_rectangle(x + k * s, y + r * s, s, s, c);
}

static void draw_badge(int kind, float x, float y, int f, float al) {
    /* sem moldura nem halo: só o ícone (com sombra de 4 px, como o texto do site);
     * com foco ele fica branco e ganha um traço embaixo */
    unsigned W = col_alpha(C_WHITE, al);
    unsigned ic = f ? W : col_alpha(C_MUTED, al);
    float ix = x + (BADGE - 32) / 2, iy = y + (BADGE - 32) / 2 - 4;
    if (kind == A_SETTINGS || kind == A_SEARCH) {
        icon8(kind == A_SETTINGS ? ICON_GEAR : ICON_SEARCH, ix + 4, iy + 4, 4, col_alpha(C_SHADOW, al));
        icon8(kind == A_SETTINGS ? ICON_GEAR : ICON_SEARCH, ix, iy, 4, ic);
        return;
    }
    if (kind == A_SYNC || kind == A_DLS) icon8(kind == A_SYNC ? ICON_SYNC : ICON_DL, ix + 4, iy + 4, 4, col_alpha(C_SHADOW, al));
    if (kind == A_SOUND) {
        const char **si = (audio_enabled() || audio_music()) ? ICON_SND_ON : ICON_SND_OFF;
        icon8(si, ix + 4, iy + 4, 4, col_alpha(C_SHADOW, al));
        icon8(si, ix, iy, 4, snd_menu ? W : ic);
    } else if (kind == A_LANG) {
        const char *l = lang == LANG_EN ? "EN" : "PT";
        title_draw(l, x + (BADGE - title_width(l, 2)) / 2, y + 18, 2, ic);
    } else if (kind == A_SYNC && (sync_state() == SYNC_RUNNING || now_s - sync_done_t < 1.2)) {
        /* sincronizando: o percentual no lugar do ícone ("Sincron..." fica no nome embaixo) */
        char pc[8];
        snprintf(pc, sizeof(pc), "%d%%", sync_state() == SYNC_RUNNING ? (int)(sync_progress() * 100) : 100);
        float tw = title_width(pc, 2);
        title_draw(pc, x + (BADGE - tw) / 2 + 2, iy + 12 + 2, 2, col_alpha(C_SHADOW, al));
        title_draw(pc, x + (BADGE - tw) / 2, iy + 12, 2, W);
    } else if (kind == A_SYNC) {
        if (sync_state() == SYNC_RUNNING) {
            /* gira em 4 passos enquanto sincroniza */
            int st = (int)(now_s * 8) % 4;
            for (int r = 0; r < 8; r++)
                for (int k = 0; k < 8; k++) {
                    int rr = r, kk = k;
                    if (st == 1) { rr = k; kk = 7 - r; }
                    else if (st == 2) { rr = 7 - r; kk = 7 - k; }
                    else if (st == 3) { rr = 7 - k; kk = r; }
                    if (ICON_SYNC[rr][kk] == '#') vita2d_draw_rectangle(ix + k * 4, iy + r * 4, 4, 4, ic);
                }
        } else {
            icon8(ICON_SYNC, ix, iy, 4, ic);
        }
    } else if (kind == A_DLS) {
        icon8(ICON_DL, ix, iy, 4, ic);
        int n = jobs_active();
        if (n) {
            Job *j = NULL;
            for (int i = 0; i < jobs_count(); i++) {
                Job *k = jobs_get(i);
                if (k && k->state > J_QUEUED && k->state < J_DONE) j = k;
            }
            /* barrinha do download atual na borda de baixo e a contagem no canto */
            if (j && j->pr.total > 0) {
                float k = (float)j->pr.done / j->pr.total;
                if (!f) {
                    vita2d_draw_rectangle(ix, y + BADGE - 6, 32, 4, col_alpha(C_LINE, al));
                    vita2d_draw_rectangle(ix, y + BADGE - 6, 32 * (k > 1 ? 1 : k), 4, W);
                }
            }
            char c[4];
            snprintf(c, sizeof(c), "%d", n > 9 ? 9 : n);
            vita2d_draw_rectangle(x + BADGE - 18, y, 18, 18, W);
            title_draw(c, x + BADGE - 13, y + 5, 1, col_alpha(C_DARK, al));
        }
    }
}

/* Texto à esquerda dos botões: o nome do botão com foco, ou o estado da sincronização */
static void draw_header_label(int act, float cx, float y, int f, float al) {
    /* O nome aparece apenas no botão selecionado; os ícones sem foco ficam
     * limpos e ocupam menos atenção no topo. */
    static int was_running;
    if (act == A_SYNC) {
        int running = sync_state() == SYNC_RUNNING;
        if (was_running && !running) sync_done_t = now_s;
        was_running = running;
    }
    if (!f) return;
    char t[48];
    hdr_label(act, t, sizeof(t));
    /* Press Start 8 px: cabe ao lado do logo e continua nítido no Vita */
    title_draw(t, cx - title_width(t, 1) / 2, y + 6, 1, col_alpha(f || (act == A_SOUND && snd_menu) ? C_WHITE : C_MUTED, al));
}

/* ---------------------------------------------------------------- intro */

#define KICK_SCALE 4
#define KICK_LINE 56

static int kicker_layout(char **lines, char *buf, int bufsz) {
    return wrap_title(TXT(S_KICKER), KICK_SCALE, 880, lines, 6, buf, bufsz);
}

static float kicker_top(int n) { return (SCR_H - n * KICK_LINE) / 2.f - 40; }

/* Tempo em que a letra idx aparece (0,3 s + 45 ms por letra, o espaço também conta) */
static double kick_char_t(int idx) { return .3 + idx * .045; }

/* Tela preta com a pergunta digitada no centro. crt: 0 normal, >0 progresso da TV desligando. */
static void draw_title_screen(double tt, float crt) {
    char *lines[6];
    static char buf[512];
    int n = kicker_layout(lines, buf, sizeof(buf));
    float ty = kicker_top(n), bh = n * KICK_LINE;
    float sx = 1, sy = 1;
    if (crt >= 1) return;
    if (crt > 0 && crt <= .5f) {
        float q = crt / .5f;
        sx = 1 + .04f * q;
        sy = 1 - .96f * q;
    } else if (crt > .5f) {
        float q = (crt - .5f) / .49f;
        sx = 1.04f * (1 - q);
        sy = .04f;
    }
    float ccx = SCR_W / 2.f, ccy = ty + bh / 2;
    int idx = 0, typed_all = 1;
    float caret_x = 0, caret_y = 0;
    for (int l = 0; l < n; l++) {
        int lw = title_width(lines[l], KICK_SCALE);
        float lx = (SCR_W - lw) / 2.f;
        for (int i = 0; lines[l][i]; i++, idx++) {
            double ct = kick_char_t(idx);
            if (tt < ct) {
                typed_all = 0;
                goto done;
            }
            caret_x = lx + (i + 1) * 8 * KICK_SCALE;
            caret_y = ty + l * KICK_LINE;
            if (lines[l][i] == ' ') continue;
            double e = tt - ct;
            float dy = e >= .12 ? 0 : -8 * (1 - ((int)(e / .04) + 1) / 3.f); /* wr-chpop */
            char ch[2] = {lines[l][i], 0};
            float gx = lx + i * 8 * KICK_SCALE, gy = ty + l * KICK_LINE + dy;
            float fx = ccx + (gx - ccx) * sx, fy = ccy + (gy - ccy) * sy;
            title_draw_f(ch, fx + 4 * sx, fy + 4 * sy, KICK_SCALE * sx, KICK_SCALE * sy, C_SHADOW);
            title_draw_f(ch, fx, fy, KICK_SCALE * sx, KICK_SCALE * sy, C_WHITE);
        }
        idx++;
    }
done:
    if (crt > 0) {
        /* linha branca da TV desligando */
        if (crt > .2f) vita2d_draw_rectangle(ccx - 440 * sx, ccy - 2, 880 * sx, 4, col_alpha(C_WHITE, .9f));
        return;
    }
    /* cursor piscando enquanto espera */
    int vis = fmod(tt, .5) < .25;
    if (vis && caret_x > 0) vita2d_draw_rectangle(caret_x + 6, caret_y + 4, 16, 24, C_WHITE);
    if (!typed_all) return;
    /* convite: aparece depois da digitação e pisca (como o .wr-start do site) */
    double since = tt - kick_char_t(idx);
    if (since < .3) return;
    static char a[96];
    snprintf(a, sizeof(a), "%s", TXT(S_START));
    upper_latin1(a);
    float tw = title_width(a, 2) + 28, px = (SCR_W - tw) / 2, py = ty + bh + 56;
    float pa = since < .6 ? (since - .3) / .3 : 1;
    pa = ((int)(pa * 4)) / 4.f;
    int blink = fmod(tt, 1.0) < .7;
    unsigned c = col_alpha(blink ? C_WHITE : C_MUTED, pa);
    for (int i = 0; i < 4; i++) vita2d_draw_rectangle(px + i * 4, py + i * 2, 4, 16 - i * 4, c);
    title_draw(a, px + 28, py, 2, c);
    const char *b = TXT(S_TAP);
    body_draw(b, (SCR_W - body_width(b)) / 2, py + 32, col_alpha(C_MUTED, pa));
}

/* Capa do projeto atual: liga a TV grande no centro, depixeliza e encaixa no palco da página. */
static void draw_stage(const Op *o, float oy) {
    float x = o->x, y = o->y - oy, w = o->w, h = o->h;
    vita2d_texture *cov = feat>=0&&feat<g_nposts?cover_tex[feat]:NULL;
    if (!started) return;
    if (!cov) { draw_image_placeholder(x, y, w, h, 1); return; }
    /* duas linhas do tempo: a intro completa e a volta para o início (mais curta, sem deslizar) */
    double t = now_s - intro_t0, t_tv = T_TV, tv_step = .075, t_mos = T_MOS, mos_step = .13, t_halo = T_HALO, halo_d = .48;
    int mos_first = 0, intro = t < T_DONE, done;
    if (intro) {
        done = 0;
    } else {
        t = now_s - home_t0;
        t_tv = 0;
        tv_step = .0375;
        t_mos = .16;
        mos_step = .06;
        mos_first = 3;
        t_halo = .3;
        halo_d = .24;
        done = t >= .9;
    }
    if (t < t_tv) return;

    /* retângulo: grande no centro, depois desliza para o lugar em 8 passos (só na intro) */
    float bw = 720, bh = 405, bx = (SCR_W - bw) / 2, by = (SCR_H - bh) / 2;
    float k = (done || !intro) ? 1 : t < T_MOVE ? 0 : (int)((t - T_MOVE) / (.5 / 8) + 1) / 8.f;
    if (k > 1) k = 1;
    float ease = k * k * (3 - 2 * k);
    float rx = bx + (x - bx) * ease, ry = by + (y - by) * ease, rw = bw + (w - bw) * ease, rh = bh + (h - bh) * ease;

    /* TV ligando: linha horizontal cresce, depois abre na vertical, com brilho */
    float p = done ? 1 : (int)((t - t_tv) / tv_step + 1) / 8.f;
    if (p > 1) p = 1;
    float cw, ch, br;
    if (p < .4f) {
        float q = p / .4f;
        cw = rw * q;
        ch = 4;
        br = 4;
    } else {
        float q = (p - .4f) / .6f;
        cw = rw;
        ch = 4 + (rh - 4) * q;
        br = 4 - 3 * q;
    }
    float cx = rx + (rw - cw) / 2, cy = ry + (rh - ch) / 2;

    /* halo: inset -4 -> -40 -> -28, 4 passos (wr-halo) */
    double hp = done ? 1 : (t - t_halo) / halo_d;
    if (hp >= 0) {
        int st = hp >= 1 ? 4 : (int)(hp * 4) + 1;
        float kk = st / 4.f, in, al;
        if (kk <= .5f) {
            in = 4 + 36 * (kk / .5f);
            al = kk / .5f;
        } else {
            in = 40 - 12 * ((kk - .5f) / .5f);
            al = 1;
        }
        halo_draw(rx - in, ry - in, rw + 2 * in, rh + 2 * in, 1, al);
    }
    /* Clip the TV aperture and source coordinates together. A scrolled
       stage can have a negative top, invalid for a hardware clip region. */
    float left=fmaxf(0,cx),top=fmaxf(0,cy),right=fminf(SCR_W,cx+cw),bottom=fminf(SCR_H,cy+ch);
    if(right<=left||bottom<=top||rw<=0||rh<=0)return;
    vita2d_draw_rectangle(left,top,right-left,bottom-top,RGBA8(0,0,0,0xFF));
    int layer = -1;
    if (!done)
        for (int mm = mos_first; mm < 8; mm++)
            if (t < t_mos + (mm - mos_first) * mos_step) {
                layer = mm;
                break;
            }
    vita2d_texture *image=layer>=0&&mos_tex[layer]?mos_tex[layer]:cov;
    float us=vita2d_texture_get_width(image)/rw,vs=vita2d_texture_get_height(image)/rh;
    if(us>0&&vs>0)vita2d_draw_texture_tint_part_scale(image,left,top,(left-rx)*us,(top-ry)*vs,
        (right-left)*us,(bottom-top)*vs,1/us,1/vs,C_WHITE);
    if(br>1)vita2d_draw_rectangle(left,top,right-left,bottom-top,col_alpha(C_WHITE,(br-1)/3*.8f));
}

/* ---------------------------------------------------------------- página */

static Job *job_by_id(int id) {
    for (int i = 0; i < jobs_count(); i++) {
        Job *j = jobs_get(i);
        if (j && j->id == id) return j;
    }
    return NULL;
}

static float job_frac(const Job *j) {
    if (j->state == J_DONE) return 1;
    if (j->pr.total <= 0) return 0;
    float k = (float)j->pr.done / j->pr.total;
    return k < 0 ? 0 : k > 1 ? 1 : k;
}

/* barra em blocos de 8 px a cada 12 px, como a .wr-pb do site */
static void seg_bar(float x, float y, float w, float h, float k, unsigned on, unsigned off) {
    for (float sx = 0; sx < w; sx += 12) {
        float sw = sx + 8 > w ? w - sx : 8;
        vita2d_draw_rectangle(x + sx, y, sw, h, sx + 8 <= w * k ? on : off);
    }
}

/* ícone de aviso em pixels (triângulo com "!") */
static void draw_warn(float x, float y, float al) {
    unsigned c = col_alpha(C_WHITE, al);
    for (int i = 0; i < 5; i++) vita2d_draw_rectangle(x + 8 - i * 2, y + i * 4, 4 + i * 4, 4, c);
    vita2d_draw_rectangle(x + 8, y + 6, 4, 6, col_alpha(C_DARK, al));
    vita2d_draw_rectangle(x + 8, y + 14, 4, 2, col_alpha(C_DARK, al));
}

/* por cima do botão de download: progresso do trabalho desse download */
static void draw_dljob(const Op *o, float x, float y, float al) {
    Job *j = jobs_find(o->s, o->scale);
    if (!j || j->state >= J_DONE) return;
    float w = o->w, h = o->h;
    vita2d_draw_rectangle(x, y, w, h, col_alpha(C_DARK, al));
    frame_rect(x, y, w, h, 4, col_alpha(C_WHITE, al));
    float k = job_frac(j);
    int busy = j->state == J_EXTRACT || j->state == J_INSTALL ||
               j->state == J_QUEUED || j->state == J_RESOLVE ||
               (j->state == J_DOWNLOAD && j->pr.done <= 0);
    if (busy && (j->state != J_EXTRACT || j->phase)) {
        /* instalando/na fila: listras andando */
        int off = (int)(now_s * 35) % 24;
        for (float sx = -24 + off; sx < w - 16; sx += 24)
            if (sx >= 0) vita2d_draw_rectangle(x + 8 + sx, y + h - 12, 12, 4, col_alpha(C_SOFT, al));
    } else {
        seg_bar(x + 8, y + h - 12, w - 16, 4, k, col_alpha(C_WHITE, al), col_alpha(RGBA8(0x24, 0x24, 0x24, 0xFF), al));
    }
    char t[64];
    if ((j->state == J_DOWNLOAD && j->pr.done > 0) ||
        (j->state == J_EXTRACT && !j->phase))
        snprintf(t, sizeof(t), "%s %d%%", job_state_text(j), (int)(k * 100));
    else snprintf(t, sizeof(t), "%s", job_state_text(j));
    upper_latin1(t);
    title_draw(t, x + (w - title_width(t, 2)) / 2, y + 12, 2, col_alpha(C_WHITE, al));
}

/* linha da tela de downloads: estado, barra, velocidade, mensagem */
static void draw_jobrow(const Op *o, float x, float y, float al) {
    Job *j = job_by_id(o->scale);
    if (!j) return;
    float k = job_frac(j);
    /* Warm scanning light during multi-stage download/extract/install. */
    if (j->state < J_DONE && !j->paused) {
        float scan = fmodf((float)now_s * 105.f, o->w + 64.f) - 32.f;
        float left = fmaxf(0.f, scan);
        float sw = fmaxf(0.f, fminf(32.f, o->w - left));
        vita2d_draw_rectangle(x, y + 46, o->w, 3, col_alpha(C_LINE, al));
        if (sw > 0) vita2d_draw_rectangle(x + left, y + 46, sw, 3,
                                           col_alpha(C_GOLD, al * .7f));
    }
    char t[256], a[24], b[24];
    fmt_size(j->pr.done, a, sizeof(a));
    fmt_size(j->pr.total, b, sizeof(b));
    char detail[96]="";
    if (j->state == J_DOWNLOAD || j->paused) {
        if(j->pr.total>0)snprintf(t,sizeof(t),"%s %d%% \xb7 %s / %s",job_state_text(j),(int)(k*100),a[0]?a:"0 KB",b);
        else snprintf(t,sizeof(t),"%s %s",job_state_text(j),a[0]?a:"0 KB");
        if(!j->paused&&j->pr.speed>1024&&j->pr.total>j->pr.done){
            char sp[24];fmt_size((long long)j->pr.speed,sp,sizeof(sp));
            long long eta=(long long)((j->pr.total-j->pr.done)/j->pr.speed);
            snprintf(detail,sizeof(detail),"%s/s \xb7 ETA %lldm %02llds",sp,eta/60,eta%60);
        }
    } else if (j->state == J_DONE && j->msg[0] && strcmp(j->msg, "pronto")) {
        snprintf(t, sizeof(t), "%s \xb7 %s", job_state_text(j), j->msg);
    } else if (j->state == J_ERROR || j->state == J_CANCELED) {
        snprintf(t, sizeof(t), "%s%s%s", job_state_text(j), j->msg[0] ? ": " : "", j->msg);
    } else {
        snprintf(t, sizeof(t), "%s", job_state_text(j));
    }
    char *lines[2];
    static char buf[512];
    int n = wrap_body(t, (int)o->w, lines, detail[0]?1:2, buf, sizeof(buf));
    for(int i=0;i<n;i++)body_draw(lines[i],x,y-4+i*21,col_alpha(j->state==J_ERROR?C_WHITE:C_SOFT,al));
    if(detail[0])body_draw(detail,x,y+17,col_alpha(C_MUTED,al));
    if (j->state < J_DONE || j->state == J_DONE) {
        int busy = (j->state == J_EXTRACT && j->phase) || j->state == J_INSTALL ||
                   j->state == J_RESOLVE || (j->state == J_DOWNLOAD && j->pr.done <= 0);
        vita2d_draw_rectangle(x, y + 46, o->w, 16, col_alpha(C_DARK, al));
        if (busy && !j->paused) {
            int off = (int)(now_s * 35) % 24;
            for (float sx = -24 + off; sx < o->w; sx += 24)
                if (sx >= 0) vita2d_draw_rectangle(x + sx, y + 50, 12, 8, col_alpha(C_SOFT, al));
        } else {
            seg_bar(x, y + 50, o->w, 8, k, col_alpha(C_WHITE, al), col_alpha(RGBA8(0x24, 0x24, 0x24, 0xFF), al));
        }
    }
}

/* Native five-card stack. No browser, no duplicate bitmaps and no glow on
 * the side cards: the center draws last and remains visually in front. */
static void draw_deck_card(const Op *o, float x, float y, float alpha, int f) {
    if (o->scale < 0 || o->scale >= g_nposts) return;
    int slot = o->bold - 2;
    const float shade = slot == 0 ? 1.f : (abs(slot) == 1 ? .78f : .36f);
    float a = alpha * shade;
    /* Short horizontal slide after a D-pad or touch selection. */
    float moving = (float)(now_s - deck_moved_t0);
    if (moving >= 0.f && moving < .24f)
        x += deck_direction * 20.f * (1.f - moving / .24f);
    if (f) y -= slot == 0 ? 10.f : (abs(slot) == 1 ? 8.f : 5.f);
    Post *p = &g_posts[o->scale];
    const PostText *t = &p->t[lang];
    float w = o->w, h = o->h;
    unsigned frame_color = slot == 0 ? C_WHITE :
                           abs(slot) == 1 ? C_BTNBRD : C_BORDER;
    /* Slight shadow only, no focus halo or scaling for side cards. */
    vita2d_draw_rectangle(x + 6, y + 8, w, h, col_alpha(C_SH2, alpha * .68f));
    vita2d_draw_rectangle(x, y, w, h, col_alpha(C_PANEL, a));
    float ch = (w - 8) * 9.f / 16.f;
    if (cover_tex[o->scale]) {
        tex_draw(cover_tex[o->scale], x + 4, y + 4, w - 8, ch,
                 col_alpha(C_WHITE, a));
    } else {
        draw_image_placeholder(x + 4, y + 4, w - 8, ch, a);
    }
    vita2d_draw_rectangle(x + 4, y + 4 + ch, w - 8, 4,
                           col_alpha(C_BTNBRD, a));
    frame_rect(x, y, w, h, 4, col_alpha(frame_color, a));
    float ty = y + 12 + ch, tw = w - 24;
    char *lines[4];
    char buffer[480];
    int tag_lines = wrap_body(t->tag, (int)tw, lines, 1, buffer, sizeof(buffer));
    if (tag_lines) body_draw(lines[0], x + 12, ty, col_alpha(C_MUTED, a));
    ty += 22;
    int count = wrap_title(t->title, 2, (int)tw, lines, 2, buffer, sizeof(buffer));
    for (int i = 0; i < count; i++)
        title_draw(lines[i], x + 12, ty + i * 24, 2, col_alpha(C_WHITE, a));
    /* Status at the bottom, clipped to a single readable line. */
    count = wrap_body(t->status, (int)tw, lines, 1, buffer, sizeof(buffer));
    if (count && y + h - 28 > ty + 10)
        body_draw(lines[0], x + 12, y + h - 26, col_alpha(C_SOFT, a));
    if (slot == 0 && f) {
        /* Protagonist only; sides only lift by 5–8 px. */
        frame_rect(x - 3, y - 3, w + 6, h + 6, 3, col_alpha(C_WHITE, alpha));
    }
}

static int focused(int it) { return it >= 0 && it == focus; }
static int last_focus = -2;
static double focus_t0 = -10;

static void draw_page(void) {
    float oy = cam;
    if (focus != last_focus) {
        last_focus = focus;
        focus_t0 = now_s;
    }
    for (int i = 0; i < nops; i++) {
        Op *o = &ops[i];
        float dy, al;
        if (!pop_state(o->pop, &dy, &al)) continue;
        float y = o->y - oy + dy, x = o->x;
        if (o->type != OP_HALO && (y > SCR_H || y + o->h + 64 < 0)) continue;
        if (o->type == OP_HALO && (y > SCR_H || y + o->h < 0)) continue;
        if (o->item >= 0 && o->item == pressed_item && now_s - pressed_t0 < .12) {
            x += 4;
            y += 4;
        }
        int f = focused(o->item);
        unsigned c = col_alpha(f ? o->cf : o->c, al);
        if (o->type == OP_TITLE && o->bold == 3 && !f) {
            /* Low-frequency, subtle alpha pulse; no whole-screen flashing. */
            float pulse = .72f + .28f * (.5f + .5f * sinf((float)now_s * 2.1f));
            c = col_alpha(C_GOLD, al * pulse);
        }
        switch (o->type) {
        case OP_RECT: vita2d_draw_rectangle(x, y, o->w, o->h, c); break;
        case OP_FRAME: frame_rect(x, y, o->w, o->h, o->bold == 2 ? 2 : 4, c); break;
        case OP_TITLE:
            if (o->bold == 2) {
                title_draw(o->s, x + 8, y + 8, o->scale, col_alpha(RGBA8(0x1A, 0x1A, 0x1A, 0xFF), al));
                title_draw(o->s, x + 4, y + 4, o->scale, col_alpha(C_SHADOW, al));
            } else if (o->shadow) {
                title_draw(o->s, x + 4, y + 4, o->scale, col_alpha(o->shadow, al));
            }
            title_draw(o->s, x, y, o->scale, c);
            break;
        case OP_BODY:
            if (o->bold) body_draw_bold(o->s, x, y, c);
            else body_draw(o->s, x, y, c);
            break;
        case OP_TEX: {
            vita2d_texture *t = o->tex;
            if (o->image_kind == 1) t = (unsigned)o->image_index<(unsigned)g_nposts?cover_tex[o->image_index]:NULL;
            else if (o->image_kind == 2) t = (unsigned)o->image_index<(unsigned)shot_count?shot_tex[o->image_index]:NULL;
            else if (o->image_kind == 3) t = (unsigned)o->image_index<(unsigned)g_nposts?download_icon_tex[o->image_index]:NULL;
            if (t) tex_draw(t, x, y, o->w, o->h, c);
            else if (o->image_kind) draw_image_placeholder(x, y, o->w, o->h, al);
            break;
        }
        case OP_HALO: {
            float a = f ? o->af : o->a;
            float d = 0;
            if (f && now_s - focus_t0 < .12) {
                /* o halo "abre" ao receber o foco, em 3 passos */
                int st = (int)((now_s - focus_t0) / .04) + 1;
                d = 8 * (1 - st / 3.f);
                if (o->a <= 0) a *= st / 3.f;
            }
            if (a > 0) halo_draw(x + d, y + d, o->w - 2 * d, o->h - 2 * d, o->scale, a * al);
            break;
        }
        case OP_BAR: {
            int pct=o->scale;
            if(o->bold==3) {
                float elapsed=fmaxf(0.f,fminf(1.f,(float)((now_s-o->pop)/.70)));
                elapsed=1.f-powf(1.f-elapsed,3.f);
                pct=(int)(pct*elapsed+.5f);
            }
            draw_bar(x,y,o->w,pct);
            break;
        }
        case OP_STAGE: draw_stage(o, oy); break;
        case OP_DECK_CARD: draw_deck_card(o, x, y, al, f); break;
        case OP_LOGO: draw_logo(x, y); break;
        case OP_PLAY: draw_play(x, y); break;
        case OP_BADGE: draw_badge(o->scale, x, y, f, al); break;
        case OP_DLJOB: draw_dljob(o, x, y, al); break;
        case OP_JOBROW: draw_jobrow(o, x, y, al); break;
        case OP_WARN: draw_warn(x, y, al); break;
        case OP_HLABEL: draw_header_label(o->scale, x, y, f, al); break;
        case OP_ICON: icon8(o->scale == A_SEARCH ? ICON_SEARCH : ICON_GEAR, x, y, 4, col_alpha(C_SOFT, al)); break;
        case OP_TROPHY: { /* troféu 10x10 em pixel art */
            static const char *TR[10] = {".########.", "##.####.##", "#..####..#", "##.####.##", "..######..",
                                         "...####...", "....##....", "....##....", "..######..", "..######.."};
            float k = o->scale;
            for (int r = 0; r < 10; r++) /* sombra de 1 pixel, como o drop-shadow do site */
                for (int c = 0; c < 10; c++)
                    if (TR[r][c] == '#') vita2d_draw_rectangle(x + c * k + k, y + r * k + k, k, k, col_alpha(RGBA8(0, 0, 0, 0xFF), al));
            for (int r = 0; r < 10; r++)
                for (int c = 0; c < 10; c++)
                    if (TR[r][c] == '#') vita2d_draw_rectangle(x + c * k, y + r * k, k, k, col_alpha(C_GOLD, al));
            vita2d_draw_rectangle(x + 2 * k, y + 1 * k, k, 3 * k, col_alpha(RGBA8(0xFF, 0xF6, 0xC8, 0xFF), al));
            break;
        }
        case OP_TRI: /* back arrow or mirrored right arrow in carousel */
            for (int i = 0; i < 4; i++) {
                int dx = o->scale == 1 ? (3 - i) * 4 : i * 4;
                vita2d_draw_rectangle(x + dx, y + 6 - i * 2, 4, 4 + i * 4, c);
            }
            break;
        default: break;
        }
    }
}

/* ---------------------------------------------------------------- dicas */

static void btn_icon(int kind, float x, float y) {
    /* ✕ ○ △ □ em pixels, 16x16 */
    unsigned c = C_WHITE;
    if (kind == 0) {
        for (int i = 0; i < 4; i++) {
            vita2d_draw_rectangle(x + 2 + i * 3, y + 2 + i * 3, 3, 3, c);
            vita2d_draw_rectangle(x + 11 - i * 3, y + 2 + i * 3, 3, 3, c);
        }
    } else if (kind == 1) {
        vita2d_draw_rectangle(x + 5, y + 1, 6, 3, c);
        vita2d_draw_rectangle(x + 5, y + 12, 6, 3, c);
        vita2d_draw_rectangle(x + 1, y + 5, 3, 6, c);
        vita2d_draw_rectangle(x + 12, y + 5, 3, 6, c);
        vita2d_draw_rectangle(x + 3, y + 3, 3, 3, c);
        vita2d_draw_rectangle(x + 10, y + 3, 3, 3, c);
        vita2d_draw_rectangle(x + 3, y + 10, 3, 3, c);
        vita2d_draw_rectangle(x + 10, y + 10, 3, 3, c);
    } else if (kind == 2) {
        for (int i = 0; i < 5; i++) vita2d_draw_rectangle(x + 7 - i * 1.5f, y + 2 + i * 2.6f, 2 + i * 3, 3, c);
    } else if (kind == 3) {
        frame_rect(x + 2, y + 2, 12, 12, 3, c); /* □ */
    } else if (kind == 4) { /* direcional */
        vita2d_draw_rectangle(x + 6, y, 4, 16, c);
        vita2d_draw_rectangle(x, y + 6, 16, 4, c);
    }
}

static float hint_slide = 0;

static float hint(float x, int icon, const char *label, const char *key) {
    float y = SCR_H - 30 + hint_slide;
    if (key) {
        body_draw(key, x, y, C_MUTED);
        x += body_width(key) + 8;
    } else {
        btn_icon(icon, x, y + 5);
        x += 22;
    }
    body_draw(label, x, y, C_WHITE);
    return x + body_width(label) + 24;
}

static float draw_hints(void) {
    vita2d_draw_rectangle(0, SCR_H - 36 + hint_slide, SCR_W, 36, RGBA8(0x06, 0x06, 0x06, 0xE6));
    vita2d_draw_rectangle(0, SCR_H - 36 + hint_slide, SCR_W, 4, C_LINE);
    float x = 24;
    if (viewer >= 0) {
        x = hint(x, 1, TXT(S_H_CLOSE), NULL);
        x = hint(x, 0, TXT(S_H_NEXT), "L/R");
        return x;
    }
    if (snd_menu) {
        x = hint(x, 4, TXT(S_H_MOVE), NULL);
        x = hint(x, 0, TXT(S_H_SELECT), NULL);
        x = hint(x, 1, TXT(S_H_CLOSE), NULL);
        return x;
    }
    if (settings_open) {
        x = hint(x, 4, TXT(S_H_MOVE), NULL);
        x = hint(x, 0, TXT(S_H_SELECT), NULL);
        x = hint(x, 1, TXT(S_H_CLOSE), NULL);
        return x;
    }
    x = hint(x, 4, TXT(S_H_MOVE), NULL);
    x = hint(x, 0, TXT(S_H_SELECT), NULL);
    x = hint(x, 1, TXT(S_H_BACK), NULL);
    x = hint(x, 0, TXT(S_H_SCROLL), "L/R");
    return x;
}

/* barra de rolagem em pixels, na borda direita */
static double scroll_t = -10;
static void draw_scrollbar(float alpha) {
    float viewh = SCR_H - hint_h;
    if (page_h <= SCR_H + 4) return;
    float top = 112, bot = viewh - 8;
    if (cam > 80) top = 8;
    float track = bot - top, th = track * viewh / page_h;
    if (th < 24) th = 24;
    float max = page_h - SCR_H, k = max > 0 ? cam / max : 0;
    if (k > 1) k = 1;
    float y = top + (track - th) * k;
    int active = now_s - scroll_t < .6;
    vita2d_draw_rectangle(SCR_W - 10, top, 4, track, col_alpha(RGBA8(0x1A, 0x1A, 0x1A, 0xFF), alpha));
    vita2d_draw_rectangle(SCR_W - 10, (int)(y / 4) * 4, 4, th, col_alpha(active ? C_WHITE : C_BORDER, alpha));
}

/* Native vote feedback overlay. Always in screen coordinates (not page
 * coordinates): users can submit at any scroll position and still see it.
 * This is a submission animation, not a success acknowledgement. */
static void draw_poll_vote_animation(void) {
    if (view != V_POST || view_post != poll_anim_post ||
        !poll_box_tex || !poll_paper_tex || poll_box_page_y < 0) return;
    PollState ps; poll_state(&ps);
    if (strcmp(ps.id,g_posts[view_post].poll_id)!=0 || ps.answered) return;
    float elapsed = (float)(now_s - poll_anim_t0);
    /* The paper floats above the ballot box, no insertion. */
    if (elapsed < 0.f || (!ps.busy && !ps.answered)) return;
    float alpha = 1.f;
    float top = poll_box_page_y - cam;
    float bob = 5.f * sinf(elapsed * 5.5f);
    tex_draw(poll_paper_tex,427,top - 126 + bob,106,121,
             col_alpha(C_WHITE,alpha));
}

static void draw_viewer(void) {
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 0xF2));
    if (viewer < 0 || viewer >= shot_count) return;
    vita2d_texture *image=viewer_full_index==viewer && viewer_full_tex ? viewer_full_tex : shot_tex[viewer];
    if (image) {
        float iw=vita2d_texture_get_width(image), ih=vita2d_texture_get_height(image);
        float scale=fminf(SCR_W/iw,(SCR_H-36.f)/ih);
        float w=floorf(iw*scale), h=floorf(ih*scale);
        tex_draw(image,floorf((SCR_W-w)/2),floorf((SCR_H-36-h)/2),w,h,C_WHITE);
    } else draw_image_placeholder(32,4,896,504,1);
    char n[32];
    snprintf(n, sizeof(n), "%d/%d", viewer + 1, shot_count);
    title_draw(n, SCR_W - 24 - title_width(n, 2), SCR_H - 28, 2, C_WHITE);
}

/* ================================================================ navegação */

static void settings_save(void) {
    sceIoMkdir(WS_DATA, 0777);
    FILE *f = fopen(WS_DATA "/settings.txt", "w");
    if (!f) return;
    fprintf(f, "lang=%s\nsound=%d\nmusic=%d\nost=%d\nbright=%d\nbackground=%d\n",
            lang == LANG_EN ? "en" : "pt", audio_enabled(), audio_music(), audio_ost_mode(), brightness,
            background_downloads);
    fclose(f);
}

static void settings_load(void) {
    FILE *f = fopen(WS_DATA "/settings.txt", "r");
    if (!f) return;
    char l[64];
    while (fgets(l, sizeof(l), f)) {
        if (!strncmp(l, "lang=pt", 7)) lang = LANG_PT;
        if (!strncmp(l, "lang=en", 7)) lang = LANG_EN;
        if (!strncmp(l, "sound=0", 7)) audio_set_enabled(0);
        if (!strncmp(l, "music=0", 7)) audio_set_music(0);
        if (!strncmp(l, "ost=", 4)) {
            int mode = atoi(l + 4);
            if (mode >= 0 && mode < AUDIO_OST_COUNT) audio_set_ost_mode(mode);
        }
        if (!strncmp(l, "bright=", 7)) {
            brightness = atoi(l + 7);
            if (brightness < 40 || brightness > 100) brightness = 100;
        }
        if (!strncmp(l, "background=", 11)) background_downloads = atoi(l + 11) != 0;
    }
    fclose(f);
}


static void cam_follow(void) {
    if (focus < 0 || focus >= nitems) return;
    Item *it = &items[focus];
    float top = it->y - 48, bot = it->y + it->h + 20;
    float viewh = SCR_H - hint_h;
    if (it->h + 96 > viewh) bot = top + viewh;
    if (top < cam_target) cam_target = top;
    if (bot > cam_target + viewh) cam_target = bot - viewh;
}

static void cam_clamp(void) {
    float max = page_h - SCR_H + (hint_h - 36);
    if (max < 0) max = 0;
    if (cam_target < 0) cam_target = 0;
    if (cam_target > max) cam_target = max;
}

static void set_focus(int f, int sound) {
    if (f == focus) return;
    focus = f;
    if (sound && f >= 0) sfx("hover");
    cam_follow();
    cam_clamp();
}

static void wipe(void) { wipe_t0 = now_s; }

static void go(int v, int arg) {
    int anim_home = v == V_HOME && view != V_HOME && started && now_s - intro_t0 >= T_DONE;
    if (anim_home) {
        home_t0 = now_s;
        sfx("home");
    }
    if ((v == V_DLS || v == V_SEARCH) && view != V_DLS && view != V_SEARCH) {
        dls_from = view;
        dls_from_arg = view == V_POST ? view_post : view_cat;
    }
    if (view != V_DLS && view != V_SEARCH) from_view = view;
    view = v;
    view_t0 = now_s;
    if (v == V_CAT) {
        if (arg >= 0 && arg < CAT_COUNT &&
            (from_view == V_HOME || (from_view == V_CAT && view_cat != arg)))
            cat_filter[arg] = -1;
        view_cat = arg;
    }
    if (v == V_POST) {
        view_post = arg;
        load_shots(arg);
    } else {
        free_shots();
    }
    focus = -1;
    cam = cam_target = 0;
    rebuild();
    if (!anim_home) wipe(); /* no início a própria capa faz a transição */
    /* foco inicial */
    if (v == V_POST) focus = find_item(A_BACK, 0);
    else if (v == V_SEARCH) focus = find_item(A_SEARCHBOX, 0);
    else if (v == V_DLS) {
        focus = find_item(A_CANCEL, -1);
        for (int i = 0; i < nitems && focus < 0; i++)
            if (items[i].act == A_CANCEL) focus = i;
        if (focus < 0) focus = find_item(A_BACK, 0);
    } else if (v == V_CAT) {
        focus = find_item(A_CAT_FILTER, cat_filter[view_cat]);
        if (focus < 0) focus = find_item(A_CAT_FILTER, -1);
        if (focus < 0) focus = find_item(A_HOME, 0);
    } else {
        focus = find_item(A_POST, feat);
        /* o palco também é A_POST; prefira o botão "Ver detalhes" */
        for (int i = 0; i < nitems; i++)
            if (items[i].act == A_POST && items[i].arg == feat && items[i].h <= 96) focus = i;
    }
    if (v == V_HOME) cam = cam_target = 0; /* o início abre sempre no topo */
    else cam_follow();
    cam_clamp();
}

/* On Vita, the browser cannot render modern GitHub: use the static GitHub Vita
 * Lite mirror instead. The public website keeps its original github.com links.
 * Release asset downloads must retain their direct URL. */
static const char *vita_github_url(const char *url, char *out, size_t cap) {
    static const char *prefix = "https://github.com/";
    if (!url || strncmp(url, prefix, strlen(prefix)) != 0) return url;
    const char *path = url + strlen(prefix);
    if (!strncmp(path, "WolffsRoom", 10) &&
        (path[10] == 0 || path[10] == '?' || path[10] == '#')) {
        snprintf(out, cap, "https://wolffsroom.github.io/WolffsStore/");
        return out;
    }
    char owner[80] = "", repo[112] = "";
    if (sscanf(path, "%79[^/]/%111[^/?#]", owner, repo) != 2) return url;
    if (strstr(path, "/releases/download/")) return url; /* actual asset */
    const char *after = strchr(path, '/');
    if (!after) return url;
    after = strchr(after + 1, '/');
    const char *section = "";
    if (after && !strncmp(after, "/releases", 9)) section = "releases/";
    else if (after && !strncmp(after, "/issues", 7)) section = "issues/";
    snprintf(out, cap, "https://wolffsroom.github.io/WolffsStore/%s/%s/%s", owner, repo, section);
    return out;
}

static void open_url(const char *url) {
    if (!url) return;
    char mapped[520], uri[620];
    const char *target = vita_github_url(url, mapped, sizeof(mapped));
    snprintf(uri, sizeof(uri), "webmodal: %s", target);
    sceAppMgrLaunchAppByUri(0xFFFFF, uri);
}

/* ---------------------------------------------------------------- avisos (toasts) */

typedef struct { char text[192]; double t0; } Toast;
static Toast toasts[4];

static void toast(const char *msg) {
    memmove(&toasts[1], &toasts[0], sizeof(Toast) * 3);
    snprintf(toasts[0].text, sizeof(toasts[0].text), "%s", msg);
    toasts[0].t0 = now_s;
}

static void close_update_notes(void) {
    update_notes_visible = 0;
    fs_write(WS_DATA "/release_notes_seen.txt", WS_VERSION,
             (int)strlen(WS_VERSION));
    sfx("confirm");
}

static void close_plugin_advice(int install) {
    if (plugin_advice_post < 0) return;
    int pi = plugin_advice_post, di = plugin_advice_dl;
    plugin_advice_post = plugin_advice_dl = -1;
    if (install) {
        Post *p = &g_posts[pi];
        const char *project = p->t[lang].title;
        if (jobs_add(p, di, project && project[0] ? project : p->dls[di].name, 0) >= 0)
            sfx("download");
    } else sfx("cancel");
}

/* Config compatibility is advisory-only: OK never authorizes a download. */
static void ws_vdb_open(int mode){vdb_opened=now_s;vdb_modal=mode;vdb_row=0;vdb_touch=-1;++vdb_generation;}
static int ws_vdb_request(void){
#ifdef WS_UNIFIED_SERVICE
 LpVdbReport report={0};int r=lp_vdb_check_vita(&report);if(r==LP_VDB_CLEAR)return 0;
 if(background_downloads){background_downloads=0;settings_save();}
 vdb_error=r;vdb_disable_failed=0;ws_vdb_open(r<0?3:r==LP_VDB_RESTART?2:1);sfx("open");return 1;
#else
 return 0;
#endif
}
static void ws_vdb_select(int choice){
 int mode=vdb_modal;if(!mode)return;vdb_modal=0;vdb_touch=-1;++vdb_generation;
#ifdef WS_UNIFIED_SERVICE
 if(mode==1&&choice==0){LpVdbReport report={0};int r=lp_vdb_disable_vita(&report);background_downloads=0;settings_save();vdb_error=r;vdb_disable_failed=r<0;ws_vdb_open(r<0?3:2);return;}
 if(mode==2&&choice==0){int r=scePowerRequestColdReset();if(r<0){vdb_error=r;vdb_disable_failed=2;ws_vdb_open(3);}return;}
#endif
 sfx("back");
}
static int ws_vdb_hit(float x,float y){
 if(y<358||y>=406)return -1;
 if(vdb_modal==3)return x>=324&&x<636?0:-1;
 return x>=132&&x<460?0:x>=500&&x<828?1:-1;
}

static void close_data_choice(int accept) {
    if (data_choice_post < 0) return;
    int pi = data_choice_post, di = data_choice_dl, background = data_choice_row == 1, beta = data_choice_beta;
    data_choice_beta=0;
#ifdef WS_BETA_TEST
    if(beta==2){
        data_choice_post=data_choice_dl=-1;
        if(!accept||(background&&!background_downloads)){sfx("back");return;}
        if(background&&ws_vdb_request())return;
        int id=jobs_add_nothuman_mode(di,background);
        if(id>=0){sfx("download");go(V_DLS,0);}else toast("Download queue unavailable");
        return;
    }
#endif
    if(accept&&background&&ws_vdb_request()){data_choice_post=data_choice_dl=-1;return;}
    data_choice_post = data_choice_dl = -1;
    if (!accept) { sfx("back"); return; }
    Post *p = &g_posts[pi];
    const char *title = p->t[lang].title;
    int id;
#ifdef WS_BETA_TEST
    if(beta)id=jobs_add_beta_mode(p->slug,di,background);else
#endif
    id = background ? jobs_add_background(p, di, title && title[0] ? title : p->dls[di].name) :
                          jobs_add(p, di, title && title[0] ? title : p->dls[di].name, 0);
    if (id >= 0) { sfx("download"); go(V_DLS, 0); }
}

static void close_translation_confirm(int install) {
    if (trans_confirm_post < 0) return;
    int pi = trans_confirm_post, di = trans_confirm_dl;
    if (install && (trans_confirm_backup || trans_confirm_base_missing ||
                    (!trans_confirm_app && !trans_confirm_plugin))) {
        sfx("back");
        return; /* backup existente ou jogo base ausente: não instalar */
    }
    trans_confirm_post = trans_confirm_dl = -1;
    if (install) {
        Post *p = &g_posts[pi];
        if (jobs_add(p, di, p->dls[di].name, 1) >= 0) {
            sfx("confirm");
            if (p->dls[di].type == DL_APP_FILES)
                toast(TXT(S_APP_LIVEAREA));
            else
                toast(TXT(S_TRANS_INSTALLING));
        }
    } else sfx("back");
}

static void toggle_lang(void) {
    lang = !lang;
    jobs_set_language(lang);
    settings_save();
    sfx("tick");
    int f = focus;
    rebuild();
    focus = f < nitems ? f : nitems - 1;
    cam_clamp();
}

static void toggle_sound(void) {
    audio_set_enabled(!audio_enabled());
    if (audio_enabled()) sfx("on");
    settings_save();
}

static void letters_wave(double at, int notes);

static void start_sync(int manual) {
    if (sync_state() == SYNC_RUNNING) return;
    sync_manual = manual;
    sync_reported = 0;
    sync_start();
    if (manual) {
        sfx("tick");
        letters_wave(now_s, 0);
        toast(TXT(S_SYNCING));
    }
}

/* ---------------------------------------------------------------- janela de configurações */

enum { SET_SFX, SET_MUSIC, SET_OST, SET_LANG, SET_BRIGHT, SET_BACKGROUND, SET_COUNT };
enum { SETTINGS_ROOT, SETTINGS_AUDIO, SETTINGS_VISUAL, SETTINGS_GENERAL, SETTINGS_BETA, SETTINGS_BETA_PROJECTS };

#ifdef WS_BETA_TEST
#define BETA_PAGE_SIZE 4
static int beta_page;
static int beta_general_row(void){return 1+!!WS_BACKGROUND_DATA;}
static int beta_post_return;
static int beta_list(BetaProjectRef *refs){
 return beta_project_list(refs,BETA_MAX_PROJECTS);
}
static int beta_post_index(const char *slug){
 for(int i=0;i<g_nposts;i++)if(!strcmp(g_posts[i].slug,slug))return i;
 return -1;
}
static int beta_page_count(int n){return n>0?(n+BETA_PAGE_SIZE-1)/BETA_PAGE_SIZE:1;}
static int beta_visible_rows(int n){
 int pages=beta_page_count(n);
 if(beta_page>=pages)beta_page=pages-1;
 if(beta_page<0)beta_page=0;
 int left=n-beta_page*BETA_PAGE_SIZE;
 return left>BETA_PAGE_SIZE?BETA_PAGE_SIZE:left>0?left:0;
}
static const char *beta_status_label(const BetaState *bs){
 if(bs->busy)return lang==LANG_PT?"Verificando...":"Checking...";
 switch(bs->status){
 case BETA_ACTIVE:return lang==LANG_PT?"Ativo":"Active";
 case BETA_REVOKED:return lang==LANG_PT?"Revogado":"Revoked";
 case BETA_EXPIRED:return lang==LANG_PT?"Expirado":"Expired";
 case BETA_INVALID:return lang==LANG_PT?"Acesso invalido":"Invalid access";
 case BETA_UNAVAILABLE:return lang==LANG_PT?"Indisponivel":"Unavailable";
 default:return lang==LANG_PT?"Nao ativado":"Not activated";
 }
}
#endif

#if defined(WS_BETA_TEST) && WS_BACKGROUND_DATA
static void livearea_check_begin(void){
    static Post check;
    const char *title=lang==LANG_PT?"Teste de download em segundo plano":"Background download test";
    ws_background_check(&check,title,WS_BG_OWNER);
    if(ws_vdb_request())return;
    int id=jobs_add_background(&check,0,title);
    if(id<0){toast(lang==LANG_PT?"Não foi possível iniciar o teste.":"Could not start the download test.");return;}
    settings_open=0;settings_save();sfx("download");go(V_DLS,0);
}
#endif
static int settings_rows(void) {
#ifdef WS_BETA_TEST
    if(settings_page == SETTINGS_GENERAL) return beta_general_row()+1+!!WS_BACKGROUND_DATA;
    if(settings_page == SETTINGS_BETA) return 5;
    if(settings_page == SETTINGS_BETA_PROJECTS){
        BetaProjectRef refs[BETA_MAX_PROJECTS];int n=beta_list(refs);
        int visible=beta_visible_rows(n);
        return visible+(beta_page_count(n)>1?1:0)+(n==0?1:0);
    }
#endif
    if (settings_page == SETTINGS_ROOT || settings_page == SETTINGS_AUDIO) return 3;
#if WS_BACKGROUND_DATA
    if (settings_page == SETTINGS_GENERAL) return 2;
#endif
    return 1;
}
/* Visual and General have independent row lists so future settings can be
 * added without growing the root modal. */
static int settings_option(int row) {
    static const int audio_rows[] = {SET_SFX, SET_MUSIC, SET_OST};
    if (settings_page == SETTINGS_AUDIO && row >= 0 && row < 3)
        return audio_rows[row];
    if (settings_page == SETTINGS_VISUAL && row == 0) return SET_BRIGHT;
    if (settings_page == SETTINGS_GENERAL && row == 0) return SET_LANG;
#if WS_BACKGROUND_DATA
    if (settings_page == SETTINGS_GENERAL && row == 1) return SET_BACKGROUND;
#endif
    return -1;
}
static void settings_geometry(float *x, float *y, float *w, float *h, float *rh) {
    *w = 624;
    *rh = 58;
#ifdef WS_BETA_TEST
    if(settings_page==SETTINGS_BETA){*w=760;*rh=58;}
    if(settings_page==SETTINGS_BETA_PROJECTS){*w=888;*rh=68;}
#endif
    *h = 148 + settings_rows() * *rh;
    *x = (SCR_W - *w) / 2;
    *y = (SCR_H - *h) / 2;
}
static void open_settings(void) {
#ifdef WS_BETA_TEST
    beta_post_return=0;
#endif
    settings_open = 1;
    settings_page = SETTINGS_ROOT;
    settings_row = settings_root_row = 0;
    settings_t0 = now_s;
    sfx("open");
}
static void close_settings(void) {
    settings_open = 0;
    settings_save();
    sfx("back");
}
static void settings_back(void) {
#ifdef WS_BETA_TEST
    if(settings_page==SETTINGS_BETA_PROJECTS){settings_page=SETTINGS_BETA;settings_row=2;settings_t0=now_s;sfx("back");return;}
    if(settings_page==SETTINGS_BETA){settings_page=SETTINGS_GENERAL;settings_row=beta_general_row();settings_t0=now_s;sfx("back");return;}
#endif
    if (settings_page != SETTINGS_ROOT) {
        settings_page = SETTINGS_ROOT;
        settings_row = settings_root_row;
        settings_t0 = now_s;
        settings_save();
        sfx("back");
    } else close_settings();
}
static void settings_change(int dir) {
    if (settings_page == SETTINGS_ROOT) {
        if (dir == 0) {
            settings_root_row = settings_row;
            settings_page = settings_row == 0 ? SETTINGS_AUDIO :
                            settings_row == 1 ? SETTINGS_VISUAL : SETTINGS_GENERAL;
            settings_row = 0;
            settings_t0 = now_s;
            sfx("open");
        }
        return;
    }
#ifdef WS_BETA_TEST
#if WS_BACKGROUND_DATA
    if(settings_page==SETTINGS_GENERAL&&settings_row==beta_general_row()+1){
        if(dir==0)livearea_check_begin();
        return;
    }
#endif
    if(settings_page==SETTINGS_GENERAL&&settings_row==beta_general_row()){
        if(dir==0){settings_page=SETTINGS_BETA;settings_row=0;settings_t0=now_s;sfx("open");}
        return;
    }
    if(settings_page==SETTINGS_BETA){
        if(dir!=0)return;
        if(settings_row==0)open_beta_key();
        else if(settings_row==2){BetaState bs;beta_state(&bs);if(!bs.active){toast(lang==LANG_PT?"Acesso indisponivel":"Access unavailable");return;}beta_page=0;settings_page=SETTINGS_BETA_PROJECTS;settings_row=0;settings_t0=now_s;sfx("open");}
        else if(settings_row==4)beta_refresh();
        return;
    }
    if(settings_page==SETTINGS_BETA_PROJECTS){
        BetaProjectRef refs[BETA_MAX_PROJECTS];int n=beta_list(refs),visible=beta_visible_rows(n),pages=beta_page_count(n);
        if(dir!=0){if(pages>1){beta_page=(beta_page+(dir<0?pages-1:1))%pages;settings_row=0;sfx("tick");}return;}
        if(settings_row>=visible){if(pages>1){beta_page=(beta_page+1)%pages;settings_row=0;sfx("tick");}return;}
        int idx=beta_page*BETA_PAGE_SIZE+settings_row;
        if(idx<0||idx>=n)return;
        int pi=beta_post_index(refs[idx].slug);
        if(pi<0){toast(lang==LANG_PT?"Post indisponivel. Sincronize a loja.":"Post unavailable. Sync the store.");return;}
        BetaProject check;if(!beta_project(refs[idx].slug,&check))return;
        settings_open=0;beta_post_return=pi+1;sfx("open");go(V_POST,pi);return;
    }
#endif
    switch (settings_option(settings_row)) {
    case SET_SFX:
        audio_set_enabled(!audio_enabled());
        if (audio_enabled()) sfx("on");
        break;
    case SET_MUSIC:
        audio_set_music(!audio_music());
        sfx("tick");
        break;
    case SET_OST: {
        int mode = audio_ost_mode();
        static const int order[AUDIO_OST_COUNT]={5,0,1,2,3,4,6};
        int at=0;while(at<AUDIO_OST_COUNT&&order[at]!=mode)at++;if(at>=AUDIO_OST_COUNT)at=0;
        mode=order[(at+(dir<0?AUDIO_OST_COUNT-1:1))%AUDIO_OST_COUNT];
        audio_ost_refresh_clock();
        audio_set_ost_mode(mode);
        sfx("tick");
        break;
    }
    case SET_LANG: toggle_lang(); break;
    case SET_BACKGROUND:
        if(!background_downloads&&ws_vdb_request())return;
        background_downloads = !background_downloads;
        sfx("tick");
        break;
    case SET_BRIGHT:
        if (dir == 0) brightness = brightness >= 100 ? 40 : brightness + 10;
        else brightness += dir * 10;
        if (brightness > 100) brightness = 100;
        if (brightness < 40) brightness = 40;
        sfx("tick");
        break;
    }
    settings_save();
}
static void draw_settings(void) {
    if (!settings_open) return;
    double e = now_s - settings_t0;
    float progress = fmaxf(0.f, fminf(1.f, (float)(e / .23)));
    float k = 1.f - powf(1.f - progress, 3.f);
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, (int)(0xD0 * k)));
    float x, y, w, h, rh;
    settings_geometry(&x, &y, &w, &h, &rh);
    y += 12 * (1 - k);
    halo_draw(x - 24, y - 24, w + 48, h + 48, 1, k);
    vita2d_draw_rectangle(x, y, w, h, col_alpha(C_PANEL, k));
    frame_rect(x, y, w, h, 4, col_alpha(C_WHITE, k));

    int category = settings_page == SETTINGS_AUDIO ? S_SET_CAT_AUDIO :
                   settings_page == SETTINGS_VISUAL ? S_SET_CAT_VISUAL : S_SET_CAT_GENERAL;
    const char *heading = settings_page == SETTINGS_BETA_PROJECTS ? (lang==LANG_PT?"Projetos Beta":"Beta Projects") : settings_page == SETTINGS_BETA ? "Beta Testers" : settings_page == SETTINGS_ROOT ? TXT(S_SETTINGS) : TXT(category);
    char t[64];
    snprintf(t, sizeof(t), "%s", heading);
    upper_latin1(t);
    icon8(ICON_GEAR, x + 24, y + 26, 3, col_alpha(C_WHITE, k));
    title_draw_shadow(t, x + 68, y + 32, 2, col_alpha(C_WHITE, k), col_alpha(C_SHADOW, k));
    const char *ver = "Wolff's Store v" WS_VERSION;
    if(title_width(t,2)+68+body_width(ver)+48<=w)
        body_draw(ver, x + w - 24 - body_width(ver), y + 34, col_alpha(C_SOFT, k));
    else body_draw(ver,x+w-24-body_width(ver),y+54,col_alpha(C_SOFT,k));
    vita2d_draw_rectangle(x + 24, y + 74, w - 48, 4, col_alpha(C_LINE, k));
    const int rows = settings_rows();
#ifdef WS_BETA_TEST
    BetaState bs;beta_state(&bs);
    BetaProjectRef refs[BETA_MAX_PROJECTS];int bn=settings_page==SETTINGS_BETA_PROJECTS?beta_list(refs):0;
    int bv=settings_page==SETTINGS_BETA_PROJECTS?beta_visible_rows(bn):0;
    if(settings_row>=rows)settings_row=rows-1;
#endif
    static const int groups[3] = {S_SET_CAT_AUDIO, S_SET_CAT_VISUAL, S_SET_CAT_GENERAL};
    static const int options[SET_COUNT] = {S_SET_SFX, S_SET_MUSIC, S_SET_OST, S_SET_LANG, S_SET_BRIGHT, -1};
    static const char *tracks[2][AUDIO_OST_COUNT] = {
        {"", "Original", "Morning", "Afternoon", "Night", "Default", "Dawn"},
        {"", "Original", "Manhã", "Tarde", "Noite", "Padrão", "Madrugada"}};

    for (int r = 0; r < rows; ++r) {
        float stagger = fmaxf(0.f, fminf(1.f, (float)((e - r * .038) / .20)));
        stagger = 1.f - powf(1.f - stagger, 3.f);
        float ry = y + 90 + r * rh + 10.f * (1.f - stagger);
        float rx = x + 24 + 16.f * (1.f - stagger), rw = w - 48;
        int focus_row = r == settings_row;
        if (focus_row) {
            float glow = .85f + .15f * sinf((float)now_s * 4.f);
            vita2d_draw_rectangle(rx, ry, rw, rh - 7, col_alpha(C_WHITE, k * glow));
        }
        unsigned tc = col_alpha(focus_row ? C_DARK : C_WHITE, k);
        int option = settings_option(r);
#ifdef WS_BETA_TEST
        if(settings_page==SETTINGS_BETA){
            const char *label=r==0?(lang==LANG_PT?"Key ativa":"Active Key"):r==1?"Status":r==2?(lang==LANG_PT?"Projetos autorizados":"Authorized projects"):r==3?(lang==LANG_PT?"Logado com:":"Logged in as:"):(lang==LANG_PT?"Atualizar acesso":"Refresh access");
            body_draw_bold(label,rx+18,ry+15,tc);
            char value[100]="";
            if(r==0){
                if(bs.session_key[0]){
                    if(strlen(bs.session_key)>14){
                        char first[33],second[33];snprintf(first,sizeof(first),"%.32s",bs.session_key);snprintf(second,sizeof(second),"%.32s",bs.session_key+32);
                        body_draw(first,rx+rw-18-body_width(first),ry+6,tc);
                        body_draw(second,rx+rw-18-body_width(second),ry+26,tc);
                        continue;
                    }
                    snprintf(value,sizeof(value),"%s",bs.session_key);
                }else snprintf(value,sizeof(value),"%s",bs.active?(lang==LANG_PT?"Sessao restaurada":"Restored session"):(lang==LANG_PT?"Inserir Key":"Enter key"));
            }else if(r==1)snprintf(value,sizeof(value),"%s",beta_status_label(&bs));
            else if(r==2){BetaProjectRef list[BETA_MAX_PROJECTS];int n=beta_list(list);snprintf(value,sizeof(value),"%d   >",n);}
            else if(r==3)snprintf(value,sizeof(value),"%s%s",bs.github[0]?"@":"",bs.github[0]?bs.github:"-");
            else snprintf(value,sizeof(value),">");
            body_draw(value,rx+rw-18-body_width(value),ry+15,tc);
            continue;
        }
        if(settings_page==SETTINGS_BETA_PROJECTS){
            if(r<bv){
                int idx=beta_page*BETA_PAGE_SIZE+r,pi=beta_post_index(refs[idx].slug);
                const char *name=pi>=0?g_posts[pi].t[lang].title:refs[idx].slug;
                char namebuf[256],wrapped[320],*lines[2];
                snprintf(namebuf,sizeof(namebuf),"%s",name&&*name?name:refs[idx].slug);
                int nl=wrap_body(namebuf,(int)(rw-80),lines,2,wrapped,sizeof(wrapped));
                for(int line=0;line<nl;line++)body_draw_bold(lines[line],rx+18,ry+4+line*19,tc);
                body_draw(refs[idx].version,rx+18,ry+42,tc);
                body_draw(pi>=0?">":"-",rx+rw-35,ry+20,tc);
            }else if(bn==0){
                body_draw(lang==LANG_PT?"Nenhum projeto disponivel":"No projects available",rx+18,ry+15,tc);
            }else{
                char page[64];snprintf(page,sizeof(page),lang==LANG_PT?"Pagina %d / %d    < >":"Page %d / %d    < >",beta_page+1,beta_page_count(bn));
                body_draw_bold(page,rx+18,ry+15,tc);
            }
            continue;
        }
#if WS_BACKGROUND_DATA
        if(settings_page==SETTINGS_GENERAL&&r==beta_general_row()+1){
            body_draw_bold(lang==LANG_PT?"Testar download em segundo plano":"Test background download",rx+18,ry+15,tc);
            body_draw(">",rx+rw-35,ry+15,tc);continue;
        }
#endif
        if(settings_page==SETTINGS_GENERAL&&r==beta_general_row()){
            body_draw_bold("Beta Testers",rx+18,ry+15,tc);
            body_draw(">",rx+rw-35,ry+15,tc);
            continue;
        }
#endif
        const char *label = option < 0 ? TXT(groups[r]) :
                            option == SET_BACKGROUND ? (lang == LANG_PT ? "Downloads em segundo plano" : "Background downloads") :
                            TXT(options[option]);
        body_draw_bold(label, rx + 18, ry + 15, tc);

        float vx = rx + rw - 19;
        /* Tiny pixel arrows stay consistent with the Store interface. */
        for (int i = 0; i < 4; ++i)
            vita2d_draw_rectangle(vx - 12 + i * 3, ry + 18 + i * 2, 3, 16 - i * 4, tc);
        if (settings_page == SETTINGS_ROOT) continue; /* submenu ▶, not switch */
        vx -= 22;
        if (option == SET_BRIGHT) {
            char pct[8];
            snprintf(pct, sizeof(pct), "%d%%", brightness);
            float pw = title_width(pct, 2);
            title_draw(pct, vx - pw, ry + 18, 2, tc);
            vx -= pw + 16;
            for (int step = 6; step >= 0; --step) {
                vx -= 12;
                vita2d_draw_rectangle(vx, ry + 18, 8, 16,
                    (40 + step * 10) <= brightness ? tc : col_alpha(focus_row ? C_SOFT : C_LINE, k));
            }
        } else {
            const char *value = option == SET_SFX ? TXT(audio_enabled() ? S_ON : S_OFF) :
                                option == SET_MUSIC ? TXT(audio_music() ? S_ON : S_OFF) :
                                option == SET_OST ? (audio_ost_mode() == 0 ? TXT(S_AUTO_OST) : keep(tracks[lang][audio_ost_mode()])) :
                                option == SET_BACKGROUND ? TXT(background_downloads ? S_ON : S_OFF) :
                                (lang == LANG_EN ? "English" : "Portugu\xeas (BR)");
            char up[48];
            snprintf(up, sizeof(up), "%s", value);
            upper_latin1(up);
            float vw = title_width(up, 2);
            title_draw(up, vx - vw, ry + 18, 2, tc);
            vx -= vw;
        }
        vx -= 26;
        for (int i = 0; i < 4; ++i)
            vita2d_draw_rectangle(vx + 9 - i * 3, ry + 18 + i * 2, 3, 16 - i * 4, tc);
    }
    float fy = y + 98 + rows * rh;
    vita2d_draw_rectangle(x + 24, fy, w - 48, 4, col_alpha(C_LINE, k));
    const char *hint = settings_page == SETTINGS_BETA || settings_page == SETTINGS_BETA_PROJECTS ? (lang==LANG_PT?"X Selecionar":"X Select") : settings_page == SETTINGS_ROOT ?
                        (lang == LANG_PT ? "X abre submenu" : "X opens submenu") : TXT(S_SET_HINT);
    body_draw(hint, x + 32, fy + 18, col_alpha(C_SOFT, k));
    float cx = x + w - 126;
    btn_icon(1, cx, fy + 24);
    body_draw(TXT(S_H_BACK), cx + 22, fy + 18, col_alpha(C_SOFT, k));
}

/* ---------------------------------------------------------------- menu de áudio (como o do site) */

static const char *ICON_NOTE[8] = {"....###.", "...####.", "...#..#.", "...#..#.", "...#..#.", ".###.###", "####.###", ".##...#."};
static const char *ICON_SPARK[8] = {"...#....", "...#....", "..###...", "#######.", "..###...", "...#..#.", "...#.###", "......#."};

static void snd_menu_geom(float *x0, float *y0) {
    float cx = hdr_x[2] + hdr_w[2] / 2;
    *x0 = cx - (64 * 2 + 12) / 2;
    if (*x0 + 64 * 2 + 12 > 944) *x0 = 944 - (64 * 2 + 12);
    *y0 = 18 + BADGE + 26 + 10 - cam;
}

static void snd_menu_toggle(int row) {
    if (row == 0) {
        audio_set_music(!audio_music());
        sfx("tick");
    } else {
        audio_set_enabled(!audio_enabled());
        if (audio_enabled()) sfx("on");
    }
    settings_save();
}

static void draw_snd_menu(void) {
    if (!snd_menu) return;
    float x0, y0;
    snd_menu_geom(&x0, &y0);
    for (int r = 0; r < 2; r++) {
        float x = x0 + r * (64 + 12), y = y0;
        int on = r == 0 ? audio_music() : audio_enabled(), f = r == snd_row;
        vita2d_draw_rectangle(x + 4, y + 4, 64, 64, C_SH2);
        vita2d_draw_rectangle(x, y, 64, 64, f ? C_WHITE : C_DARK);
        frame_rect(x, y, 64, 64, 4, f ? C_WHITE : C_BTNBRD);
        unsigned ic = f ? C_DARK : (on ? C_WHITE : C_MUTED);
        icon8(r == 0 ? ICON_NOTE : ICON_SPARK, x + 16, y + 16, 4, ic);
        if (!on) /* desligado: traço na diagonal */
            for (int k = 0; k < 10; k++) vita2d_draw_rectangle(x + 10 + k * 4, y + 50 - k * 4, 4, 4, f ? C_DARK : C_WHITE);
    }
    const char *lab = TXT(snd_row == 0 ? S_MUSIC : S_SFX);
    float lw = body_width(lab), lx = x0 + (64 * 2 + 12) / 2 - lw / 2;
    vita2d_draw_rectangle(lx - 10, y0 + 64 + 8, lw + 20, 30, C_DARK);
    frame_rect(lx - 10, y0 + 64 + 8, lw + 20, 30, 4, C_BTNBRD);
    body_draw_bold(lab, lx, y0 + 64 + 13, C_WHITE);
}

/* toque com o menu aberto: liga/desliga o quadrado tocado; fora dele fecha. Devolve 1 se usou o toque. */
static int snd_menu_touch(float tx, float ty) {
    if (!snd_menu) return 0;
    float x0, y0;
    snd_menu_geom(&x0, &y0);
    for (int r = 0; r < 2; r++) {
        float x = x0 + r * (64 + 12);
        if (tx >= x && tx < x + 64 && ty >= y0 && ty < y0 + 64) {
            snd_row = r;
            snd_menu_toggle(r);
            return 1;
        }
    }
    if (tx >= hdr_x[2] && tx < hdr_x[2] + hdr_w[2] && ty + cam >= 18 && ty + cam < 18 + BADGE + 26) return 0; /* o próprio botão fecha */
    snd_menu = 0;
    sfx("back");
    return 1;
}

/* ---------------------------------------------------------------- vídeo em tela cheia */

static void close_video(void) {
    if (!vid_open) return;
    video_close();
    vid_open = 0;
    if (vid_music) audio_set_music(1);
    sfx("back");
}

static void draw_video(void) {
    if (!vid_open) return;
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 0xFF));
    video_draw();
    int st = video_state();
    if (st == VID_LOADING) {
        char t[64];
        snprintf(t, sizeof(t), "%s %d%%", TXT(S_VID_LOAD), (int)(video_load_progress() * 100));
        upper_latin1(t);
        title_draw(t, SCR_W / 2 - title_width(t, 2) / 2, SCR_H / 2 - 24, 2, C_WHITE);
        float w = 400, k = video_load_progress();
        frame_rect(SCR_W / 2 - w / 2, SCR_H / 2 + 8, w, 24, 4, C_WHITE);
        for (float sx = 0; sx < (w - 8) * k; sx += 12) vita2d_draw_rectangle(SCR_W / 2 - w / 2 + 4 + sx, SCR_H / 2 + 12, 8, 16, C_WHITE);
    } else if (st == VID_ERROR) {
        char *lines[4];
        static char buf[512];
        title_draw(TXT(S_VID_FAIL), 24, SCR_H / 2 - 48, 1, C_WHITE);
        int n = wrap_body(video_error(), 900, lines, 4, buf, sizeof(buf));
        for (int i = 0; i < n; i++) body_draw(lines[i], 24, SCR_H / 2 - 24 + i * BODY_LINE, C_SOFT);
    } else if (st == VID_PAUSED) {
        vita2d_draw_rectangle(SCR_W / 2 - 28, SCR_H / 2 - 32, 20, 64, C_WHITE);
        vita2d_draw_rectangle(SCR_W / 2 + 8, SCR_H / 2 - 32, 20, 64, C_WHITE);
    }
    /* dica e tempo no rodapé */
    vita2d_draw_rectangle(0, SCR_H - 36, SCR_W, 36, RGBA8(0x06, 0x06, 0x06, 0xC0));
    body_draw(TXT(S_VID_HINT), 24, SCR_H - 30, C_SOFT);
    unsigned long long ms = video_time_ms();
    char tm[16];
    snprintf(tm, sizeof(tm), "%02u:%02u", (unsigned)(ms / 60000), (unsigned)(ms / 1000 % 60));
    title_draw(tm, SCR_W - 24 - title_width(tm, 2), SCR_H - 26, 2, C_WHITE);
}

/* ---------------------------------------------------------------- teclado do Vita (pesquisa) */

static SceWChar16 ime_title[32], ime_init[128], ime_buf[128];
#ifdef WS_BETA_TEST
static int ime_beta;
static int report_ime_field;
static SceWChar16 report_ime_initial[513],report_ime_input[513];
static const char *report_categories[]={"Crash / Bug","Performance","Graphics","Audio","Controls","Other"};
static const int report_top[]={80,121,162,228,269,330,390},report_height[]={37,37,62,37,57,56,40};
static int report_nonempty(const char *s){for(;*s;s++)if((unsigned char)*s>32)return 1;return 0;}
static void report_close(void){
 BetaReportResult rs;beta_report_result(&rs);if(rs.busy)return;
 report_open=0;report_attach_open=0;report_selected=0;beta_report_reset();memset(report_title,0,sizeof(report_title));memset(report_description,0,sizeof(report_description));sfx("back");
}
static void report_begin(void){
 if(view!=V_POST||view_post<0||view_post>=g_nposts)return;
 BetaProject bp;BetaState bs;beta_state(&bs);
 if(!bs.active||!beta_project(g_posts[view_post].slug,&bp)||!bp.report){toast("Report unavailable");return;}
 beta_report_reset();report_open=1;report_row=0;report_category=0;report_consent=0;report_system=0;report_mapped=bp;report_selected=0;report_attach_open=0;
 snprintf(report_slug,sizeof(report_slug),"%s",bp.slug);snprintf(report_version,sizeof(report_version),"%s",bp.version);
 snprintf(report_name,sizeof(report_name),"%s",g_posts[view_post].t[lang].title);
 snprintf(report_user,sizeof(report_user),"%s",bs.github);
 report_title[0]=report_description[0]=report_notice[0]=0;sfx("open");
}
static void open_report_ime(int field){
 if(ime_open)return;
 const char *t=field==1?"Report title":"Report description";
 const char *value=field==1?report_title:report_description;
 int max=field==1?120:512;
 memset(ime_title,0,sizeof(ime_title));for(int i=0;t[i]&&i<31;i++)ime_title[i]=(unsigned char)t[i];
 memset(report_ime_initial,0,sizeof(report_ime_initial));memset(report_ime_input,0,sizeof(report_ime_input));
 for(int i=0;value[i]&&i<max;i++)report_ime_initial[i]=(unsigned char)value[i];
 SceImeDialogParam p;sceImeDialogParamInit(&p);
 p.supportedLanguages=SCE_IME_LANGUAGE_ENGLISH|SCE_IME_LANGUAGE_PORTUGUESE;p.languagesForced=SCE_FALSE;p.type=SCE_IME_TYPE_DEFAULT;
 p.option=SCE_IME_OPTION_NO_AUTO_CAPITALIZATION;p.dialogMode=SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
 p.textBoxMode=SCE_IME_DIALOG_TEXTBOX_MODE_WITH_CLEAR;p.title=ime_title;p.maxTextLength=max;p.initialText=report_ime_initial;p.inputTextBuffer=report_ime_input;p.enterLabel=SCE_IME_ENTER_LABEL_SEARCH;
 if(sceImeDialogInit(&p)>=0){report_ime_field=field;ime_open=1;sfx("open");}
 else snprintf(report_notice,sizeof(report_notice),"Keyboard unavailable");
}
static void report_select(int dir){
 BetaReportResult rs;beta_report_result(&rs);
 if(rs.busy)return;
 if(rs.issue){report_close();return;}
 if(report_row==0){report_category=(report_category+(dir<0?5:1))%6;sfx("tick");return;}
 if(dir)return;
 if(report_row==1||report_row==2){open_report_ime(report_row);return;}
 if(report_row==3){report_system=!report_system;sfx("tick");return;}
 if(report_row==4){
  report_attach_open=1;report_attach_row=0;report_attach_page=0;
  for(int j=0;j<report_mapped.attachment_count;j++){
   SceIoStat st;report_sizes[j]=(sceIoGetstat(report_mapped.attachment_paths[j],&st)>=0&&SCE_S_ISREG(st.st_mode))?st.st_size:-1;
   if(report_sizes[j]<=0)report_selected&=~(1u<<j);
  }
  return;
 }
 if(report_row==5){report_consent=!report_consent;sfx("tick");return;}
 if(report_row==6){
  if(!report_nonempty(report_title)||!report_nonempty(report_description)){snprintf(report_notice,sizeof(report_notice),"%s",lang==LANG_PT?"Preencha titulo e descricao.":"Enter title and description.");return;}
  if(!report_consent){snprintf(report_notice,sizeof(report_notice),"%s",lang==LANG_PT?"Autorize a publicacao do relato.":"Confirm public issue submission.");return;}
  report_notice[0]=0;if(!beta_report_submit(report_slug,report_version,report_categories[report_category],report_title,report_description,report_system,&report_mapped,report_selected))snprintf(report_notice,sizeof(report_notice),"Report unavailable; refresh access");
 }
}
static int report_attachment_count(void){int n=0;for(int i=0;i<report_mapped.attachment_count;i++)if(report_selected&(1u<<i))n++;return n;}
static void report_attach_toggle(int i){
 if(i<0||i>=report_mapped.attachment_count)return;
 if(report_selected&(1u<<i)){report_selected&=~(1u<<i);return;}
 SceIoStat st;const char *path=report_mapped.attachment_paths[i];
 if(sceIoGetstat(path,&st)<0||!SCE_S_ISREG(st.st_mode)||st.st_size<=0){snprintf(report_notice,sizeof(report_notice),"File unavailable");return;}
 if(strstr(path,".psp2dmp")&&st.st_size>BETA_ATTACHMENT_LIMIT){snprintf(report_notice,sizeof(report_notice),"Dump exceeds 2 MiB");return;}
 report_selected|=1u<<i;report_notice[0]=0;sfx("tick");
}
static void draw_report_attachments(float x,float y,float w){
 title_draw("PRIVATE ATTACHMENTS",x+24,y+18,2,C_WHITE);
 body_draw("Select mapped diagnostics only. Files go privately to DEV.",x+24,y+53,C_MUTED);
 body_draw("Logs/dumps can contain personal data. Select only if you agree.",x+24,y+78,C_MUTED);
 if(!report_mapped.attachment_count)body_draw("No files mapped for this project.",x+24,y+130,C_WHITE);
 int start=report_attach_page*5;
 for(int i=start;i<report_mapped.attachment_count&&i<start+5;i++){
  float yy=y+116+(i-start)*56;unsigned fg=i==report_attach_row?C_DARK:C_WHITE;
  vita2d_draw_rectangle(x+24,yy,w-48,52,i==report_attach_row?C_WHITE:C_DARK);
  const char *path=report_mapped.attachment_paths[i];char label[300],sz[32];
  if(report_sizes[i]<=0)snprintf(sz,sizeof(sz),"Unavailable");
  else fmt_size(report_sizes[i],sz,sizeof(sz));
  snprintf(label,sizeof(label),"%s %s  (%s)",report_selected&(1u<<i)?"[X]":"[ ]",path,sz);
  char buf[300],*lines[2];int n=wrap_body(label,(int)w-74,lines,2,buf,sizeof(buf));
  for(int j=0;j<n;j++)body_draw(lines[j],x+35,yy+5+j*20,fg);
 }
 char footer[120];snprintf(footer,sizeof(footer),"%d selected | Page %d/%d | Max 2 MiB total",report_attachment_count(),report_attach_page+1,(report_mapped.attachment_count+4)/5? (report_mapped.attachment_count+4)/5:1);
 body_draw(footer,x+24,y+412,C_WHITE);
 body_draw(report_notice[0]?report_notice:"X Select    O Back    L/R Page",x+24,y+444,C_SOFT);
 title_draw("BACK",x+w-125,y+466,2,C_WHITE);
}
static void draw_report(void){
 if(!report_open)return;
 BetaReportResult rs;beta_report_result(&rs);
 const float x=42,y=22,w=876,h=500;
 vita2d_draw_rectangle(0,0,SCR_W,SCR_H,RGBA8(0,0,0,0xE5));halo_draw(x-12,y-12,w+24,h+24,0,1);
 vita2d_draw_rectangle(x,y,w,h,C_PANEL);frame_rect(x,y,w,h,4,C_WHITE);
 if(report_attach_open){draw_report_attachments(x,y,w);return;}
 title_draw("REPORT ISSUE",x+24,y+18,2,C_PROGRESS_LOW);
 char info[230];snprintf(info,sizeof(info),"%s / %s",report_name,report_version);
 while(strlen(info)>4&&body_width(info)>w-48){size_t n=strlen(info);info[n-4]='.';info[n-3]='.';info[n-2]='.';info[n-1]=0;}
 body_draw(info,x+24,y+47,C_MUTED);
 vita2d_draw_rectangle(x+24,y+74,w-48,3,C_LINE);
 if(rs.issue){
  char result[96];snprintf(result,sizeof(result),"Issue #%d",rs.issue);
  title_draw(lang==LANG_PT?"RELATO ENVIADO":"REPORT SENT",x+32,y+122,2,C_WHITE);
  body_draw(result,x+32,y+166,C_WHITE);
  body_draw(lang==LANG_PT?"A equipe podera acompanhar a Issue no GitHub.":"The development team can follow the issue on GitHub.",x+32,y+210,C_MUTED);
  body_draw("X / O",x+32,y+420,C_SOFT);return;
 }
 for(int i=0;i<7;i++){
  float ry=y+report_top[i];unsigned fg=i==report_row?C_DARK:C_WHITE;
  vita2d_draw_rectangle(x+24,ry,w-48,report_height[i],i==report_row?C_WHITE:C_DARK);
  if(i==0){
   body_draw_bold(lang==LANG_PT?"Categoria":"Category",x+36,ry+10,fg);
   body_draw(report_categories[report_category],x+w-48-body_width(report_categories[report_category]),ry+10,fg);
  }else if(i==1||i==2){
   const char *label=i==1?(lang==LANG_PT?"Titulo":"Title"):(lang==LANG_PT?"Descricao":"Description");
   const char *val=i==1?report_title:report_description;
   body_draw_bold(label,x+36,ry+5,fg);
   if(!val[0])val=lang==LANG_PT?"X para editar":"X to edit";
   char buf[640],*lines[3];int count=wrap_body(val,(int)w-220,lines,i==1?1:2,buf,sizeof(buf));
   for(int j=0;j<count;j++)body_draw(lines[j],x+190,ry+6+22*j,fg);
  }else if(i==3)body_draw(report_system?(lang==LANG_PT?"[X] Incluir versao da Store":"[X] Include Store version"):(lang==LANG_PT?"[ ] Incluir versao da Store":"[ ] Include Store version"),x+36,ry+10,fg);
  else if(i==4){
   char label[100];snprintf(label,sizeof(label),"Private attachments: %d / %d",report_attachment_count(),report_mapped.attachment_count);
   body_draw(label,x+36,ry+5,fg);body_draw("X: select mapped logs / dumps",x+36,ry+29,fg);
  }else if(i==5){
   body_draw(report_consent?(lang==LANG_PT?"[X] Autorizar Issue publica":"[X] Confirm public GitHub issue"):(lang==LANG_PT?"[ ] Autorizar Issue publica":"[ ] Confirm public GitHub issue"),x+36,ry+5,fg);
   body_draw(lang==LANG_PT?"Nao inclua senhas ou dados pessoais.":"Do not include passwords or personal information.",x+36,ry+29,fg);
  }else title_draw(lang==LANG_PT?"ENVIAR REPORT":"SEND REPORT",x+36,ry+13,2,fg);
 }
 snprintf(info,sizeof(info),lang==LANG_PT?"Logado como @%s | Anexos privados: %d":"Reporting as @%s | Private attachments: %d",report_user,report_attachment_count());
 body_draw(info,x+24,y+436,C_SOFT);
 const char *status=rs.busy?(lang==LANG_PT?"Enviando...":"Sending..."):report_notice[0]?report_notice:rs.done?rs.message:"X Select    O Back";
 body_draw(status,x+24,y+466,C_SOFT);
}
static void report_touch(float x,float y){
 BetaReportResult rs;beta_report_result(&rs);if(rs.busy)return;
 if(rs.issue){report_close();return;}
 if(report_attach_open){
  if(y>=22+462){report_attach_open=0;return;}
  int idx=(int)((y-22-116)/56)+report_attach_page*5;
  if(x>=42&&x<=918&&y>=22+116&&y<22+396){report_attach_row=idx;report_attach_toggle(idx);}
  return;
 }
 if(x<42||x>918||y<22||y>522){report_close();return;}
 for(int i=0;i<7;i++)if(y>=22+report_top[i]&&y<22+report_top[i]+report_height[i]){report_row=i;report_select(0);break;}
}
static void open_beta_key(void){
    if(ime_open)return;
    const char *t="Key (XXXX-XXXX-XXXX)";int i=0;for(;t[i];i++)ime_title[i]=(unsigned char)t[i];ime_title[i]=0;
    memset(ime_init,0,sizeof(ime_init));memset(ime_buf,0,sizeof(ime_buf));
    SceImeDialogParam p;sceImeDialogParamInit(&p);
    p.supportedLanguages=SCE_IME_LANGUAGE_ENGLISH;p.languagesForced=SCE_FALSE;p.type=SCE_IME_TYPE_DEFAULT;
    p.option=SCE_IME_OPTION_NO_AUTO_CAPITALIZATION;p.dialogMode=SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
    p.textBoxMode=SCE_IME_DIALOG_TEXTBOX_MODE_WITH_CLEAR;p.title=ime_title;p.maxTextLength=64;p.initialText=ime_init;p.inputTextBuffer=ime_buf;
    p.enterLabel=SCE_IME_ENTER_LABEL_SEARCH;
    if(sceImeDialogInit(&p)>=0){ime_beta=1;ime_open=1;sfx("open");}
}
#endif

static void open_search(void) {
    if (ime_open) return;
    if (view != V_SEARCH) go(V_SEARCH, 0);
    const char *t = TXT(S_TIP_SEARCH);
    int i = 0;
    for (; t[i] && i < 31; i++) ime_title[i] = (unsigned char)t[i]; /* Latin-1 = primeiros 256 do Unicode */
    ime_title[i] = 0;
    for (i = 0; search_q[i] && i < 127; i++) ime_init[i] = (unsigned char)search_q[i];
    ime_init[i] = 0;
    memset(ime_buf, 0, sizeof(ime_buf));
    SceImeDialogParam p;
    sceImeDialogParamInit(&p);
    p.supportedLanguages = SCE_IME_LANGUAGE_ENGLISH | SCE_IME_LANGUAGE_PORTUGUESE;
    p.languagesForced = SCE_FALSE;
    p.type = SCE_IME_TYPE_DEFAULT;
    p.option = SCE_IME_OPTION_NO_AUTO_CAPITALIZATION;
    p.dialogMode = SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
    p.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_WITH_CLEAR;
    p.title = ime_title;
    p.maxTextLength = 64;
    p.initialText = ime_init;
    p.inputTextBuffer = ime_buf;
    p.enterLabel = SCE_IME_ENTER_LABEL_SEARCH;
    if (sceImeDialogInit(&p) >= 0) {
        ime_open = 1;
        sfx("open");
    }
}

static void poll_ime(void) {
    if (!ime_open || sceImeDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED) return;
    SceImeDialogResult r;
    memset(&r, 0, sizeof(r));
    sceImeDialogGetResult(&r);
#ifdef WS_BETA_TEST
    if(report_ime_field){
        if(r.button==SCE_IME_DIALOG_BUTTON_ENTER){
            char *dest=report_ime_field==1?report_title:report_description;int max=report_ime_field==1?120:512;
            int i=0;for(;i<max&&report_ime_input[i];i++)dest[i]=report_ime_input[i]<256?(char)report_ime_input[i]:'?';dest[i]=0;report_notice[0]=0;
        }
        sceImeDialogTerm();ime_open=0;report_ime_field=0;memset(report_ime_input,0,sizeof(report_ime_input));memset(report_ime_initial,0,sizeof(report_ime_initial));return;
    }
    if(ime_beta){
        char key[65]={0};
        if(r.button==SCE_IME_DIALOG_BUTTON_ENTER){
            int i=0;for(;ime_buf[i]&&i<64;i++)key[i]=ime_buf[i]<128?(char)ime_buf[i]:'?';
            beta_activate(key);
        }
        sceImeDialogTerm();ime_open=0;ime_beta=0;memset(key,0,sizeof(key));memset(ime_buf,0,sizeof(ime_buf));return;
    }
#endif
    if (r.button == SCE_IME_DIALOG_BUTTON_ENTER) {
        int i = 0;
        for (; ime_buf[i] && i < (int)sizeof(search_q) - 1; i++) search_q[i] = ime_buf[i] < 256 ? (char)ime_buf[i] : '?';
        search_q[i] = 0;
        view_t0 = now_s;
        rebuild();
        focus = find_item(A_SEARCHBOX, 0);
        for (int k = 0; k < nitems; k++) /* foco no primeiro resultado */
            if (items[k].act == A_POST) {
                focus = k;
                break;
            }
        cam_follow();
        cam_clamp();
        sfx("peek");
    }
    sceImeDialogTerm();
    ime_open = 0;
}

static void start_intro(void);

static void activate(int it) {
    if (it < 0 || it >= nitems) return;
    Item *x = &items[it];
    pressed_item = it;
    pressed_t0 = now_s;
    switch (x->act) {
#ifdef WS_BETA_TEST
    case A_NH_PUBLIC:
        if(view==V_POST&&view_post>=0&&view_post<g_nposts&&x->arg>=0&&x->arg<=2){
            data_choice_beta=2;data_choice_post=view_post;data_choice_dl=x->arg;data_choice_row=0;sfx("open");
        }
        break;
    case A_BETA_REPORT: report_begin(); break;
    case A_BETA_DL:
        if(view==V_POST&&view_post>=0&&view_post<g_nposts){
            BetaProject bp;
            if(background_downloads&&beta_project(g_posts[view_post].slug,&bp)&&x->arg>=0&&x->arg<bp.count){
                data_choice_beta=1;data_choice_post=view_post;data_choice_dl=x->arg;data_choice_row=0;sfx("open");break;
            }
            int id=jobs_add_beta(g_posts[view_post].slug,x->arg);
            toast(id>=0?(lang==LANG_PT?"Adicionado a fila":"Added to queue"):(lang==LANG_PT?"Acesso indisponivel":"Access unavailable"));
        }
        break;
#endif
    case A_START: start_intro(); break;
    case A_SYNC: start_sync(1); break;
    case A_DLS:
        if (view == V_DLS) break;
        sfx("open");
        go(V_DLS, 0);
        break;
    case A_LANG: toggle_lang(); break;
    case A_SOUND:
        snd_menu = !snd_menu;
        snd_row = 0;
        sfx(snd_menu ? "open" : "back");
        break;
    case A_VIDEO:
        if (x->arg >= 0 && x->arg < g_nposts && g_posts[x->arg].video_file) {
            sfx("confirm");
            vid_music = audio_music();
            if (vid_music) audio_set_music(0);
            video_open(g_posts[x->arg].video_file, g_posts[x->arg].slug);
            vid_open = 1;
        }
        break;
    case A_SETTINGS: open_settings(); break;
    case A_SEARCH:
    case A_SEARCHBOX: open_search(); break;
    case A_REGUPD: {
        RegEntry *e = reg_get(x->arg);
        if (!e) break;
        for (int i = 0; i < g_nposts; i++)
            if (!strcmp(g_posts[i].slug, e->slug) && e->dl < g_posts[i].ndls) {
                /* Installed records can retain old mirror labels; the
                 * project title is the canonical download queue name. */
                const char *project = g_posts[i].t[lang].title;
                if (g_posts[i].dls[e->dl].type == DL_TRANS ||
                    g_posts[i].dls[e->dl].type == DL_APP_FILES) {
                    open_translation_confirm(i, e->dl);
                } else if (g_posts[i].dls[e->dl].type == DL_TAI_PLUGIN) {
                    open_plugin_advice(i, e->dl);
                } else if (g_posts[i].dls[e->dl].type == DL_VPK &&
                           g_posts[i].dls[e->dl].advisory_plugin &&
                           g_posts[i].dls[e->dl].advisory_plugin[0]) {
                    open_plugin_advice(i, e->dl);
                } else if (jobs_add(&g_posts[i], e->dl,
                             project && project[0] ? project : g_posts[i].dls[e->dl].name, 0) >= 0)
                    sfx("confirm");
                break;
            }
        break;
    }
    case A_LAUNCH: { /* abre o jogo/app instalado */
        char tid[16] = "";
        if (x->url) snprintf(tid, sizeof(tid), "%s", x->url);
        else if (view == V_POST && x->arg >= 0 && x->arg < g_posts[view_post].ndls) {
            DlStatus st;
            dl_status(&g_posts[view_post], x->arg, &st);
            snprintf(tid, sizeof(tid), "%s", st.tid);
        }
        if (tid[0]) {
            char uri[48];
            snprintf(uri, sizeof(uri), "psgm:play?titleid=%s", tid);
            sfx("confirm");
            int r = sceAppMgrLaunchAppByUri(0xFFFFF, uri);
            if (r < 0) ws_log("abrir %s falhou: 0x%08X", tid, r);
        }
        break;
    }
    case A_DL: {
        if (view != V_POST || view_post < 0) break;
        Post *p = &g_posts[view_post];
        if (background_downloads && ws_bg_supported(&p->dls[x->arg])) {
            data_choice_beta=0;data_choice_post = view_post;
            data_choice_dl = x->arg;
            data_choice_row = 0;
            sfx("open");
            break;
        }
        Job *j = jobs_find(p->slug, x->arg);
        if (j && j->state < J_DONE) { /* já está baixando: mostra a fila */
            sfx("open");
            go(V_DLS, 0);
            break;
        }
        /* Do not label the queue by a mirror/CDN asset, e.g. "Download
         * alternativo (Google Drive)". Keep the actual post name visible. */
        if (p->dls[x->arg].type == DL_TRANS ||
            p->dls[x->arg].type == DL_APP_FILES) {
            open_translation_confirm(view_post, x->arg);
            break;
        }
        if(p->dls[x->arg].type == DL_TAI_PLUGIN) {
            open_plugin_advice(view_post,x->arg);
            break;
        }
        if (p->dls[x->arg].type == DL_VPK &&
            p->dls[x->arg].advisory_plugin &&
            p->dls[x->arg].advisory_plugin[0]) {
            open_plugin_advice(view_post, x->arg);
            break;
        }
        const char *project = p->t[lang].title;
        if (jobs_add(p, x->arg,
                     project && project[0] ? project : p->dls[x->arg].name, 0) >= 0)
            sfx("download");
        break;
    }
    case A_INSTALL_READY:
        if(jobs_install_downloaded(x->arg)>=0){sfx("download");rebuild();}else sfx("back");
        break;
    case A_PAUSE: {
        int r=jobs_toggle_pause(x->arg);
        if(r>=0)sfx("tick");
        else {char msg[192],latin[192];ws_bg_format_error(msg,sizeof(msg),r,0);utf8_to_latin1(msg,latin,sizeof(latin));toast(latin);}
        break;
    }
    case A_CANCEL:
        jobs_cancel(x->arg);
        sfx("cancel");
        break;
    case A_CLEAR:
        jobs_clear_finished();
        sfx("tick");
        rebuild();
        focus = find_item(A_BACK, 0);
        break;
    case A_POST:
        sfx("open");
        if(x->arg>=0 && x->arg<g_nposts && g_posts[x->arg].poll_id[0]) {
            Post *poll=&g_posts[x->arg];
            poll_selected=-1;
            poll_box_page_y=-1.f;
            poll_anim_post=-1;
            poll_success_t0=-100;
            poll_open(poll->poll_id,poll->poll_ends_at,
                      poll->poll_count,poll->poll_closed || poll_local_ended(poll->poll_ends_at));
        }
        go(V_POST, x->arg);
        break;
    case A_POLL_CHOOSE:
        if(view==V_POST && view_post>=0 && g_posts[view_post].poll_id[0]) {
            poll_selected=x->arg;
            sfx("tick");
            rebuild();
        }
        break;
    case A_POLL_SEND:
        if(view==V_POST && view_post>=0 && poll_selected>=0 &&
           g_posts[view_post].poll_id[0] && poll_vote(poll_selected)) {
            poll_anim_post = view_post;
            poll_anim_t0 = now_s;
            sfx("download");
            rebuild(); /* Rebuild first: options disappear before camera scroll. */
            if (poll_box_page_y >= 0) {
                /* Frame the confirming button, floating paper and box, not
                 * the previous voting-options layout. */
                float desired = poll_box_page_y + 183.f - (SCR_H - hint_h);
                cam_target = desired > 0.f ? desired : 0.f;
                cam_clamp();
            }
        } else sfx("notice");
        break;
    case A_DECK_CARD: {
        if (view != V_HOME || now_s < deck_access_t0 ||
            deck_n == 0 || x->arg < 0 || x->arg >= deck_n) break;
        int selected = x->arg;
        if (selected == deck_pos) {
            sfx("open");
            go(V_POST, deck_order[selected]);
        } else {
            int step = selected - deck_pos;
            if (step > deck_n / 2) step -= deck_n;
            if (step < -deck_n / 2) step += deck_n;
            deck_direction = step < 0 ? -1 : 1;
            deck_pos = selected;
            deck_moved_t0 = now_s;
            sfx("tick");
            rebuild();
            focus = find_item(A_DECK_CARD, deck_pos);
            cam_follow();
            cam_clamp();
        }
        break;
    }
    case A_DECK_ARROW: {
        if (view != V_HOME || now_s < deck_access_t0 || deck_n < 2) break;
        int direction = x->arg < 0 ? -1 : 1;
        deck_direction = direction;
        deck_pos = (deck_pos + direction + deck_n) % deck_n;
        deck_moved_t0 = now_s;
        sfx("tick");
        rebuild();
        focus = find_item(A_DECK_CARD, deck_pos);
        cam_follow();
        cam_clamp();
        break;
    }
    case A_PEEK:
        if (x->arg == CAT_REVIEWS) journal_mark_seen();
        if (peek == x->arg) {
            peek = -1;
            sfx("back");
            rebuild();
        } else {
            peek = x->arg;
            peek_t0 = now_s;
            sfx("peek");
            rebuild();
            /* desce até os cards */
            int f = -1;
            for (int i = 0; i < nitems; i++)
                if (items[i].act == A_POST && items[i].y > items[it].y) {
                    f = i;
                    break;
                }
            if (f < 0) f = find_item(A_ALL, peek);
            if (f >= 0) {
                focus = f;
                cam_follow();
                cam_clamp();
            }
        }
        break;
    case A_ALL:
        if (x->arg == CAT_REVIEWS) journal_mark_seen();
        sfx("open");
        go(V_CAT, x->arg);
        break;
    case A_CAT_FILTER: {
        if (view != V_CAT || view_cat < 0 || view_cat >= CAT_COUNT) break;
        int selected = x->arg;
        if (selected < -1 || selected >= cat_section_count(view_cat)+cat_has_beta_filter(view_cat)) break;
        cat_filter[view_cat] = selected;
        sfx("tick");
        rebuild();
        focus = find_item(A_CAT_FILTER, selected);
        if (focus < 0) focus = find_item(A_CAT_FILTER, -1);
        cam_follow();
        cam_clamp();
        break;
    }
    case A_HOME:
        go(V_HOME, 0);
        break;
    case A_BACK:
#ifdef WS_BETA_TEST
        if(view==V_POST&&beta_post_return==view_post+1){beta_post_return=0;settings_open=1;settings_page=SETTINGS_BETA_PROJECTS;settings_row=0;settings_t0=now_s;sfx("back");break;}
#endif
    {
        if (view == V_DLS || view == V_SEARCH) {
            sfx("back");
            if (dls_from == V_POST && dls_from_arg >= 0 && dls_from_arg < g_nposts) go(V_POST, dls_from_arg);
            else if (dls_from == V_CAT) go(V_CAT, dls_from_arg);
            else go(V_HOME, 0);
            break;
        }
        int pi = view_post;
        if (from_view == V_CAT) {
            sfx("back");
            go(V_CAT, view_cat);
        } else {
            go(V_HOME, 0);
        }
        /* categoria: volta com o foco no card de onde saiu; início: sempre no topo */
        if (view == V_CAT) {
            for (int i = 0; i < nitems; i++)
                if (items[i].act == A_POST && items[i].arg == pi && items[i].h > 96) {
                    focus = i;
                    break;
                }
            cam_follow();
            cam_clamp();
        } else {
            cam = cam_target = 0;
        }
        break;
    }
    case A_URL:
        sfx("confirm");
        open_url(x->url);
        break;
    case A_SHOT:
        sfx("open");
        select_shot(x->arg);
        break;
    case A_TOP:
        if (view != V_HOME) go(V_HOME, 0);
        else sfx("up");
        cam_target = 0;
        break;
    }
}

static void back(void) {
    if (viewer >= 0) {
        select_shot(-1);
        sfx("back");
        return;
    }
    if (view == V_POST || view == V_DLS || view == V_SEARCH) {
        int it = find_item(A_BACK, 0);
        activate(it);
    } else if (view == V_CAT) {
        go(V_HOME, 0); /* volta ao início sempre no topo */
    } else if (peek >= 0) {
        int c = peek;
        peek = -1;
        sfx("back");
        rebuild();
        focus = find_item(A_PEEK, c);
        cam_target = 0;
    }
}

static int visible(const Item *it) { return it->y + it->h > cam && it->y < cam + SCR_H - hint_h; }

/* dir: 0 cima, 1 baixo, 2 esquerda, 3 direita */
static void move(int dir) {
    if (view == V_HOME && now_s < deck_access_t0 &&
        focus >= 0 && focus < nitems &&
        (items[focus].act == A_DECK_CARD || items[focus].act == A_DECK_ARROW))
        return; /* Cards are not interactive while they are invisible. */
    if (view == V_HOME && now_s >= deck_access_t0 && focus >= 0 && focus < nitems &&
        (items[focus].act == A_DECK_CARD || items[focus].act == A_DECK_ARROW) &&
        (dir == 2 || dir == 3) && deck_n >= 2) {
        deck_direction = dir == 2 ? -1 : 1;
        deck_pos = (deck_pos + deck_direction + deck_n) % deck_n;
        deck_moved_t0 = now_s;
        sfx("tick");
        rebuild();
        focus = find_item(A_DECK_CARD, deck_pos);
        cam_follow();
        cam_clamp();
        return;
    }
    if (focus < 0 || !visible(&items[focus])) {
        /* o foco saiu da tela (rolagem manual): pega o item visível mais próximo do centro */
        int best = -1;
        float bd = 1e9f;
        for (int i = 0; i < nitems; i++) {
            if (!visible(&items[i])) continue;
            float cx = items[i].x + items[i].w / 2 - SCR_W / 2, cy = items[i].y + items[i].h / 2 - (cam + SCR_H / 2);
            float d = cx * cx + cy * cy;
            if (d < bd) {
                bd = d;
                best = i;
            }
        }
        if (best >= 0) {
            set_focus(best, 1);
            return;
        }
    }
    int best = -1;
    float bs = 1e9f;
    if (focus >= 0) {
        Item *a = &items[focus];
        float ax = a->x + a->w / 2, ay = a->y + a->h / 2;
        for (int i = 0; i < nitems; i++) {
            if (i == focus) continue;
            Item *b = &items[i];
            float bx = b->x + b->w / 2, by = b->y + b->h / 2;
            float dx = bx - ax, dy = by - ay, s;
            if (dir == 0) {
                if (b->y + b->h > a->y + 2) continue;
                s = -dy + fabsf(dx) * 2;
            } else if (dir == 1) {
                if (b->y < a->y + a->h - 2) continue;
                s = dy + fabsf(dx) * 2;
            } else if (dir == 2) {
                if (b->x + b->w > a->x + 2 || b->y > a->y + a->h || b->y + b->h < a->y) continue;
                s = -dx + fabsf(dy) * 3;
            } else {
                if (b->x < a->x + a->w - 2 || b->y > a->y + a->h || b->y + b->h < a->y) continue;
                s = dx + fabsf(dy) * 3;
            }
            /* não pula itens ainda escondidos (intro) */
            if (b->pop > now_s) continue;
            if (s < bs) {
                bs = s;
                best = i;
            }
        }
    }
    if (best >= 0) {
        /* para baixo/cima com texto longo no meio: rola antes de pular */
        Item *b = &items[best];
        float viewh = SCR_H - hint_h;
        if (dir == 1 && b->y > cam_target + viewh + 120) {
            cam_target += 160;
            cam_clamp();
            sfx("tick");
            return;
        }
        if (dir == 0 && b->y + b->h < cam_target - 120) {
            cam_target -= 160;
            cam_clamp();
            sfx("tick");
            return;
        }
        set_focus(best, 1);
    } else if (dir <= 1) {
        float old = cam_target;
        cam_target += dir ? 160 : -160;
        cam_clamp();
        if (cam_target != old) sfx("tick");
    }
}

/* ================================================================ intro */

typedef struct { double t; int kind, arg; } Cue; /* t: tempo absoluto (now_s) */
static Cue cues[128];
static int ncues, cue_next;

static int cue_cmp(const void *a, const void *b) {
    double d = ((const Cue *)a)->t - ((const Cue *)b)->t;
    return d < 0 ? -1 : d > 0;
}

static void cue(double t, int kind, int arg) {
    /* descarta os já tocados para abrir espaço */
    if (cue_next > 0) {
        memmove(cues, cues + cue_next, (ncues - cue_next) * sizeof(Cue));
        ncues -= cue_next;
        cue_next = 0;
    }
    if (ncues >= 128) return;
    cues[ncues++] = (Cue){t, kind, arg};
    qsort(cues, ncues, sizeof(Cue), cue_cmp);
}

/* Ao abrir o app: boot e a digitação da pergunta */
static void title_cues(void) {
    ncues = cue_next = 0;
    cue(title_t0 + .12, 0, 0);
    char *lines[6];
    static char buf[512];
    int n = kicker_layout(lines, buf, sizeof(buf)), idx = 0;
    for (int l = 0; l < n; l++) {
        for (int i = 0; lines[l][i]; i++, idx++)
            if (lines[l][i] != ' ') cue(title_t0 + kick_char_t(idx), 1, 0);
        idx++;
    }
}

/* The site logo is split in three exact transparent pixel layers, embedded
 * as 393x54 point-filtered .wrt assets. Keep all layers at identical coordinates
 * when they have landed: this produces the provided combined image exactly. */
static void startup_load_layers(void) {
    startup_layers[0] = tex_load("app0:data/tex/startup_layer3.wrt", 1);
    startup_layers[1] = tex_load("app0:data/tex/startup_layer2.wrt", 1);
    startup_layers[2] = tex_load("app0:data/tex/startup_layer1.wrt", 1);
}

static void startup_tick_sounds(void) {
    static const double starts[3] = {.16, 1.08, 2.00};
    static const double hits[3] = {.86, 1.78, 2.70};
    for (int i = 0; i < 3; ++i) {
        unsigned fall_bit = 1u << (2 * i);
        unsigned hit_bit = 1u << (2 * i + 1);
        if ((now_s - first_sync_t0) >= starts[i] && !(startup_sfx_mask & fall_bit)) {
            startup_sfx_mask |= fall_bit;
            sfx("logo_fall");
        }
        if ((now_s - first_sync_t0) >= hits[i] && !(startup_sfx_mask & hit_bit)) {
            startup_sfx_mask |= hit_bit;
            sfx(i == 0 ? "logo_hit3" : i == 1 ? "logo_hit2" : "logo_hit1");
        }
    }
}

static float startup_layer_y(double t, int i) {
    const double start[3] = {.16, 1.08, 2.00};
    const double end[3] = {.86, 1.78, 2.70};
    const float target = 185.f; /* frame remains below the centered wordmark */
    if (t < start[i]) return -128.f;
    if (t <= end[i]) {
        float u = (float)((t - start[i]) / (end[i] - start[i]));
        /* Accelerating falling layers; no arbitrary offsets after landing. */
        return -128.f + (target + 128.f) * u * u * u;
    }
    if (t < end[i] + .23) {
        float q = (float)((t - end[i]) / .23);
        return target - 6.f * sinf(3.14159265f * q) * (1.f - q);
    }
    return target;
}

static void draw_first_sync(void) {
    const float logo_x = (SCR_W - 393) / 2.f;
    int st = sync_state();
    /* Solid black like the supplied preview, regardless of later theme. */
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 255));
    int valid = 1;
    for (int i = 0; i < 3; ++i) {
        if (!startup_layers[i]) { valid = 0; break; }
    }
    if (valid) {
        for (int i = 0; i < 3; ++i) {
            float yy = startup_layer_y(now_s - first_sync_t0, i);
            if (yy > -70.f)
                tex_draw(startup_layers[i], logo_x, yy, 393, 54, C_WHITE);
        }
    } else {
        /* Graceful fallback for missing startup resources. */
        const char *logo = "WOLFF'S ROOM";
        title_draw_shadow(logo, (SCR_W - title_width(logo, 3)) / 2,
                          205, 3, C_WHITE, C_SHADOW);
    }

    /* Keep the falling-logo opening visually clean. The ORIGINAL unframed
     * bouncing update message only begins once every layer has landed. */
    double elapsed = now_s - first_sync_t0 - STARTUP_FINISH;
    if (elapsed < 0.0) return;

    static const char *headings[2] = {
        "Updating the Store...", "Atualizando a loja..."
    };
    static const char *subtitles[2][5] = {
        {"Dusting off the ports", "Recompiling projects",
         "Fixing a bug or two", "Organizing the shelves",
         "Moving things around"},
        {"Tirando a poeira dos ports", "Recompilando projetos",
         "Corrigindo alguns bugs aqui e ali", "Organizando as prateleiras",
         "Movendo as coisas de lugar"}
    };
    const char *heading = headings[lang == LANG_PT ? 1 : 0];
    const int scale = 2;
    float x = (SCR_W - title_width(heading, scale)) / 2.f;
    float y = 306.f;

    /* Exact original per-letter bounce from draw_first_sync. The animation
     * is offset by STARTUP_FINISH, so it never overlaps with falling layers. */
    for (int i = 0; heading[i]; i++) {
        char ch[2] = {heading[i], 0};
        int bounce = (int)(fabsf(sinf((float)elapsed * 5.2f - i * .36f)) * 8.f);
        float cx = x + i * (8 * scale);
        title_draw(ch, cx + 2, y + 2 - bounce, scale, C_SHADOW);
        title_draw(ch, cx, y - bounce, scale, C_WHITE);
    }

    /* The Store's humorous submessages are unchanged. They rotate ONLY
     * during genuinely long synchronization (3.4 s after notice appears). */
    if (st == SYNC_RUNNING && elapsed >= 3.4) {
        int idx = (int)((elapsed - 3.4) / 3.0) % 5;
        const char *sub = subtitles[lang == LANG_PT ? 1 : 0][idx];
        body_draw(sub, (SCR_W - body_width(sub)) / 2.f, y + 56, C_SOFT);
    }

}

static void letters_wave(double at, int notes) {
    wave_t0 = at;
    if (!notes) return;
    for (int i = 0; LOGO[i]; i++)
        if (LOGO[i] != ' ') cue(at + i * .06, 6, i);
}

static void start_intro(void) {
    if (started) return;
    started = 1;
    intro_t0 = now_s;
    ncues = cue_next = 0; /* para a digitação, se ainda estiver rolando */
    cue(now_s, 2, 0);                                   /* TV desligando */
    cue(now_s + T_TV, 3, 0);                            /* TV ligando */
    for (int m = 0; m < 8; m++) cue(now_s + T_MOS + m * .13, 4, m);
    cue(now_s + T_MOVE, 7, 0);                          /* capa encaixa */
    letters_wave(now_s + T_HEAD + .1, 1);               /* letras do logo */
    cue(now_s + T_NAV + .3, 5, 0);                      /* ready */
    rebuild();
    focus = -1;
}

static void run_cues(void) {
    while (cue_next < ncues && cues[cue_next].t <= now_s) {
        Cue *c = &cues[cue_next++];
        switch (c->kind) {
        case 0: sfx("boot"); break;
        case 1: if (!started) sfx("type"); break;
        case 2: sfx("off"); break;
        case 3: sfx("tvon"); break;
        case 4: sfx_mos(c->arg); break;
        case 5:
            sfx("ready");
            if (view == V_HOME && focus < 0) {
                for (int i = 0; i < nitems; i++)
                    if (items[i].act == A_POST && items[i].arg == feat && items[i].h <= 96) focus = i;
            }
            break;
        case 6: sfx_letter(c->arg); break;
        case 7: sfx("up"); break;
        }
    }
}

/* ================================================================ recursos */

static void free_mosaic(void) {
    for (int m = 0; m < 8; m++)
        if (mos_tex[m]) {
            vita2d_free_texture(mos_tex[m]);
            mos_tex[m] = NULL;
        }
}

static void make_mosaic(void) {
    /* as 8 camadas da depixelização (larguras 12..288), por média de blocos, lidas da própria capa */
    vita2d_texture *c = feat>=0&&feat<g_nposts?cover_tex[feat]:NULL;
    free_mosaic();
    if (!c) return;
    int w = vita2d_texture_get_width(c), h = vita2d_texture_get_height(c);
    int stride = vita2d_texture_get_stride(c);
    int bpp = vita2d_texture_get_format(c) == SCE_GXM_TEXTURE_FORMAT_U8U8U8_BGR ? 3 : 4; /* JPG / PNG */
    const unsigned char *px = vita2d_texture_get_datap(c);
    for (int m = 0; m < 8; m++) {
        int mw = MOS_W[m], mh = (mw * 9 + 8) / 16;
        unsigned char *out = malloc((size_t)mw * mh * 4);
        if (!out) break;
        for (int y = 0; y < mh; y++)
            for (int x = 0; x < mw; x++) {
                int x0 = x * w / mw, x1 = (x + 1) * w / mw, y0 = y * h / mh, y1 = (y + 1) * h / mh;
                unsigned s[4] = {0}, n = 0;
                for (int yy = y0; yy < y1; yy++)
                    for (int xx = x0; xx < x1; xx++, n++) {
                        const unsigned char *q = px + (size_t)yy * stride + (size_t)xx * bpp;
                        s[0] += q[0];
                        s[1] += q[1];
                        s[2] += q[2];
                        s[3] += bpp == 4 ? q[3] : 255;
                    }
                for (int k = 0; k < 4; k++) out[((size_t)y * mw + x) * 4 + k] = n ? s[k] / n : 0;
            }
        mos_tex[m] = tex_from_rgba(out, mw, mh, 1);
        free(out);
    }
}

static void free_covers(void) {
    art_rebind=1;
    memset(cover_retry,0,sizeof(cover_retry));
    memset(icon_retry,0,sizeof(icon_retry));
    memset(cover_tex,0,sizeof(cover_tex));
    memset(download_icon_tex,0,sizeof(download_icon_tex));
}

static void art_release(Artwork *entry) {
    vita2d_texture *t=entry->tex;
    if(!t)return;
    for(int i=0;i<MAX_POSTS;i++){
        if(cover_tex[i]==t)cover_tex[i]=NULL;
        if(download_icon_tex[i]==t)download_icon_tex[i]=NULL;
    }
    for(int i=0;i<16;i++)if(shot_tex[i]==t)shot_tex[i]=NULL;
    vita2d_wait_rendering_done();
    vita2d_free_texture(t);
    art_bytes-=entry->bytes;
    memset(entry,0,sizeof(*entry));
}

static Artwork *art_oldest(void){
    Artwork *old=NULL;
    for(int i=0;i<ART_SLOTS;i++)
        if(art[i].tex&&(!old||art[i].last<old->last))old=&art[i];
    return old;
}

static void art_store(Artwork *entry,const char *key,vita2d_texture *t,int final){
    unsigned bytes=vita2d_texture_get_stride(t)*vita2d_texture_get_height(t);
    if(entry)art_release(entry);
    while(art_bytes&&art_bytes+bytes>ART_BYTES)art_release(art_oldest());
    if(!entry)for(int i=0;i<ART_SLOTS;i++)if(!art[i].tex){entry=&art[i];break;}
    if(!entry){entry=art_oldest();art_release(entry);}
    snprintf(entry->key,sizeof(entry->key),"%s",key);
    entry->tex=t;entry->last=++art_clock;entry->bytes=bytes;entry->final=final;
    art_bytes+=bytes;
}

/* Always rebind warm entries, even when this tick's decoder is busy. */
static int prepare_image(int kind,int index,int *budget){
    int pi=kind==2?view_post:index;
    if(pi<0||pi>=g_nposts||(kind==2&&(index<0||index>=shot_count)))return 0;
    Post *p=&g_posts[pi];
    const char *rel=kind==1?p->cover_url:kind==2?p->shot_url[index]:p->download_icon_url;
    if(rel&&(!*rel||strlen(rel)>200||strncmp(rel,"store/",6)||strstr(rel,"..")||strpbrk(rel,":\\?#")))rel=NULL;
    ArtRetry *r=kind==1?&cover_retry[pi]:kind==2?&shot_retry[index]:&icon_retry[pi];
    vita2d_texture **target=kind==1?&cover_tex[pi]:kind==2?&shot_tex[index]:&download_icon_tex[pi];
    char key[288],path[256];
    snprintf(key,sizeof(key),"%d/%d/%s/%d/%s",kind,p->pixel,p->slug,kind==2?index:0,rel?rel:"");
    Artwork *hit=NULL;
    for(int i=0;i<ART_SLOTS;i++)if(art[i].tex&&!strcmp(art[i].key,key)){hit=&art[i];break;}
    int changed=0;
    if(hit){
        hit->last=++art_clock;
        changed=*target!=hit->tex&&kind==1&&pi==feat;
        *target=hit->tex;
        if(hit->final)return changed;
    }
    if(now_s<r->retry)return changed;
    int cached=0;
    if(rel){
        store_cache_path(rel,path,sizeof(path));
        cached=fs_exists(path);
        if(!cached)sync_request_image(rel);
    }
    if(!cached&&hit){r->retry=now_s+.15;return changed;}
    if(*budget<=0)return changed;
    --*budget;
    vita2d_texture *next=cached?load_cached_image(path,kind==3?0:p->pixel):NULL;
    int final=next!=NULL||!rel;
    if(cached&&!next){
        /* Allow transient GPU pressure to clear before refreshing a corrupt cache file once. */
        if(++r->failures==2&&sceIoRemove(path)>=0)sync_request_image(rel);
        r->retry=now_s+(r->failures<3?1.0:15.0);
    }else if(!cached)r->retry=rel?now_s+.15:now_s+30;
    if(!next&&!hit){
        if(kind==3){
            snprintf(path,sizeof(path),"app0:data/download-icons/%s.png",p->slug);
            if(fs_exists(path))next=vita2d_load_PNG_file(path);
        }else{
            char wrt[32];
            if(kind==2)snprintf(wrt,sizeof(wrt),"shot%d.wrt",index);
            else snprintf(wrt,sizeof(wrt),"cover.wrt");
            next=load_image(NULL,p->slug,wrt,p->pixel);
        }
    }
    if(!next)return changed;
    if((uint64_t)vita2d_texture_get_stride(next)*vita2d_texture_get_height(next)>ART_BYTES){
        vita2d_free_texture(next);r->retry=now_s+30;return changed;
    }
    art_store(hit,key,next,final);
    *target=next;
    return kind==1&&pi==feat;
}

static void load_covers(void){
    int budget=1;
    if(feat>=0&&feat<g_nposts&&g_posts[feat].cover)prepare_image(1,feat,&budget);
}

static void prepare_visible_images(void) {
    static double next_tick;
    if (now_s < next_tick && !art_rebind) return;
    art_rebind=0;
    next_tick = now_s + .030;
    int budget = 1, mosaic = 0;
    if (viewer >= 0) {prepare_image(2, viewer, &budget);return;}
    if (first_sync || !started) {
        if (feat >= 0 && feat < g_nposts) mosaic |= prepare_image(1, feat, &budget);
    } else {
        for (int i = 0; i < nops; ++i) {
            Op *o = &ops[i];
            float y = o->y - cam;
            if (y > SCR_H + 64 || y + o->h < -64 || o->pop > now_s) continue;
            if (o->image_kind) mosaic |= prepare_image(o->image_kind, o->image_index, &budget);
            else if (o->type == OP_DECK_CARD) mosaic |= prepare_image(1, o->scale, &budget);
            else if (o->type == OP_STAGE) mosaic |= prepare_image(1, feat, &budget);
        }
    }
    if (mosaic) {vita2d_wait_rendering_done();make_mosaic();}
}

/* ================================================================ loja: sync, fila e auto-atualização */

/* Verify the installed helper artwork byte-for-byte, not only filenames. */
static int updater_asset_matches(const char *relative) {
    char src[240], installed[240];
    snprintf(src, sizeof(src), WS_PKG_SELF "/updater_v2/sce_sys/%s", relative);
    snprintf(installed, sizeof(installed), "ux0:app/WFFS00043/sce_sys/%s", relative);
    int a_len = 0, b_len = 0;
    char *a = fs_read(src, &a_len);
    char *b = fs_read(installed, &b_len);
    int match = a && b && a_len == b_len && memcmp(a, b, (size_t)a_len) == 0;
    ws_log("updater LiveArea %s: %s (%d/%d bytes)", relative,
           match ? "verified" : "MISMATCH", a_len, b_len);
    free(a);
    free(b);
    return match;
}

/* The self-update worker extracted the NEXT release into WS_PKG_SELF.
 * The new app installs updater_v2/ as WFFS00043. updater/ is a legacy
 * compatibility bridge for the old WOLF00001 / WOLF00002 updater code. */
static int copy_new_updater_file(const char *relative, const char *dst) {
    char src[512];
    snprintf(src, sizeof(src), WS_PKG_SELF "/updater_v2/%s", relative);
    int r = fs_copy(src, dst);
    if (r < 0) ws_log("updater: NEW VPK missing %s (0x%08X)", src, r);
    return r == 0;
}

static int updater_cleanup_owned(const char *id);

static void launch_updater(void) {
#if WS_BACKGROUND_TEST
    toast("Atualizacao da loja desativada nesta versao de teste.");
    return;
#endif
    /* Prepare the updater from the downloaded VPK; keep its registered
     * LiveArea title installed to avoid a forced SceShell transition. */
    fs_rm_rf(WS_PKG_UPD);
    fs_mkdir_p(WS_PKG_UPD "/sce_sys");
    fs_mkdir_p(WS_PKG_UPD "/sce_sys/livearea/contents");
    fs_mkdir_p(WS_PKG_UPD "/data/tex");
    /* All files, including icon and LiveArea, MUST come from NEW release. */
    int ok = copy_new_updater_file("eboot.bin", WS_PKG_UPD "/eboot.bin") &&
             copy_new_updater_file("sce_sys/param.sfo", WS_PKG_UPD "/sce_sys/param.sfo") &&
             copy_new_updater_file("data/tex/paw4.wrt", WS_PKG_UPD "/data/tex/paw4.wrt") &&
             copy_new_updater_file("data/tex/font_title.wrt", WS_PKG_UPD "/data/tex/font_title.wrt") &&
             copy_new_updater_file("sce_sys/icon0.png", WS_PKG_UPD "/sce_sys/icon0.png") &&
             copy_new_updater_file("sce_sys/livearea/contents/bg0.png", WS_PKG_UPD "/sce_sys/livearea/contents/bg0.png") &&
             copy_new_updater_file("sce_sys/livearea/contents/startup.png", WS_PKG_UPD "/sce_sys/livearea/contents/startup.png") &&
             copy_new_updater_file("sce_sys/livearea/contents/template.xml", WS_PKG_UPD "/sce_sys/livearea/contents/template.xml");
    if (ok) ok = inst_make_head_bin(WS_PKG_UPD) == 0;
    /* Deleting an installed title while Store is foreground makes SceShell
     * refresh the LiveArea/app database; on real PS Vita this has been
     * observed to eject Store to LiveArea even when DeletePkg succeeds.
     * Re-promote the owned WFFS00043 package as an in-place update instead.
     * The harmless helper bubble remains installed for the next upgrade. */
    if (ok && fs_exists("ux0:app/WFFS00043/sce_sys/param.sfo") &&
        !updater_cleanup_owned("WFFS00043")) {
        ws_log("updater: installed WFFS00043 is not our helper; refuse overwrite");
        toast("Updater existente nao verificado. Nenhum app foi removido.");
        upd_job = -1;
        upd_skipped = 1;
        return;
    }
    if (ok) {
        ws_log("updater: promoting reusable WFFS00043 in place (no DeletePkg)");
        ok = inst_promote(WS_PKG_UPD) == 0;
    }
    if (ok) {
        /* Refuse handoff to a helper whose LiveArea was not installed. */
        ok = fs_exists("ux0:app/WFFS00043/sce_sys/icon0.png") &&
             fs_exists("ux0:app/WFFS00043/sce_sys/livearea/contents/bg0.png") &&
             fs_exists("ux0:app/WFFS00043/sce_sys/livearea/contents/startup.png") &&
             fs_exists("ux0:app/WFFS00043/sce_sys/livearea/contents/template.xml");
        if (ok) {
            ok = updater_asset_matches("icon0.png") &&
                 updater_asset_matches("livearea/contents/bg0.png") &&
                 updater_asset_matches("livearea/contents/startup.png") &&
                 updater_asset_matches("livearea/contents/template.xml");
        }
        if (!ok) ws_log("updater: installed bubble missing custom LiveArea files or stale asset bytes");
    }
    if (!ok) {
        ws_log("updater: required files from downloaded release could not be installed/validated");
        toast("Nao foi possivel instalar o updater da nova versao.");
        upd_job = -1;
        upd_skipped = 1; /* no repeated destructive install attempts */
        return;
    }
    /* VitaShell-style shell handoff. 0x20000 requested the second game while
     * Store was still foreground and made the user confirm closing Store.
     * Queue a shell launch once, then exit immediately. No second launch:
     * repeated requests provoke another "close the updater?" dialog. */
    vita2d_wait_rendering_done();
    ws_log("updater: VitaShell-style handoff to WFFS00043");
    int launched = sceAppMgrLaunchAppByUri(0x20000, "psgm:play?titleid=WFFS00043");
    ws_log("updater: direct app launch returned 0x%08X", launched);
    if (launched >= 0) sceKernelExitProcess(0);
    toast("Falha ao abrir o Auto Updater. Abra WFFS00043 pela LiveArea.");
}

static void maybe_self_update(void) {
#if WS_BACKGROUND_TEST
    return; /* the isolated local test must not install a public Store update */
#endif
    if (upd_job >= 0 || upd_skipped || !app_rel.url[0] || !app_rel.version[0]) return;
    if (version_cmp(WS_VERSION, app_rel.version) >= 0) return;
    upd_job = jobs_add_self(&app_rel);
}

static void apply_sync(void) {
    static Post fresh[MAX_POSTS];
    AppRelease app;
    int n = sync_take(fresh, MAX_POSTS, &app);
    if (n <= 0) return;
    char cur[48] = "";
    if (view_post >= 0 && view_post < g_nposts) snprintf(cur, sizeof(cur), "%s", g_posts[view_post].slug);
    vita2d_wait_rendering_done();
    free_covers();
    free_shots();
    memcpy(g_posts, fresh, sizeof(Post) * n);
    g_nposts = n;
    app_rel = app;
    feat = featured_post_for_device();
    load_covers();
    make_mosaic();
    view_post = -1;
    for (int i = 0; i < g_nposts && cur[0]; i++)
        if (!strcmp(g_posts[i].slug, cur)) view_post = i;
    if(viewer>=0&&(view_post<0||viewer>=g_posts[view_post].shots))select_shot(-1);
    if (view == V_POST && view_post < 0) {
        go(V_HOME, 0);
    } else {
        if (view == V_POST) load_shots(view_post);
        int f = focus;
        rebuild();
        focus = f < nitems ? f : nitems - 1;
        cam_clamp();
    }
    if (sync_manual) toast(TXT(S_SYNC_OK));
}

static unsigned jobs_seen_version;

/* Before reusing an existing updater bubble, verify both its TITLE_ID
 * and TITLE; never overwrite an unrelated title during in-place promotion. */
static int updater_cleanup_owned(const char *id) {
    char sfo[140], installed_id[32] = "", installed_title[100] = "";
    snprintf(sfo, sizeof(sfo), "ux0:app/%s/sce_sys/param.sfo", id);
    return fs_exists(sfo) &&
           sfo_get(sfo, "TITLE_ID", installed_id, sizeof(installed_id)) == 0 &&
           strcmp(installed_id, id) == 0 &&
           sfo_get(sfo, "TITLE", installed_title, sizeof(installed_title)) == 0 &&
           strcmp(installed_title, "Wolff's Store Updater") == 0;
}

/* Older updater binaries (including v1.0.10) leave this marker behind.
 * A package delete during any Store session - including its initialization -
 * can force SceShell to drop Store back into LiveArea. Clearing ONLY the
 * obsolete marker is safe; keep WFFS00043 installed for reuse. */
static void updater_retire_marker_at_startup(void) {
    const char *marker = WS_DATA "/updater_cleanup.pending";
    if (!fs_exists(marker)) return;
    ws_log("updater: old cleanup marker found; preserving helper to avoid LiveArea exit");
    fs_rm_rf(marker);
    if (fs_exists(marker))
        ws_log("updater: could not clear old marker; skipping destructive cleanup");
}

static void tick_store(void) {
    PollState poll_snapshot;
    poll_state(&poll_snapshot);
    if(poll_snapshot.version != poll_seen_version) {
        poll_seen_version = poll_snapshot.version;
        if(poll_snapshot.answered && poll_anim_post>=0 &&
           poll_anim_post<g_nposts &&
           !strcmp(g_posts[poll_anim_post].poll_id,poll_snapshot.id)) {
            poll_success_t0=now_s;
            sfx("confirm");
        }
        if(poll_snapshot.answered && feat>=0 && feat<g_nposts &&
           g_posts[feat].poll_id[0]) feat=featured_post_for_device();
        if(view==V_POST && view_post>=0 && view_post<g_nposts &&
           g_posts[view_post].poll_id[0] &&
           !strcmp(g_posts[view_post].poll_id,poll_snapshot.id)) {
            rebuild();
            if(poll_snapshot.answered && poll_receipt_page_y>=0.f) {
                /* Keep "Voto processado!" on-screen after the layout shrinks:
                 * scrolling from the taller vote form would otherwise leave
                 * the receipt behind, near the off-screen floating box. */
                cam_target = fmaxf(0.f,poll_receipt_page_y-132.f);
                cam_clamp();
                cam = cam_target;
            }
        }
    }
    int intro_done = started && now_s - intro_t0 >= T_DONE;
    int st = sync_state();
    if (first_sync && st == SYNC_RUNNING && g_nposts > 0 &&
        now_s - first_sync_t0 >= STARTUP_FINISH + STARTUP_NOTICE_MIN) {
        /* The cached/bundled catalog is usable even on a slow connection. */
        first_sync = 0;
        title_t0 = now_s;
        title_cues();
        ws_log("startup: local catalog available; sync continues in background");
        return;
    }
    if (first_sync && st == SYNC_READY && now_s - first_sync_t0 >= STARTUP_FINISH + STARTUP_NOTICE_MIN) {
        /* apply_sync() may synchronously decode many covers and rebuild
         * the featured mosaic. The 'now_s' value from the start of this
         * frame becomes stale during that work. If it is reused as the
         * typewriter origin, the entire question may render instantly.
         * Sample the monotonic clock AFTER preparing the featured post. */
        apply_sync();
        ws_log("intro: fresh catalog applied; starting full typewriter");
        now_s = clock_s() - app_clock_t0;
        first_sync = 0;
        title_t0 = now_s;
        title_cues();
        return;
    }
    if (first_sync && (st == SYNC_OFFLINE || st == SYNC_FAIL) &&
        now_s - first_sync_t0 >= STARTUP_FINISH + STARTUP_NOTICE_MIN) {
        /* The same timeline restart applies to offline cached catalogs. */
        ws_log("intro: offline catalog ready; starting full typewriter");
        now_s = clock_s() - app_clock_t0;
        first_sync = 0;
        title_t0 = now_s;
        title_cues();
        return;
    }
    /* resultado da sincronização: só troca o catálogo com a intro terminada */
    if (st == SYNC_READY && intro_done && viewer < 0) apply_sync();
    if ((st == SYNC_OFFLINE || st == SYNC_FAIL) && !sync_reported && intro_done) {
        sync_reported = 1;
        toast(TXT(st == SYNC_OFFLINE ? S_SYNC_OFF : S_SYNC_FAIL));
    }
    if (intro_done) maybe_self_update();
    if (update_notes_pending && !first_sync && intro_done &&
        !update_notes_visible && upd_job < 0 && view == V_HOME &&
        !settings_open && !vid_open && !snd_menu) {
        update_notes_pending = 0;
        update_notes_visible = 1;
        update_notes_t0 = now_s;
        sfx("updates");
    }
    /* trabalhos que terminaram */
    if (jobs_version() != jobs_seen_version) {
        jobs_seen_version = jobs_version();
        int touched = 0;
        for (int i = 0; i < jobs_count(); i++) {
            Job *j = jobs_get(i);
            if (!j || j->seen || j->state < J_DONE) continue;
            j->seen = 1;
            touched = 1;
            if (j->kind == JK_SELF) {
                if (j->state == J_DONE) launch_updater();
                else {
                    char t[256];
                    snprintf(t, sizeof(t), "%s %s: %s", j->name, TXT(S_T_FAILED), j->msg);
                    if (j->state != J_CANCELED) toast(t);
                    upd_job = -1;
                    upd_skipped = 1;
                }
                continue;
            }
            char t[256];
            if (j->state == J_DONE) {
                if((j->background||j->kind==JK_BETA_FILE)&&j->bg_fileonly==LP_DATA_BETA_ZIP){
                    sfx("complete");toast(jobs_install_ready(j)?(lang==LANG_PT?"Dados prontos para instalar":"Data ready to install"):j->msg);continue;
                }
                if((j->background||j->kind==JK_BETA_FILE)&&j->bg_fileonly==LP_DATA_VPK_FILE){sfx("complete");snprintf(t,sizeof(t),"%s: %s",j->name,lang==LANG_PT?"download concluído, pronto para instalar":"download complete, ready to install");toast(t);continue;}
                /* guarda o que foi instalado e em qual versão */
                int kind = j->kind == JK_TRANS ? DL_TRANS : j->kind == JK_APP_FILES ? DL_APP_FILES
                         : j->kind == JK_TAI_PLUGIN ? DL_TAI_PLUGIN
                         : j->kind == JK_PLUGIN ? DL_PLUGIN : j->kind == JK_FILE ? DL_FILE
                         : j->kind == JK_DATA ? DL_DATA : DL_VPK;
                char path[192];
                if (kind == DL_TRANS) snprintf(path, sizeof(path), "ux0:rePatch/%s", j->tids[0]);
                else snprintf(path, sizeof(path), "%s", j->msg);
                int reg_index=j->dl;
                if(kind==DL_VPK&&(!strcmp(j->slug,"no-im-not-a-human")||lp_beta_url(j->url)))reg_index=BETA_REG_VPK;
                if(reg_index>=0)reg_set(j->slug,reg_index,kind,j->version,j->name,path);
                sfx("complete");
                if (j->kind == JK_TAI_PLUGIN)
                    snprintf(t,sizeof(t),"%s: %s",j->name,
                      lang==LANG_PT ? "instalado, reinicie o Vita" : "installed, reboot the Vita");
                else if (j->kind == JK_VPK) snprintf(t, sizeof(t), "%s %s", j->name, TXT(S_T_INSTALLED));
                else if (j->kind == JK_TRANS) snprintf(t, sizeof(t), "%s: %s (%s)", j->name, TXT(S_T_TRANS), j->msg);
                else if (j->kind == JK_DATA) snprintf(t, sizeof(t), "%s: %s", j->name, TXT(S_DATA_TO));
                else if (j->kind == JK_APP_FILES)
                    snprintf(t, sizeof(t), "%s. %s", TXT(S_T_TRANS), TXT(S_APP_LIVEAREA));
                else snprintf(t, sizeof(t), "%s %s", j->name, TXT(S_T_SAVED));
            } else if (j->state == J_ERROR) {
                sfx("back");
                snprintf(t, sizeof(t), "%s %s: %s", j->name, TXT(S_T_FAILED), j->msg);
            } else {
                snprintf(t, sizeof(t), "%s: %s", j->name, TXT(S_CANCELED));
            }
            toast(t);
        }
        /* telas que mostram estado de downloads se refazem */
        if (view == V_DLS || (touched && view == V_POST)) {
            int f = focus;
            rebuild();
            focus = f < nitems ? f : nitems - 1;
            if (view == V_DLS && (focus < 0 || items[focus].act == A_NONE)) focus = find_item(A_BACK, 0);
            cam_clamp();
        }
    }
}

/* Faixa de status logo acima da barra de dicas (como as notificações do PKGj):
 * mostra o download atual ou o último aviso. O conteúdo da página nunca fica por baixo dela,
 * porque a área útil da tela diminui enquanto ela aparece. */
static Job *current_job(void) {
    Job *j = NULL;
    for (int i = 0; i < jobs_count(); i++) {
        Job *k = jobs_get(i);
        if (k && k->state > J_QUEUED && k->state < J_DONE && k->kind != JK_SELF) j = k;
    }
    return j;
}

static int strip_visible(void) {
    if (upd_job >= 0 || !started || now_s - intro_t0 < T_DONE) return 0;
    if (toasts[0].text[0] && now_s - toasts[0].t0 < 4.0) return 1;
    return current_job() != NULL;
}

/* Status/toasts live INSIDE the existing shortcut bar, not in an extra row.
 * Long messages cycle through visible characters as a pixel-text marquee. */
static void draw_strip(float hint_right) {
    if (!strip_visible()) return;
    float x = hint_right + 6, avail = SCR_W - x - 16;
    if (avail < 100) return; /* shortcuts always take priority */
    char msg[512] = "";
    Toast *t = &toasts[0];
    double e = now_s - t->t0;
    if (t->text[0] && e < 4.0) {
        /* Status punctuation follows the label; never prefix with !. */
        size_t n = strlen(t->text);
        snprintf(msg, sizeof(msg), n && (t->text[n - 1] == '!' ||
                                          t->text[n - 1] == '.' || t->text[n - 1] == '?')
                 ? "%s" : "%s!", t->text);
    } else {
        Job *j = current_job();
        if (!j) return;
        float k = job_frac(j);
        if (j->state == J_DOWNLOAD && j->pr.done > 0) {
            char size[24] = "";
            fmt_size((long long)j->pr.speed, size, sizeof(size));
            snprintf(msg, sizeof(msg), "%s - %s %d%% %s/s",
                     j->name, job_state_text(j), (int)(k * 100), size);
        } else {
            snprintf(msg, sizeof(msg), "%s - %s", j->name, job_state_text(j));
        }
        int n = jobs_active();
        if (n > 1) {
            size_t off = strlen(msg);
            snprintf(msg + off, sizeof(msg) - off, " (+%d)", n - 1);
        }
    }
    float y = SCR_H - 30 + hint_slide;
    vita2d_draw_rectangle(x - 4, SCR_H - 32 + hint_slide, SCR_W - x - 12, 30,
                          RGBA8(0x06, 0x06, 0x06, 0xFF));
    if (body_width(msg) <= avail) {
        body_draw(msg, x + avail - body_width(msg), y, C_SOFT);
        return;
    }
    /* Character-stepped loop avoids drawing outside the free space (no clip API). */
    static char cycle[600];
    snprintf(cycle, sizeof(cycle), "%s     *     ", msg);
    int len = (int)strlen(cycle);
    if (!len) return;
    int offset = ((int)(now_s * 9.0)) % len;
    char visible[256] = "";
    for (int i = 0; i < len && i < (int)sizeof(visible) - 1; i++) {
        int n = (int)strlen(visible);
        visible[n] = cycle[(offset + i) % len];
        visible[n + 1] = 0;
        if (body_width(visible) > avail) { visible[n] = 0; break; }
    }
    body_draw(visible, x, y, C_SOFT);
}

/* tela da atualização do próprio app */
static void draw_update(void) {
    Job *j = upd_job >= 0 ? job_by_id(upd_job) : NULL;
    if (!j || j->state >= J_DONE) return;
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 0xE6));
    float w = 680, h = 330, x = (SCR_W - w) / 2, y = (SCR_H - h) / 2;
    halo_draw(x - 28, y - 28, w + 56, h + 56, 1, 1);
    vita2d_draw_rectangle(x, y, w, h, C_PANEL);
    frame_rect(x, y, w, h, 4, C_WHITE);
    const char *brand = "WOLFF'S ROOM";
    float brand_x = x + (w - title_width(brand, 3)) / 2;
    for (int i = 0; brand[i]; i++) {
        char ch[2] = {brand[i], 0};
        float bounce = -fabsf(sinf((float)now_s * 4.8f - i * .48f)) * 7.f;
        float cx = brand_x + i * 24;
        title_draw(ch, cx + 4, y + 48 + 4 + bounce, 3, C_SHADOW);
        title_draw(ch, cx, y + 48 + bounce, 3, C_WHITE);
    }
    char t[96];
    snprintf(t, sizeof(t), "%s", TXT(S_UPD_TITLE));
    upper_latin1(t);
    title_draw_shadow(t, x + (w - title_width(t, 2)) / 2, y + 96, 2, C_WHITE, C_SHADOW);
    char v[64];
    snprintf(v, sizeof(v), "v%s > v%s", WS_VERSION, app_rel.version);
    title_draw(v, x + (w - title_width(v, 2)) / 2, y + 128, 2, C_SOFT);
    float k = job_frac(j);
    char s[96];
    if (j->state == J_DOWNLOAD) snprintf(s, sizeof(s), "%s %d%%", job_state_text(j), (int)(k * 100));
    else snprintf(s, sizeof(s), "%s", job_state_text(j));
    body_draw(s, x + (w - body_width(s)) / 2, y + 168, C_TEXT);
    frame_rect(x + 40, y + 198, w - 80, 40, 4, C_WHITE);
    seg_bar(x + 50, y + 208, w - 100, 20, k, C_WHITE, RGBA8(0x24, 0x24, 0x24, 0xFF));
    char pc[8];
    snprintf(pc, sizeof(pc), "%d%%", (int)(k * 100));
    title_draw(pc, x + (w - title_width(pc, 1)) / 2, y + 246, 1, C_SOFT);
    const char *n = TXT(S_UPD_RESTART);
    body_draw(n, x + (w - body_width(n)) / 2, y + 272, C_MUTED);
    char sk[64];
    snprintf(sk, sizeof(sk), "%s", TXT(S_UPD_SKIP));
    float sw = body_width(sk) + 22;
    btn_icon(1, x + (w - sw) / 2, y + 307);
    body_draw(sk, x + (w - sw) / 2 + 22, y + 301, C_WHITE);
}

/* Same square 4px border, 48-56px height, Press Start text and primary
 * white-fill visual language as the Store's normal Download buttons. */
static void draw_translation_action(float x, float y, float w, const char *label,
                                    int primary, int disabled) {
    float h = 48;
    unsigned fill = disabled ? C_LINE : primary ? C_WHITE : C_DARK;
    unsigned border = disabled ? C_BTNBRD : primary ? C_WHITE : C_BTNBRD;
    unsigned ink = disabled ? C_MUTED : primary ? C_DARK : C_WHITE;
    if (primary && !disabled) vita2d_draw_rectangle(x + 4, y + 4, w, h, C_SH1);
    vita2d_draw_rectangle(x, y, w, h, fill);
    frame_rect(x, y, w, h, 4, border);
    float tw = title_width(label, 2);
    title_draw(label, x + (w - tw) / 2, y + 16, 2, ink);
}

static void draw_vdb_notice(void){
 if(!vdb_modal)return;const float x=100,y=116,w=760,h=324;
 vita2d_draw_rectangle(0,0,SCR_W,SCR_H,RGBA8(0,0,0,0xE5));halo_draw(x-16,y-16,w+32,h+32,0,1);vita2d_draw_rectangle(x,y,w,h,C_PANEL);frame_rect(x,y,w,h,4,C_WHITE);
 const char*heading=vdb_modal==2?(lang==LANG_PT?"REINICIAR VITA":"RESTART VITA"):vdb_modal==3?(lang==LANG_PT?"NAO FOI POSSIVEL CONCLUIR":"COULD NOT COMPLETE"):(lang==LANG_PT?"PLUGIN INCOMPATIVEL":"INCOMPATIBLE PLUGIN");
 title_draw(heading,x+(w-title_width(heading,2))/2,y+24,2,C_WHITE);vita2d_draw_rectangle(x+28,y+70,w-56,4,C_LINE);
 const char*lines[3];
 if(vdb_modal==1){lines[0]=lang==LANG_PT?"vdb_daemon.suprx está habilitado no config.txt.":"vdb_daemon.suprx is enabled in config.txt.";lines[1]=lang==LANG_PT?"Ele é incompatível com o LiveAreaPlus.":"It conflicts with LiveAreaPlus.";lines[2]=lang==LANG_PT?"Desative e reinicie. OK fecha sem ativar.":"Disable and restart. OK closes without enabling.";}
 else if(vdb_modal==2){lines[0]=lang==LANG_PT?"Há alterações pendentes no config.txt.":"There are pending config.txt changes.";lines[1]=lang==LANG_PT?"Reinicie o Vita para aplicá-las.":"Restart the Vita to apply them.";lines[2]=lang==LANG_PT?"Downloads em segundo plano continuam desativados.":"Background downloads remain disabled.";}
 else if(vdb_disable_failed==2){lines[0]=lang==LANG_PT?"Não foi possível reiniciar o Vita.":"Could not restart the Vita.";lines[1]=lang==LANG_PT?"Reinicie pelo menu do sistema.":"Restart using the system menu.";lines[2]="";}
 else{lines[0]=lang==LANG_PT?"Não foi possível verificar ou alterar o config.":"Could not check or change the config.";lines[1]=vdb_disable_failed?(lang==LANG_PT?"Confira config e backups antes de reiniciar.":"Check config and backups before restarting."):(lang==LANG_PT?"Nenhuma tarefa em segundo plano foi iniciada.":"No background task was started.");lines[2]="";}
 for(int i=0;i<3;++i){char text[256];utf8_to_latin1(lines[i],text,sizeof(text));body_draw(text,x+28,y+102+i*40,i==0?C_WHITE:C_MUTED);}
 if(vdb_modal==3){char code[48];snprintf(code,sizeof(code),"%08X",(unsigned)vdb_error);body_draw(code,x+28,y+182,C_PROGRESS_LOW);draw_translation_action(324,358,312,"OK",1,0);}
 else{const char*first=vdb_modal==2?(lang==LANG_PT?"REINICIAR":"RESTART"):(lang==LANG_PT?"DESATIVAR":"DISABLE");const char*second=vdb_modal==2?(lang==LANG_PT?"DEPOIS":"LATER"):"OK";draw_translation_action(132,358,328,first,vdb_row==0,0);draw_translation_action(500,358,328,second,vdb_row==1,0);}
}

static void draw_translation_confirm(void) {
    if (trans_confirm_post < 0) return;
    const float x = 100, y = 64, w = 760, h = 410;
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 0xE5));
    halo_draw(x - 16, y - 16, w + 32, h + 32, 0, 1);
    vita2d_draw_rectangle(x, y, w, h, C_PANEL);
    frame_rect(x, y, w, h, 4, C_WHITE);
    const char *heading = TXT(S_TRANS_DIALOG_TITLE);
    title_draw(heading, x + (w - title_width(heading, 2)) / 2, y + 26, 2, C_WHITE);
    vita2d_draw_rectangle(x + 28, y + 76, w - 56, 4, C_LINE);

    if (trans_confirm_app) {
        char destination[128];
        snprintf(destination, sizeof(destination), "%s",
                 lang == LANG_PT ? "Destino: ux0:app/PCSF00007/"
                                 : "Destination: ux0:app/PCSF00007/");
        body_draw(destination, x + 28, y + 108, C_WHITE);
        body_draw(lang == LANG_PT ? "Backup: ux0:data/WolffsStore/backups/"
                                 : "Backup: ux0:data/WolffsStore/backups/",
                  x + 28, y + 156, C_MUTED);
        body_draw(TXT(S_APP_LIVEAREA), x + 28, y + 204, C_GOLD);
        const char *status = trans_confirm_base_missing
            ? (lang == LANG_PT ? "BLOQUEADO: instale o jogo PCSF00007 primeiro."
                               : "BLOCKED: install game PCSF00007 first.")
            : (lang == LANG_PT ? "RAR contendo apenas torrent sera rejeitado."
                               : "Torrent-only archives will be rejected.");
        body_draw(status, x + 28, y + 254,
                  trans_confirm_base_missing ? C_PROGRESS_LOW : C_MUTED);
    } else {
        body_draw(TXT(S_TRANS_REQUIRE), x + 28, y + 108, C_TEXT);
        /* Both status strings came through the standard UTF-8 -> Latin-1
         * UI pipeline. The detected status is highlighted in gold. */
        body_draw(trans_confirm_plugin ? TXT(S_TRANS_DETECTED) : TXT(S_TRANS_MISSING),
                  x + 28, y + 151, trans_confirm_plugin ? C_GOLD : C_PROGRESS_LOW);
        char note_utf8[180], note[180];
        if (trans_confirm_mod) {
            const Download *d = &g_posts[trans_confirm_post].dls[trans_confirm_dl];
            snprintf(note_utf8, sizeof(note_utf8),
                     lang == LANG_PT ? "Mod existente será salvo em %s_bkp."
                                     : "Existing mod backed up as %s_bkp.",
                     d->ntids ? d->tids[0] : "PCSE...");
        } else {
            snprintf(note_utf8, sizeof(note_utf8), "%s",
                     lang == LANG_PT ? "Nenhum mod existente será alterado."
                                     : "No existing mods will be changed.");
        }
        utf8_to_latin1(note_utf8, note, sizeof(note));
        body_draw(note, x + 28, y + 206, C_MUTED);
        if (trans_confirm_backup) {
            char msg[180];
            utf8_to_latin1(lang == LANG_PT
                          ? "BLOQUEADO: backup _bkp já existe. Preserve-o!"
                          : "BLOCKED: a _bkp backup already exists.", msg, sizeof(msg));
            body_draw(msg, x + 28, y + 250, C_PROGRESS_LOW);
        } else if (!trans_confirm_plugin) {
            body_draw(lang == LANG_PT ? "Ative o rePatch no taiHEN e reinicie o Vita."
                                     : "Enable rePatch in taiHEN and restart your Vita.",
                      x + 28, y + 250, C_MUTED);
        } else {
            body_draw(lang == LANG_PT ? "Destino: ux0:rePatch/"
                                     : "Destination: ux0:rePatch/",
                      x + 28, y + 250, C_MUTED);
        }
    }

    const int blocked = trans_confirm_backup || trans_confirm_base_missing ||
                        (!trans_confirm_app && !trans_confirm_plugin);
    const float by = y + 316;
    draw_translation_action(x + 32, by, 328, TXT(S_TRANS_CONFIRM), 1, blocked);
    draw_translation_action(x + 400, by, 328, TXT(S_TRANS_CANCEL), 0, 0);
}

static void draw_plugin_advice(void) {
    if (plugin_advice_post < 0) return;
    const float x = 100, y = 64, w = 760, h = 410;
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 0xE5));
    halo_draw(x - 16, y - 16, w + 32, h + 32, 0, 1);
    vita2d_draw_rectangle(x, y, w, h, C_PANEL);
    frame_rect(x, y, w, h, 4, C_WHITE);
    const Download *d=&g_posts[plugin_advice_post].dls[plugin_advice_dl];
    const int tai=d->type==DL_TAI_PLUGIN;
    const char *heading=tai
        ? (lang==LANG_PT ? "INSTALAR TOUCHONVITA?" : "INSTALL TOUCHONVITA?")
        : TXT(S_CAP_TITLE);
    title_draw(heading,x+(w-title_width(heading,2))/2,y+26,2,C_WHITE);
    vita2d_draw_rectangle(x+28,y+76,w-56,4,C_LINE);
    if(tai){
        body_draw(lang==LANG_PT ? "O jogo Darkest Dungeon deve estar instalado."
                                : "Darkest Dungeon must be installed.",x+28,y+115,C_GOLD);
        body_draw(lang==LANG_PT ? "Backup de config.txt e plugin anterior."
                                : "Backup of config.txt and previous plugin.",x+28,y+164,C_WHITE);
        body_draw(lang==LANG_PT ? "Instala ur0:tai e ux0:data. Reinicie o Vita."
                                : "Installs to ur0:tai and ux0:data. Reboot PS Vita.",x+28,y+217,C_MUTED);
    }else{
        char line[160];
        snprintf(line,sizeof(line),"%s%s",TXT(S_CAP_RECOMMEND),d->advisory_plugin);
        body_draw(line,x+28,y+115,C_GOLD);
        body_draw(TXT(S_CAP_CPU),x+28,y+164,C_WHITE);
        body_draw(TXT(S_CAP_OPTIONAL),x+28,y+217,C_MUTED);
    }
    draw_translation_action(x + 32, y + 316, 328, TXT(S_TRANS_CONFIRM), 1, 0);
    draw_translation_action(x + 400, y + 316, 328, TXT(S_TRANS_CANCEL), 0, 0);
}

static void draw_data_choice(void) {
    if (data_choice_post < 0) return;
    const float x = 150, y = 118, w = 660, h = 308;
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, 0xE5));
    halo_draw(x - 16, y - 16, w + 32, h + 32, 0, 1);
    vita2d_draw_rectangle(x, y, w, h, C_PANEL);
    frame_rect(x, y, w, h, 4, C_WHITE);
    int closed_beta=data_choice_beta==2;
    const char *heading = closed_beta?(lang==LANG_PT?"BETA FECHADA":"CLOSED BETA"):(lang == LANG_PT ? "COMO BAIXAR?" : "HOW TO DOWNLOAD?");
    title_draw(heading, x + (w - title_width(heading, 2)) / 2, y + 26, 2, C_WHITE);
    body_draw(closed_beta?(lang==LANG_PT?"Para jogar: Key valida e Wi-Fi.":"Playing requires a valid Key and Wi-Fi."):(lang == LANG_PT ? "Escolha onde o download deve continuar." : "Choose where the download should continue."), x + 34, y + 82, C_MUTED);
    if(closed_beta)body_draw(lang==LANG_PT?"Baixar nao concede acesso a Beta.":"Downloading does not grant beta access.",x+34,y+106,C_TEXT);
    const char *labels[2] = {closed_beta&&!background_downloads?(lang==LANG_PT?"CONTINUAR":"CONTINUE"):(lang == LANG_PT ? "NA LOJA" : "IN STORE"),
                             closed_beta&&!background_downloads?(lang==LANG_PT?"CANCELAR":"CANCEL"):(lang == LANG_PT ? "SEGUNDO PLANO" : "IN BACKGROUND")};
    for (int i = 0; i < 2; ++i) {
        WsDownloadChoiceRect hit=ws_download_choice_rect(i);float bx=hit.x,by=hit.y;
        unsigned bg = i == data_choice_row ? C_WHITE : C_DARK;
        unsigned fg = i == data_choice_row ? C_DARK : C_WHITE;
        vita2d_draw_rectangle(bx, by, hit.w, hit.h, bg);
        frame_rect(bx, by, hit.w, hit.h, 4, C_WHITE);
        title_draw(labels[i], bx + (286 - title_width(labels[i], 2)) / 2, by + 27, 2, fg);
    }
    if(closed_beta){
        const char *detail=data_choice_dl==0?(lang==LANG_PT?"VPK: 35 MB. Nao baixa os dados.":"VPK: 35 MB. Does not download game data."):data_choice_dl==1?(lang==LANG_PT?"Somente dados: 558 MB; 1,42 GB extraidos.":"Data only: 558 MB; 1.42 GB extracted."):(lang==LANG_PT?"VPK + dados necessarios (35 + 558 MB).":"VPK + required game data (35 + 558 MB).");
        body_draw(detail,x+34,y+218,C_MUTED);
        body_draw(data_choice_dl==0?(lang==LANG_PT?"Os dados precisam ser instalados a parte.":"Game data must be installed separately."):(lang==LANG_PT?"A Store reaproveita os dados instalados.":"The Store reuses installed game data."),x+34,y+244,C_SOFT);
        body_draw(background_downloads?(lang==LANG_PT?"LiveArea: finalize em Downloads.":"LiveArea: finish in Downloads."):(lang==LANG_PT?"X confirma   O cancela":"X confirms   O cancels"),x+34,y+270,C_SOFT);
        return;
    }
    body_draw(lang == LANG_PT ? "Atualizou? Reinicie o Vita antes da LiveArea." :
                                "Updated? Restart before using LiveArea.",x+34,y+218,C_MUTED);
    int is_vpk=!data_choice_beta&&g_posts[data_choice_post].dls[data_choice_dl].type==DL_VPK;
#ifdef WS_BETA_TEST
    if(data_choice_beta){BetaProject bp;is_vpk=beta_project(g_posts[data_choice_post].slug,&bp)&&data_choice_dl>=0&&data_choice_dl<bp.count&&(!strcmp(bp.assets[data_choice_dl].type,"vpk")||!strcmp(bp.slug,"no-im-not-a-human"));}
#endif
    body_draw(is_vpk?(lang==LANG_PT?"Após baixar, instale pela tela Downloads.":"After downloading, install from Downloads."):(lang==LANG_PT?"X confirma   O cancela":"X confirms   O cancels"),x+34,y+244,C_SOFT);
}

/* Patch notes are a one-time modal AFTER the welcome animation. */
static void draw_update_notes(void) {
    if (!update_notes_visible) return;
    float p = fmaxf(0.f, fminf(1.f, (float)((now_s - update_notes_t0) / .25)));
    p = 1.f - powf(1.f - p, 3.f);
    const float x = 110, y = 74 + 18 * (1 - p), w = 740, h = 396;
    vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, (int)(0xDD * p)));
    halo_draw(x - 16, y - 16, w + 32, h + 32, 1, p);
    vita2d_draw_rectangle(x, y, w, h, col_alpha(C_PANEL, p));
    frame_rect(x, y, w, h, 4, col_alpha(C_WHITE, p));
    char headline[100], line[220], details[3][220];
    utf8_to_latin1(lang == LANG_PT ? "NOTAS DA ATUALIZAÇÃO" : "UPDATE NOTES",
                   headline, sizeof(headline));
    title_draw(headline, x + (w - title_width(headline, 2)) / 2,
               y + 34, 2, col_alpha(C_WHITE, p));
    snprintf(line, sizeof(line), "Wolff's Store v%s", WS_VERSION);
    body_draw(line, x + (w - body_width(line)) / 2, y + 79, col_alpha(C_GOLD, p));
    vita2d_draw_rectangle(x + 32, y + 111, w - 64, 4, col_alpha(C_LINE, p));
    /* Concise, user-visible update notes MUST change with every release. */
#if WS_BACKGROUND_DATA
    static const char *pt[] = {
        "VPK e dados beta em segundo plano.",
        "Abra os jogos beta instalados pela loja.",
        "Capas e capturas recentes ficam em cache."};
    static const char *en[] = {
        "Background beta VPK and data downloads.",
        "Open installed beta games in the Store.",
        "Recent covers and screenshots stay cached."};
#else
    static const char *pt[] = {
        "RE4: MediaFire como servidor prioritario.",
        "Troca de servidor se o primeiro falhar.",
        "Validação SHA-256 mantida em todas as partes."};
    static const char *en[] = {
        "RE4: MediaFire as the primary server.",
        "Automatic fallback if the first server fails.",
        "SHA-256 verification retained for every part."};
#endif
    for (int i = 0; i < 3; i++) {
        utf8_to_latin1(lang == LANG_PT ? pt[i] : en[i], details[i], sizeof(details[i]));
        body_draw(details[i], x + 40, y + 138 + i * 52, col_alpha(C_WHITE, p));
    }
    vita2d_draw_rectangle(x + 32, y + 324, w - 64, 4, col_alpha(C_LINE, p));
    const char *close = lang == LANG_PT ? "X  FECHAR" : "X  CLOSE";
    title_draw(close, x + (w - title_width(close, 2)) / 2,
               y + 347, 2, col_alpha(C_WHITE, p));
}

/* ================================================================ main */

int main(void) {
    for (int l = 0; l < 2; l++)
        for (int k = 0; k < S_COUNT; k++) utf8_to_latin1(UI_UTF8[l][k], UI[l][k], sizeof(UI[l][k]));

    if(vita2d_init_advanced(2u*1024*1024)<0)return 1;
    vita2d_set_clear_color(C_BG);
    vita2d_set_vblank_wait(1);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);

    gfx_init();
    startup_load_layers();
    poll_box_tex = vita2d_load_PNG_file("app0:data/polls/caixa.png");
    poll_paper_tex = vita2d_load_PNG_file("app0:data/polls/papel.png");
    if (poll_box_tex) vita2d_texture_set_filters(poll_box_tex,
        SCE_GXM_TEXTURE_FILTER_POINT, SCE_GXM_TEXTURE_FILTER_POINT);
    if (poll_paper_tex) vita2d_texture_set_filters(poll_paper_tex,
        SCE_GXM_TEXTURE_FILTER_POINT, SCE_GXM_TEXTURE_FILTER_POINT);
    audio_init();
    settings_load();
    jobs_set_language(lang);
    reg_load();
    sceSysmoduleLoadModule(SCE_SYSMODULE_IME);
    SceCommonDialogConfigParam cdc;
    sceCommonDialogConfigParamInit(&cdc);
    sceCommonDialogSetConfigParam(&cdc);
    /* catálogo: o último sincronizado (cartão) ou o que veio no VPK */
    int cached = store_load_cache(g_posts, MAX_POSTS, &app_rel);
    /* Refresh in background. A slow connection never blocks the local catalog. */
    first_sync = 1;
    if (cached > 0) g_nposts = cached;
    else catalog_load("app0:data/catalog.txt");
    feat = featured_post_for_device();
    load_covers();
    make_mosaic();
    /* Defer helper removal only until it has finished exiting, not until a
     * SECOND launch of Store. The updater writes the marker after promotion. */
    fs_mkdir_p(WS_DATA);
    {
        char *seen = fs_read(WS_DATA "/journal_seen_slug.txt", NULL);
        if (seen) {
            snprintf(journal_seen_slug, sizeof(journal_seen_slug), "%.47s", seen);
            free(seen);
        }
    }
    {
        int last_len = 0;
        char *last = fs_read(WS_DATA "/last_started_version.txt", &last_len);
        free(last);
        fs_write(WS_DATA "/last_started_version.txt", WS_VERSION, (int)strlen(WS_VERSION));
        char *seen = fs_read(WS_DATA "/release_notes_seen.txt", NULL);
        if (last_len <= 0 && !seen) {
            /* Fresh Store installation is not an update. */
            fs_write(WS_DATA "/release_notes_seen.txt", WS_VERSION, (int)strlen(WS_VERSION));
        } else if (!seen || strcmp(seen, WS_VERSION) != 0) {
            update_notes_pending = 1;
        }
        free(seen);
    }
    /* Existing v1.0.10 updater may have left a delete-on-boot marker.
     * Do not remove its LiveArea title from the foreground Store process. */
    updater_retire_marker_at_startup();

    /* sobras de uma atualização do próprio app */
    fs_rm_rf(WS_PKG_SELF);
    fs_rm_rf(WS_PKG_UPD);
    net_init(); /* Initialize once before any network worker can run. */
    jobs_init();
#ifdef WS_BETA_TEST
    beta_init();
#endif
    start_sync(0);

    double t_start = clock_s();
    app_clock_t0 = t_start;
    now_s = 0;
    first_sync_t0 = now_s;
    view_t0 = 0;
    build_home();
    /* Title cues begin only after apply_sync has applied latest featured
     * metadata and the featured artwork/mosaic was rebuilt. */

    unsigned prev = 0;
    int prev_ly = 128;
    double rep_t = 0;
    int rep_dir = -1;
    int touching = 0;
    float t_x0 = 0, t_y0 = 0, t_last = 0, t_cam0 = 0;
    double t_t0 = 0;
    int dragged = 0;
    int music_started_after_frame = 0;

    for (;;) {
        now_s = clock_s() - t_start;
        /* Vita RTC is local: select the daypart automatically and refresh
         * only occasionally, including when the console clock changes. */
        static double ost_clock_next = 0;
        if (now_s >= ost_clock_next) {
            audio_ost_refresh_clock();
            ost_clock_next = now_s + 20.0;
        }
        SceCtrlData pad;
        memset(&pad, 0, sizeof(pad));
        sceCtrlPeekBufferPositive(0, &pad, 1);
        unsigned b = pad.buttons, down = b & ~prev;
        prev = b;

        /* analógico esquerdo funciona como direcional */
        if (pad.ly < 40) b |= SCE_CTRL_UP;
        if (pad.ly > 216) b |= SCE_CTRL_DOWN;
        if (pad.lx < 40) b |= SCE_CTRL_LEFT;
        if (pad.lx > 216) b |= SCE_CTRL_RIGHT;

        if (first_sync) {
            /* Opening and synchronization are non-interactive. */
        } else if (!started) {
            if (down & (SCE_CTRL_START | SCE_CTRL_CROSS | SCE_CTRL_CIRCLE)) start_intro();
        } else if (now_s - intro_t0 < T_DONE) {
            /* ✕ ou START durante a intro: pula para o final */
            if (down & (SCE_CTRL_START | SCE_CTRL_CROSS)) {
                intro_t0 = now_s - T_DONE;
                ncues = cue_next = 0;
                wave_t0 = -100;
                rebuild();
                for (int i = 0; i < nitems; i++)
                    if (items[i].act == A_POST && items[i].arg == feat && items[i].h <= 96) focus = i;
            }
        } else if (update_notes_visible) {
            if (down & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START))
                close_update_notes();
        } else if (vdb_modal) {
            if(vdb_modal!=3){if(down&(SCE_CTRL_LEFT|SCE_CTRL_UP))vdb_row=0;if(down&(SCE_CTRL_RIGHT|SCE_CTRL_DOWN))vdb_row=1;}
            if((down&SCE_CTRL_CROSS)&&now_s-vdb_opened>=0.15)ws_vdb_select(vdb_modal==3?0:vdb_row);
            else if(down&SCE_CTRL_CIRCLE)ws_vdb_select(1);
        } else if (ime_open) {
            /* o teclado do sistema cuida da entrada */
#ifdef WS_BETA_TEST
        } else if(report_open){
            BetaReportResult rs;beta_report_result(&rs);
            if(report_attach_open){
                int n=report_mapped.attachment_count;
                if(down&SCE_CTRL_CIRCLE){report_attach_open=0;report_notice[0]=0;}
                else if(down&SCE_CTRL_CROSS)report_attach_toggle(report_attach_row);
                else if(n>0){
                    if(down&SCE_CTRL_UP)report_attach_row=(report_attach_row+n-1)%n;
                    if(down&SCE_CTRL_DOWN)report_attach_row=(report_attach_row+1)%n;
                    if(down&SCE_CTRL_LTRIGGER)report_attach_row=(report_attach_row+ n-5%n)%n;
                    if(down&SCE_CTRL_RTRIGGER)report_attach_row=(report_attach_row+5)%n;
                    report_attach_page=report_attach_row/5;
                }
            }else if(!rs.busy){
                if(down&SCE_CTRL_CIRCLE)report_close();
                else if(down&SCE_CTRL_CROSS)report_select(0);
                else if(!rs.issue){
                    if(down&SCE_CTRL_UP){report_row=(report_row+6)%7;sfx("hover");}
                    if(down&SCE_CTRL_DOWN){report_row=(report_row+1)%7;sfx("hover");}
                    if(down&SCE_CTRL_LEFT)report_select(-1);
                    if(down&SCE_CTRL_RIGHT)report_select(1);
                }
            }
#endif
        } else if (vid_open) {
            if (down & SCE_CTRL_CIRCLE) close_video();
            if (down & SCE_CTRL_CROSS) video_toggle_pause();
            if (down & (SCE_CTRL_RIGHT | SCE_CTRL_RTRIGGER)) video_seek(10);
            if (down & (SCE_CTRL_LEFT | SCE_CTRL_LTRIGGER)) video_seek(-10);
        } else if (snd_menu) {
            if (down & SCE_CTRL_LEFT && snd_row > 0) { snd_row = 0; sfx("hover"); }
            if (down & SCE_CTRL_RIGHT && snd_row < 1) { snd_row = 1; sfx("hover"); }
            if (down & SCE_CTRL_CROSS) snd_menu_toggle(snd_row);
            if (down & (SCE_CTRL_CIRCLE | SCE_CTRL_UP)) { snd_menu = 0; sfx("back"); }
        } else if (data_choice_post >= 0) {
            if (down & (SCE_CTRL_LEFT | SCE_CTRL_UP)) { data_choice_row = 0; sfx("hover"); }
            if (down & (SCE_CTRL_RIGHT | SCE_CTRL_DOWN)) { data_choice_row = 1; sfx("hover"); }
            if (down & SCE_CTRL_CROSS) close_data_choice(1);
            else if (down & SCE_CTRL_CIRCLE) close_data_choice(0);
        } else if (plugin_advice_post >= 0) {
            if (down & SCE_CTRL_CIRCLE) close_plugin_advice(0);
            else if (down & SCE_CTRL_CROSS) close_plugin_advice(1);
        } else if (trans_confirm_post >= 0) {
            if (down & SCE_CTRL_CIRCLE) close_translation_confirm(0);
            else if (down & SCE_CTRL_CROSS) close_translation_confirm(1);
        } else if (settings_open) {
            int dir = (down & SCE_CTRL_UP) ? 0 : (down & SCE_CTRL_DOWN) ? 1 : -1;
            if (pad.ly < 40 && !(prev_ly < 40)) dir = 0;
            if (pad.ly > 216 && !(prev_ly > 216)) dir = 1;
            if (dir == 0 && settings_row > 0) { settings_row--; sfx("hover"); }
            if (dir == 1 && settings_row < settings_rows() - 1) { settings_row++; sfx("hover"); }
            if (down & SCE_CTRL_LEFT) settings_change(-1);
            if (down & SCE_CTRL_RIGHT) settings_change(1);
            if (down & SCE_CTRL_CROSS) settings_change(0);
            if (down & SCE_CTRL_CIRCLE) settings_back();
            if (down & SCE_CTRL_START) close_settings();
        } else if (upd_job >= 0 && job_by_id(upd_job) && job_by_id(upd_job)->state < J_DONE) {
            /* atualização do app na tela: ○ deixa para depois */
            if (down & SCE_CTRL_CIRCLE) {
                jobs_cancel(upd_job);
                upd_job = -1;
                upd_skipped = 1;
                sfx("back");
            }
        } else if (viewer >= 0) {
            if (down & (SCE_CTRL_CIRCLE | SCE_CTRL_CROSS)) back();
            if (down & (SCE_CTRL_RTRIGGER | SCE_CTRL_RIGHT) && shot_count) {
                select_shot((viewer + 1) % shot_count);
                sfx("tick");
            }
            if (down & (SCE_CTRL_LTRIGGER | SCE_CTRL_LEFT) && shot_count) {
                select_shot((viewer + shot_count - 1) % shot_count);
                sfx("tick");
            }
        } else {
            int dir = (b & SCE_CTRL_UP) ? 0 : (b & SCE_CTRL_DOWN) ? 1 : (b & SCE_CTRL_LEFT) ? 2 : (b & SCE_CTRL_RIGHT) ? 3 : -1;
            if (dir >= 0) {
                if (dir != rep_dir) {
                    move(dir);
                    rep_dir = dir;
                    rep_t = now_s + .35;
                } else if (now_s >= rep_t) {
                    move(dir);
                    rep_t = now_s + .12;
                }
            } else {
                rep_dir = -1;
            }
            if (down & SCE_CTRL_CROSS) activate(focus);
            if (down & SCE_CTRL_CIRCLE) back();
            if (down & SCE_CTRL_TRIANGLE) start_sync(1);      /* sincronizar com o repo */
            if (down & SCE_CTRL_SQUARE) {                       /* downloads */
                if (view == V_DLS) back();
                else {
                    sfx("open");
                    go(V_DLS, 0);
                }
            }
            if (down & SCE_CTRL_SELECT) open_search();          /* pesquisa */
            if (down & SCE_CTRL_START) open_settings();         /* configurações */
            if (down & SCE_CTRL_LTRIGGER) {
                cam_target -= SCR_H - 120;
                cam_clamp();
            }
            if (down & SCE_CTRL_RTRIGGER) {
                cam_target += SCR_H - 120;
                cam_clamp();
            }
            /* analógico direito rola a página */
            int ry = pad.ry - 128;
            if (ry > 24 || ry < -24) {
                cam_target += ry / 10.f;
                cam_clamp();
            }
        }

        /* toque: arrastar rola, tocar abre */
        SceTouchData td;
        memset(&td, 0, sizeof(td));
        sceTouchPeek(SCE_TOUCH_PORT_FRONT, &td, 1);
        if (td.reportNum > 0) {
            float tx = td.report[0].x / 2.f, ty = td.report[0].y / 2.f;
            if (!touching) {
                touching = 1;
                dragged = 0;
                t_x0 = tx;
                t_y0 = ty;
                t_cam0 = cam_target;
                t_t0 = now_s;
                data_choice_touch=data_choice_post>=0?ws_download_choice_hit(tx,ty):-1;
                vdb_touch_generation=vdb_modal?vdb_generation:0;vdb_touch=vdb_modal&&now_s-vdb_opened>=0.15?ws_vdb_hit(tx,ty):-1;
            } else if (fabsf(ty - t_y0) > 16 || fabsf(tx - t_x0) > 16) {
                dragged = 1;
            }
            /* passar o dedo no logo: as letras pulam com a nota (como o hover no PC) */
            if (started && !first_sync && !vid_open && !settings_open && !report_open && trans_confirm_post < 0 && plugin_advice_post < 0 && data_choice_post < 0 && !vdb_modal && !vdb_touch_generation) {
                float wy = ty + cam;
                float logo_x = first_sync ? (SCR_W - title_width(LOGO, 5)) / 2 : LOGO_X;
                float logo_y = first_sync ? SCR_H / 2 - 52 : 30;
                float logo_step = first_sync ? 40 : LOGO_STEP;
                if (wy >= logo_y && wy < logo_y + 56 && tx >= logo_x && tx < logo_x + 13 * logo_step) {
                    int li = (int)((tx - logo_x) / logo_step);
                    if (li >= 0 && li < 13 && LOGO[li] != ' ' && now_s - letter_hop[li] > .2) {
                        letter_hop[li] = now_s;
                        sfx_letter(li);
                    }
                }
            }
            if (dragged && viewer < 0 && !vid_open && !settings_open && !report_open && !snd_menu && !update_notes_visible && trans_confirm_post < 0 && plugin_advice_post < 0 && data_choice_post < 0 && !vdb_modal && !vdb_touch_generation) {
                cam_target = t_cam0 - (ty - t_y0);
                cam_clamp();
                cam = cam_target;
            }
            if(vdb_touch_generation&&(td.reportNum!=1||vdb_generation!=vdb_touch_generation||ws_vdb_hit(tx,ty)!=vdb_touch))vdb_touch=-1;
            if(data_choice_post>=0&&data_choice_touch>=0&&(td.reportNum!=1||ws_download_choice_hit(tx,ty)!=data_choice_touch))data_choice_touch=-1;
            t_last = ty;
        } else if (touching) {
            touching = 0;
            if(vdb_touch_generation){
                if(vdb_modal&&vdb_generation==vdb_touch_generation&&!dragged){if(vdb_touch>=0)ws_vdb_select(vdb_touch);else if(ws_vdb_hit(t_x0,t_y0)<0)ws_vdb_select(1);}vdb_touch=-1;vdb_touch_generation=0;
            }else if(data_choice_post>=0){
                if(data_choice_touch>=0){data_choice_row=data_choice_touch;data_choice_touch=-1;close_data_choice(1);}
                else if(ws_download_choice_outside(t_x0,t_y0))close_data_choice(0);
            } else if (!dragged && now_s - t_t0 < .6) {
                if (first_sync) {
                    /* Keep falling logo and update frame uninterrupted. */
                } else if (!started) start_intro();
                else if (vid_open) video_toggle_pause();
                else if (update_notes_visible) close_update_notes();
#ifdef WS_BETA_TEST
                else if(report_open){if(!ime_open)report_touch(t_x0,t_y0);}
#endif
                else if (plugin_advice_post >= 0) {
                    if (t_y0 >= 380 && t_y0 < 428) {
                        if (t_x0 >= 132 && t_x0 < 460) close_plugin_advice(1);
                        else if (t_x0 >= 500 && t_x0 < 828) close_plugin_advice(0);
                    } else if (t_y0 < 70 || t_y0 > 475) close_plugin_advice(0);
                } else if (trans_confirm_post >= 0) {
                    if (t_y0 >= 380 && t_y0 < 428) {
                        if (t_x0 >= 132 && t_x0 < 460) close_translation_confirm(1);
                        else if (t_x0 >= 500 && t_x0 < 828) close_translation_confirm(0);
                    } else if (t_y0 < 70 || t_y0 > 475) close_translation_confirm(0);
                } else if (snd_menu_touch(t_x0, t_y0)) {
                } else if (t_x0 >= 24 && t_x0 < 24 + 72 && t_y0 + cam >= 12 && t_y0 + cam < 12 + 76 && !settings_open) {
                    if (view != V_HOME) go(V_HOME, 0);
                    else {
                        bark_t0 = now_s; /* na Home, tocar na pata: latido */
                        sfx("bark");
                    }
                } else if (ime_open) {
                } else if (settings_open) {
                    float x, y, w, h, rh;
                    settings_geometry(&x, &y, &w, &h, &rh);
                    int row = (int)((t_y0 - (y + 90)) / rh);
                    if (t_x0 < x || t_x0 > x + w || t_y0 < y || t_y0 > y + h) settings_back();
                    else if (t_y0 >= y + 90 && row >= 0 && row < settings_rows()) {
                        settings_row = row;
                        int activate_row=settings_page==SETTINGS_ROOT||settings_page==SETTINGS_BETA||settings_page==SETTINGS_BETA_PROJECTS;
#ifdef WS_BETA_TEST
                        if(settings_page==SETTINGS_GENERAL&&row==beta_general_row())activate_row=1;
#endif
                        settings_change(activate_row ? 0 : (t_x0 < x + w / 2 ? -1 : 1));
                    }
                } else if (viewer >= 0) back();
                else {
                    float px = t_x0, py = t_y0 + cam;
                    for (int i = nitems - 1; i >= 0; i--) {
                        Item *it = &items[i];
                        if (px >= it->x && px < it->x + it->w && py >= it->y && py < it->y + it->h && it->pop <= now_s) {
                            focus = i;
                            activate(i);
                            break;
                        }
                    }
                }
            }
        }
        (void)t_last;

        prev_ly = pad.ly;
        poll_ime();
#ifdef WS_BETA_TEST
        {static double next_beta=0;static int previous_beta=-1;BetaState bs;beta_state(&bs);
         if(!first_sync&&started&&!report_open&&now_s>=next_beta){
             if(!bs.busy&&fs_exists(WS_DATA "/beta-credential"))beta_refresh();
             next_beta=now_s+120;
         }
         if(previous_beta!=bs.version){previous_beta=bs.version;if(view==V_POST|| (view==V_CAT&&cat_has_beta_filter(view_cat))){rebuild();cam_clamp();}}
        }
#endif
        run_cues();
        if (first_sync) startup_tick_sounds();
        tick_store();
        {
            float nh = 36; /* notifications reuse unused right side of hints */
            if (nh != hint_h) {
                hint_h = nh;
                cam_follow();
                cam_clamp();
            }
        }
        if (fabsf(cam_target - cam) > 1) scroll_t = now_s;
        cam += (cam_target - cam) * .25f;
        if (fabsf(cam_target - cam) < .5f) cam = cam_target;

        prepare_visible_images();
        update_viewer_image();
        vita2d_set_clear_color(started ? C_BG : RGBA8(0, 0, 0, 0xFF));
        /* libvita2d reuses transient vertex storage on the next begin. */
        vita2d_wait_rendering_done();
        vita2d_start_drawing();
        vita2d_clear_screen();
        if (first_sync) {
            draw_first_sync();
        } else if (!started) {
            draw_title_screen(now_s - title_t0, 0);
        } else {
            double t = now_s - intro_t0;
            float save = cam;
            cam = (float)(int)cam;
            draw_page();
            cam = save;
            draw_poll_vote_animation();
            /* a pergunta some com o efeito de TV desligando (.3 s, 5 passos) */
            if (t < .3) draw_title_screen(now_s - title_t0, ((int)(t / .06) + 1) / 5.f);
            if (viewer >= 0) draw_viewer();
            if (now_s - intro_t0 >= T_DONE) {
                draw_update();
            }
            draw_snd_menu();
            draw_settings();
            float dy, al;
            if (pop_state(intro_t0 + T_UI, &dy, &al)) {
                if (viewer < 0) draw_scrollbar(al);
                hint_slide = 36 * (1 - al);
                float hint_right = draw_hints();
                if (now_s - intro_t0 >= T_DONE) draw_strip(hint_right);
            }
        }
        draw_video();
        draw_translation_confirm();
        draw_plugin_advice();
        draw_data_choice();
#ifdef WS_BETA_TEST
        draw_report();
#endif
        draw_update_notes();
        draw_vdb_notice();
        /* transição wr-wipe: sólido, 75%, 50%, 25% */
        double we = now_s - wipe_t0;
        if (we < .4) dither_fill((int)(we / .1), 0, 0, SCR_W, SCR_H, C_BG);
        /* brilho do app: escurece tudo por cima */
        if (brightness < 100) vita2d_draw_rectangle(0, 0, SCR_W, SCR_H, RGBA8(0, 0, 0, (100 - brightness) * 0xC0 / 60));
        vita2d_end_drawing();
        if (ime_open) vita2d_common_dialog_update(); /* teclado do sistema por cima */
        vita2d_swap_buffers();
        /* Start BGM only AFTER the fully loaded main Home has been drawn.
         * No music while loading, on the title/intro, or during handoff. */
        if (!music_started_after_frame && !first_sync && started &&
            view == V_HOME && now_s - intro_t0 >= T_DONE &&
            upd_job < 0) {
            audio_start_music_after_first_frame();
            music_started_after_frame = 1;
            ws_log("music: started after main Home became ready");
        }
    }
    return 0;
}
