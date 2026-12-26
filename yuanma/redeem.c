#include "redeem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Prize {
    int id;
    const char *name;
    int cost;
} Prize;

typedef struct RedeemRecord {
    char user_id[MAX_ID];
    int  prize_id;
    char prize_name[NAME_LEN];
    int  cost;
    char time[20];
    struct RedeemRecord *next;
} RedeemRecord;

/* 固定奖品目录，不做库存管理 */
static const Prize PRIZES[] = {
    {1, "免洗洗手液",     50},
    {2, "食堂饮料券",     80},
    {3, "洗衣券（一次）", 120},
    {4, "校园文创帆布袋", 150}
};
#define PRIZE_COUNT ((int)(sizeof(PRIZES) / sizeof(PRIZES[0])))

static void copyStr(char *dst, const char *src, int size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
}

static int parseRecordLine(char *line, RedeemRecord *r)
{
    char *f[5];
    int i;
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
    }
    for (i = 0; i < 5; i++) {
        f[i] = strtok(i == 0 ? line : NULL, "|");
        if (f[i] == NULL) {
            return 0;
        }
    }
    copyStr(r->user_id, f[0], MAX_ID);
    r->prize_id = atoi(f[1]);
    copyStr(r->prize_name, f[2], NAME_LEN);
    r->cost = atoi(f[3]);
    copyStr(r->time, f[4], (int)sizeof(r->time));
    return 1;
}

static RedeemRecord *redeemLoadRecords(const char *path, int *total)
{
    FILE *fp = fopen(path, "r");
    RedeemRecord *head = NULL;
    char line[LINE_LEN];
    *total = 0;

    if (fp == NULL) {
        fp = fopen(path, "w");
        if (fp == NULL) {
            return NULL;
        }
        fclose(fp);
        return NULL;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        RedeemRecord tmp;
        RedeemRecord *node;
        if (!parseRecordLine(line, &tmp)) {
            continue;
        }
        node = (RedeemRecord *)malloc(sizeof(RedeemRecord));
        if (node == NULL) {
            break;
        }
        *node = tmp;
        node->next = head;
        head = node;
        (*total)++;
    }
    fclose(fp);
    return head;
}

static void redeemFreeRecords(RedeemRecord *head)
{
    while (head != NULL) {
        RedeemRecord *next = head->next;
        free(head);
        head = next;
    }
}

int redeemGetPrizes(PrizeInfo *out, int max)
{
    int i, n = (PRIZE_COUNT < max) ? PRIZE_COUNT : max;
    for (i = 0; i < n; i++) {
        out[i].id = PRIZES[i].id;
        copyStr(out[i].name, PRIZES[i].name, NAME_LEN);
        out[i].cost = PRIZES[i].cost;
    }
    return n;
}

int redeemAppendRecord(const char *userId, int prizeId, const char *prizeName,
                       int cost, const char *time)
{
    FILE *fp = fopen(FILE_REDEEM, "a");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "%s|%d|%s|%d|%s\n", userId, prizeId, prizeName, cost, time);
    fclose(fp);
    return 1;
}

int redeemFormatAllRecords(const char *path, char *outRows, int maxRows, int rowSize)
{
    RedeemRecord *head, *p;
    int total = 0, n = 0;

    head = redeemLoadRecords(path, &total);
    for (p = head; p != NULL && n < maxRows; p = p->next) {
        snprintf(outRows + (size_t)n * rowSize, (size_t)rowSize,
                 "兑换 | %s | 编号%d %s | 消耗 %d 分 | %s",
                 p->user_id, p->prize_id, p->prize_name, p->cost, p->time);
        n++;
    }
    redeemFreeRecords(head);
    return n;
}
