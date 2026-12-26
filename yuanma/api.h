#ifndef API_H
#define API_H

#include "common.h"
#include "garbage.h"
#include "user.h"
#include "quiz.h"
#include "redeem.h"

#define API_MSG_LEN   256
#define API_ROW_LEN   256

typedef struct AppContext {
    GarbageTable gt;
    UserList     users;
    int          role;              /* ROLE_GUEST / ROLE_STUDENT / ROLE_ADMIN */
    char         currentUserId[MAX_ID];
} AppContext;

typedef struct ApiResult {
    int  ok;                        /* 1 成功，0 失败 */
    char msg[API_MSG_LEN];          /* UTF-8 提示文本 */
} ApiResult;

typedef struct ApiQueryRow {
    char name[NAME_LEN];
    int  bin;
    char guide[GUIDE_LEN];
    int  points;
} ApiQueryRow;

typedef struct ApiQuizOutcome {
    int  ok;
    char item[NAME_LEN];
    int  chosen_bin;
    int  correct_bin;
    int  is_correct;
    int  award;                     /* 本次实际加分 */
    int  today_points;              /* 今日累计得分 */
    int  total_points;              /* 用户总积分 */
    char guide[GUIDE_LEN];
    char msg[API_MSG_LEN];
} ApiQuizOutcome;

typedef PrizeInfo ApiPrize;
typedef struct ApiRankRow {
    char id[MAX_ID];
    int  points;
} ApiRankRow;

void apiInit(AppContext *ctx);
void apiDestroy(AppContext *ctx);

ApiResult apiRegister(AppContext *ctx, const char *id, const char *pwd, const char *pwd2);
ApiResult apiLogin(AppContext *ctx, const char *id, const char *pwd, int *role);
void      apiLogout(AppContext *ctx);

int  apiQuery(AppContext *ctx, const char *keyword, int binFilter,
              ApiQueryRow *rows, int maxRows);
int  apiQuizPick(const GarbageTable *gt, const char *avoidItem,
                 char *itemOut, int size);
ApiQuizOutcome apiQuizSubmit(AppContext *ctx, const char *item, int chosenBin);
int  apiGetPrizes(ApiPrize *out, int max);
ApiResult apiRedeem(AppContext *ctx, int prizeId, int *newPoints);
int  apiGetRanking(AppContext *ctx, ApiRankRow *out, int max);
int  apiGetMyRecords(AppContext *ctx, char *outRows, int maxRows, int rowSize);
void apiGetMyStats(AppContext *ctx, int *attempts, int *correct, int *earned);

int  apiGetGarbageRows(AppContext *ctx, ApiQueryRow *rows, int maxRows);
int  apiGetAllUsers(AppContext *ctx, char *outRows, int maxRows, int rowSize);
int  apiGetAllQuizRecords(AppContext *ctx, char *outRows, int maxRows, int rowSize);
int  apiGetAllRedeemRecords(AppContext *ctx, char *outRows, int maxRows, int rowSize);

ApiResult apiGarbageAdd(AppContext *ctx, const char *name, int bin,
                        const char *guide, int points);
ApiResult apiGarbageModify(AppContext *ctx, const char *name, int bin,
                           const char *guide, int points);
ApiResult apiGarbageDelete(AppContext *ctx, const char *name);
ApiResult apiRestoreData(AppContext *ctx);

#endif
