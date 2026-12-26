#include "garbage.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 别名映射表：别名 -> 垃圾库中的标准物品名 */
typedef struct AliasRule {
    const char *alias;
    const char *canonical;
} AliasRule;

static const AliasRule ALIAS_RULES[] = {
    {"打包盒",     "餐盒"},
    {"外卖盒",     "餐盒"},
    {"一次性餐盒", "餐盒"},
    {"饭盒",       "餐盒"},
    {"废纽扣电池", "废电池"},
    {"纽扣电池",   "废电池"},
    {"干电池",     "废电池"},
    {"废干电池",   "废电池"},
    {"蓄电池",     "废电池"},
    {"矿泉水",     "矿泉水瓶"},
    {"塑料饮料瓶", "矿泉水瓶"},
    {"纸箱",       "快递纸箱"},
    {"瓦楞纸箱",   "快递纸箱"},
    {"旧杂志",     "旧报纸"},
    {"铝罐",       "易拉罐"},
    {"一次性口罩", "口罩"},
    {"医用口罩",   "口罩"},
    {"木筷",       "一次性筷子"},
    {"餐巾纸",     "用过的纸巾"},
    {"外卖塑料袋", "污损塑料袋"},
    {"碎瓷片",     "陶瓷碎片"}
};
#define ALIAS_COUNT ((int)(sizeof(ALIAS_RULES) / sizeof(ALIAS_RULES[0])))

unsigned int hashName(const char *name)
{
    unsigned int h = 5381;
    const unsigned char *p = (const unsigned char *)name;
    while (*p != '\0') {
        h = h * 33 + *p;
        p++;
    }
    return h % HASH_SIZE;
}

void garbageInit(GarbageTable *t)
{
    int i;
    for (i = 0; i < HASH_SIZE; i++) {
        t->buckets[i] = NULL;
    }
    t->count = 0;
}

void garbageFree(GarbageTable *t)
{
    int i;
    for (i = 0; i < HASH_SIZE; i++) {
        Garbage *p = t->buckets[i];
        while (p != NULL) {
            Garbage *next = p->next;
            free(p);
            p = next;
        }
        t->buckets[i] = NULL;
    }
    t->count = 0;
}

Garbage *garbageFind(const GarbageTable *t, const char *name)
{
    unsigned int h = hashName(name);
    Garbage *p = t->buckets[h];
    while (p != NULL) {
        if (strcmp(p->name, name) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

int garbageInsert(GarbageTable *t, const char *name, int bin,
                  const char *guide, int points)
{
    unsigned int h;
    Garbage *old;
    Garbage *g;

    if (name[0] == '\0' || bin < 0 || bin >= BIN_TYPE_COUNT) {
        return 0;
    }
    old = garbageFind(t, name);
    if (old != NULL) {
        old->bin = bin;
        old->points = points;
        strncpy(old->guide, guide, GUIDE_LEN - 1);
        old->guide[GUIDE_LEN - 1] = '\0';
        return 0;
    }
    g = (Garbage *)malloc(sizeof(Garbage));
    if (g == NULL) {
        return -1;
    }
    strncpy(g->name, name, NAME_LEN - 1);
    g->name[NAME_LEN - 1] = '\0';
    g->bin = bin;
    strncpy(g->guide, guide, GUIDE_LEN - 1);
    g->guide[GUIDE_LEN - 1] = '\0';
    g->points = points;

    h = hashName(g->name);
    g->next = t->buckets[h];
    t->buckets[h] = g;
    t->count++;
    return 1;
}

int garbageDelete(GarbageTable *t, const char *name)
{
    unsigned int h = hashName(name);
    Garbage *p = t->buckets[h];
    Garbage *prev = NULL;

    while (p != NULL) {
        if (strcmp(p->name, name) == 0) {
            if (prev == NULL) {
                t->buckets[h] = p->next;
            } else {
                prev->next = p->next;
            }
            free(p);
            t->count--;
            return 1;
        }
        prev = p;
        p = p->next;
    }
    return 0;
}

/* 去掉名称首尾空白，便于别名匹配 */
static void trimName(char *dst, const char *src, int size)
{
    int len;
    const char *p;
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
    len = (int)strlen(dst);
    while (len > 0 && isspace((unsigned char)dst[len - 1])) {
        dst[--len] = '\0';
    }
    p = dst;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (p != dst) {
        memmove(dst, p, strlen(p) + 1);
    }
}

const char *garbageAliasOf(const char *name)
{
    int i;
    if (name == NULL) {
        return NULL;
    }
    for (i = 0; i < ALIAS_COUNT; i++) {
        if (strcmp(name, ALIAS_RULES[i].alias) == 0) {
            return ALIAS_RULES[i].canonical;
        }
    }
    return name;
}

const char *garbageCanonicalName(const GarbageTable *t, const char *name)
{
    char key[NAME_LEN];
    Garbage *g;
    const char *canon;

    if (name == NULL) {
        return NULL;
    }
    trimName(key, name, sizeof(key));
    g = garbageFind(t, key);
    if (g != NULL) {
        return g->name;
    }
    canon = garbageAliasOf(key);
    if (canon != key) {
        g = garbageFind(t, canon);
        if (g != NULL) {
            return g->name;
        }
    }
    return NULL;
}

Garbage *garbageFindAlias(const GarbageTable *t, const char *name)
{
    const char *canon = garbageCanonicalName(t, name);
    return (canon == NULL) ? NULL : garbageFind(t, canon);
}

int garbageLoad(GarbageTable *t, const char *path)
{
    FILE *fp = fopen(path, "r");
    char line[LINE_LEN];

    if (fp == NULL) {
        fp = fopen(path, "w");
        if (fp == NULL) {
            return -1;
        }
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *name, *binStr, *guide, *ptsStr;
        int bin, points;
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        name = strtok(line, "|");
        binStr = strtok(NULL, "|");
        guide = strtok(NULL, "|");
        ptsStr = strtok(NULL, "|");
        if (name == NULL || binStr == NULL || guide == NULL || ptsStr == NULL) {
            continue;
        }
        bin = atoi(binStr);
        points = atoi(ptsStr);
        if (garbageInsert(t, name, bin, guide, points) == -1) {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);
    return 0;
}

int garbageSave(const GarbageTable *t, const char *path)
{
    FILE *fp = fopen(path, "w");
    int i;
    if (fp == NULL) {
        return -1;
    }
    for (i = 0; i < HASH_SIZE; i++) {
        Garbage *p = t->buckets[i];
        while (p != NULL) {
            fprintf(fp, "%s|%d|%s|%d\n", p->name, p->bin, p->guide, p->points);
            p = p->next;
        }
    }
    fclose(fp);
    return 0;
}

/* 将条目格式化为一行文本（供控制台与 GUI 共用） */
void garbageFormatItem(const Garbage *g, char *buf, int size)
{
    snprintf(buf, (size_t)size, "%s | %s | 答对 +%d 分 | %s",
             g->name, binName(g->bin), g->points, g->guide);
}
