#ifndef REDEEM_H
#define REDEEM_H

#include "common.h"
#include "user.h"

#define FILE_REDEEM "redeem.dat"

typedef struct PrizeInfo {
    int  id;
    char name[NAME_LEN];
    int  cost;
} PrizeInfo;

int redeemGetPrizes(PrizeInfo *out, int max);
int redeemAppendRecord(const char *userId, int prizeId, const char *prizeName,
                       int cost, const char *time);
int redeemFormatAllRecords(const char *path, char *outRows, int maxRows, int rowSize);

#endif
