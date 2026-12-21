#ifndef WS_BETA_H
#define WS_BETA_H
#define BETA_API "https://wolffs-store-beta.gabrielfwchaves.workers.dev"
#define BETA_MAX_ASSETS 12
#define BETA_MAX_ATTACHMENTS 12
#define BETA_ATTACHMENT_LIMIT 2097152
typedef struct {char id[64],type[8],name[121],sha256[65];long long size;} BetaAsset;
typedef struct {char slug[64],version[41],notes[512];int count,report,attachment_count;char attachment_paths[BETA_MAX_ATTACHMENTS][241];BetaAsset assets[BETA_MAX_ASSETS];} BetaProject;
enum { BETA_NOT_ACTIVATED, BETA_ACTIVE, BETA_REVOKED, BETA_EXPIRED, BETA_INVALID, BETA_UNAVAILABLE };
#define BETA_MAX_PROJECTS 32
typedef struct {int busy,active,version,status;char github[40],message[96],session_key[65];} BetaState;
typedef struct {char slug[64],version[41];} BetaProjectRef;
void beta_init(void);
int beta_activate(const char *key);
int beta_refresh(void);
void beta_state(BetaState *out);
int beta_project(const char *slug,BetaProject *out);
int beta_project_list(BetaProjectRef *out,int max);
int beta_credentials(char device[65],char credential[65]);
typedef struct {int busy,done,http,issue;char message[96];} BetaReportResult;
void beta_report_result(BetaReportResult *out);
void beta_report_reset(void);
int beta_report_submit(const char *slug,const char *version,const char *category,const char *title,const char *description,int include_version,const BetaProject *mapped,unsigned selected);
#endif
