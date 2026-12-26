#ifndef GARBAGE_H
#define GARBAGE_H

#include "common.h"

typedef struct Garbage {
    char name[NAME_LEN];
    int  bin;
    char guide[GUIDE_LEN];
    int  points;
    struct Garbage *next;
} Garbage;

typedef struct GarbageTable {
    Garbage *buckets[HASH_SIZE];
    int count;
} GarbageTable;

unsigned int hashName(const char *name);
void garbageInit(GarbageTable *t);
void garbageFree(GarbageTable *t);
int  garbageLoad(GarbageTable *t, const char *path);
int  garbageSave(const GarbageTable *t, const char *path);
Garbage *garbageFind(const GarbageTable *t, const char *name);
int  garbageInsert(GarbageTable *t, const char *name, int bin,
                   const char *guide, int points);
int  garbageDelete(GarbageTable *t, const char *name);   /* 1 删除成功，0 未找到 */
const char *garbageAliasOf(const char *name);            /* 别名转标准名，无映射时返回原名 */
const char *garbageCanonicalName(const GarbageTable *t, const char *name);
Garbage *garbageFindAlias(const GarbageTable *t, const char *name);
void garbageFormatItem(const Garbage *g, char *buf, int size);

#endif
