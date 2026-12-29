#ifndef WS_NOTHUMAN_PUBLIC_H
#define WS_NOTHUMAN_PUBLIC_H
#include "beta.h"
#define WS_NH_PUBLIC_MANIFEST "https://downloads.wolffsroom.store/v1/download/nothuman/manifest.json"
/* -1: external link; 0: VPK; 1: data archive. */
int nh_public_link_type(const char *slug,const char *url);
int nh_public_parse(const char *json,BetaProject *project,char urls[2][512]);
enum { NH_MANIFEST_OFFLINE=-1, NH_MANIFEST_CLOCK=-2, NH_MANIFEST_FORMAT=-3, NH_MANIFEST_MEMORY=-4 };
int nh_public_project(BetaProject *project,char urls[2][512]);
#endif
