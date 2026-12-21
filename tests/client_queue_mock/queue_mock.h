#ifndef QUEUE_MOCK_H
#define QUEUE_MOCK_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
typedef int SceUID;typedef struct {long long st_size;unsigned st_mode;} SceIoStat;
#define SCE_O_RDONLY 0
#define SCE_O_WRONLY 1
#define SCE_O_CREAT 2
#define SCE_O_EXCL 4
#define SCE_O_TRUNC 8
#define SCE_S_ISREG(x) ((x)==1)
#define sceClibSnprintf snprintf
#define sceClibMemcpy memcpy
extern "C" {
int sceIoGetstat(const char*,SceIoStat*);int sceIoOpen(const char*,int,int);int sceIoClose(int);
int sceIoRead(int,void*,unsigned);int sceIoWrite(int,const void*,unsigned);int sceIoRemove(const char*);
int sceIoRename(const char*,const char*);int sceIoMkdir(const char*,int);int sceIoSync(const char*,int);
uint64_t sceKernelGetSystemTimeWide(void);
}
#endif
