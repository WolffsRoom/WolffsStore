#ifndef WS_RE4_INSTALL_H
#define WS_RE4_INSTALL_H
#include <stddef.h>
#include "jobs.h"
/* Experimental verified multipart/texture installation; all writes are staged. */
int re4_install(Job *j, void (*state)(Job *, int), char *err, size_t cap);
#endif
